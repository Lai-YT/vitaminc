#include "frontend/type_checker.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "ast/ast.hpp"
#include "ast/visitor.hpp"
#include "frontend/location.hpp"
#include "support/operator.hpp"
#include "support/scope.hpp"
#include "support/symbol.hpp"
#include "support/type.hpp"
#include "support/unique_ptr.hpp"

namespace {

template <class R, class T>
constexpr bool IsInRange(T n) noexcept {
  return n >= std::numeric_limits<R>::min() &&
         n <= std::numeric_limits<R>::max();
}

// 6.3.2.3 An integer constant expression with the value 0, or such an
// expression cast to type void *, is called a null pointer constant.
bool IsNullPointerConstant(const ExprNode& expr) {
  if (expr.int_const_val.has_value() && expr.int_const_val.value() == 0) {
    return true;
  }
  if (const auto* cast_expr = dynamic_cast<const CastExprNode*>(&expr)) {
    return cast_expr->type->IsVoidPtr() &&
           IsNullPointerConstant(*cast_expr->expr);
  }
  return false;
}

// 6.5.16.1 One of the following shall hold:
// * the left operand has qualified or unqualified arithmetic type and the
//   right has arithmetic type;
// * the left operand has a qualified or unqualified version of a structure or
//   union type compatible with the type of the right;
// * both operands are pointers to qualified or unqualified versions of
//   compatible types, and the type pointed to by the left has all the
//   qualifiers of the type pointed to by the right;
// * one operand is a pointer to an object or incomplete type and the other is
//   a pointer to a qualified or unqualified version of void, and the type
//   pointed to by the left has all the qualifiers of the type pointed to by
//   the right;
// * the left operand is a pointer and the right is a null pointer constant; or
// * the left operand has type _Bool and the right is a pointer.
bool IsCompatibleAssignment(const Type& lhs_type, const ExprNode& rhs) {
  // Most of the checks are covered by the convertibility, except the null
  // pointer constant case.

  if (lhs_type.IsConvertibleTo(*rhs.type)) {
    return true;
  }

  return lhs_type.Is<PtrType>() && IsNullPointerConstant(rhs);
}

}  // namespace

bool TypeChecker::IsInBodyOf_(BodyType type) const {
  return std::find(body_types_.begin(), body_types_.end(), type) !=
         body_types_.end();
}

NonNullUniquePtr<Type> TypeChecker::ResolveType_(const Type& type) {
  if (type.IsArithmetic() || type.Is<VoidType>()) {
    return type.Clone();
  }

  // Lookup the definition.
  // NOTE: unnamed types should always be defined at appearance; no resolution
  // required.

  if (const auto* record_type = type.As<RecordType>()) {
    if (record_type->IsUnnamed()) {
      return record_type->Clone();
    }
    if (auto* entry = env_.LookUpType(record_type->id())) {
      return entry->type->Clone();
    }
    // 6.7.2.3p7: A struct/union tag appearing without a visible prior
    // declaration (e.g., `struct S *p;`) declares an incomplete type in the
    // current scope. Registering it here ensures a later definition in the same
    // scope completes this canonical RecordType in place.
    auto* entry =
        env_.AddType(MakeNonNullUniquePtr<TypeEntry>(
                         record_type->id(), record_type->Clone(), false),
                     env_.CurrentScopeKind());
    return entry->type->Clone();
  }

  // Resolve recursively.

  if (const auto* ptr_type = type.As<PtrType>()) {
    return MakeNonNullUniquePtr<PtrType>(ResolveType_(ptr_type->base_type()));
  }

  if (const auto* arr_type = type.As<ArrType>()) {
    auto elem_type = ResolveType_(arr_type->element_type());
    if (const auto* expr_arr = arr_type->As<ExprBoundArrType>()) {
      const auto& len_expr = expr_arr->len_expr();
      Visit(*len_expr);
      // 6.7.5.2p1: If they are present, the expressions in brackets shall have
      // integer type. If the expression is a constant expression, it shall have
      // a value greater than zero.
      if (!len_expr->type->IsInteger()) {
        ErrorTypeAt_(len_expr->loc, "size of array has non-integer type '{}'",
                     *len_expr->type);
      }
      if (!len_expr->int_const_val) {
        ErrorAt_(len_expr->loc,
                 "array size is not an integer constant expression");
      }
      if (*len_expr->int_const_val <= 0) {
        ErrorAt_(len_expr->loc, "size of array must be positive (got {})",
                 static_cast<std::int64_t>(*len_expr->int_const_val));
      }
      return MakeNonNullUniquePtr<ConstBoundArrType>(
          std::move(elem_type),
          static_cast<std::size_t>(*len_expr->int_const_val));
    }
    if (const auto* const_arr = arr_type->As<ConstBoundArrType>()) {
      return MakeNonNullUniquePtr<ConstBoundArrType>(std::move(elem_type),
                                                     const_arr->len());
    }
    return MakeNonNullUniquePtr<UnboundedArrType>(std::move(elem_type));
  }

  if (const auto* func_type = type.As<FuncType>()) {
    auto ret_type = ResolveType_(func_type->return_type());
    auto param_types = std::vector<NonNullUniquePtr<Type>>{};
    param_types.reserve(func_type->param_types().size());

    for (const auto& param_type : func_type->param_types()) {
      param_types.push_back(ResolveType_(*param_type));
    }
    return MakeNonNullUniquePtr<FuncType>(
        std::move(ret_type), std::move(param_types), func_type->IsVariadic());
  }

  assert(false);
}

void TypeChecker::VisitDeclStmt(DeclStmtNode& decl_stmt) {
  for (auto& decl : decl_stmt.decls) {
    Visit(*decl);
  }
}

std::optional<__int128> TypeChecker::FoldCastConst_(
    const Type& target_type, const ExprNode& expr) const {
  if (!expr.int_const_val) {
    return std::nullopt;
  }
  const __int128 val = *expr.int_const_val;
  if (target_type.Is<CharType, SCharType>()) {
    // Plain char is signed; convert through signed char to apply its
    // representation and preserve the resulting value in int_const_val.
    return static_cast<__int128>(static_cast<signed char>(val));
  }
  if (target_type.Is<UCharType>()) {
    return static_cast<__int128>(static_cast<unsigned char>(val));
  }
  if (target_type.Is<ShortType>()) {
    return static_cast<__int128>(static_cast<std::int16_t>(val));
  }
  if (target_type.Is<UShortType>()) {
    return static_cast<__int128>(static_cast<std::uint16_t>(val));
  }
  if (target_type.Is<UIntType>()) {
    return static_cast<__int128>(static_cast<std::uint32_t>(val));
  }
  if (target_type.Is<IntType, EnumType>()) {
    return static_cast<__int128>(static_cast<std::int32_t>(val));
  }
  if (target_type.Is<ULongType, ULongLongType>()) {
    return static_cast<__int128>(static_cast<std::uint64_t>(val));
  }
  if (target_type.Is<LongType, LongLongType>()) {
    return static_cast<__int128>(static_cast<std::int64_t>(val));
  }
  // Cannot be folded, e.g., (void*)0.
  return std::nullopt;
}

void TypeChecker::ConvertIfNeeded_(const Type& target_type,
                                   NonNullUniquePtr<ExprNode>& expr) {
  if (expr->type->IsEqual(target_type)) {
    return;
  }
  // Treat `enum` and `int` as representationally identical.
  if (expr->type->Is<IntType, EnumType>() &&
      target_type.Is<IntType, EnumType>()) {
    return;
  }
  auto const_val = FoldCastConst_(target_type, *expr);
  const auto loc = expr->loc;
  expr = MakeNonNullUniquePtr<CastExprNode>(loc, target_type.Clone(),
                                            std::move(expr));
  expr->int_const_val = const_val;
}

void TypeChecker::DecayIfNeeded_(NonNullUniquePtr<ExprNode>& expr) {
  // 6.3.2.1
  // 3 Except when it is the operand of the sizeof operator or the unary &
  // operator, or is a string literal used to initialize an array, an expression
  // that has type "array of type" is converted to an expression with type
  // "pointer to type" that points to the initial element of the array object
  // and is not an lvalue. If the array object has register storage class, the
  // behavior is undefined.
  //
  // 4 A function designator is an expression that has function type. Except
  // when it is the operand of the sizeof operator or the unary & operator, a
  // function designator with type "function returning type" is converted to an
  // expression that has type "pointer to function returning type".
  if (expr->type->Is<ArrType, FuncType>()) {
    const auto loc = expr->loc;
    auto decayed = expr->type->Decay();
    expr = MakeNonNullUniquePtr<CastExprNode>(loc, std::move(decayed),
                                              std::move(expr));
    expr->value_category = ValueCategory::kRvalue;
  }
}

void TypeChecker::ConsumeAsRvalue_(NonNullUniquePtr<ExprNode>& expr) {
  // 6.3.2.1p2 Except when it is the operand of the sizeof operator, the unary &
  // operator, the ++ operator, the -- operator, or the left operand of the .
  // operator or an assignment operator, an lvalue that does not have array type
  // is converted to the value stored in the designated object (and is no longer
  // an lvalue).
  //
  // Array and function designators decay to pointer rvalues (6.3.2.1p3-4),
  DecayIfNeeded_(expr);
  expr->value_category = ValueCategory::kRvalue;
}

void TypeChecker::PromoteIfNeeded_(NonNullUniquePtr<ExprNode>& expr) {
  // 6.3.1.1
  // If an int can represent all values of the original type, the value is
  // converted to an int; otherwise, it is converted to an unsigned int. These
  // are called the integer promotions. All other types are unchanged by the
  // integer promotions.
  //
  // The integer promotions preserve value including sign. This implementation's
  // int can represent every value of both short types.
  if (expr->type->IsCharacter() || expr->type->Is<ShortType, UShortType>()) {
    ConvertIfNeeded_(IntType{}, expr);
  }
}

NonNullUniquePtr<Type> TypeChecker::UsualArithmeticConvert_(
    NonNullUniquePtr<ExprNode>& lhs, NonNullUniquePtr<ExprNode>& rhs) {
  assert(lhs->type->IsArithmetic() && rhs->type->IsArithmetic());

  auto convert_operands = [&](NonNullUniquePtr<Type> res) {
    ConvertIfNeeded_(*res, lhs);
    ConvertIfNeeded_(*res, rhs);
    return res;
  };

  // 6.3.1.8
  // The integer promotions are performed on both operands.
  // Then the following rules are applied to the promoted operands:
  PromoteIfNeeded_(lhs);
  PromoteIfNeeded_(rhs);

  // * If both operands have the same type, then no further conversion is
  // needed.
  if (lhs->type->Is<IntType, EnumType>() &&
      rhs->type->Is<IntType, EnumType>()) {
    return convert_operands(MakeNonNullUniquePtr<IntType>());
  }
  if (lhs->type->IsEqual(*rhs->type)) {
    return lhs->type->Clone();
  }

  // * Otherwise, if both operands have signed integer types or both have
  // unsigned integer types, the operand with the type of lesser integer
  // conversion rank is converted to the type of the operand with greater
  // rank.
  if (lhs->type->IsSigned() == rhs->type->IsSigned()) {
    const auto& greater = lhs->type->IntegerRank() >= rhs->type->IntegerRank()
                              ? *lhs->type
                              : *rhs->type;
    return convert_operands(greater.Clone());
  }

  const Type& unsigned_type = lhs->type->IsUnsigned() ? *lhs->type : *rhs->type;
  const Type& signed_type = lhs->type->IsSigned() ? *lhs->type : *rhs->type;
  // * Otherwise, if the operand that has unsigned integer type has rank greater
  // or equal to the rank of the type of the other operand, then the operand
  // with signed integer type is converted to the type of the operand with
  // unsigned integer type.
  if (unsigned_type.IntegerRank() >= signed_type.IntegerRank()) {
    return convert_operands(unsigned_type.Clone());
  }

  // * Otherwise, if the type of the operand with signed integer type can
  // represent all of the values of the type of the operand with unsigned
  // integer type, then the operand with unsigned integer type is converted to
  // the type of the operand with signed integer type.
  if (signed_type.size() > unsigned_type.size()) {
    return convert_operands(signed_type.Clone());
  }

  auto corresponding_unsigned =
      [](const Type& signed_type) -> NonNullUniquePtr<Type> {
    if (signed_type.Is<LongLongType>()) {
      return MakeNonNullUniquePtr<ULongLongType>();
    }
    if (signed_type.Is<LongType>()) {
      return MakeNonNullUniquePtr<ULongType>();
    }
    return MakeNonNullUniquePtr<UIntType>();
  };
  // * Otherwise, both operands are converted to the unsigned integer type
  // corresponding to the type of the operand with signed integer type.
  return convert_operands(corresponding_unsigned(signed_type));
}

class TypeChecker::InitializerChecker
    : public ModifyingAstVisitor<TypeChecker::InitializerChecker, void,
                                 const Type&, NonNullUniquePtr<ExprNode>&,
                                 bool> {
 public:
  explicit InitializerChecker(TypeChecker& type_checker)
      : type_checker_{type_checker} {}

  /// @brief Checks whether `init` can be used to initialize an `object_type`
  /// object and wraps necessary casts around `init`.
  void Check(const Type& object_type, NonNullUniquePtr<ExprNode>& init,
             bool is_static_storage) {
    type_checker_.Visit(*init);
    Visit(*init, object_type, init, is_static_storage);
  }

 private:
  friend class AstVisitor<TypeChecker::InitializerChecker, void, true,
                          const Type&, NonNullUniquePtr<ExprNode>&, bool>;

  void VisitInitListExpr(InitListExprNode& init_list, const Type& object_type,
                         NonNullUniquePtr<ExprNode>& init,
                         bool is_static_storage) {
    if (const auto* arr_type = object_type.As<ArrType>()) {
      if (arr_type->element_type().IsCharacter() &&
          init_list.inits.size() == 1 &&
          init_list.inits.front()->kind == AstNode::NodeKind::kStrLiteralExpr) {
        Check(object_type, init_list.inits.front(), is_static_storage);
      } else {
        for (auto& elem : init_list.inits) {
          Check(arr_type->element_type(), elem, is_static_storage);
        }
      }
      init->type = object_type.Clone();
      return;
    }

    if (const auto* record_type = object_type.As<RecordType>()) {
      // Excess positional initializers have no corresponding member type to
      // check with.
      for (auto i = std::size_t{0},
                e = std::min(init_list.inits.size(), record_type->SlotCount());
           i < e; ++i) {
        Check(*record_type->fields().at(i)->type, init_list.inits.at(i),
              is_static_storage);
      }
      init->type = object_type.Clone();
      return;
    }

    if (init_list.inits.size() != 1) {
      type_checker_.ErrorAt_(init_list.inits.at(1)->loc,
                             "excess elements in scalar initializer");
    }
    Check(object_type, init_list.inits.front(), is_static_storage);
    init->type = object_type.Clone();
  }

  void VisitStrLiteralExpr(StrLiteralExprNode& str_lit, const Type& object_type,
                           NonNullUniquePtr<ExprNode>& init,
                           bool is_static_storage) {
    if (const auto* arr_type = object_type.As<ArrType>();
        arr_type && arr_type->element_type().IsCharacter()) {
      return;
    }
    CheckScalar_(object_type, init, /*is_str_literal=*/true, is_static_storage);
  }

  void VisitExpr(ExprNode&, const Type& object_type,
                 NonNullUniquePtr<ExprNode>& init, bool is_static_storage) {
    CheckScalar_(object_type, init, /*is_str_literal=*/false,
                 is_static_storage);
  }

  void CheckScalar_(const Type& object_type, NonNullUniquePtr<ExprNode>& init,
                    bool is_str_literal, bool is_static_storage) {
    if (object_type.Is<ArrType>()) {
      type_checker_.ErrorAt_(init->loc,
                             "array initializer must be an initializer list");
    }

    type_checker_.ConsumeAsRvalue_(init);

    // The initializer expression's type must be convertible to the object's
    // type.
    if (!IsCompatibleAssignment(object_type, *init)) {
      type_checker_.ErrorTypeAt_(
          init->loc,
          "initializing '{}' with an expression of incompatible type '{}'",
          object_type, *init->type);
    }
    // 6.7.8 All the expressions in an initializer for an object that has static
    // storage duration shall be constant expressions or string literals.
    if (is_static_storage && !init->int_const_val && !is_str_literal) {
      type_checker_.ErrorAt_(
          init->loc, "initializer element is not a compile-time constant");
    }
    type_checker_.ConvertIfNeeded_(object_type, init);
  }

  TypeChecker& type_checker_;
};

void TypeChecker::VisitVarDecl(VarDeclNode& decl) {
  const bool is_file_scope = env_.CurrentScopeKind() == ScopeKind::kFile;

  // Determine linkage (6.2.2).
  if (is_file_scope && decl.storage_class == StorageClass::kStatic) {
    // File-scope `static` gives internal linkage.
    decl.linkage = Linkage::kInternal;
  } else if (decl.storage_class == StorageClass::kExtern) {
    // `extern` inherits linkage from a visible prior declaration with linkage;
    // otherwise it defaults to external linkage.
    if (auto* prior = env_.LookUpSymbol(decl.id);
        prior && prior->linkage != Linkage::kNone) {
      decl.linkage = prior->linkage;
    } else {
      decl.linkage = Linkage::kExternal;
    }
  } else if (is_file_scope) {
    // File-scope object without a storage-class specifier has external linkage.
    decl.linkage = Linkage::kExternal;
  } else {
    // Block-scope object without `extern` has no linkage.
    decl.linkage = Linkage::kNone;
  }

  // 6.2.4 An object whose identifier is declared with external or internal
  // linkage, or with the storage-class specifier static has static storage
  // duration.
  if (decl.linkage != Linkage::kNone ||
      decl.storage_class == StorageClass::kStatic) {
    decl.storage_duration = StorageDuration::kStatic;
  } else {
    decl.storage_duration = StorageDuration::kAutomatic;
  }

  // 6.7.8 If the declaration of an identifier has block scope, and the
  // identifier has external or internal linkage, the declaration shall have no
  // initializer for the identifier.
  if (!is_file_scope && decl.linkage != Linkage::kNone && decl.init) {
    ErrorAt_(decl.loc,
             "declaration of block scope identifier with linkage cannot have "
             "an initializer");
  }

  assert(!decl.IsUnnamed());
  // Two declarations in the same scope conflict if either has no linkage.
  if (auto* prior = env_.ProbeSymbol(decl.id);
      prior &&
      (decl.linkage == Linkage::kNone || prior->linkage == Linkage::kNone)) {
    ErrorAt_(decl.loc, "redefinition of '{}'", decl.id);
  }

  decl.type = ResolveType_(*decl.type);

  if (decl.linkage != Linkage::kNone) {
    // Symbols with linkage must agree across the entire translation unit.
    if (auto* prior = linkage_symbols_.Probe(decl.id)) {
      if (prior->linkage != decl.linkage) {
        ErrorAt_(decl.loc, "conflicting linkage for '{}'", decl.id);
      }
      if (!decl.type->IsEqual(*prior->type)) {
        ErrorAt_(decl.loc, "conflicting types for '{}'; was '{}'", decl.id,
                 prior->type->ToString());
      }
    } else {
      linkage_symbols_.Add(MakeNonNullUniquePtr<SymbolEntry>(decl, false));
    }
  }

  // 6.2.1 p7 ... Any other identifier has scope that begins just after the
  // completion of its declarator.
  // `int s = sizeof(s);` is valid as the initialize is in the scope where `s`
  // is declared. However, `int arr[] = {sizeof(arr)};` is not because the type
  // of`arr` isn't yet complete.
  auto* symbol = env_.AddSymbol(MakeNonNullUniquePtr<SymbolEntry>(decl, false),
                                env_.CurrentScopeKind());

  // Validate type completeness and deduce array size from initializer.
  if (auto* arr_type = decl.type->As<ArrType>()) {
    if (arr_type->element_type().IsIncomplete()) {
      ErrorTypeAt_(decl.loc, "array has incomplete element type '{}'",
                   arr_type->element_type());
    }

    if (arr_type->IsIncomplete()) {
      if (decl.init) {
        // Deduce array length from string literal or brace initializer list.
        std::size_t size = 0;

        // 6.7.8 An array of character type may be initialized by a character
        // string literal, optionally enclosed in braces.
        if (const auto* str_lit =
                dynamic_cast<const StrLiteralExprNode*>(decl.init.get());
            str_lit && arr_type->element_type().IsCharacter()) {
          size = str_lit->val.size() + 1;
        } else if (const auto* init_list =
                       dynamic_cast<const InitListExprNode*>(decl.init.get())) {
          size = init_list->inits.size();
          // A string literal in {}.
          if (arr_type->element_type().IsCharacter() && size == 1) {
            if (const auto* str_lit = dynamic_cast<const StrLiteralExprNode*>(
                    init_list->inits.front().get())) {
              size = str_lit->val.size() + 1 /* '\0' */;
            }
          }
        } else {
          ErrorAt_(decl.init->loc,
                   "array initializer must be an initializer list");
        }

        decl.type = MakeNonNullUniquePtr<ConstBoundArrType>(
            arr_type->element_type().Clone(), size);
      } else if (decl.IsDefinition()) {
        ErrorAt_(decl.loc, "array size missing in '{}'", decl.id);
      }
    }
  } else if (decl.type->IsIncomplete() && decl.IsDefinition()) {
    ErrorTypeAt_(decl.loc, "variable has incomplete type '{}'", *decl.type);
  }

  if (decl.init) {
    auto init = AsNonNullUniquePtr(std::move(decl.init));
    InitializerChecker{*this}.Check(
        *decl.type, init, decl.storage_duration == StorageDuration::kStatic);
    decl.init = std::move(init);
  }

  if (decl.linkage != Linkage::kNone) {
    // Symbols with linkage must agree across the entire translation unit.
    auto* linked_sym = linkage_symbols_.Probe(decl.id);
    assert(linked_sym);
    if (linked_sym->has_definition && decl.IsDefinition()) {
      ErrorAt_(decl.loc, "redefinition of '{}'", decl.id);
    }
    // Update incomplete type if this declaration completes it.
    if (linked_sym->type->IsIncomplete() && !decl.type->IsIncomplete()) {
      linked_sym->type = decl.type->Clone();
    }
    linked_sym->has_definition |= decl.IsDefinition();
  }
  // Update incomplete type if this declaration completes it.
  if (symbol->type->IsIncomplete() && !decl.type->IsIncomplete()) {
    symbol->type = decl.type->Clone();
  }
  symbol->has_definition |= decl.IsDefinition();
}

void TypeChecker::VisitRecordDecl(RecordDeclNode& record_decl) {
  if (auto* type = env_.ProbeType(record_decl.id);
      type && type->has_definition && record_decl.IsDefinition()) {
    ErrorAt_(record_decl.loc, "redefinition of '{}'", record_decl.id);
  }

  // 6.2.1 p7 Structure, union, and enumeration tags have scope that begins just
  // after the appearance of the tag in a type specifier that declares the tag
  if (!record_decl.IsUnnamed()) {
    auto decl_type = MakeNonNullUniquePtr<TypeEntry>(record_decl, false);
    env_.AddType(std::move(decl_type), env_.CurrentScopeKind());
  }

  // For definitions, resolve the fields' type.
  if (record_decl.IsDefinition()) {
    auto fields = std::vector<NonNullUniquePtr<Field>>{};
    fields.reserve(record_decl.members.size());
    for (auto& member : record_decl.members) {
      Visit(*member);
      if (auto* field = dynamic_cast<FieldDeclNode*>(member.get())) {
        fields.push_back(
            MakeNonNullUniquePtr<Field>(field->id, field->type->Clone()));
      }
    }

    if (!record_decl.IsUnnamed()) {
      // Complete the canonical RecordType in the type table in place so all
      // existing cloned handles (e.g. pointers to incomplete structs/unions)
      // automatically observe the completed fields.
      auto* type_entry = env_.ProbeType(record_decl.id);
      assert(type_entry);
      auto* canonical = type_entry->type->As<RecordType>();
      assert(canonical);
      canonical->Complete(std::move(fields));
      type_entry->has_definition = true;
      record_decl.type = type_entry->type->Clone();
    } else {
      record_decl.type->As<RecordType>()->Complete(std::move(fields));
    }
  }
}

void TypeChecker::VisitFieldDecl(FieldDeclNode& field) {
  field.type = ResolveType_(*field.type);
  if (field.type->IsIncomplete()) {
    ErrorTypeAt_(field.loc, "field has incomplete type '{}'", *field.type);
  }
}

void TypeChecker::VisitEnumConstDecl(EnumConstDeclNode& enum_const_decl) {
  if (env_.ProbeSymbol(enum_const_decl.id)) {
    ErrorAt_(enum_const_decl.loc, "redefinition of enumerator '{}'",
             enum_const_decl.id);
  }
  // Enum constants have type int, including when they are declared by an enum.
  if (enum_const_decl.val_expr) {
    Visit(*enum_const_decl.val_expr);
  }
}

void TypeChecker::VisitEnumDecl(EnumDeclNode& enum_decl) {
  // NOTE: There's no forward declaration for enum.
  if (env_.ProbeType(enum_decl.id)) {
    ErrorAt_(enum_decl.loc, "redefinition of '{}'", enum_decl.id);
  }

  // 6.2.1 p7 Structure, union, and enumeration tags have scope that begins just
  // after the appearance of the tag in a type specifier that declares the tag.
  if (!enum_decl.IsUnnamed()) {
    auto decl_type = MakeNonNullUniquePtr<TypeEntry>(enum_decl, false);
    env_.AddType(std::move(decl_type), env_.CurrentScopeKind());
  }

  // Set the value of the enumerators.
  // 6.7.2.2 If the first enumerator has no =, the value of its enumeration
  // constant is 0. Each subsequent enumerator with no = defines its enumeration
  // constant as the value of the constant expression obtained by adding 1 to
  // the value of the previous enumeration constant. (The use of enumerators
  // with = may produce enumeration constants with values that duplicate other
  // values in the same enumeration.)
  auto next_value = __int128{0};
  for (auto& enum_const : enum_decl.enum_consts) {
    Visit(*enum_const);
    auto value = next_value;
    if (enum_const->val_expr) {
      // 6.7.2.2 The expression that defines the value of an enumeration
      // constant shall be an integer constant expression that has a value
      // representable as an `int`.
      if (!enum_const->val_expr->type->IsInteger()) {
        ErrorAt_(enum_const->val_expr->loc,
                 "enumerator value must have integer type");
      }
      if (!enum_const->val_expr->int_const_val) {
        ErrorAt_(
            enum_const->val_expr->loc,
            "enumerator value for '{}' is not an integer constant expression",
            enum_const->id);
      }
      value = *enum_const->val_expr->int_const_val;
    }
    if (!IsInRange<int>(value)) {
      ErrorAt_(enum_const->loc, "enumerator value outside the range of 'int'");
    }
    enum_const->val = static_cast<int>(value);
    auto symbol = MakeNonNullUniquePtr<SymbolEntry>(*enum_const);
    symbol->enum_const_value = enum_const->val;
    // The enum constant is introduced as a symbol in the current scope.
    env_.AddSymbol(std::move(symbol), env_.CurrentScopeKind());
    next_value = value + 1;
  }

  if (!enum_decl.IsUnnamed()) {
    auto* symbol = env_.LookUpType(enum_decl.id);
    assert(symbol);
    symbol->has_definition = true;
  }
}

void TypeChecker::VisitFuncDecl(FuncDeclNode& func_decl) {
  auto func_symbol_scope = ScopeKind::kFile;
  if (func_decl.IsDefinition()) {
    // This invariant is enforced by the grammar.
    assert(env_.CurrentScopeKind() == ScopeKind::kFile);
  } else {
    // A function declaration can have either file scope or block scope.
    func_symbol_scope = env_.CurrentScopeKind();
    if (func_symbol_scope == ScopeKind::kBlock &&
        func_decl.storage_class != StorageClass::kNone &&
        func_decl.storage_class != StorageClass::kExtern) {
      ErrorAt_(func_decl.loc,
               "function declared in block scope cannot have explicit storage "
               "class other than 'extern'");
    }
  }

  // 6.2.2 Linkages of identifiers for functions.
  if (func_decl.storage_class == StorageClass::kStatic) {
    func_decl.linkage = Linkage::kInternal;
  } else {
    if (auto* prior = env_.LookUpSymbol(func_decl.id);
        prior && prior->linkage != Linkage::kNone) {
      func_decl.linkage = prior->linkage;
    } else {
      func_decl.linkage = Linkage::kExternal;
    }
  }

  if (auto* local_sym = env_.ProbeSymbol(func_decl.id);
      local_sym && local_sym->linkage == Linkage::kNone) {
    // A block-scope identifier with no linkage cannot be redeclared as a
    // function.
    ErrorAt_(func_decl.loc, "redefinition of '{}' as different kind of symbol",
             func_decl.id);
  }

  if (auto* linked_sym = linkage_symbols_.Probe(func_decl.id)) {
    if (linked_sym->linkage != func_decl.linkage) {
      ErrorAt_(func_decl.loc, "conflicting linkage for '{}'", func_decl.id);
    }
    if (linked_sym->has_definition && func_decl.IsDefinition()) {
      ErrorAt_(func_decl.loc, "redefinition of '{}'", func_decl.id);
    }
  }

  if (func_decl.IsDefinition()) {
    env_.PushScope(ScopeKind::kFunc);
    // NOTE: This block scope will be merged with the function body.
    // Don't pop it.
    env_.PushScope(ScopeKind::kBlock);
    env_.MergeWithNextScope();
  } else {
    env_.PushScope(ScopeKind::kParam);
  }
  for (auto& parameter : func_decl.parameters) {
    Visit(*parameter);
  }

  func_decl.type = ResolveType_(*func_decl.type);

  // The type of some parameters may be decayed to pointer type.
  // The type of the function should be updated accordingly.
  auto decayed_param_types = std::vector<NonNullUniquePtr<Type>>{};
  for (auto& parameter : func_decl.parameters) {
    decayed_param_types.push_back(parameter->type->Clone());
  }
  const auto* func_type = func_decl.type->As<FuncType>();
  assert(func_type);
  func_decl.type = MakeNonNullUniquePtr<FuncType>(
      func_type->return_type().Clone(), std::move(decayed_param_types),
      func_type->IsVariadic());
  // 6.2.1 p7 ... Any other identifier has scope that begins just after the
  // completion of its declarator.
  auto symbol =
      MakeNonNullUniquePtr<SymbolEntry>(func_decl, func_decl.IsDefinition());
  auto* added_sym = env_.AddSymbol(std::move(symbol), func_symbol_scope);
  added_sym->has_definition |= func_decl.IsDefinition();

  if (auto* linked_sym = linkage_symbols_.Probe(func_decl.id)) {
    if (!func_decl.type->IsEqual(*linked_sym->type)) {
      ErrorAt_(func_decl.loc, "conflicting types for '{}'; was '{}'",
               func_decl.id, linked_sym->type->ToString());
    }
    linked_sym->has_definition |= func_decl.IsDefinition();
  } else {
    linkage_symbols_.Add(
        MakeNonNullUniquePtr<SymbolEntry>(func_decl, func_decl.IsDefinition()));
  }

  if (func_decl.IsDefinition()) {
    defined_labels_.clear();
    pending_gotos_.clear();
    func_return_type_ = &func_decl.type->As<FuncType>()->return_type();
    func_has_return_ = false;
    Visit(*func_decl.body);
    for (const auto* goto_stmt : pending_gotos_) {
      if (!defined_labels_.count(goto_stmt->label)) {
        ErrorAt_(goto_stmt->loc, "label '{}' used but not defined",
                 goto_stmt->label);
      }
    }
    // 6.9.1 p12 If the } that terminates a function is reached, and the value
    // of the function call is used by the caller, the behavior is undefined.
    if (!func_return_type_->Is<VoidType>() && !func_has_return_) {
      // 5.1.2.2.3 ... reaching the } that terminates the main function returns
      // a value of 0.
      if (func_decl.id == "main") {
        auto ret0 = MakeNonNullUniquePtr<ReturnStmtNode>(
            Location::Invalid(),
            MakeNonNullUniquePtr<IntConstExprNode>(Location::Invalid(), 0));
        Visit(*ret0);
        func_decl.body->stmts.emplace_back(std::move(ret0));
      } else {
        // NOTE: This diagnostic is stricter than the standard requires, since
        // the caller is not required to use the return value.
        ErrorAt_(func_decl.loc, "non-void function does not return a value");
      }
    }
    func_has_return_ = false;
    func_return_type_ = nullptr;
    defined_labels_.clear();
    pending_gotos_.clear();
  }
  // Pops the function scope for definition, parameter scope for declaration.
  env_.PopScope();
}

void TypeChecker::VisitParam(ParamNode& parameter) {
  if (env_.ProbeSymbol(parameter.id)) {
    ErrorAt_(parameter.loc, "redefinition of parameter '{}'", parameter.id);
  }

  parameter.type = ResolveType_(*parameter.type);
  parameter.type = parameter.type->Decay();
  if (parameter.type->Is<VoidType>()) {
    ErrorAt_(parameter.loc, "argument may not have 'void' type");
  }

  // 6.9.1 The declarations in the declaration list shall contain no
  // storage-class specifier other than register ...
  if (parameter.storage_class != StorageClass::kNone) {
    ErrorAt_(parameter.loc,
             "invalid storage-class specifier in function declarator");
  }

  if (!parameter.IsUnnamed()) {
    auto symbol = MakeNonNullUniquePtr<SymbolEntry>(parameter);
    env_.AddSymbol(std::move(symbol), env_.CurrentScopeKind());
  }
}

void TypeChecker::VisitLoopInit(LoopInitNode& loop_init) {
  std::visit([this](auto&& clause) { Visit(*clause); }, loop_init.clause);
}

void TypeChecker::VisitCompoundStmt(CompoundStmtNode& compound_stmt) {
  env_.PushScope(ScopeKind::kBlock);
  for (auto& stmt : compound_stmt.stmts) {
    Visit(*stmt);
  }
  env_.PopScope();
}

void TypeChecker::VisitExternDecl(ExternDeclNode& extern_decl) {
  std::visit([this](auto&& extern_decl) { Visit(*extern_decl); },
             extern_decl.decl);
}

void TypeChecker::VisitTransUnit(TransUnitNode& trans_unit) {
  env_.PushScope(ScopeKind::kFile);
  for (auto& extern_decl : trans_unit.extern_decls) {
    Visit(*extern_decl);
  }
  env_.PopScope();
}

void TypeChecker::VisitIfStmt(IfStmtNode& if_stmt) {
  Visit(*if_stmt.predicate);
  ConsumeAsRvalue_(if_stmt.predicate);
  Visit(*if_stmt.then);
  if (if_stmt.or_else) {
    Visit(*if_stmt.or_else);
  }
}

void TypeChecker::VisitWhileStmt(WhileStmtNode& while_stmt) {
  Visit(*while_stmt.predicate);
  ConsumeAsRvalue_(while_stmt.predicate);
  body_types_.push_back(BodyType::kLoop);
  Visit(*while_stmt.loop_body);
  body_types_.pop_back();
}

void TypeChecker::VisitForStmt(ForStmtNode& for_stmt) {
  env_.PushScope(ScopeKind::kBlock);
  Visit(*for_stmt.loop_init);
  Visit(*for_stmt.predicate);
  ConsumeAsRvalue_(for_stmt.predicate);
  Visit(*for_stmt.step);
  body_types_.push_back(BodyType::kLoop);
  Visit(*for_stmt.loop_body);
  body_types_.pop_back();
  env_.PopScope();
}

void TypeChecker::VisitReturnStmt(ReturnStmtNode& ret_stmt) {
  assert(func_return_type_);
  // 6.8.6.4 A return statement with an expression shall not appear in a
  // function whose return type is void. A return statement without an
  // expression shall only appear in a function whose return type is void.
  if (!ret_stmt.expr) {
    if (!func_return_type_->Is<VoidType>()) {
      ErrorAt_(ret_stmt.loc, "non-void function should return a value");
    }
    return;
  }

  Visit(*ret_stmt.expr);

  auto expr = AsNonNullUniquePtr(std::move(ret_stmt.expr));
  ConsumeAsRvalue_(expr);
  func_has_return_ = true;

  if (func_return_type_->Is<VoidType>()) {
    ErrorAt_(ret_stmt.loc, "void function should not return a value");
  }
  if (!IsCompatibleAssignment(*func_return_type_, *expr)) {
    ErrorTypeAt_(
        expr->loc,
        "returning '{}' from a function with incompatible result type '{}'",
        *expr->type, *func_return_type_);
  }
  // 6.8.6.4
  // If the expression has a type different from the return type of the function
  // in which it appears, the value is converted as if by assignment to an
  // object having the return type of the function.
  ConvertIfNeeded_(*func_return_type_, expr);
  ret_stmt.expr = std::move(expr);
}

void TypeChecker::VisitGotoStmt(GotoStmtNode& goto_stmt) {
  // Backward gotos are already resolved; forward gotos are verified at the end
  // of the enclosing function body. Labels are not added to the environment.
  if (!defined_labels_.count(goto_stmt.label)) {
    pending_gotos_.push_back(&goto_stmt);
  }
}

void TypeChecker::VisitBreakStmt(BreakStmtNode& break_stmt) {
  if (!IsInBodyOf_(BodyType::kLoop) && !IsInBodyOf_(BodyType::kSwitch)) {
    ErrorAt_(break_stmt.loc,
             "'break' statement not in loop or switch statement");
  }
}

void TypeChecker::VisitContinueStmt(ContinueStmtNode& continue_stmt) {
  if (!IsInBodyOf_(BodyType::kLoop)) {
    ErrorAt_(continue_stmt.loc, "'continue' statement not in loop statement");
  }
}

void TypeChecker::VisitSwitchStmt(SwitchStmtNode& switch_stmt) {
  Visit(*switch_stmt.ctrl);
  ConsumeAsRvalue_(switch_stmt.ctrl);
  if (!switch_stmt.ctrl->type->IsInteger()) {
    ErrorTypeAt_(switch_stmt.ctrl->loc,
                 "statement requires expression of integer type, not '{}'",
                 *switch_stmt.ctrl->type);
  }
  // 6.8.4.2 The integer promotions are performed on the controlling expression.
  PromoteIfNeeded_(switch_stmt.ctrl);
  body_types_.push_back(BodyType::kSwitch);
  switch_control_type_.push_back(switch_stmt.ctrl->type.get());
  switch_already_has_default_.push_back(false);
  switch_case_values_.emplace_back();
  Visit(*switch_stmt.stmt);
  switch_case_values_.pop_back();
  switch_already_has_default_.pop_back();
  switch_control_type_.pop_back();
  body_types_.pop_back();
}

void TypeChecker::VisitIdLabeledStmt(IdLabeledStmtNode& id_labeled_stmt) {
  if (defined_labels_.count(id_labeled_stmt.label)) {
    ErrorAt_(id_labeled_stmt.loc, "redefinition of label '{}'",
             id_labeled_stmt.label);
  }
  defined_labels_.insert(id_labeled_stmt.label);
  Visit(*id_labeled_stmt.stmt);
}

void TypeChecker::VisitCaseStmt(CaseStmtNode& case_stmt) {
  if (!IsInBodyOf_(BodyType::kSwitch)) {
    ErrorAt_(case_stmt.loc, "'case' statement not in switch statement");
  }
  Visit(*case_stmt.expr);
  if (!case_stmt.expr->type->IsInteger()) {
    ErrorTypeAt_(case_stmt.expr->loc,
                 "integer constant expression must have integer type, not '{}'",
                 *case_stmt.expr->type);
  }
  if (!case_stmt.expr->int_const_val) {
    ErrorAt_(case_stmt.expr->loc,
             "expression is not an integer constant expression");
  }
  // 6.8.4.2 The constant expression in each case label is converted to the
  // promoted type of the controlling expression.
  ConvertIfNeeded_(*switch_control_type_.back(), case_stmt.expr);
  const __int128 value = *case_stmt.expr->int_const_val;
  if (!switch_case_values_.back().insert(value).second) {
    const auto formatted =
        switch_control_type_.back()->IsUnsigned()
            ? std::to_string(static_cast<std::uint64_t>(value))
            : std::to_string(static_cast<std::int64_t>(value));
    ErrorAt_(case_stmt.expr->loc, "duplicate case value '{}'", formatted);
  }
  Visit(*case_stmt.stmt);
}

void TypeChecker::VisitDefaultStmt(DefaultStmtNode& default_stmt) {
  if (!IsInBodyOf_(BodyType::kSwitch)) {
    ErrorAt_(default_stmt.loc, "'default' label not within a switch statement");
  }
  assert(!switch_already_has_default_.empty());
  if (switch_already_has_default_.back()) {
    ErrorAt_(default_stmt.loc, "multiple 'default' labels in one switch");
  }
  switch_already_has_default_.back() = true;
  Visit(*default_stmt.stmt);
}

void TypeChecker::VisitExprStmt(ExprStmtNode& expr_stmt) {
  Visit(*expr_stmt.expr);
  ConsumeAsRvalue_(expr_stmt.expr);
}

void TypeChecker::VisitInitListExpr(InitListExprNode& init_expr) {
  for (auto& inits : init_expr.inits) {
    Visit(*inits);
  }
}

void TypeChecker::VisitNullExpr(NullExprNode&) {
  /* do nothing */
}

void TypeChecker::VisitIdExpr(IdExprNode& id_expr) {
  auto* symbol = env_.LookUpSymbol(id_expr.id);
  if (!symbol) {
    ErrorAt_(id_expr.loc, "'{}' undeclared", id_expr.id);
  }
  id_expr.type = symbol->type->Clone();
  id_expr.decl_ref = symbol->decl_ref;
  // This identifier is one of the following:
  // 1. An enumeration constant (rvalue).
  // 2. A function designator (not an lvalue per 6.3.2.1p1).
  // 3. An object variable (lvalue per 6.3.2.1p1).
  if (symbol->enum_const_value) {
    id_expr.int_const_val = symbol->enum_const_value;
    id_expr.const_expr = MakeNonNullUniquePtr<IntConstExprNode>(
        id_expr.loc, *symbol->enum_const_value);
    Visit(*id_expr.const_expr);
    id_expr.value_category = ValueCategory::kRvalue;
  } else if (id_expr.type->IsObject() ||
             (id_expr.type->IsIncomplete() && !id_expr.type->Is<VoidType>())) {
    id_expr.value_category = ValueCategory::kLvalue;
  }
}

void TypeChecker::VisitIntConstExpr(IntConstExprNode& int_expr) {
  // 6.4.4.1p5: Decimal constants select the first candidate type that can
  // represent the value.
  auto select_type = [&int_expr](auto type, bool can_represent) {
    if (can_represent) {
      int_expr.type = std::move(type);
    }
    return can_represent;
  };
  const auto value = int_expr.val;
  bool selected = false;
  switch (int_expr.suffix) {
    case IntegerSuffix::kNone:
      selected = select_type(MakeNonNullUniquePtr<IntType>(),
                             IsInRange<std::int32_t>(value)) ||
                 select_type(MakeNonNullUniquePtr<LongType>(),
                             IsInRange<std::int64_t>(value)) ||
                 select_type(MakeNonNullUniquePtr<LongLongType>(),
                             IsInRange<std::int64_t>(value));
      break;
    case IntegerSuffix::kUnsigned:
      selected = select_type(MakeNonNullUniquePtr<UIntType>(),
                             IsInRange<std::uint32_t>(value)) ||
                 select_type(MakeNonNullUniquePtr<ULongType>(),
                             IsInRange<std::uint64_t>(value)) ||
                 select_type(MakeNonNullUniquePtr<ULongLongType>(),
                             IsInRange<std::uint64_t>(value));
      break;
    case IntegerSuffix::kLong:
      selected = select_type(MakeNonNullUniquePtr<LongType>(),
                             IsInRange<std::int64_t>(value)) ||
                 select_type(MakeNonNullUniquePtr<LongLongType>(),
                             IsInRange<std::int64_t>(value));
      break;
    case IntegerSuffix::kUnsignedLong:
      selected = select_type(MakeNonNullUniquePtr<ULongType>(),
                             IsInRange<std::uint64_t>(value)) ||
                 select_type(MakeNonNullUniquePtr<ULongLongType>(),
                             IsInRange<std::uint64_t>(value));
      break;
    case IntegerSuffix::kLongLong:
      selected = select_type(MakeNonNullUniquePtr<LongLongType>(),
                             IsInRange<std::int64_t>(value));
      break;
    case IntegerSuffix::kUnsignedLongLong:
      selected = select_type(MakeNonNullUniquePtr<ULongLongType>(),
                             IsInRange<std::uint64_t>(value));
      break;
  }
  if (!selected) {
    ErrorAt_(int_expr.loc, "integer literal out of range");
  }

  int_expr.int_const_val = value;
}

void TypeChecker::VisitStrLiteralExpr(StrLiteralExprNode& str_expr) {
  // 6.4.5 For character string literals, the array elements have type char, and
  // are initialized with the individual bytes of the multibyte character
  // sequence; ...
  // 6.5.1p4 A string literal is an lvalue.
  str_expr.type = MakeNonNullUniquePtr<ConstBoundArrType>(
      MakeNonNullUniquePtr<CharType>(), str_expr.val.size() + 1 /* null */);
  str_expr.value_category = ValueCategory::kLvalue;
}

void TypeChecker::VisitArrSubExpr(ArrSubExprNode& arr_sub_expr) {
  Visit(*arr_sub_expr.arr);
  ConsumeAsRvalue_(arr_sub_expr.arr);
  Visit(*arr_sub_expr.index);
  ConsumeAsRvalue_(arr_sub_expr.index);

  // NOTE: Out-of-bounds access is not an error.
  if (const auto* ptr_type = arr_sub_expr.arr->type->As<PtrType>()) {
    arr_sub_expr.type = ptr_type->base_type().Clone();
    // 6.5.2.1p2 The result of the [] operator is an lvalue.
    arr_sub_expr.value_category = ValueCategory::kLvalue;
  } else {
    // Arrays should already decayed to pointers.
    assert(!arr_sub_expr.arr->type->Is<ArrType>());
    ErrorAt_(arr_sub_expr.arr->loc,
             "subscripted value is not an array or pointer");
  }
}

void TypeChecker::VisitCondExpr(CondExprNode& cond_expr) {
  Visit(*cond_expr.predicate);
  Visit(*cond_expr.then);
  Visit(*cond_expr.or_else);

  auto& pred = cond_expr.predicate;
  auto& then = cond_expr.then;
  auto& or_else = cond_expr.or_else;
  ConsumeAsRvalue_(pred);
  ConsumeAsRvalue_(then);
  ConsumeAsRvalue_(or_else);

  // 6.5.15
  // The first operand shall have scalar type.
  // One of the following shall hold for the second and third operands:
  // * both operands have arithmetic type;
  // * both operands have the same structure or union type;
  // * both operands have void type;
  // * both operands are pointers to qualified or unqualified versions of
  //   compatible types;
  // * one operand is a pointer and the other is a null pointer constant; or
  // * one operand is a pointer to an object or incomplete type and the other is
  //   a pointer to a qualified or unqualified version of void.
  if (!pred->type->IsScalar()) {
    ErrorTypeAt_(pred->loc, "used type '{}' where scalar type is required",
                 *pred->type);
  }
  auto error_incompatible_operand = [&]() {
    ErrorTypeAt_(cond_expr.loc, "incompatible operand types ('{}' and '{}')",
                 *then->type, *or_else->type);
  };
  // If both the second and third operands have arithmetic type, the result
  // type that would be determined by the usual arithmetic conversions, were
  // they applied to those two operands, is the type of the result. If both
  // the operands have structure or union type, the result has that type. If
  // both operands have void type, the result has void type.
  if (then->type->IsArithmetic() && or_else->type->IsArithmetic()) {
    cond_expr.type = UsualArithmeticConvert_(then, or_else);
  } else if (then->type->IsEqual(*or_else->type)) {
    cond_expr.type = then->type->Clone();
  } else if (then->type->Is<PtrType>() || or_else->type->Is<PtrType>()) {
    // If both the second and third operands are pointers or one is a null
    // pointer constant and the other is a pointer, the result type is a pointer
    // to a type qualified with all the type qualifiers of the types pointed-to
    // by both operands. Furthermore, if both operands are pointers to
    // compatible types or to differently qualified versions of compatible
    // types, the result type is a pointer to an appropriately qualified version
    // of the composite type; if one operand is a null pointer constant, the
    // result has the type of the other operand; ...
    if (IsNullPointerConstant(*or_else)) {
      ConvertIfNeeded_(*then->type, or_else);
    }
    if (IsNullPointerConstant(*then)) {
      ConvertIfNeeded_(*or_else->type, then);
    }
    if (then->type->IsVoidPtr()) {
      ConvertIfNeeded_(*then->type, or_else);
    }
    if (or_else->type->IsVoidPtr()) {
      ConvertIfNeeded_(*or_else->type, then);
    }
    if (then->type->IsEqual(*or_else->type)) {
      cond_expr.type = then->type->Clone();
    } else {
      error_incompatible_operand();
    }
  } else {
    error_incompatible_operand();
  }

  if (pred->int_const_val && then->int_const_val && or_else->int_const_val) {
    cond_expr.int_const_val =
        *pred->int_const_val ? *then->int_const_val : *or_else->int_const_val;
  }
}

void TypeChecker::VisitFuncCallExpr(FuncCallExprNode& call_expr) {
  Visit(*call_expr.func_expr);
  ConsumeAsRvalue_(call_expr.func_expr);

  // The function expression should be a function pointer as a function would
  // have decayed.
  const FuncType* func_type = nullptr;
  if (const auto* ptr_type = call_expr.func_expr->type->As<PtrType>()) {
    func_type = ptr_type->base_type().As<FuncType>();
  }
  if (!func_type) {
    ErrorTypeAt_(
        call_expr.func_expr->loc,
        "called object type '{}' is not a function or function pointer",
        *call_expr.func_expr->type);
  }

  call_expr.type = func_type->return_type().Clone();

  const auto& param_types = func_type->param_types();
  auto& args = call_expr.args;
  if (func_type->IsVariadic()) {
    if (args.size() < param_types.size()) {
      ErrorAt_(
          call_expr.loc,
          "too few arguments to function call, expected at least {}, have {}",
          param_types.size(), args.size());
    }
  } else if (args.size() < param_types.size()) {
    ErrorAt_(call_expr.loc,
             "too few arguments to function call, expected {}, have {}",
             param_types.size(), args.size());
  } else if (args.size() > param_types.size()) {
    ErrorAt_(call_expr.args.at(param_types.size())->loc,
             "too many arguments to function call, expected {}, have {}",
             param_types.size(), args.size());
  }

  for (auto i = std::size_t{0}; i < args.size(); ++i) {
    auto& arg = args.at(i);
    Visit(*arg);
    ConsumeAsRvalue_(arg);

    if (i < param_types.size()) {
      const auto& param_type = param_types.at(i);
      if (!IsCompatibleAssignment(*param_type, *arg)) {
        ErrorAt_(
            arg->loc,
            "incompatible type for argument {}, expected '{}' but got '{}'", i,
            param_type->ToString(), arg->type->ToString());
      }
      // 6.5.2.2 If the expression that denotes the called function has a type
      // that does include a prototype, the arguments are implicitly converted,
      // as if by assignment, to the types of the corresponding parameters,
      // taking the type of each parameter to be the unqualified version of its
      // declared type.
      if (arg->type->IsArithmetic() && param_type->IsArithmetic()) {
        ConvertIfNeeded_(*param_type, arg);
      }
    } else if (arg->type->IsArithmetic()) {
      // The ellipsis notation in a function prototype declarator causes
      // argument type conversion to stop after the last declared parameter. The
      // default argument promotions are performed on trailing arguments.
      PromoteIfNeeded_(arg);
    }
  }
}

void TypeChecker::VisitPostfixArithExpr(PostfixArithExprNode& postfix_expr) {
  auto& operand = postfix_expr.operand;
  Visit(*operand);

  // 6.5.2.4p1 The operand of the postfix increment or decrement operator shall
  // have qualified or unqualified real or pointer type and shall be a
  // modifiable lvalue.
  if (!operand->IsModifiableLvalue()) {
    ErrorAt_(operand->loc, "expression is not assignable");
  }
  postfix_expr.type = operand->type->Clone();
}

void TypeChecker::VisitRecordMemExpr(RecordMemExprNode& mem_expr) {
  Visit(*mem_expr.expr);

  const RecordType* record_type = nullptr;
  if (mem_expr.op == PostfixOperator::kArrow) {
    // 6.5.2.3p4 The first operand of -> is evaluated as an rvalue pointer.
    ConsumeAsRvalue_(mem_expr.expr);
    // Should be a pointer to record.
    const auto* ptr_type = mem_expr.expr->type->As<PtrType>();
    if (!ptr_type) {
      ErrorTypeAt_(mem_expr.expr->loc,
                   "member reference type '{}' is not a pointer",
                   *mem_expr.expr->type);
    }
    record_type = ptr_type->base_type().As<RecordType>();
    // 6.5.2.3p4 The result of -> is always an lvalue.
    mem_expr.value_category = ValueCategory::kLvalue;
  } else if (mem_expr.op == PostfixOperator::kDot) {
    // 6.5.2.3p3 The first operand of . is not converted to an rvalue; the
    // result is an lvalue if the first operand is an lvalue.
    record_type = mem_expr.expr->type->As<RecordType>();
    if (mem_expr.expr->IsLvalue()) {
      mem_expr.value_category = ValueCategory::kLvalue;
    }
  } else {
    assert(false);
  }
  if (!record_type) {
    ErrorTypeAt_(mem_expr.loc,
                 "member reference base type '{}' is not a structure or union",
                 *mem_expr.expr->type);
  }
  if (!record_type->IsMember(mem_expr.id)) {
    ErrorAt_(mem_expr.loc, "no member named '{}' in '{}'", mem_expr.id,
             record_type->ToString());
  }
  mem_expr.type = record_type->MemberType(mem_expr.id).Clone();
}

void TypeChecker::VisitUnaryExpr(UnaryExprNode& unary_expr) {
  auto* operand = std::get_if<NonNullUniquePtr<ExprNode>>(&unary_expr.operand);
  if (operand) {
    Visit(**operand);
    // 6.3.2.1p2-4: &, sizeof, ++, and -- do not perform lvalue-to-rvalue
    // conversion or array/function decay on their operand.
    if (unary_expr.op != UnaryOperator::kAddr &&
        unary_expr.op != UnaryOperator::kSizeof &&
        unary_expr.op != UnaryOperator::kIncr &&
        unary_expr.op != UnaryOperator::kDecr) {
      ConsumeAsRvalue_(*operand);
    }
  }
  auto error_invalid_argument = [&]() {
    ErrorTypeAt_((*operand)->loc,
                 "invalid argument type '{}' to unary expression",
                 *(*operand)->type);
  };
  switch (unary_expr.op) {
    case UnaryOperator::kAddr: {
      assert(operand);
      // 6.5.3.2p1 The operand of the unary & operator shall be either a
      // function designator, the result of a [] or unary * operator, or an
      // lvalue that designates an object...
      if (!(*operand)->IsLvalue() && !(*operand)->type->Is<FuncType>()) {
        ErrorAt_((*operand)->loc, "taking address requires lvalue operand");
      }
      unary_expr.type =
          MakeNonNullUniquePtr<PtrType>((*operand)->type->Clone());
    } break;
    case UnaryOperator::kIncr:
    case UnaryOperator::kDecr:
      assert(operand);
      // 6.5.3.1p1 The operand of the prefix increment or decrement operator
      // shall be a modifiable lvalue.
      if (!(*operand)->IsModifiableLvalue()) {
        ErrorAt_((*operand)->loc, "expression is not assignable");
      }
      unary_expr.type = (*operand)->type->Clone();
      break;
    case UnaryOperator::kDeref: {
      assert(operand);
      const auto* ptr_type = (*operand)->type->As<PtrType>();
      if (!ptr_type) {
        ErrorTypeAt_((*operand)->loc,
                     "indirection requires pointer operand ('{}' invalid)",
                     *(*operand)->type);
      }
      unary_expr.type = ptr_type->base_type().Clone();
      // 6.5.3.2p4 If the operand points to a function, the result is a function
      // designator (not an lvalue); if it points to an object, the result is an
      // lvalue designating the object.
      if (unary_expr.type->IsObject() || (unary_expr.type->IsIncomplete() &&
                                          !unary_expr.type->Is<VoidType>())) {
        unary_expr.value_category = ValueCategory::kLvalue;
      }
    } break;
    case UnaryOperator::kSizeof:
      // 6.5.3.4 The sizeof operator shall not be applied to an expression that
      // has function type or an incomplete type, to the parenthesized name of
      // such a type, ...
      if (operand && (*operand)->type->Is<FuncType>()) {
        ErrorAt_((*operand)->loc,
                 "invalid application of 'sizeof' to a function type");
      }
      if (operand && (*operand)->type->IsIncomplete()) {
        ErrorTypeAt_(
            (*operand)->loc,
            "invalid application of 'sizeof' to an incomplete type '{}'",
            *(*operand)->type);
      }

      if (auto* type =
              std::get_if<NonNullUniquePtr<Type>>(&unary_expr.operand)) {
        *type = ResolveType_(**type);
        if ((*type)->IsIncomplete()) {
          ErrorTypeAt_(
              unary_expr.loc,
              "invalid application of 'sizeof' to an incomplete type '{}'",
              **type);
        }
      }
      // The value of the result is implementation-defined, and its type (an
      // unsigned integer type) is `size_t`, ...
      unary_expr.type = MakeNonNullUniquePtr<UIntType>();
      break;
    case UnaryOperator::kPos:
    case UnaryOperator::kNeg:
      assert(operand);
      // 6.5.3.3 The result of the unary +/- operator is the value of its
      // (promoted) operand. The integer promotions are performed on the
      // operand, and the result has the promoted type.
      if (!(*operand)->type->IsArithmetic()) {
        error_invalid_argument();
      }
      PromoteIfNeeded_(*operand);
      unary_expr.type = (*operand)->type->Clone();
      break;
    case UnaryOperator::kBitComp:
      assert(operand);
      // 6.5.3.3 The result of the ~ operator is the bitwise complement of its
      // (promoted) operand (that is, each bit in the result is set if and only
      // if the corresponding bit in the converted operand is not set). The
      // integer promotions are performed on the operand, and the result has the
      // promoted type.
      if (!(*operand)->type->IsInteger()) {
        error_invalid_argument();
      }
      PromoteIfNeeded_(*operand);
      unary_expr.type = (*operand)->type->Clone();
      break;
    case UnaryOperator::kNot:
      assert(operand);
      // 6.5.3.3 The result of the logical negation operator ! is 0 if the value
      // of its operand compares unequal to 0, 1 if the value of its operand
      // compares equal to 0. The result has type `int`.
      if (!(*operand)->type->IsScalar()) {
        error_invalid_argument();
      }
      unary_expr.type = MakeNonNullUniquePtr<IntType>();
      break;
  }

  // 6.6 Each constant expression shall evaluate to a constant that is in the
  // range of representable values for its type.
  if (unary_expr.op == UnaryOperator::kSizeof) {
    std::size_t size = 0;
    if (const auto* type =
            std::get_if<NonNullUniquePtr<Type>>(&unary_expr.operand)) {
      size = ResolveType_(**type)->size();
    } else {
      assert(operand);
      size = (*operand)->type->size();
    }
    unary_expr.int_const_val = static_cast<__int128>(size);
  } else if (unary_expr.type->IsInteger() && operand &&
             (*operand)->int_const_val) {
    const __int128 value = *(*operand)->int_const_val;

    switch (unary_expr.op) {
      case UnaryOperator::kPos:
        unary_expr.int_const_val = value;
        break;
      case UnaryOperator::kNeg:
        if (unary_expr.type->IsUnsigned()) {
          // Unsigned negation is performed modulo 2^32 or 2^64.
          unary_expr.int_const_val =
              unary_expr.type->size() == 8
                  ? static_cast<__int128>(static_cast<std::uint64_t>(-value))
                  : static_cast<__int128>(static_cast<std::uint32_t>(-value));
        } else {
          const __int128 min_val =
              unary_expr.type->size() == 8
                  ? std::numeric_limits<std::int64_t>::min()
                  : std::numeric_limits<std::int32_t>::min();
          if (value != min_val) {
            unary_expr.int_const_val = -value;
          }
        }
        break;
      case UnaryOperator::kNot:
        unary_expr.int_const_val = !value;
        break;
      case UnaryOperator::kBitComp:
        unary_expr.int_const_val = ~value;
        break;
      default:
        break;
    }
    unary_expr.int_const_val = FoldCastConst_(*unary_expr.type, unary_expr);
  }
}

void TypeChecker::VisitCastExpr(CastExprNode& cast_expr) {
  Visit(*cast_expr.expr);
  ConsumeAsRvalue_(cast_expr.expr);

  cast_expr.type = ResolveType_(*cast_expr.type);

  // 6.5.4 Unless the type name specifies a void type, the type name shall
  // specify qualified or unqualified scalar type and the operand shall have
  // scalar type.
  if (!cast_expr.type->Is<VoidType>() &&
      !(cast_expr.type->IsScalar() && cast_expr.expr->type->IsScalar())) {
    ErrorTypeAt_(cast_expr.loc,
                 "operand of type '{}' where scalar type is required",
                 *cast_expr.expr->type);
  }
  cast_expr.int_const_val = FoldCastConst_(*cast_expr.type, *cast_expr.expr);
}

void TypeChecker::VisitBinaryExpr(BinaryExprNode& bin_expr) {
  Visit(*bin_expr.lhs);
  Visit(*bin_expr.rhs);
  ConsumeAsRvalue_(bin_expr.lhs);
  ConsumeAsRvalue_(bin_expr.rhs);

  const auto& lhs_type = *bin_expr.lhs->type;
  const auto& rhs_type = *bin_expr.rhs->type;
  auto error_invalid_operand = [&]() {
    ErrorTypeAt_(bin_expr.loc,
                 "invalid operands to binary expression ('{}' and '{}')",
                 lhs_type, rhs_type);
  };
  auto is_ptr_to_obj = [](const Type& type) {
    if (const auto* ptr = type.As<PtrType>()) {
      return ptr->base_type().IsObject();
    }
    return false;
  };
  switch (bin_expr.op) {
    case BinaryOperator::kMul:
    case BinaryOperator::kDiv:
      if (lhs_type.IsArithmetic() && rhs_type.IsArithmetic()) {
        bin_expr.type = UsualArithmeticConvert_(bin_expr.lhs, bin_expr.rhs);
        break;
      }
      error_invalid_operand();
    case BinaryOperator::kMod:
      if (lhs_type.IsInteger() && rhs_type.IsInteger()) {
        bin_expr.type = UsualArithmeticConvert_(bin_expr.lhs, bin_expr.rhs);
        break;
      }
      error_invalid_operand();
    case BinaryOperator::kAdd:
      // 6.5.6 For addition, either both operands shall have arithmetic type, or
      // one operand shall be a pointer to an object type and the other shall
      // have integer type.

      if (lhs_type.IsArithmetic() && rhs_type.IsArithmetic()) {
        bin_expr.type = UsualArithmeticConvert_(bin_expr.lhs, bin_expr.rhs);
        break;
      }

      // Is pointer arithmetic.
      if (is_ptr_to_obj(lhs_type) && rhs_type.IsInteger()) {
        PromoteIfNeeded_(bin_expr.rhs);
        bin_expr.type = lhs_type.Clone();
        break;
      }
      if (is_ptr_to_obj(rhs_type) && lhs_type.IsInteger()) {
        PromoteIfNeeded_(bin_expr.lhs);
        bin_expr.type = rhs_type.Clone();
        break;
      }

      error_invalid_operand();
    case BinaryOperator::kSub:
      // 6.5.6 For subtraction, one of the following shall hold:
      // * both operands have arithmetic type;
      // * both operands are pointers to qualified or unqualified versions of
      //   compatible object types; or
      // * the left operand is a pointer to an object type and the right operand
      //   has integer type.

      if (lhs_type.IsArithmetic() && rhs_type.IsArithmetic()) {
        bin_expr.type = UsualArithmeticConvert_(bin_expr.lhs, bin_expr.rhs);
        break;
      }

      // Is pointer arithemtic.
      if (is_ptr_to_obj(lhs_type) && is_ptr_to_obj(rhs_type) &&
          lhs_type.IsEqual(rhs_type)) {
        bin_expr.type = MakeNonNullUniquePtr<IntType>();
        break;
      }
      if (is_ptr_to_obj(lhs_type) && rhs_type.IsInteger()) {
        PromoteIfNeeded_(bin_expr.rhs);
        bin_expr.type = lhs_type.Clone();
        break;
      }

      error_invalid_operand();
    case BinaryOperator::kShl:
    case BinaryOperator::kShr:
      // 6.5.7 The integer promotions are performed on each of the operands. The
      // type of the result is that of the promoted left operand. If the value
      // of the right operand is negative or is greater than or equal to the
      // width of the promoted left operand, the behavior is undefined.
      if (lhs_type.IsInteger() && rhs_type.IsInteger()) {
        PromoteIfNeeded_(bin_expr.lhs);
        PromoteIfNeeded_(bin_expr.rhs);
        bin_expr.type = bin_expr.lhs->type->Clone();
        break;
      }
      error_invalid_operand();
    case BinaryOperator::kLt:
    case BinaryOperator::kGt:
    case BinaryOperator::kLte:
    case BinaryOperator::kGte:
      // 6.5.8 One of the following shall hold:
      // * both operands have real type;
      // * both operands are pointers to qualified or unqualified versions of
      //   compatible object types; or
      // * both operands are pointers to qualified or unqualified versions of
      //   compatible incomplete types.
      if (lhs_type.IsReal() && rhs_type.IsReal()) {
        UsualArithmeticConvert_(bin_expr.lhs, bin_expr.rhs);
        bin_expr.type = MakeNonNullUniquePtr<IntType>();
        break;
      }
      if (is_ptr_to_obj(lhs_type) && lhs_type.IsEqual(rhs_type)) {
        bin_expr.type = MakeNonNullUniquePtr<IntType>();
        break;
      }
      error_invalid_operand();
    case BinaryOperator::kEq:
    case BinaryOperator::kNeq:
      // 6.8.9 One of the following shall hold:
      // * both operands have arithmetic type;
      // * both operands are pointers to qualified or unqualified versions of
      //   compatible types;
      // * one operand is a pointer to an object or incomplete type and the
      //   other is a pointer to a qualified or unqualified version of void; or
      // * one operand is a pointer and the other is a null pointer constant.
      if (lhs_type.IsArithmetic() && rhs_type.IsArithmetic()) {
        UsualArithmeticConvert_(bin_expr.lhs, bin_expr.rhs);
        bin_expr.type = MakeNonNullUniquePtr<IntType>();
        break;
      }
      if (lhs_type.Is<PtrType>() && rhs_type.Is<PtrType>() &&
          lhs_type.IsConvertibleTo(rhs_type)) {
        bin_expr.type = MakeNonNullUniquePtr<IntType>();
        break;
      }
      error_invalid_operand();
    case BinaryOperator::kAnd:
    case BinaryOperator::kXor:
    case BinaryOperator::kOr:
      if (lhs_type.IsInteger() && rhs_type.IsInteger()) {
        bin_expr.type = UsualArithmeticConvert_(bin_expr.lhs, bin_expr.rhs);
        break;
      }
      error_invalid_operand();
    case BinaryOperator::kLor:
    case BinaryOperator::kLand:
      if (lhs_type.IsScalar() && rhs_type.IsScalar()) {
        bin_expr.type = MakeNonNullUniquePtr<IntType>();
        break;
      }
      error_invalid_operand();
    case BinaryOperator::kComma:
      // 6.5.17 The left operand of a comma operator is evaluated as a void
      // expression; there is a sequence point after its evaluation. Then the
      // right operand is evaluated; the result has its type and value.
      bin_expr.type = rhs_type.Clone();
      break;
  };

  if (!bin_expr.type->IsInteger() || !bin_expr.lhs->int_const_val ||
      !bin_expr.rhs->int_const_val) {
    return;
  }
  // Assume promoted integer type as operands underwent usual arithmetic
  // conversions.
  assert(bin_expr.type->size() >= 4);

  // 6.6 Each constant expression shall evaluate to a constant that is in the
  // range of representable values for its type.

  // Lhs and rhs are already promoted. They are not necessarily the same type,
  // e.g., for shift operators.
  const __int128 lhs = *FoldCastConst_(*bin_expr.lhs->type, *bin_expr.lhs);
  const __int128 rhs = *FoldCastConst_(*bin_expr.rhs->type, *bin_expr.rhs);
  const bool is_unsigned = bin_expr.type->IsUnsigned();
  const bool is_64 = bin_expr.type->size() == 8;
  const int int_width = is_64 ? 64 : 32;
  // Overflowing a signed integer is undefined behavior, thus not a constant
  // expression.
  const auto checked = [is_64](__int128 value) -> std::optional<__int128> {
    if ((is_64 && IsInRange<std::int64_t>(value)) ||
        (!is_64 && IsInRange<std::int32_t>(value))) {
      return value;
    }
    return std::nullopt;
  };
  switch (bin_expr.op) {
    case BinaryOperator::kAdd:
      bin_expr.int_const_val =
          is_unsigned ? std::optional<__int128>{lhs + rhs} : checked(lhs + rhs);
      break;
    case BinaryOperator::kSub:
      bin_expr.int_const_val =
          is_unsigned ? std::optional<__int128>{lhs - rhs} : checked(lhs - rhs);
      break;
    case BinaryOperator::kMul:
      bin_expr.int_const_val =
          is_unsigned ? std::optional<__int128>{lhs * rhs} : checked(lhs * rhs);
      break;
    case BinaryOperator::kDiv:
      if (rhs != 0) {
        bin_expr.int_const_val = is_unsigned
                                     ? std::optional<__int128>{lhs / rhs}
                                     : checked(lhs / rhs);
      }
      break;
    case BinaryOperator::kMod:
      if (rhs != 0) {
        bin_expr.int_const_val = is_unsigned
                                     ? std::optional<__int128>{lhs % rhs}
                                     : checked(lhs % rhs);
      }
      break;
    case BinaryOperator::kShl: {
      const __int128 max_val = is_64 ? std::numeric_limits<std::int64_t>::max()
                                     : std::numeric_limits<std::int32_t>::max();
      if (is_unsigned) {
        if (rhs >= 0 && rhs < int_width) {
          bin_expr.int_const_val =
              static_cast<__int128>(static_cast<unsigned __int128>(lhs) << rhs);
        }
      } else if (rhs >= 0 && rhs < int_width && lhs >= 0 &&
                 lhs <= (max_val >> rhs)) {
        bin_expr.int_const_val = checked(lhs << rhs);
      }
    } break;
    case BinaryOperator::kShr:
      if (rhs >= 0 && rhs < int_width) {
        bin_expr.int_const_val = is_unsigned
                                     ? std::optional<__int128>{lhs >> rhs}
                                     : checked(lhs >> rhs);
      }
      break;
    case BinaryOperator::kGt:
      bin_expr.int_const_val = lhs > rhs;
      break;
    case BinaryOperator::kGte:
      bin_expr.int_const_val = lhs >= rhs;
      break;
    case BinaryOperator::kLt:
      bin_expr.int_const_val = lhs < rhs;
      break;
    case BinaryOperator::kLte:
      bin_expr.int_const_val = lhs <= rhs;
      break;
    case BinaryOperator::kEq:
      bin_expr.int_const_val = lhs == rhs;
      break;
    case BinaryOperator::kNeq:
      bin_expr.int_const_val = lhs != rhs;
      break;
    case BinaryOperator::kAnd:
      bin_expr.int_const_val = lhs & rhs;
      break;
    case BinaryOperator::kXor:
      bin_expr.int_const_val = lhs ^ rhs;
      break;
    case BinaryOperator::kOr:
      bin_expr.int_const_val = lhs | rhs;
      break;
    case BinaryOperator::kLor:
      bin_expr.int_const_val = lhs || rhs;
      break;
    case BinaryOperator::kLand:
      bin_expr.int_const_val = lhs && rhs;
      break;
    case BinaryOperator::kComma:
      // 6.6 Constant expressions shall not contain assignment, increment,
      // decrement, function-call, or comma operators.
      break;
  }
  bin_expr.int_const_val = FoldCastConst_(*bin_expr.type, bin_expr);
}

void TypeChecker::VisitSimpleAssignmentExpr(
    SimpleAssignmentExprNode& assign_expr) {
  Visit(*assign_expr.lhs);
  Visit(*assign_expr.rhs);
  ConsumeAsRvalue_(assign_expr.rhs);

  // 6.5.16p2 An assignment operator shall have a modifiable lvalue as its left
  // operand.
  if (!assign_expr.lhs->IsModifiableLvalue()) {
    ErrorAt_(assign_expr.lhs->loc, "expression is not assignable");
  }

  if (!IsCompatibleAssignment(*assign_expr.lhs->type, *assign_expr.rhs)) {
    ErrorTypeAt_(assign_expr.loc,
                 "assigning to '{}' from incompatible type '{}'",
                 *assign_expr.lhs->type, *assign_expr.rhs->type);
  }

  ConvertIfNeeded_(*assign_expr.lhs->type, assign_expr.rhs);
  // The type of the assignment is the type of the left-hand side.
  assign_expr.type = assign_expr.lhs->type->Clone();
}

#include "frontend/type_checker.hpp"

#include <fmt/core.h>

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "ast/ast.hpp"
#include "support/operator.hpp"
#include "support/scope.hpp"
#include "support/symbol.hpp"
#include "support/type.hpp"

namespace {

/// @brief Some statements can only appear in body of certain constructs, namely
/// the return, break, and continue statements.
enum class BodyType : std::uint8_t {
  /// @brief No special semantics.
  kNone = 0,
  kLoop,
  kSwitch,
};

/// @note Constructs that enters a body (compound statement) should add their
/// body type to this list.
auto body_types  // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)
    = std::vector<BodyType>{};

bool IsInBodyOf(BodyType type) {
  return std::any_of(body_types.cbegin(), body_types.cend(),
                     [type](auto&& t) { return t == type; });
}

auto
    id_is_global  // NOLINT(cppcoreguidelines-avoid-non-const-global-variables):
                  // Accessible only within this translation unit;
                  // declaring as a data member introduces unnecessary
                  // dependency.
    = std::map<std::string, bool>{};

template <class R, class T>
constexpr bool IsInRange(T n) noexcept {
  return n >= std::numeric_limits<R>::min() &&
         n <= std::numeric_limits<R>::max();
}
/// @brief LValues are non-enum-constant id, *ptr, arr[i], and struct->member
/// (->, or . on an lvalue).
bool IsLValue(const ExprNode& expr) {
  if (const auto* id_expr = dynamic_cast<const IdExprNode*>(&expr)) {
    return !id_expr->const_expr;
  }
  if (const auto* unary_expr = dynamic_cast<const UnaryExprNode*>(&expr)) {
    return unary_expr->op == UnaryOperator::kDeref;
  }
  if (dynamic_cast<const ArrSubExprNode*>(&expr)) {
    return true;
  }
  if (const auto* mem_expr = dynamic_cast<const RecordMemExprNode*>(&expr)) {
    return mem_expr->op == PostfixOperator::kArrow || IsLValue(*mem_expr->expr);
  }
  return false;
}

/// @brief Arrays and functions are not modifiable.
bool IsModifiableLValue(const ExprNode& expr) {
  return IsLValue(expr) && !expr.type->IsArr() && !expr.type->IsFunc();
}

}  // namespace

std::unique_ptr<Type> TypeChecker::ResolveType_(const Type& type) {
  if (type.IsPrim()) {
    return type.Clone();
  }

  // Lookup the definition.
  // NOTE: unnamed types should always be defined at appearance; no resolution
  // required.

  if (const auto* enum_type = dynamic_cast<const EnumType*>(&type)) {
    if (enum_type->id().empty()) {
      return enum_type->Clone();
    }
    return env_.LookUpType(enum_type->id())->type->Clone();
  }

  if (const auto* record_type = dynamic_cast<const RecordType*>(&type)) {
    if (record_type->id().empty()) {
      return record_type->Clone();
    }
    return env_.LookUpType(record_type->id())->type->Clone();
  }

  // Resolve recursively.

  if (const auto* ptr_type = dynamic_cast<const PtrType*>(&type)) {
    return std::make_unique<PtrType>(ResolveType_(ptr_type->base_type()));
  }

  if (const auto* arr_type = dynamic_cast<const ArrType*>(&type)) {
    return std::make_unique<ArrType>(ResolveType_(arr_type->element_type()),
                                     arr_type->len());
  }

  if (const auto* func_type = dynamic_cast<const FuncType*>(&type)) {
    auto ret_type = ResolveType_(func_type->return_type());
    auto param_types = std::vector<std::unique_ptr<Type>>{};
    param_types.reserve(func_type->param_types().size());

    for (const auto& param_type : func_type->param_types()) {
      param_types.push_back(ResolveType_(*param_type));
    }
    return std::make_unique<FuncType>(
        std::move(ret_type), std::move(param_types), func_type->IsVariadic());
  }

  assert(false);
}

void TypeChecker::Visit(DeclStmtNode& decl_stmt) {
  for (auto& decl : decl_stmt.decls) {
    decl->Accept(*this);
  }
}

void TypeChecker::Visit(VarDeclNode& decl) {
  if (env_.ProbeSymbol(decl.id)) {
    ErrorAt_(decl.loc, "redefinition of '{}'", decl.id);
  }

  decl.type = ResolveType_(*decl.type);

  if (decl.init) {
    if (env_.CurrentScopeKind() == ScopeKind::kFile) {
      decl.init->is_global = true;
    }

    decl.init->Accept(*this);
    if (!decl.init->type->IsConvertibleTo(*decl.type)) {
      ErrorTypeAt_(
          decl.loc,
          "initializing '{}' with an expression of incompatible type '{}'",
          *decl.type, *decl.init->type);
    }
  }

  auto symbol = std::make_unique<SymbolEntry>(decl);
  env_.AddSymbol(std::move(symbol), env_.CurrentScopeKind());

  if (env_.CurrentScopeKind() == ScopeKind::kFile) {
    decl.is_global = true;
    id_is_global[decl.id] = true;
  }
}

void TypeChecker::Visit(ArrDeclNode& arr_decl) {
  if (env_.ProbeSymbol(arr_decl.id)) {
    ErrorAt_(arr_decl.loc, "redefinition of '{}'", arr_decl.id);
  }

  arr_decl.type = ResolveType_(*arr_decl.type);

  const auto& arr_type = dynamic_cast<const ArrType&>(*arr_decl.type);
  for (auto& init : arr_decl.init_list) {
    // An undesignated item initializes the next element. A designated path
    // starts at the whole array so its first designator can select an index.
    const Type& target_type =
        init->des.empty() ? arr_type.element_type() : *arr_decl.type;
    CheckInitializer_(*init, target_type);

    if (env_.CurrentScopeKind() == ScopeKind::kFile) {
      init->is_global = true;
    }
  }

  auto symbol = std::make_unique<SymbolEntry>(arr_decl);
  env_.AddSymbol(std::move(symbol), env_.CurrentScopeKind());

  if (env_.CurrentScopeKind() == ScopeKind::kFile) {
    arr_decl.is_global = true;
    id_is_global[arr_decl.id] = true;
  }
}

void TypeChecker::Visit(RecordDeclNode& record_decl) {
  if (auto type = env_.ProbeType(record_decl.id);
      type && type->is_definition && record_decl.is_definition) {
    ErrorAt_(record_decl.loc, "redefinition of '{}'", record_decl.id);
  }

  // For definitions, resolve the fields' type.
  if (record_decl.is_definition) {
    auto fields = std::vector<std::unique_ptr<Field>>{};
    fields.reserve(record_decl.fields.size());
    for (auto& field : record_decl.fields) {
      field->Accept(*this);
      fields.push_back(
          std::make_unique<Field>(field->id, field->type->Clone()));
    }

    if (record_decl.type->IsStruct()) {
      record_decl.type =
          std::make_unique<StructType>(record_decl.id, std::move(fields));
    } else {
      record_decl.type =
          std::make_unique<UnionType>(record_decl.id, std::move(fields));
    }
  }

  if (!record_decl.id.empty()) {
    // If there's already a declaration; update its type.
    if (auto type = env_.ProbeType(record_decl.id)) {
      type->type = record_decl.type->Clone();
    } else {
      auto decl_type =
          std::make_unique<TypeEntry>(record_decl, record_decl.is_definition);
      env_.AddType(std::move(decl_type), env_.CurrentScopeKind());
    }
  }
}

void TypeChecker::Visit(FieldNode& field) {
  field.type = ResolveType_(*field.type);
}

void TypeChecker::Visit(RecordVarDeclNode& record_var_decl) {
  if (env_.ProbeSymbol(record_var_decl.id)) {
    ErrorAt_(record_var_decl.loc, "redefinition of '{}'", record_var_decl.id);
  }
  record_var_decl.type = ResolveType_(*record_var_decl.type);

  const auto& record_type =
      dynamic_cast<const RecordType&>(*record_var_decl.type);
  // Is a copy from another record.
  if (auto* init_expr =
          std::get_if<std::unique_ptr<ExprNode>>(&record_var_decl.inits)) {
    auto& expr = **init_expr;
    expr.Accept(*this);
    if (!expr.type->IsConvertibleTo(*record_var_decl.type)) {
      ErrorTypeAt_(
          record_var_decl.loc,
          "initializing '{}' with an expression of incompatible type '{}'",
          *record_var_decl.type, *expr.type);
    }
    if (env_.CurrentScopeKind() == ScopeKind::kFile) {
      expr.is_global = true;
    }
  } else {
    auto& inits = std::get<std::vector<std::unique_ptr<InitExprNode>>>(
        record_var_decl.inits);
    for (auto i = std::size_t{0}; i < inits.size(); ++i) {
      auto& init = inits.at(i);
      if (!init->des.empty()) {
        // A designator path starts from the whole record; otherwise this item
        // initializes the corresponding member.
        CheckInitializer_(*init, *record_var_decl.type);
      } else if (i < record_type.SlotCount()) {
        CheckInitializer_(*init, *record_type.fields().at(i)->type);
      } else {
        // Excess positional initializers; no corresponding member type to
        // check with.
        init->expr->Accept(*this);
        init->type = init->expr->type->Clone();
      }
      if (env_.CurrentScopeKind() == ScopeKind::kFile) {
        init->is_global = true;
      }
    }
  }

  auto symbol = std::make_unique<SymbolEntry>(record_var_decl);
  env_.AddSymbol(std::move(symbol), env_.CurrentScopeKind());

  if (env_.CurrentScopeKind() == ScopeKind::kFile) {
    record_var_decl.is_global = true;
    id_is_global[record_var_decl.id] = true;
  }
}

void TypeChecker::Visit(EnumConstDeclNode& enum_const_decl) {
  if (env_.ProbeSymbol(enum_const_decl.id)) {
    ErrorAt_(enum_const_decl.loc, "redefinition of enumerator '{}'",
             enum_const_decl.id);
  }
  // Enum constants have type int, including when they are declared by an enum.
  if (enum_const_decl.val_expr) {
    enum_const_decl.val_expr->Accept(*this);
  }
}

void TypeChecker::Visit(EnumDeclNode& enum_decl) {
  // NOTE: There's no forward declaration for enum.
  if (env_.ProbeType(enum_decl.id)) {
    ErrorAt_(enum_decl.loc, "redefinition of '{}'", enum_decl.id);
  }

  // Set the value of the enumerators.
  // 6.7.2.2 If the first enumerator has no =, the value of its enumeration
  // constant is 0. Each subsequent enumerator with no = defines its enumeration
  // constant as the value of the constant expression obtained by adding 1 to
  // the value of the previous enumeration constant. (The use of enumerators
  // with = may produce enumeration constants with values that duplicate other
  // values in the same enumeration.)
  auto next_value = std::int64_t{0};
  for (auto& enum_const : enum_decl.enum_consts) {
    enum_const->Accept(*this);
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
    auto symbol = std::make_unique<SymbolEntry>(*enum_const);
    symbol->enum_const_value = enum_const->val;
    // The enum constant is introduced as a symbol in the current scope.
    env_.AddSymbol(std::move(symbol), env_.CurrentScopeKind());
    next_value = value + 1;
  }
  if (!enum_decl.id.empty()) {
    auto decl_type = std::make_unique<TypeEntry>(enum_decl, true);
    env_.AddType(std::move(decl_type), env_.CurrentScopeKind());
  }
}

void TypeChecker::Visit(FuncDeclNode& func_decl) {
  if (auto symbol = env_.ProbeSymbol(func_decl.id)) {
    if (symbol->is_function_definition) {
      ErrorAt_(func_decl.loc, "redefinition of '{}'", func_decl.id);
    }
    if (!func_decl.type->IsEqual(*symbol->type)) {
      ErrorAt_(func_decl.loc, "conflicting types for '{}'; was '{}'",
               func_decl.id, symbol->type->ToString());
    }
  }

  func_decl.type = ResolveType_(*func_decl.type);

  if (func_decl.is_definition) {
    env_.PushScope(ScopeKind::kFunc);
    // NOTE: This block scope will be merged with the function body. Don't pop
    // it.
    env_.PushScope(ScopeKind::kBlock);
    env_.MergeWithNextScope();
  } else {
    env_.PushScope(ScopeKind::kParam);
  }
  for (auto& parameter : func_decl.parameters) {
    parameter->Accept(*this);
  }
  // The type of some parameters may be decayed to pointer type.
  // The type of the function should be updated accordingly.
  auto decayed_param_types = std::vector<std::unique_ptr<Type>>{};
  for (auto& parameter : func_decl.parameters) {
    decayed_param_types.push_back(parameter->type->Clone());
  }
  auto& func_type = dynamic_cast<FuncType&>(*func_decl.type);
  func_decl.type = std::make_unique<FuncType>(func_type.return_type().Clone(),
                                              std::move(decayed_param_types),
                                              func_type.IsVariadic());
  auto symbol =
      std::make_unique<SymbolEntry>(func_decl, func_decl.is_definition);
  env_.AddSymbol(std::move(symbol), ScopeKind::kFile);

  if (func_decl.is_definition) {
    defined_labels_.clear();
    pending_gotos_.clear();
    func_decl.body->Accept(*this);
    for (const auto* goto_stmt : pending_gotos_) {
      if (!defined_labels_.count(goto_stmt->label)) {
        ErrorAt_(goto_stmt->loc, "label '{}' used but not defined",
                 goto_stmt->label);
      }
    }
    defined_labels_.clear();
    pending_gotos_.clear();
  }
  // Pops the function scope for definition, parameter scope for declaration.
  env_.PopScope();
}

void TypeChecker::Visit(ParamNode& parameter) {
  if (env_.ProbeSymbol(parameter.id)) {
    ErrorAt_(parameter.loc, "redefinition of parameter '{}'", parameter.id);
  }

  parameter.type = parameter.type->Decay();

  if (!parameter.id.empty()) {
    auto symbol = std::make_unique<SymbolEntry>(parameter);
    env_.AddSymbol(std::move(symbol), env_.CurrentScopeKind());
  }
}

void TypeChecker::Visit(LoopInitNode& loop_init) {
  std::visit([this](auto&& clause) { clause->Accept(*this); },
             loop_init.clause);
}

void TypeChecker::Visit(CompoundStmtNode& compound_stmt) {
  env_.PushScope(ScopeKind::kBlock);
  for (auto& stmt : compound_stmt.stmts) {
    stmt->Accept(*this);
  }
  env_.PopScope();
}

void TypeChecker::InstallBuiltins_() {
  // The supported builtins are:
  // - int __builtin_print(int)

  auto param_types = std::vector<std::unique_ptr<Type>>{};
  param_types.emplace_back(std::make_unique<PrimType>(PrimitiveType::kInt));
  auto func_type = std::make_unique<FuncType>(
      std::make_unique<PrimType>(PrimitiveType::kInt), std::move(param_types));
  auto symbol = std::make_unique<SymbolEntry>(
      "__builtin_print", std::move(func_type), BuiltinKind::kPrint);
  env_.AddSymbol(std::move(symbol), ScopeKind::kFile);
}

void TypeChecker::Visit(ExternDeclNode& extern_decl) {
  std::visit([this](auto&& extern_decl) { extern_decl->Accept(*this); },
             extern_decl.decl);
}

void TypeChecker::Visit(TransUnitNode& trans_unit) {
  env_.PushScope(ScopeKind::kFile);
  InstallBuiltins_();
  for (auto& extern_decl : trans_unit.extern_decls) {
    extern_decl->Accept(*this);
  }

  env_.PopScope();
}

void TypeChecker::Visit(IfStmtNode& if_stmt) {
  if_stmt.predicate->Accept(*this);
  if_stmt.then->Accept(*this);
  if (if_stmt.or_else) {
    if_stmt.or_else->Accept(*this);
  }
}

void TypeChecker::Visit(WhileStmtNode& while_stmt) {
  while_stmt.predicate->Accept(*this);
  body_types.push_back(BodyType::kLoop);
  while_stmt.loop_body->Accept(*this);
  body_types.pop_back();
}

void TypeChecker::Visit(ForStmtNode& for_stmt) {
  env_.PushScope(ScopeKind::kBlock);
  for_stmt.loop_init->Accept(*this);
  for_stmt.predicate->Accept(*this);
  for_stmt.step->Accept(*this);
  body_types.push_back(BodyType::kLoop);
  for_stmt.loop_body->Accept(*this);
  body_types.pop_back();
  env_.PopScope();
}

void TypeChecker::Visit(ReturnStmtNode& ret_stmt) {
  ret_stmt.expr->Accept(*this);
  if (!ret_stmt.expr->type->IsEqual(PrimitiveType::kInt)) {
    // TODO: return value type does not match the function type
  }
}

void TypeChecker::Visit(GotoStmtNode& goto_stmt) {
  // Backward gotos are already resolved; forward gotos are verified at the end
  // of the enclosing function body. Labels are not added to the environment.
  if (!defined_labels_.count(goto_stmt.label)) {
    pending_gotos_.push_back(&goto_stmt);
  }
}

void TypeChecker::Visit(BreakStmtNode& break_stmt) {
  if (!IsInBodyOf(BodyType::kLoop) && !IsInBodyOf(BodyType::kSwitch)) {
    ErrorAt_(break_stmt.loc,
             "'break' statement not in loop or switch statement");
  }
}

void TypeChecker::Visit(ContinueStmtNode& continue_stmt) {
  if (!IsInBodyOf(BodyType::kLoop)) {
    ErrorAt_(continue_stmt.loc, "'continue' statement not in loop statement");
  }
}

void TypeChecker::Visit(SwitchStmtNode& switch_stmt) {
  switch_stmt.ctrl->Accept(*this);
  if (!switch_stmt.ctrl->type->IsInteger()) {
    ErrorTypeAt_(switch_stmt.ctrl->loc,
                 "statement requires expression of integer type, not '{}'",
                 *switch_stmt.ctrl->type);
  }
  body_types.push_back(BodyType::kSwitch);
  switch_already_has_default_.push_back(false);
  switch_case_values_.emplace_back();
  switch_stmt.stmt->Accept(*this);
  switch_case_values_.pop_back();
  switch_already_has_default_.pop_back();
  body_types.pop_back();
}

void TypeChecker::Visit(IdLabeledStmtNode& id_labeled_stmt) {
  if (defined_labels_.count(id_labeled_stmt.label)) {
    ErrorAt_(id_labeled_stmt.loc, "redefinition of label '{}'",
             id_labeled_stmt.label);
  }
  defined_labels_.insert(id_labeled_stmt.label);
  id_labeled_stmt.stmt->Accept(*this);
}

void TypeChecker::Visit(CaseStmtNode& case_stmt) {
  if (!IsInBodyOf(BodyType::kSwitch)) {
    ErrorAt_(case_stmt.loc, "'case' statement not in switch statement");
  }
  case_stmt.expr->Accept(*this);
  if (!case_stmt.expr->type->IsInteger()) {
    ErrorTypeAt_(case_stmt.expr->loc,
                 "integer constant expression must have integer type, not '{}'",
                 *case_stmt.expr->type);
  }
  if (!case_stmt.expr->int_const_val) {
    ErrorAt_(case_stmt.expr->loc,
             "expression is not an integer constant expression");
  }
  const auto value = *case_stmt.expr->int_const_val;
  if (!switch_case_values_.back().insert(value).second) {
    ErrorAt_(case_stmt.expr->loc, "duplicate case value '{}'", value);
  }
  case_stmt.stmt->Accept(*this);
}

void TypeChecker::Visit(DefaultStmtNode& default_stmt) {
  if (!IsInBodyOf(BodyType::kSwitch)) {
    ErrorAt_(default_stmt.loc, "'default' label not within a switch statement");
  }
  assert(!switch_already_has_default_.empty());
  if (switch_already_has_default_.back()) {
    ErrorAt_(default_stmt.loc, "multiple 'default' labels in one switch");
  }
  switch_already_has_default_.back() = true;
  default_stmt.stmt->Accept(*this);
}

void TypeChecker::Visit(ExprStmtNode& expr_stmt) {
  expr_stmt.expr->Accept(*this);
}

void TypeChecker::Visit(InitExprNode& init_expr) {
  // The caller sets this to the type of the object being initialized. Each
  // designator selects a subobject and passes its type to the next designator.
  // For example, an array of structs has the designator `[1].x`, which first
  // selects the struct type, then the member type.
  auto target_type = std::move(init_expr.type);
  for (auto& des : init_expr.des) {
    des->type = target_type->Clone();
    des->Accept(*this);
    target_type = des->type->Clone();
  }
  // After the last designator, this is the type of the selected object.
  init_expr.type = std::move(target_type);
  init_expr.expr->Accept(*this);
  // The initializer expression's type must be convertible to the selected
  // object's type.
  if (!init_expr.expr->type->IsConvertibleTo(*init_expr.type)) {
    ErrorTypeAt_(
        init_expr.loc,
        "initializing '{}' with an expression of incompatible type '{}'",
        *init_expr.type, *init_expr.expr->type);
  }
  if (env_.CurrentScopeKind() == ScopeKind::kFile) {
    init_expr.expr->is_global = true;
  }
}

void TypeChecker::CheckInitializer_(InitExprNode& init_expr,
                                    const Type& target_type) {
  init_expr.type = target_type.Clone();
  init_expr.Accept(*this);
}

void TypeChecker::Visit(ArrDesNode& arr_des) {
  arr_des.index->Accept(*this);
  const auto* arr_type = dynamic_cast<const ArrType*>(arr_des.type.get());
  if (!arr_type) {
    ErrorAt_(arr_des.loc, "array designator in non-array initializer");
  }
  if (!arr_des.index->type->IsInteger()) {
    ErrorAt_(arr_des.index->loc,
             "index in array designator not of integer type");
  }
  if (!arr_des.index->int_const_val) {
    ErrorAt_(arr_des.index->loc, "non-constant index in array designator");
  }
  const auto index = *arr_des.index->int_const_val;
  if (index < 0 || static_cast<std::size_t>(index) >= arr_type->len()) {
    ErrorAt_(arr_des.index->loc,
             "array designator index '{}' exceeds array bounds '{}'", index,
             arr_type->len());
  }
  auto element_type = arr_type->element_type().Clone();
  arr_des.type = std::move(element_type);
}

void TypeChecker::Visit(IdDesNode& id_des) {
  const auto* record_type = dynamic_cast<const RecordType*>(id_des.type.get());
  if (!record_type) {
    ErrorTypeAt_(
        id_des.loc,
        "member designator cannot initialize a non-struct, non-union type '{}'",
        *id_des.type);
  }
  if (!record_type->IsMember(id_des.id)) {
    ErrorAt_(id_des.loc, "'{}' has no member named '{}'",
             record_type->ToString(), id_des.id);
  }
  auto member_type = record_type->MemberType(id_des.id).Clone();
  id_des.type = std::move(member_type);
}

void TypeChecker::Visit(NullExprNode&) {
  /* do nothing */
}

void TypeChecker::Visit(IdExprNode& id_expr) {
  auto symbol = env_.LookUpSymbol(id_expr.id);
  if (!symbol) {
    ErrorAt_(id_expr.loc, "'{}' undeclared", id_expr.id);
  }
  id_expr.type = symbol->type->Clone();
  id_expr.id_ref = symbol->id_ref;
  if (id_is_global.count(id_expr.id) != 0) {
    id_expr.is_global = true;
  }
  // This identifier is one of the following:
  // 1. An enumeration constant.
  // 2. A variable.
  if (symbol->enum_const_value) {
    id_expr.int_const_val = symbol->enum_const_value;
    id_expr.const_expr = std::make_unique<IntConstExprNode>(
        id_expr.loc, *symbol->enum_const_value);
    id_expr.const_expr->Accept(*this);
  }
}

void TypeChecker::Visit(IntConstExprNode& int_expr) {
  int_expr.type = std::make_unique<PrimType>(PrimitiveType::kInt);
  int_expr.int_const_val = int_expr.val;
}

void TypeChecker::Visit(ArgExprNode& arg_expr) {
  arg_expr.arg->Accept(*this);
  arg_expr.type = arg_expr.arg->type->Clone();
}

void TypeChecker::Visit(ArrSubExprNode& arr_sub_expr) {
  arr_sub_expr.arr->Accept(*this);
  arr_sub_expr.index->Accept(*this);
  // NOTE: Out-of-bounds access is not an error.
  if (const auto* arr_type =
          dynamic_cast<ArrType*>(arr_sub_expr.arr->type.get())) {
    arr_sub_expr.type = arr_type->element_type().Clone();
  } else if (const auto& ptr_type =
                 dynamic_cast<PtrType*>(arr_sub_expr.arr->type.get())) {
    arr_sub_expr.type = ptr_type->base_type().Clone();
  } else {
    ErrorAt_(arr_sub_expr.arr->loc,
             "subscripted value is not an array or pointer");
  }
  arr_sub_expr.is_global = arr_sub_expr.arr->is_global;
}

void TypeChecker::Visit(CondExprNode& cond_expr) {
  // TODO: support operand pointer types
  cond_expr.predicate->Accept(*this);
  cond_expr.then->Accept(*this);
  cond_expr.or_else->Accept(*this);
  if (!cond_expr.then->type->IsEqual(*cond_expr.or_else->type)) {
    ErrorTypeAt_(cond_expr.loc, "incompatible operand types ('{}' and '{}')",
                 *cond_expr.then->type, *cond_expr.or_else->type);
  }
  // If both the second and third operands have arithmetic type, the result
  // type that would be determined by the usual arithmetic conversions, were
  // they applied to those two operands, is the type of the result. If both
  // the operands have structure or union type, the result has that type. If
  // both operands have void type, the result has void type.
  cond_expr.type = cond_expr.then->type->Clone();

  if (cond_expr.type->IsEqual(PrimitiveType::kInt) &&
      cond_expr.predicate->int_const_val && cond_expr.then->int_const_val &&
      cond_expr.or_else->int_const_val) {
    cond_expr.int_const_val = *cond_expr.predicate->int_const_val
                                  ? *cond_expr.then->int_const_val
                                  : *cond_expr.or_else->int_const_val;
  }
}

void TypeChecker::Visit(FuncCallExprNode& call_expr) {
  call_expr.func_expr->Accept(*this);

  // The function expression should have a function type or a pointer to a
  // function type.
  const Type* func_expr_type = call_expr.func_expr->type.get();
  if (const auto* ptr_type = dynamic_cast<const PtrType*>(func_expr_type)) {
    func_expr_type = &ptr_type->base_type();
  }

  const auto* func_type = dynamic_cast<const FuncType*>(func_expr_type);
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
    args.at(i)->Accept(*this);
    if (i < param_types.size() &&
        !args.at(i)->type->Decay()->IsConvertibleTo(*param_types.at(i))) {
      ErrorAt_(args.at(i)->loc,
               "incompatible type for argument {}, expected '{}' but got '{}'",
               i, param_types.at(i)->ToString(), args.at(i)->type->ToString());
    }
  }
}

void TypeChecker::Visit(PostfixArithExprNode& postfix_expr) {
  postfix_expr.operand->Accept(*this);
  if (!IsModifiableLValue(*postfix_expr.operand)) {
    ErrorAt_(postfix_expr.operand->loc, "expression is not assignable");
  }
  postfix_expr.type = postfix_expr.operand->type->Clone();
}

void TypeChecker::Visit(RecordMemExprNode& mem_expr) {
  mem_expr.expr->Accept(*this);
  const RecordType* record_type = nullptr;
  if (mem_expr.op == PostfixOperator::kArrow) {
    // Should be a pointer to record.
    auto* ptr_type = dynamic_cast<PtrType*>(mem_expr.expr->type.get());
    if (!ptr_type) {
      ErrorTypeAt_(mem_expr.expr->loc,
                   "member reference type '{}' is not a pointer",
                   *mem_expr.expr->type);
    }
    record_type = dynamic_cast<const RecordType*>(&ptr_type->base_type());
  } else if (mem_expr.op == PostfixOperator::kDot) {
    record_type = dynamic_cast<const RecordType*>(mem_expr.expr->type.get());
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

void TypeChecker::Visit(UnaryExprNode& unary_expr) {
  auto* operand = std::get_if<std::unique_ptr<ExprNode>>(&unary_expr.operand);
  if (operand) {
    (*operand)->Accept(*this);
  }
  switch (unary_expr.op) {
    case UnaryOperator::kAddr: {
      if (!IsLValue(**operand)) {
        ErrorAt_((*operand)->loc, "taking address requires lvalue operand");
      }
      unary_expr.type = std::make_unique<PtrType>((*operand)->type->Clone());
    } break;
    case UnaryOperator::kIncr:
    case UnaryOperator::kDecr:
      if (!IsModifiableLValue(**operand)) {
        ErrorAt_((*operand)->loc, "expression is not assignable");
      }
      unary_expr.type = (*operand)->type->Clone();
      break;
    case UnaryOperator::kDeref:
      if (!(*operand)->type->IsPtr()) {
        ErrorTypeAt_((*operand)->loc,
                     "dereferencing requires pointer operand (have '{}')",
                     *(*operand)->type);
      }
      unary_expr.type =
          dynamic_cast<PtrType&>(*(*operand)->type).base_type().Clone();
      break;
    case UnaryOperator::kSizeof:
      // 6.5.3.4 The sizeof operator shall not be applied to an expression that
      // has function type or an incomplete type, to the parenthesized name of
      // such a type, ...
      if (operand && (*operand)->type->IsFunc()) {
        ErrorAt_((*operand)->loc,
                 "invalid application of 'sizeof' to a function type");
      }
      // TODO:
      // The value of the result is implementation-defined, and its type (an
      // unsigned integer type) is `size_t`, ...
      unary_expr.type = std::make_unique<PrimType>(PrimitiveType::kInt);
      break;
    case UnaryOperator::kPos:
    case UnaryOperator::kNeg:
      // 6.5.3.3 The result of the unary +/- operator is the value of its
      // (promoted) operand. The integer promotions are performed on the
      // operand, and the result has the promoted type.
      if (!(*operand)->type->IsArithmetic()) {
        ErrorTypeAt_((*operand)->loc,
                     "invalid argument type '{}' to unary expression",
                     *(*operand)->type);
      }
      unary_expr.type = (*operand)->type->Clone();
      break;
    case UnaryOperator::kBitComp:
      // 6.5.3.3 The result of the ~ operator is the bitwise complement of its
      // (promoted) operand (that is, each bit in the result is set if and only
      // if the corresponding bit in the converted operand is not set). The
      // integer promotions are performed on the operand, and the result has the
      // promoted type.
      if (!(*operand)->type->IsInteger()) {
        ErrorTypeAt_((*operand)->loc,
                     "invalid argument type '{}' to unary expression",
                     *(*operand)->type);
      }
      unary_expr.type = (*operand)->type->Clone();
      break;
    case UnaryOperator::kNot:
      // 6.5.3.3 The result of the logical negation operator ! is 0 if the value
      // of its operand compares unequal to 0, 1 if the value of its operand
      // compares equal to 0. The result has type `int`.
      if (!(*operand)->type->IsScalar()) {
        ErrorTypeAt_((*operand)->loc,
                     "invalid argument type '{}' to unary expression",
                     *(*operand)->type);
      }
      unary_expr.type = std::make_unique<PrimType>(PrimitiveType::kInt);
      break;
  }

  // 6.6 Each constant expression shall evaluate to a constant that is in the
  // range of representable values for its type.
  if (unary_expr.op == UnaryOperator::kSizeof) {
    std::size_t size = 0;
    if (const auto* type =
            std::get_if<std::unique_ptr<Type>>(&unary_expr.operand)) {
      size = ResolveType_(**type)->size();
    } else {
      size = (*operand)->type->size();
    }
    if (size <= static_cast<std::size_t>(std::numeric_limits<int>::max())) {
      unary_expr.int_const_val = static_cast<int>(size);
    }
  } else if (unary_expr.type->IsEqual(PrimitiveType::kInt) && operand &&
             (*operand)->int_const_val) {
    const auto value = *(*operand)->int_const_val;
    switch (unary_expr.op) {
      case UnaryOperator::kPos:
        unary_expr.int_const_val = value;
        break;
      case UnaryOperator::kNeg:
        if (value != std::numeric_limits<int>::min()) {
          unary_expr.int_const_val = -value;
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
  }
}

void TypeChecker::Visit(BinaryExprNode& bin_expr) {
  bin_expr.lhs->Accept(*this);
  bin_expr.rhs->Accept(*this);

  const auto& lhs_type = *bin_expr.lhs->type;
  const auto& rhs_type = *bin_expr.rhs->type;
  auto error_invalid_operand = [&]() {
    ErrorTypeAt_(bin_expr.loc,
                 "invalid operands to binary expression ('{}' and '{}')",
                 lhs_type, rhs_type);
  };
  auto is_ptr_to_obj = [](const Type& type) {
    if (const auto* ptr = dynamic_cast<const PtrType*>(&type)) {
      return ptr->base_type().IsObject();
    }
    return false;
  };
  switch (bin_expr.op) {
    case BinaryOperator::kMul:
    case BinaryOperator::kDiv:
      if (lhs_type.IsArithmetic() && rhs_type.IsArithmetic()) {
        bin_expr.type = lhs_type.Clone();
        break;
      }
      error_invalid_operand();
    case BinaryOperator::kMod:
      if (lhs_type.IsInteger() && rhs_type.IsInteger()) {
        bin_expr.type = lhs_type.Clone();
        break;
      }
      error_invalid_operand();
    case BinaryOperator::kAdd:
      // 6.5.6 For addition, either both operands shall have arithmetic type, or
      // one operand shall be a pointer to an object type and the other shall
      // have integer type.

      if (lhs_type.IsArithmetic() && rhs_type.IsArithmetic()) {
        bin_expr.type = lhs_type.Clone();
        break;
      }

      // Is pointer arithmetic.
      if (is_ptr_to_obj(lhs_type) && rhs_type.IsInteger()) {
        bin_expr.type = lhs_type.Clone();
        break;
      }
      if (is_ptr_to_obj(rhs_type) && lhs_type.IsInteger()) {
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
        bin_expr.type = lhs_type.Clone();
        break;
      }

      // Is pointer arithemtic.
      if (is_ptr_to_obj(lhs_type) && is_ptr_to_obj(rhs_type) &&
          lhs_type.IsEqual(rhs_type)) {
        bin_expr.type = std::make_unique<PrimType>(PrimitiveType::kInt);
        break;
      }
      if (is_ptr_to_obj(lhs_type) && rhs_type.IsInteger()) {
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
        bin_expr.type = lhs_type.Clone();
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
      if ((lhs_type.IsReal() && rhs_type.IsReal()) ||
          (is_ptr_to_obj(lhs_type) && lhs_type.IsEqual(rhs_type))) {
        bin_expr.type = std::make_unique<PrimType>(PrimitiveType::kInt);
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
      if ((lhs_type.IsArithmetic() && rhs_type.IsArithmetic()) ||
          (lhs_type.IsPtr() && lhs_type.IsEqual(rhs_type))) {
        bin_expr.type = std::make_unique<PrimType>(PrimitiveType::kInt);
        break;
      }
      error_invalid_operand();
    case BinaryOperator::kAnd:
    case BinaryOperator::kXor:
    case BinaryOperator::kOr:
      if (lhs_type.IsInteger() && rhs_type.IsInteger()) {
        bin_expr.type = lhs_type.Clone();
        break;
      }
      error_invalid_operand();
    case BinaryOperator::kLor:
    case BinaryOperator::kLand:
      if (lhs_type.IsScalar() && rhs_type.IsScalar()) {
        bin_expr.type = std::make_unique<PrimType>(PrimitiveType::kInt);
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

  if (!bin_expr.type->IsEqual(PrimitiveType::kInt) ||
      !bin_expr.lhs->int_const_val || !bin_expr.rhs->int_const_val) {
    return;
  }

  // 6.6 Each constant expression shall evaluate to a constant that is in the
  // range of representable values for its type.
  const int lhs = *bin_expr.lhs->int_const_val;
  const int rhs = *bin_expr.rhs->int_const_val;
  const auto wide_lhs = static_cast<std::int64_t>(lhs);
  const auto wide_rhs = static_cast<std::int64_t>(rhs);
  const int int_width = std::numeric_limits<unsigned int>::digits;
  const auto checked = [](std::int64_t value) {
    return IsInRange<int>(value) ? std::optional{static_cast<int>(value)}
                                 : std::nullopt;
  };
  switch (bin_expr.op) {
    case BinaryOperator::kAdd:
      bin_expr.int_const_val = checked(wide_lhs + wide_rhs);
      break;
    case BinaryOperator::kSub:
      bin_expr.int_const_val = checked(wide_lhs - wide_rhs);
      break;
    case BinaryOperator::kMul:
      bin_expr.int_const_val = checked(wide_lhs * wide_rhs);
      break;
    case BinaryOperator::kDiv: {
      bool would_overflow =
          (lhs == std::numeric_limits<int>::min() && rhs == -1);
      if (rhs != 0 && !would_overflow) {
        bin_expr.int_const_val = checked(wide_lhs / wide_rhs);
      }
    } break;
    case BinaryOperator::kMod: {
      bool would_overflow =
          (lhs == std::numeric_limits<int>::min() && rhs == -1);
      if (rhs != 0 && !would_overflow) {
        bin_expr.int_const_val = checked(wide_lhs % wide_rhs);
      }
    } break;
    case BinaryOperator::kShl:
      if (rhs >= 0 && rhs < int_width && lhs >= 0 &&
          lhs <= (std::numeric_limits<int>::max() >> rhs)) {
        bin_expr.int_const_val = checked(wide_lhs << rhs);
      }
      break;
    case BinaryOperator::kShr:
      if (rhs >= 0 && rhs < int_width) {
        bin_expr.int_const_val = checked(lhs >> rhs);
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
}

void TypeChecker::Visit(SimpleAssignmentExprNode& assign_expr) {
  assign_expr.lhs->Accept(*this);
  assign_expr.rhs->Accept(*this);
  if (!IsModifiableLValue(*assign_expr.lhs)) {
    ErrorAt_(assign_expr.lhs->loc, "expression is not assignable");
  }
  if (!assign_expr.rhs->type->IsConvertibleTo(*assign_expr.lhs->type)) {
    ErrorTypeAt_(assign_expr.loc,
                 "assigning to '{}' from incompatible type '{}'",
                 *assign_expr.lhs->type, *assign_expr.rhs->type);
  } else {
    // The type of the assignment is the type of the left-hand side.
    assign_expr.type = assign_expr.lhs->type->Clone();
  }
}

#include "frontend/type_checker.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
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
  decl.type = ResolveType_(*decl.type);

  if (decl.init) {
    if (env_.CurrentScopeKind() == ScopeKind::kFile) {
      decl.init->is_global = true;
    }

    decl.init->Accept(*this);
    if (decl.init->type != decl.type) {
      // TODO: incompatible types when initializing type 'type' using type
      // 'init->type'
    }
  }

  if (env_.ProbeSymbol(decl.id)) {
    // TODO: redefinition of 'id'
  } else {
    auto symbol = std::make_unique<SymbolEntry>(decl);
    env_.AddSymbol(std::move(symbol), env_.CurrentScopeKind());

    if (env_.CurrentScopeKind() == ScopeKind::kFile) {
      decl.is_global = true;
      id_is_global[decl.id] = true;
    }
  }
}

void TypeChecker::Visit(ArrDeclNode& arr_decl) {
  arr_decl.type = ResolveType_(*arr_decl.type);

  if (env_.ProbeSymbol(arr_decl.id)) {
    // TODO: redefinition of 'id'
  } else {
    auto symbol = std::make_unique<SymbolEntry>(arr_decl);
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
    env_.AddSymbol(std::move(symbol), env_.CurrentScopeKind());

    if (env_.CurrentScopeKind() == ScopeKind::kFile) {
      arr_decl.is_global = true;
      id_is_global[arr_decl.id] = true;
    }
  }

  // TODO: Check initializer type
}

void TypeChecker::Visit(RecordDeclNode& record_decl) {
  if (auto type = env_.ProbeType(record_decl.id);
      type && type->is_definition && record_decl.is_definition) {
    assert(false);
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
    // TODO: redefinition of 'id'
    assert(false);
  } else {
    record_var_decl.type = ResolveType_(*record_var_decl.type);
    auto symbol = std::make_unique<SymbolEntry>(record_var_decl);
    const auto& record_type =
        dynamic_cast<const RecordType&>(*record_var_decl.type);
    // Is a copy from another record.
    if (auto* init_expr =
            std::get_if<std::unique_ptr<ExprNode>>(&record_var_decl.inits)) {
      auto& expr = **init_expr;
      expr.Accept(*this);
      if (!expr.type->IsConvertibleTo(*record_var_decl.type)) {
        // TODO: initializing '' with an expression of incompatible type ''
        assert(false);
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

    env_.AddSymbol(std::move(symbol), env_.CurrentScopeKind());
    if (env_.CurrentScopeKind() == ScopeKind::kFile) {
      record_var_decl.is_global = true;
      id_is_global[record_var_decl.id] = true;
    }
  }
}

void TypeChecker::Visit(EnumConstDeclNode& enum_const_decl) {
  // Enum constants have type int, including when they are declared by an enum.
  if (enum_const_decl.val_expr) {
    enum_const_decl.val_expr->Accept(*this);
  }
  if (env_.ProbeSymbol(enum_const_decl.id)) {
    // TODO: redefinition of 'id'
    assert(false);
  }
}

void TypeChecker::Visit(EnumDeclNode& enum_decl) {
  // NOTE: There's no forward declaration for enum.
  if (env_.ProbeType(enum_decl.id)) {
    // TODO: redefinition of 'id'
    assert(false);
  }

  // Set the value of the enumerators.
  auto enumerators = std::vector<std::unique_ptr<EnumConst>>{};
  enumerators.reserve(enum_decl.enum_consts.size());
  auto next_value = std::int64_t{0};
  for (auto& enum_const : enum_decl.enum_consts) {
    enum_const->Accept(*this);
    auto value = next_value;
    if (enum_const->val_expr) {
      if (!enum_const->val_expr->type->IsEqual(PrimitiveType::kInt)) {
        assert(false);
      }
      if (!enum_const->val_expr->int_const_val) {
        assert(false);
      }
      value = *enum_const->val_expr->int_const_val;
    }
    if (!IsInRange<int>(value)) {
      assert(false);
    }
    enum_const->val = static_cast<int>(value);
    auto symbol = std::make_unique<SymbolEntry>(*enum_const);
    symbol->enum_const_value = enum_const->val;
    // The enum constant is introduced as a symbol in the current scope.
    env_.AddSymbol(std::move(symbol), env_.CurrentScopeKind());
    enumerators.push_back(
        std::make_unique<EnumConst>(enum_const->id, *enum_const->val));
    next_value = value + 1;
  }
  enum_decl.type =
      std::make_unique<EnumType>(enum_decl.id, std::move(enumerators));
  if (!enum_decl.id.empty()) {
    auto decl_type = std::make_unique<TypeEntry>(enum_decl, true);
    env_.AddType(std::move(decl_type), env_.CurrentScopeKind());
  }
}

namespace {

/// @brief Associate with a function scope. Keep track of the use and definition
/// of a label. This is essential for forward referencing. Each time a label is
/// used, add it to the map. Each time a label is defined, mark its
/// corresponding mapping as true. In case a label is defined before used, also
/// add it to the map.
std::unordered_map<std::string, bool>
    label_defined;  // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)
}  // namespace

void TypeChecker::Visit(FuncDeclNode& func_decl) {
  func_decl.type = ResolveType_(*func_decl.type);

  if (auto symbol = env_.ProbeSymbol(func_decl.id)) {
    if (symbol->is_function_definition) {
      // TODO: redefinition of function
      assert(false);
    }
    if (!func_decl.type->IsEqual(*symbol->type)) {
      // TODO: conflicting types
      assert(false);
    }
  }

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
    label_defined.clear();
    func_decl.body->Accept(*this);
    for (auto& [label, defined] : label_defined) {
      if (!defined) {
        // TODO: use of undeclared label 'label'
      }
    }
    label_defined.clear();
  }
  // Pops the function scope for definition, parameter scope for declaration.
  env_.PopScope();
  //  TODO: check body return type and function return type
}

void TypeChecker::Visit(ParamNode& parameter) {
  if (env_.ProbeSymbol(parameter.id)) {
    // TODO: redefinition of 'id'
  } else {
    parameter.type = parameter.type->Decay();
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
  // NOTE: We can know whether a label is defined until the function is about to
  // end. Thus, it's checked in the function definition.
  // Also the lookup from the environment is not necessary. In fact, labels are
  // not added to the environment.
  const bool is_not_defined =
      label_defined.find(goto_stmt.label) == label_defined.end() ||
      !label_defined.at(goto_stmt.label);
  if (is_not_defined) {
    label_defined[goto_stmt.label] = false;
  }
}

void TypeChecker::Visit(BreakStmtNode& break_stmt) {
  if (!IsInBodyOf(BodyType::kLoop) && !IsInBodyOf(BodyType::kSwitch)) {
    assert(false);
    // TODO: 'break' statement not in loop or switch statement
  }
}

void TypeChecker::Visit(ContinueStmtNode& continue_stmt) {
  if (!IsInBodyOf(BodyType::kLoop)) {
    assert(false);
    // TODO: 'continue' statement not in loop statement
  }
}

namespace {
/// @brief A shared state to convey the presence of a default label in a switch
/// statement.
/// @note To allow nested switch statements, the state is stacked.
auto
    switch_already_has_default  // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)
    = std::vector<bool>{};
}  // namespace

void TypeChecker::Visit(SwitchStmtNode& switch_stmt) {
  switch_stmt.ctrl->Accept(*this);
  if (!switch_stmt.ctrl->type->IsEqual(PrimitiveType::kInt)) {
    // TODO: statement requires expression of integer type
  }
  body_types.push_back(BodyType::kSwitch);
  switch_already_has_default.push_back(false);
  switch_stmt.stmt->Accept(*this);
  switch_already_has_default.pop_back();
  body_types.pop_back();
  // TODO: No two of the case constant expressions in the same switch statement
  // shall have the same value (we need constant expression support on this).
}

void TypeChecker::Visit(IdLabeledStmtNode& id_labeled_stmt) {
  if (label_defined.find(id_labeled_stmt.label) != label_defined.end() &&
      label_defined.at(id_labeled_stmt.label)) {
    // TODO: redefinition of label 'label'
  }
  label_defined[id_labeled_stmt.label] = true;
  id_labeled_stmt.stmt->Accept(*this);
}

void TypeChecker::Visit(CaseStmtNode& case_stmt) {
  if (!IsInBodyOf(BodyType::kSwitch)) {
    // TODO: 'case' statement not in switch statement
  }
  case_stmt.expr->Accept(*this);
  if (!case_stmt.expr->type->IsEqual(PrimitiveType::kInt)) {
    // TODO: expression is not an integer constant expression
  }
  case_stmt.stmt->Accept(*this);
}

void TypeChecker::Visit(DefaultStmtNode& default_stmt) {
  if (!IsInBodyOf(BodyType::kSwitch)) {
    // TODO: 'default' statement not in switch statement
  }
  assert(!switch_already_has_default.empty());
  if (switch_already_has_default.back()) {
    // TODO: multiple default labels in one switch
  }
  switch_already_has_default.back() = true;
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
    assert(false);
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
    // TODO: array designator applied to non-array type ''
    assert(false);
  }
  if (!arr_des.index->type->IsEqual(PrimitiveType::kInt)) {
    // TODO: array designator index must have integer type
    assert(false);
  }
  if (!arr_des.index->int_const_val) {
    // TODO: must be constant expression
    assert(false);
  }
  const auto index = *arr_des.index->int_const_val;
  if (index < 0 || static_cast<std::size_t>(index) >= arr_type->len()) {
    // TODO: array designator index is out of bounds
    assert(false);
  }
  auto element_type = arr_type->element_type().Clone();
  arr_des.type = std::move(element_type);
}

void TypeChecker::Visit(IdDesNode& id_des) {
  const auto* record_type = dynamic_cast<const RecordType*>(id_des.type.get());
  if (!record_type) {
    // TODO: member designator applied to non-record type ''
    assert(false);
  }
  if (!record_type->IsMember(id_des.id)) {
    // TODO: no member named '' in ''
    assert(false);
  }
  auto member_type = record_type->MemberType(id_des.id).Clone();
  id_des.type = std::move(member_type);
}

void TypeChecker::Visit(NullExprNode&) {
  /* do nothing */
}

void TypeChecker::Visit(IdExprNode& id_expr) {
  if (auto symbol = env_.LookUpSymbol(id_expr.id)) {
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
  } else {
    // TODO: 'id' undeclared
    assert(false);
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
  if (const auto* arr_type =
          dynamic_cast<ArrType*>(arr_sub_expr.arr->type.get())) {
    arr_sub_expr.type = arr_type->element_type().Clone();
    if (const auto* int_const_expr =
            dynamic_cast<IntConstExprNode*>(arr_sub_expr.index.get());
        int_const_expr &&
        (int_const_expr->val < 0 ||
         static_cast<std::size_t>(int_const_expr->val) >= arr_type->len())) {
      // TODO: out of bound
      assert(false);
    }
  } else if (const auto& ptr_type =
                 dynamic_cast<PtrType*>(arr_sub_expr.arr->type.get())) {
    arr_sub_expr.type = ptr_type->base_type().Clone();
  } else {
    // TODO: only array and pointer can be subscripted
    assert(false);
  }
  arr_sub_expr.is_global = arr_sub_expr.arr->is_global;
}

void TypeChecker::Visit(CondExprNode& cond_expr) {
  // TODO: support operand pointer types
  cond_expr.predicate->Accept(*this);
  cond_expr.then->Accept(*this);
  cond_expr.or_else->Accept(*this);
  if (!cond_expr.then->type->IsEqual(*cond_expr.or_else->type)) {
    // TODO: unmatched operand types
  } else {
    // If both the second and third operands have arithmetic type, the result
    // type that would be determined by the usual arithmetic conversions, were
    // they applied to those two operands, is the type of the result. If both
    // the operands have structure or union type, the result has that type. If
    // both operands have void type, the result has void type.
    cond_expr.type = cond_expr.then->type->Clone();
  }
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
    // TODO: called object type 'type' is not a function or function pointer
    assert(false);
    return;
  }

  call_expr.type = func_type->return_type().Clone();

  const auto& param_types = func_type->param_types();
  auto& args = call_expr.args;
  if (func_type->IsVariadic()) {
    if (args.size() < param_types.size()) {
      // TODO: too few arguments
    }
  } else if (args.size() != param_types.size()) {
    // TODO: argument size doesn't match
  }

  for (auto i = std::size_t{0}; i < args.size(); ++i) {
    args.at(i)->Accept(*this);
    if (i < param_types.size() &&
        !args.at(i)->type->IsConvertibleTo(*param_types.at(i))) {
      // TODO: unmatched argument type
    }
  }
}

void TypeChecker::Visit(PostfixArithExprNode& postfix_expr) {
  postfix_expr.operand->Accept(*this);
  // NOTE: The operand of the postfix increment or decrement operator shall
  // have atomic, qualified, or unqualified real or pointer type, and shall
  // be a modifiable lvalue.
  const auto* id_expr = dynamic_cast<IdExprNode*>((postfix_expr.operand).get());
  if (!id_expr || !env_.LookUpSymbol(id_expr->id)) {
    // TODO: lvalue required for postfix increment
  }
  postfix_expr.type = postfix_expr.operand->type->Clone();
}

void TypeChecker::Visit(RecordMemExprNode& mem_expr) {
  mem_expr.expr->Accept(*this);
  const RecordType* record_type = nullptr;
  if (mem_expr.op == PostfixOperator::kArrow) {
    // Should be a pointer to record.
    auto* ptr_type = dynamic_cast<PtrType*>(mem_expr.expr->type.get());
    assert(ptr_type);
    record_type = dynamic_cast<const RecordType*>(&ptr_type->base_type());
  } else if (mem_expr.op == PostfixOperator::kDot) {
    record_type = dynamic_cast<const RecordType*>(mem_expr.expr->type.get());
  } else {
    assert(false);
  }
  if (!record_type) {
    // TODO: Throw error since symbol is not struct nor union type.
    assert(false);
  }
  if (record_type->IsMember(mem_expr.id)) {
    mem_expr.type = record_type->MemberType(mem_expr.id).Clone();
  } else {
    assert(false);
    // TODO: Throw error if mem_expr.id is not a symbol's member.
  }
}

void TypeChecker::Visit(UnaryExprNode& unary_expr) {
  auto* operand = std::get_if<std::unique_ptr<ExprNode>>(&unary_expr.operand);
  if (operand) {
    (*operand)->Accept(*this);
  }
  switch (unary_expr.op) {
    case UnaryOperator::kAddr: {
      const auto* id_expr = dynamic_cast<IdExprNode*>(operand->get());
      // NOTE: The operand of unary '&' must be an lvalue, and the only
      // supported lvalue is an identifier.
      if (!id_expr || !env_.LookUpSymbol(id_expr->id)) {
        // TODO: lvalue required as unary '&' operand
      }
      unary_expr.type = std::make_unique<PtrType>((*operand)->type->Clone());
    } break;
    case UnaryOperator::kDeref:
      if (!(*operand)->type->IsPtr()) {
        // TODO: the operand of unary '*' shall have pointer type
        assert(false);
      }
      unary_expr.type =
          dynamic_cast<PtrType&>(*(*operand)->type).base_type().Clone();
      break;
    case UnaryOperator::kSizeof:
      // FIXME: `sizeof` returns `size_t` (unsigned), but we currently use
      // `int`.
      unary_expr.type = std::make_unique<PrimType>(PrimitiveType::kInt);
      break;
    default:
      unary_expr.type = (*operand)->type->Clone();
      break;
  }
  // TODO: check operands type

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

  switch (bin_expr.op) {
    case BinaryOperator::kComma:
      // NOTE: The left operand of a comma operator is evaluated as a void
      // expression; there is a sequence point after its evaluation. Then the
      // right operand is evaluated; the result has its type and value.
      bin_expr.type = bin_expr.rhs->type->Clone();
      break;
    case BinaryOperator::kAdd:
    case BinaryOperator::kSub:
      // Is pointer arithemtic.
      if (bin_expr.lhs->type->IsPtr() &&
          bin_expr.rhs->type->IsEqual(PrimitiveType::kInt)) {
        bin_expr.type = bin_expr.lhs->type->Clone();
        break;
      }
      // fallthrough
    default:
      if (!bin_expr.lhs->type->IsEqual(*bin_expr.rhs->type)) {
        // TODO: invalid operands to binary +
        assert(false);
      }
      bin_expr.type = bin_expr.lhs->type->Clone();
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
  if (!assign_expr.rhs->type->IsConvertibleTo(*assign_expr.lhs->type)) {
    // TODO: unmatched assignment type
    assert(false);
  } else {
    // The type of the assignment is the type of the left-hand side.
    assign_expr.type = assign_expr.lhs->type->Clone();
  }
}

#ifndef TYPE_CHECKER_HPP_
#define TYPE_CHECKER_HPP_

#include <fmt/core.h>

#include <memory>
#include <string>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <vector>

#include "ast/ast.hpp"
#include "ast/visitor.hpp"
#include "frontend/error.hpp"
#include "support/location.hpp"
#include "support/scope.hpp"
#include "support/type.hpp"

/// @brief A modifying pass; resolves the type of expressions.
class TypeChecker : public ModifyingVisitor {
 public:
  TypeChecker(std::string filename, std::string content)
      : filename_{std::move(filename)}, content_{std::move(content)} {}

  void Visit(DeclStmtNode&) override;
  void Visit(LoopInitNode&) override;
  void Visit(VarDeclNode&) override;
  void Visit(ArrDeclNode&) override;
  void Visit(RecordDeclNode&) override;
  void Visit(FieldNode&) override;
  void Visit(RecordVarDeclNode&) override;
  void Visit(EnumConstDeclNode&) override;
  void Visit(EnumDeclNode&) override;
  void Visit(FuncDeclNode&) override;
  void Visit(ParamNode&) override;
  void Visit(CompoundStmtNode&) override;
  void Visit(ExternDeclNode&) override;
  void Visit(TransUnitNode&) override;
  void Visit(IfStmtNode&) override;
  void Visit(WhileStmtNode&) override;
  void Visit(ForStmtNode&) override;
  void Visit(ReturnStmtNode&) override;
  void Visit(GotoStmtNode&) override;
  void Visit(BreakStmtNode&) override;
  void Visit(ContinueStmtNode&) override;
  void Visit(SwitchStmtNode&) override;
  void Visit(IdLabeledStmtNode&) override;
  void Visit(CaseStmtNode&) override;
  void Visit(DefaultStmtNode&) override;
  void Visit(ExprStmtNode&) override;
  void Visit(InitExprNode&) override;
  void Visit(ArrDesNode&) override;
  void Visit(IdDesNode&) override;
  void Visit(NullExprNode&) override;
  void Visit(IdExprNode&) override;
  void Visit(IntConstExprNode&) override;
  void Visit(ArgExprNode&) override;
  void Visit(ArrSubExprNode&) override;
  void Visit(CondExprNode&) override;
  void Visit(FuncCallExprNode&) override;
  void Visit(PostfixArithExprNode&) override;
  void Visit(RecordMemExprNode&) override;
  void Visit(UnaryExprNode&) override;
  void Visit(BinaryExprNode&) override;
  void Visit(SimpleAssignmentExprNode&) override;

 private:
  std::string filename_;
  std::string content_;

  ScopeStack env_{};

  /// @brief Labels defined in the current function body.
  std::unordered_set<std::string> defined_labels_{};
  /// @brief `goto` statements in the current function body whose target label
  /// was not yet defined when visited.
  std::vector<const GotoStmtNode*> pending_gotos_{};

  /// @brief A shared state to convey the presence of a default label in a
  /// switch statement.
  /// @note To allow nested switch statements, the state is stacked.
  std::vector<bool> switch_already_has_default_{};
  std::vector<std::unordered_set<int>> switch_case_values_{};

  /// @brief Installs built-in symbols into the current scope.
  void InstallBuiltins_();

  /// @brief Reconstruct a type while resolving named type references using
  /// definitions in the current scope.
  std::unique_ptr<Type> ResolveType_(const Type&);
  /// @brief Checks an initializer against the type of the object it
  /// initializes. A designator path selects a nested subobject before the
  /// expression is checked.
  void CheckInitializer_(InitExprNode&, const Type&);

  template <typename... Args>
  [[noreturn]] void ErrorAt_(const Location& loc,
                             fmt::format_string<Args...> fmt,
                             Args&&... args) const {
    ErrorAt(filename_, content_, loc, fmt, std::forward<Args>(args)...);
  }

  template <typename... Args>
  [[noreturn]] void ErrorTypeAt_(
      const Location& loc,
      fmt::format_string<decltype(std::declval<Args>().ToString())...> fmt,
      Args&&... args) {
    ErrorAt_(loc, fmt, std::forward<Args>(args).ToString()...);
  }
};

#endif  // TYPE_CHECKER_HPP_

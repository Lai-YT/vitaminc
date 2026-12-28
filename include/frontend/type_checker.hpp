#ifndef VITAMINC_INCLUDE_FRONTEND_TYPE_CHECKER_HPP_
#define VITAMINC_INCLUDE_FRONTEND_TYPE_CHECKER_HPP_

#include <fmt/core.h>

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "ast/ast.hpp"
#include "ast/visitor.hpp"
#include "frontend/error.hpp"
#include "frontend/location.hpp"
#include "support/scope.hpp"
#include "support/symbol.hpp"
#include "support/type.hpp"
#include "support/unique_ptr.hpp"

/// @brief A modifying pass; resolves the type of expressions.
class TypeChecker : public ModifyingAstVisitor<TypeChecker> {
 public:
  TypeChecker(std::string filename, std::string content)
      : filename_{std::move(filename)}, content_{std::move(content)} {}

  void VisitDeclStmt(DeclStmtNode&);
  void VisitLoopInit(LoopInitNode&);
  void VisitVarDecl(VarDeclNode&);
  void VisitRecordDecl(RecordDeclNode&);
  void VisitField(FieldNode&);
  void VisitEnumConstDecl(EnumConstDeclNode&);
  void VisitEnumDecl(EnumDeclNode&);
  void VisitFuncDecl(FuncDeclNode&);
  void VisitParam(ParamNode&);
  void VisitCompoundStmt(CompoundStmtNode&);
  void VisitExternDecl(ExternDeclNode&);
  void VisitTransUnit(TransUnitNode&);
  void VisitIfStmt(IfStmtNode&);
  void VisitWhileStmt(WhileStmtNode&);
  void VisitForStmt(ForStmtNode&);
  void VisitReturnStmt(ReturnStmtNode&);
  void VisitGotoStmt(GotoStmtNode&);
  void VisitBreakStmt(BreakStmtNode&);
  void VisitContinueStmt(ContinueStmtNode&);
  void VisitSwitchStmt(SwitchStmtNode&);
  void VisitIdLabeledStmt(IdLabeledStmtNode&);
  void VisitCaseStmt(CaseStmtNode&);
  void VisitDefaultStmt(DefaultStmtNode&);
  void VisitExprStmt(ExprStmtNode&);
  void VisitInitListExpr(InitListExprNode&);
  void VisitNullExpr(NullExprNode&);
  void VisitIdExpr(IdExprNode&);
  void VisitIntConstExpr(IntConstExprNode&);
  void VisitStrLiteralExpr(StrLiteralExprNode&);
  void VisitArrSubExpr(ArrSubExprNode&);
  void VisitCondExpr(CondExprNode&);
  void VisitFuncCallExpr(FuncCallExprNode&);
  void VisitPostfixArithExpr(PostfixArithExprNode&);
  void VisitRecordMemExpr(RecordMemExprNode&);
  void VisitUnaryExpr(UnaryExprNode&);
  void VisitCastExpr(CastExprNode&);
  void VisitBinaryExpr(BinaryExprNode&);
  void VisitSimpleAssignmentExpr(SimpleAssignmentExprNode&);

 private:
  std::string filename_;
  std::string content_;

  ScopeStack env_{};
  /// @brief Tracks symbols with internal or external linkage across the
  /// translation unit (including block-scope `extern` declarations).
  SymbolTable linkage_symbols_{};

  /// @brief Some statements can only appear in body of certain constructs,
  /// namely the return, break, and continue astatements.
  enum class BodyType : std::uint8_t {
    /// @brief No special semantics.
    kNone = 0,
    kLoop,
    kSwitch,
  };

  /// @note Constructs that enters a body (compound statement) should add their
  /// body type to this list.
  std::vector<BodyType> body_types_{};
  bool IsInBodyOf_(BodyType type) const;

  /// @brief Labels defined in the current function body.
  std::unordered_set<std::string> defined_labels_{};
  /// @brief `goto` statements in the current function body whose target label
  /// was not yet defined when visited.
  std::vector<const GotoStmtNode*> pending_gotos_{};

  /// @brief A shared state to convey the presence of a default label in a
  /// switch statement.
  /// @note To allow nested switch statements, the state is stacked.
  std::vector<bool> switch_already_has_default_{};
  /// @brief For the case expressions to perform conversions.
  std::vector<const Type*> switch_control_type_{};
  std::vector<std::unordered_set<std::int64_t>> switch_case_values_{};

  const Type* current_func_return_type_{nullptr};

  /// @brief Reconstruct a type with resolved named type references using
  /// visible definitions. If there wasn't a definition, the type is kept
  /// incomplete.
  NonNullUniquePtr<Type> ResolveType_(const Type&);

  /// @brief Checks whether `init` can be used to initialize `object` and wraps
  /// necessary casts around `init`.
  void CheckInitializer_(const Type& object_type,
                         NonNullUniquePtr<ExprNode>& init,
                         bool is_static_storage = false);

  /// @brief Wraps `expr` in a `CastExprNode` if its type differs from
  /// `target_type`.
  void ConvertIfNeeded_(const Type& target_type,
                        NonNullUniquePtr<ExprNode>& expr);
  /// @brief Wraps `expr` in a `CastExprNode` if it has array or function type.
  void DecayIfNeeded_(NonNullUniquePtr<ExprNode>& expr);
  /// @brief Performs lvalue-to-rvalue conversion and array/function-to-pointer
  /// decay.
  /// @note Used when the expression is used in an rvalue context.
  void ConsumeAsRvalue_(NonNullUniquePtr<ExprNode>& expr);
  /// @brief Performs integer promotions on `expr` (e.g. `char` -> `int`).
  void PromoteIfNeeded_(NonNullUniquePtr<ExprNode>& expr);
  /// @brief Performs usual arithmetic conversions on `lhs` and `rhs`, returning
  /// the common type.
  NonNullUniquePtr<Type> UsualArithmeticConvert_(
      NonNullUniquePtr<ExprNode>& lhs, NonNullUniquePtr<ExprNode>& rhs);
  /// @brief Computes `int_const_val` for a cast from `expr` to `target_type`.
  std::optional<std::int64_t> FoldCastConst_(const Type& target_type,
                                             const ExprNode& expr) const;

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

#endif  // VITAMINC_INCLUDE_FRONTEND_TYPE_CHECKER_HPP_

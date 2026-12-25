#ifndef VITAMINC_INCLUDE_FRONTEND_TYPE_CHECKER_HPP_
#define VITAMINC_INCLUDE_FRONTEND_TYPE_CHECKER_HPP_

#include <fmt/core.h>

#include <cstdint>
#include <memory>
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
#include "support/type.hpp"

/// @brief A modifying pass; resolves the type of expressions.
class TypeChecker : public ModifyingVisitor {
 public:
  TypeChecker(std::string filename, std::string content)
      : filename_{std::move(filename)}, content_{std::move(content)} {}

  void Visit(DeclStmtNode&) override;
  void Visit(LoopInitNode&) override;
  void Visit(VarDeclNode&) override;
  void Visit(RecordDeclNode&) override;
  void Visit(FieldNode&) override;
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
  void Visit(InitListExprNode&) override;
  void Visit(NullExprNode&) override;
  void Visit(IdExprNode&) override;
  void Visit(IntConstExprNode&) override;
  void Visit(StrLiteralExprNode&) override;
  void Visit(ArrSubExprNode&) override;
  void Visit(CondExprNode&) override;
  void Visit(FuncCallExprNode&) override;
  void Visit(PostfixArithExprNode&) override;
  void Visit(RecordMemExprNode&) override;
  void Visit(UnaryExprNode&) override;
  void Visit(CastExprNode&) override;
  void Visit(BinaryExprNode&) override;
  void Visit(SimpleAssignmentExprNode&) override;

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
  std::unique_ptr<Type> ResolveType_(const Type&);

  /// @brief Checks whether `init` can be used to initialize `object` and wraps
  /// necessary casts around `init`.
  void CheckInitializer_(const Type& object_type,
                         std::unique_ptr<ExprNode>& init,
                         bool is_static_storage = false);

  /// @brief Wraps `expr` in a `CastExprNode` if its type differs from
  /// `target_type`.
  void ConvertIfNeeded_(const Type& target_type,
                        std::unique_ptr<ExprNode>& expr);
  /// @brief Wraps `expr` in a `CastExprNode` if it has array or function type.
  void DecayIfNeeded_(std::unique_ptr<ExprNode>& expr);
  /// @brief Performs lvalue-to-rvalue conversion and array/function-to-pointer
  /// decay.
  /// @note Used when the expression is used in an rvalue context.
  void ConsumeAsRvalue_(std::unique_ptr<ExprNode>& expr);
  /// @brief Performs integer promotions on `expr` (e.g. `char` -> `int`).
  void PromoteIfNeeded_(std::unique_ptr<ExprNode>& expr);
  /// @brief Performs usual arithmetic conversions on `lhs` and `rhs`, returning
  /// the common type.
  std::unique_ptr<Type> UsualArithmeticConvert_(std::unique_ptr<ExprNode>& lhs,
                                                std::unique_ptr<ExprNode>& rhs);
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

#ifndef VITAMINC_INCLUDE_AST_VISITOR_HPP_
#define VITAMINC_INCLUDE_AST_VISITOR_HPP_

#include <cassert>
#include <type_traits>
#include <utility>

#include "ast/ast.hpp"

#define DISPATCH_CASE(NAME) \
  case AstNode::NodeKind::k##NAME: \
    return DerivedPtr_()->Visit##NAME(static_cast<CondMut<NAME##Node>&>(node), \
                                      std::forward<ParamTys>(args)...);

#define DEFAULT_VISIT(NAME, BASE) \
  RetTy Visit##NAME(CondMut<NAME##Node>& node, ParamTys... args) { \
    return DerivedPtr_()->Visit##BASE(node, std::forward<ParamTys>(args)...); \
  }

/// @brief CRTP-based AST visitor (analogous to Clang's `StmtVisitor`),
/// dispatching on `AstNode::NodeKind` without virtual `Accept()` methods.
///
/// @tparam Derived The concrete visitor subclass.
/// @tparam RetTy Return type of `Visit(...)`. Defaults to `void`.
/// @tparam is_modifying If `true`, visit methods receive non-const references;
/// otherwise, const references. Defaults to `false`.
/// @tparam ParamTys Extra parameter types forwarded to every `Visit*` call.
template <typename Derived, typename RetTy = void, bool is_modifying = false,
          typename... ParamTys>
class AstVisitor {
 public:
  /// @brief Conditionally mutable.
  template <typename Visitable>
  using CondMut = std::conditional_t<is_modifying, Visitable, const Visitable>;

  RetTy Visit(CondMut<AstNode>& node, ParamTys... args) {
    switch (node.kind) {
      DISPATCH_CASE(DeclStmt)
      DISPATCH_CASE(VarDecl)
      DISPATCH_CASE(RecordDecl)
      DISPATCH_CASE(FieldDecl)
      DISPATCH_CASE(EnumConstDecl)
      DISPATCH_CASE(EnumDecl)
      DISPATCH_CASE(FuncDecl)
      DISPATCH_CASE(Param)
      DISPATCH_CASE(LoopInit)
      DISPATCH_CASE(CompoundStmt)
      DISPATCH_CASE(ExternDecl)
      DISPATCH_CASE(TransUnit)
      DISPATCH_CASE(IfStmt)
      DISPATCH_CASE(WhileStmt)
      DISPATCH_CASE(ForStmt)
      DISPATCH_CASE(ReturnStmt)
      DISPATCH_CASE(GotoStmt)
      DISPATCH_CASE(BreakStmt)
      DISPATCH_CASE(ContinueStmt)
      DISPATCH_CASE(SwitchStmt)
      DISPATCH_CASE(IdLabeledStmt)
      DISPATCH_CASE(CaseStmt)
      DISPATCH_CASE(DefaultStmt)
      DISPATCH_CASE(ExprStmt)
      DISPATCH_CASE(InitListExpr)
      DISPATCH_CASE(NullExpr)
      DISPATCH_CASE(IdExpr)
      DISPATCH_CASE(IntConstExpr)
      DISPATCH_CASE(StrLiteralExpr)
      DISPATCH_CASE(ArrSubExpr)
      DISPATCH_CASE(CondExpr)
      DISPATCH_CASE(FuncCallExpr)
      DISPATCH_CASE(PostfixArithExpr)
      DISPATCH_CASE(RecordMemExpr)
      DISPATCH_CASE(UnaryExpr)
      DISPATCH_CASE(CastExpr)
      DISPATCH_CASE(BinaryExpr)
      DISPATCH_CASE(SimpleAssignmentExpr)
    }
    assert(false && "unreachable AstNode::NodeKind");
    return RetTy();
  }

  // Default handlers form a fallback hierarchy matching the AST class
  // hierarchy: concrete nodes fall back to their base class handler, up to
  // `VisitAstNode`.

  RetTy VisitAstNode(CondMut<AstNode>&, ParamTys...) {
    return RetTy();
  }

  DEFAULT_VISIT(Stmt, AstNode)
  DEFAULT_VISIT(Decl, AstNode)
  DEFAULT_VISIT(Expr, AstNode)

  DEFAULT_VISIT(DeclStmt, Stmt)
  DEFAULT_VISIT(VarDecl, Decl)
  DEFAULT_VISIT(RecordDecl, Decl)
  DEFAULT_VISIT(FieldDecl, Decl)
  DEFAULT_VISIT(EnumConstDecl, Decl)
  DEFAULT_VISIT(EnumDecl, Decl)
  DEFAULT_VISIT(FuncDecl, Decl)
  DEFAULT_VISIT(Param, VarDecl)
  DEFAULT_VISIT(LoopInit, AstNode)
  DEFAULT_VISIT(CompoundStmt, Stmt)
  DEFAULT_VISIT(ExternDecl, AstNode)
  DEFAULT_VISIT(TransUnit, AstNode)
  DEFAULT_VISIT(IfStmt, Stmt)
  DEFAULT_VISIT(WhileStmt, Stmt)
  DEFAULT_VISIT(ForStmt, Stmt)
  DEFAULT_VISIT(ReturnStmt, Stmt)
  DEFAULT_VISIT(GotoStmt, Stmt)
  DEFAULT_VISIT(BreakStmt, Stmt)
  DEFAULT_VISIT(ContinueStmt, Stmt)
  DEFAULT_VISIT(SwitchStmt, Stmt)
  DEFAULT_VISIT(LabeledStmt, Stmt)
  DEFAULT_VISIT(IdLabeledStmt, LabeledStmt)
  DEFAULT_VISIT(CaseStmt, LabeledStmt)
  DEFAULT_VISIT(DefaultStmt, LabeledStmt)
  DEFAULT_VISIT(ExprStmt, Stmt)
  DEFAULT_VISIT(InitListExpr, Expr)
  DEFAULT_VISIT(NullExpr, Expr)
  DEFAULT_VISIT(IdExpr, Expr)
  DEFAULT_VISIT(ConstExpr, Expr)
  DEFAULT_VISIT(IntConstExpr, ConstExpr)
  DEFAULT_VISIT(StrLiteralExpr, Expr)
  DEFAULT_VISIT(ArrSubExpr, Expr)
  DEFAULT_VISIT(CondExpr, Expr)
  DEFAULT_VISIT(FuncCallExpr, Expr)
  DEFAULT_VISIT(PostfixArithExpr, Expr)
  DEFAULT_VISIT(RecordMemExpr, Expr)
  DEFAULT_VISIT(UnaryExpr, Expr)
  DEFAULT_VISIT(CastExpr, Expr)
  DEFAULT_VISIT(BinaryExpr, Expr)
  DEFAULT_VISIT(AssignmentExpr, Expr)
  DEFAULT_VISIT(SimpleAssignmentExpr, AssignmentExpr)

  ~AstVisitor() = default;

  // Delete copy/move operations to avoid slicing.
  AstVisitor(const AstVisitor&) = delete;
  AstVisitor& operator=(const AstVisitor&) = delete;
  AstVisitor(AstVisitor&&) = delete;
  AstVisitor& operator=(AstVisitor&&) = delete;

 protected:
  AstVisitor() = default;

 private:
  Derived* DerivedPtr_() noexcept {
    return static_cast<Derived*>(this);
  }
};

#undef DEFAULT_VISIT
#undef DISPATCH_CASE

template <typename Derived, typename RetTy = void, typename... ParamTys>
using ModifyingAstVisitor = AstVisitor<Derived, RetTy, true, ParamTys...>;

template <typename Derived, typename RetTy = void, typename... ParamTys>
using NonModifyingAstVisitor = AstVisitor<Derived, RetTy, false, ParamTys...>;

#endif  // VITAMINC_INCLUDE_AST_VISITOR_HPP_

#ifndef VITAMINC_INCLUDE_AST_AST_DUMPER_HPP_
#define VITAMINC_INCLUDE_AST_AST_DUMPER_HPP_

#include "ast/ast.hpp"
#include "ast/visitor.hpp"
#include "support/indenter.hpp"

class AstDumper : public NonModifyingAstVisitor<AstDumper> {
 public:
  void VisitDeclStmt(const DeclStmtNode&);
  void VisitLoopInit(const LoopInitNode&);
  void VisitVarDecl(const VarDeclNode&);
  void VisitRecordDecl(const RecordDeclNode&);
  void VisitFieldDecl(const FieldDeclNode&);
  void VisitEnumConstDecl(const EnumConstDeclNode&);
  void VisitEnumDecl(const EnumDeclNode&);
  void VisitFuncDecl(const FuncDeclNode&);
  void VisitParam(const ParamNode&);
  void VisitCompoundStmt(const CompoundStmtNode&);
  void VisitExternDecl(const ExternDeclNode&);
  void VisitTransUnit(const TransUnitNode&);
  void VisitIfStmt(const IfStmtNode&);
  void VisitWhileStmt(const WhileStmtNode&);
  void VisitForStmt(const ForStmtNode&);
  void VisitReturnStmt(const ReturnStmtNode&);
  void VisitGotoStmt(const GotoStmtNode&);
  void VisitBreakStmt(const BreakStmtNode&);
  void VisitContinueStmt(const ContinueStmtNode&);
  void VisitSwitchStmt(const SwitchStmtNode&);
  void VisitIdLabeledStmt(const IdLabeledStmtNode&);
  void VisitCaseStmt(const CaseStmtNode&);
  void VisitDefaultStmt(const DefaultStmtNode&);
  void VisitExprStmt(const ExprStmtNode&);
  void VisitInitListExpr(const InitListExprNode&);
  void VisitNullExpr(const NullExprNode&);
  void VisitIdExpr(const IdExprNode&);
  void VisitIntConstExpr(const IntConstExprNode&);
  void VisitStrLiteralExpr(const StrLiteralExprNode&);
  void VisitArrSubExpr(const ArrSubExprNode&);
  void VisitCondExpr(const CondExprNode&);
  void VisitFuncCallExpr(const FuncCallExprNode&);
  void VisitPostfixArithExpr(const PostfixArithExprNode&);
  void VisitRecordMemExpr(const RecordMemExprNode&);
  void VisitUnaryExpr(const UnaryExprNode&);
  void VisitCastExpr(const CastExprNode&);
  void VisitBinaryExpr(const BinaryExprNode&);
  void VisitSimpleAssignmentExpr(const SimpleAssignmentExprNode&);

  AstDumper(Indenter indenter) : indenter_{indenter} {}

 private:
  Indenter indenter_;
};

#endif  // VITAMINC_INCLUDE_AST_AST_DUMPER_HPP_

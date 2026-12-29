#ifndef VITAMINC_INCLUDE_CODEGEN_LLVM_IR_GENERATOR_HPP_
#define VITAMINC_INCLUDE_CODEGEN_LLVM_IR_GENERATOR_HPP_

#include <llvm/IR/Constant.h>
#include <llvm/IR/Value.h>
#include <llvm/Support/raw_os_ostream.h>

#include <cassert>
#include <cstddef>
#include <iosfwd>
#include <string>
#include <utility>
#include <vector>

#include "ast/ast.hpp"
#include "ast/visitor.hpp"
#include "support/type.hpp"
#include "support/unique_ptr.hpp"

struct LlvmCodeGenContext;

class LlvmExprCodeGenerator
    : public NonModifyingAstVisitor<LlvmExprCodeGenerator,
                                    /*RetTy=*/llvm::Value * VITAMINC_NULLABLE> {
 public:
  using RetTy = llvm::Value* VITAMINC_NULLABLE;

  explicit LlvmExprCodeGenerator(LlvmCodeGenContext& ctx) : ctx_{ctx} {}

  RetTy VisitAstNode(const AstNode&) {
    assert(false && "LlvmExprCodeGenerator only visits ExprNode");
    return nullptr;
  }

  RetTy VisitInitListExpr(const InitListExprNode&);
  RetTy VisitNullExpr(const NullExprNode&);
  RetTy VisitIdExpr(const IdExprNode&);
  RetTy VisitIntConstExpr(const IntConstExprNode&);
  RetTy VisitStrLiteralExpr(const StrLiteralExprNode&);
  RetTy VisitArrSubExpr(const ArrSubExprNode&);
  RetTy VisitCondExpr(const CondExprNode&);
  RetTy VisitFuncCallExpr(const FuncCallExprNode&);
  RetTy VisitRecordMemExpr(const RecordMemExprNode&);
  RetTy VisitPostfixArithExpr(const PostfixArithExprNode&);
  RetTy VisitUnaryExpr(const UnaryExprNode&);
  RetTy VisitCastExpr(const CastExprNode&);
  RetTy VisitBinaryExpr(const BinaryExprNode&);
  RetTy VisitSimpleAssignmentExpr(const SimpleAssignmentExprNode&);

 private:
  LlvmCodeGenContext& ctx_;
};

// NOLINTBEGIN(cppcoreguidelines-special-member-functions):
// The base class already deletes copy and move operations.
// The destructor is defined out-of-class using `= default` because
// `LlvmCodeGenContext` is an incomplete type in this header; it is not a custom
// destructor.
class LlvmIrGenerator : public NonModifyingAstVisitor<LlvmIrGenerator> {
  // NOLINTEND(cppcoreguidelines-special-member-functions)
 public:
  void VisitDeclStmt(const DeclStmtNode&);
  void VisitLoopInit(const LoopInitNode&);
  void VisitVarDecl(const VarDeclNode&);
  void VisitRecordDecl(const RecordDeclNode&);
  void VisitField(const FieldNode&);
  void VisitFuncDecl(const FuncDeclNode&);
  void VisitParam(const ParamNode&);
  void VisitCompoundStmt(const CompoundStmtNode&);
  void VisitTransUnit(const TransUnitNode&);
  void VisitExternDecl(const ExternDeclNode&);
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

  LlvmIrGenerator(std::ostream& output, const std::string& filename);
  ~LlvmIrGenerator();

  /// @brief Print LLVM IR to output.
  void PrintIR();

 private:
  /// @brief A LLVM ostream wrapper for writing to output.
  llvm::raw_os_ostream output_;
  NonNullUniquePtr<LlvmCodeGenContext> ctx_;
  LlvmExprCodeGenerator expr_gen_;
  /// @brief Counter to disambiguate block-scope static variable names in IR.
  std::size_t static_var_counter_ = 0;

  struct LabelInfo {
    llvm::BasicBlock* VITAMINC_NONNULL entry;
    llvm::BasicBlock* VITAMINC_NONNULL exit;
    std::vector<std::pair<llvm::Value * VITAMINC_NULLABLE,
                          llvm::BasicBlock * VITAMINC_NONNULL>>
        cases{};
  };

  /// @note Blocks that allow jumping within or out of them should add their
  /// labels to this list.
  std::vector<LabelInfo> jumpable_block_labels_{};

  /// @brief Generates initializers recursively.
  /// @param addr If is `nullptr`, the initializer is for a global variable.
  /// Otherwise the initializer is for a local variable and stores are emitted
  /// to the corresponding addresses.
  ///
  /// @return The constant initializer for a global variable or `nullptr` for a
  /// local variable.
  llvm::Constant* VITAMINC_NULLABLE GenerateInitializers_(
      const Type& type, ExprNode& init, llvm::Value* VITAMINC_NULLABLE addr);
};

#endif  // VITAMINC_INCLUDE_CODEGEN_LLVM_IR_GENERATOR_HPP_

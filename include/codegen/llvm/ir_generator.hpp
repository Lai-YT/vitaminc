#ifndef VITAMINC_INCLUDE_CODEGEN_LLVM_IR_GENERATOR_HPP_
#define VITAMINC_INCLUDE_CODEGEN_LLVM_IR_GENERATOR_HPP_

#include <llvm/IR/Constant.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Value.h>
#include <llvm/IR/ValueHandle.h>
#include <llvm/Support/raw_os_ostream.h>

#include <cstddef>
#include <iosfwd>
#include <string>
#include <unordered_map>

#include "ast/ast.hpp"
#include "ast/visitor.hpp"
#include "codegen/llvm/ir_builder_helper.hpp"
#include "support/type.hpp"
#include "support/unique_ptr.hpp"

class LlvmIrGenerator
    : public NonModifyingAstVisitor<LlvmIrGenerator,
                                    /*RetTy=*/llvm::Value * VITAMINC_NULLABLE> {
 public:
  /// @note Nodes other than `*ExprNode`s have no values and are expected to
  /// return `nullptr`.
  using RetTy = llvm::Value* VITAMINC_NULLABLE;

  RetTy VisitDeclStmt(const DeclStmtNode&);
  RetTy VisitLoopInit(const LoopInitNode&);
  RetTy VisitVarDecl(const VarDeclNode&);
  RetTy VisitRecordDecl(const RecordDeclNode&);
  RetTy VisitField(const FieldNode&);
  RetTy VisitFuncDecl(const FuncDeclNode&);
  RetTy VisitParam(const ParamNode&);
  RetTy VisitCompoundStmt(const CompoundStmtNode&);
  RetTy VisitTransUnit(const TransUnitNode&);
  RetTy VisitExternDecl(const ExternDeclNode&);
  RetTy VisitIfStmt(const IfStmtNode&);
  RetTy VisitWhileStmt(const WhileStmtNode&);
  RetTy VisitForStmt(const ForStmtNode&);
  RetTy VisitReturnStmt(const ReturnStmtNode&);
  RetTy VisitGotoStmt(const GotoStmtNode&);
  RetTy VisitBreakStmt(const BreakStmtNode&);
  RetTy VisitContinueStmt(const ContinueStmtNode&);
  RetTy VisitSwitchStmt(const SwitchStmtNode&);
  RetTy VisitIdLabeledStmt(const IdLabeledStmtNode&);
  RetTy VisitCaseStmt(const CaseStmtNode&);
  RetTy VisitDefaultStmt(const DefaultStmtNode&);
  RetTy VisitExprStmt(const ExprStmtNode&);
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

  LlvmIrGenerator(std::ostream& output, const std::string& filename);

  /// @brief Print LLVM IR to output.
  void PrintIR() {
    module_.print(output_, nullptr);
  }

 private:
  /// @brief A LLVM ostream wrapper for writing to output.
  llvm::raw_os_ostream output_;
  /// @brief A LLVM object that includes core LLVM infrastructure.
  llvm::LLVMContext context_;
  /// @brief Provides LLVM Builder API for constructing IR. By default, Constant
  /// folding is enabled and we have more flexibility for inserting
  /// instructions.
  llvm::IRBuilder<> builder_;
  /// @brief Stores global variables, function lists, and the constructed IR.
  llvm::Module module_;
  /// @brief Wrapping IR builder to provide handy LLVM types and functions for
  /// IR generation.
  LLVMIRBuilderHelper builder_helper_;

  /// @brief Stores the `AllocaInst` for automatic variables and
  /// `GlobalVariable` for static variables.
  /// @note Because a later definition may create a new `GlobalVariable` with
  /// the complete type and erases the old one, the value handled is stored
  /// instead to have the uses updated automatically.
  std::unordered_map<const DeclNode * VITAMINC_NONNULL,
                     llvm::TrackingVH<llvm::Value>>
      decl_to_val_;
  /// @brief Counter to disambiguate block-scope static variable names in IR.
  std::size_t static_var_counter_ = 0;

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

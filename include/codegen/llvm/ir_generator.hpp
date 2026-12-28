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

class LlvmIrGenerator : public NonModifyingAstVisitor<LlvmIrGenerator> {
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
  void VisitInitListExpr(const InitListExprNode&);
  void VisitNullExpr(const NullExprNode&);
  void VisitIdExpr(const IdExprNode&);
  void VisitIntConstExpr(const IntConstExprNode&);
  void VisitStrLiteralExpr(const StrLiteralExprNode&);
  void VisitArrSubExpr(const ArrSubExprNode&);
  void VisitCondExpr(const CondExprNode&);
  void VisitFuncCallExpr(const FuncCallExprNode&);
  void VisitRecordMemExpr(const RecordMemExprNode&);
  void VisitPostfixArithExpr(const PostfixArithExprNode&);
  void VisitUnaryExpr(const UnaryExprNode&);
  void VisitCastExpr(const CastExprNode&);
  void VisitBinaryExpr(const BinaryExprNode&);
  void VisitSimpleAssignmentExpr(const SimpleAssignmentExprNode&);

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

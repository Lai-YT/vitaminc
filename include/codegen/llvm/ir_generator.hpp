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

class LlvmIrGenerator : public NonModifyingVisitor {
 public:
  void Visit(const DeclStmtNode&) override;
  void Visit(const LoopInitNode&) override;
  void Visit(const VarDeclNode&) override;
  void Visit(const RecordDeclNode&) override;
  void Visit(const FieldNode&) override;
  void Visit(const FuncDeclNode&) override;
  void Visit(const ParamNode&) override;
  void Visit(const CompoundStmtNode&) override;
  void Visit(const TransUnitNode&) override;
  void Visit(const ExternDeclNode&) override;
  void Visit(const IfStmtNode&) override;
  void Visit(const WhileStmtNode&) override;
  void Visit(const ForStmtNode&) override;
  void Visit(const ReturnStmtNode&) override;
  void Visit(const GotoStmtNode&) override;
  void Visit(const BreakStmtNode&) override;
  void Visit(const ContinueStmtNode&) override;
  void Visit(const SwitchStmtNode&) override;
  void Visit(const IdLabeledStmtNode&) override;
  void Visit(const CaseStmtNode&) override;
  void Visit(const DefaultStmtNode&) override;
  void Visit(const ExprStmtNode&) override;
  void Visit(const InitListExprNode&) override;
  void Visit(const NullExprNode&) override;
  void Visit(const IdExprNode&) override;
  void Visit(const IntConstExprNode&) override;
  void Visit(const StrLiteralExprNode&) override;
  void Visit(const ArgExprNode&) override;
  void Visit(const ArrSubExprNode&) override;
  void Visit(const CondExprNode&) override;
  void Visit(const FuncCallExprNode&) override;
  void Visit(const RecordMemExprNode&) override;
  void Visit(const PostfixArithExprNode&) override;
  void Visit(const UnaryExprNode&) override;
  void Visit(const CastExprNode&) override;
  void Visit(const BinaryExprNode&) override;
  void Visit(const SimpleAssignmentExprNode&) override;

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
  std::unordered_map<const DeclNode*, llvm::TrackingVH<llvm::Value>>
      decl_to_val_;
  /// @brief Counter to disambiguate block-scope static variable names in IR.
  std::size_t static_var_counter_ = 0;

  /// @brief Generates and returns the address of an lvalue expression.
  llvm::Value* GenerateLValueAddress_(const ExprNode&);

  /// @brief Generates initializers recursively.
  /// @param addr If is `nullptr`, the initializer is for a global variable.
  /// Otherwise the initializer is for a local variable and stores are emitted
  /// to the corresponding addresses.
  ///
  /// @return The constant initializer for a global variable or `nullptr` for a
  /// local variable.
  llvm::Constant* GenerateInitializers_(const Type& type, ExprNode& init,
                                        llvm::Value* addr);
};

#endif  // VITAMINC_INCLUDE_CODEGEN_LLVM_IR_GENERATOR_HPP_

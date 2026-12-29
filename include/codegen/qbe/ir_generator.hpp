#ifndef VITAMINC_INCLUDE_CODEGEN_QBE_IR_GENERATOR_HPP_
#define VITAMINC_INCLUDE_CODEGEN_QBE_IR_GENERATOR_HPP_

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <optional>
#include <vector>

#include "ast/ast.hpp"
#include "ast/visitor.hpp"
#include "codegen/qbe/sigil.hpp"
#include "support/type.hpp"
#include "support/unique_ptr.hpp"

class QbeCodeGenContext;

class QbeExprCodeGenerator
    : public NonModifyingAstVisitor<QbeExprCodeGenerator,
                                    /*RetTy=*/std::optional<Sigil>> {
 public:
  /// @note Expressions with `void` type have no sigil and return
  /// `std::nullopt`.
  using RetTy = std::optional<Sigil>;

  explicit QbeExprCodeGenerator(QbeCodeGenContext& ctx) : ctx_{ctx} {}

  RetTy VisitAstNode(const AstNode&) {
    assert(false && "QbeExprCodeGenerator only visits ExprNode");
    return std::nullopt;
  }

  RetTy VisitInitListExpr(const InitListExprNode&);
  RetTy VisitNullExpr(const NullExprNode&);
  RetTy VisitIdExpr(const IdExprNode&);
  RetTy VisitIntConstExpr(const IntConstExprNode&);
  RetTy VisitStrLiteralExpr(const StrLiteralExprNode&);
  RetTy VisitArrSubExpr(const ArrSubExprNode&);
  RetTy VisitCondExpr(const CondExprNode&);
  RetTy VisitFuncCallExpr(const FuncCallExprNode&);
  RetTy VisitPostfixArithExpr(const PostfixArithExprNode&);
  RetTy VisitRecordMemExpr(const RecordMemExprNode&);
  RetTy VisitUnaryExpr(const UnaryExprNode&);
  RetTy VisitCastExpr(const CastExprNode&);
  RetTy VisitBinaryExpr(const BinaryExprNode&);
  RetTy VisitSimpleAssignmentExpr(const SimpleAssignmentExprNode&);

 private:
  QbeCodeGenContext& ctx_;

  /// @brief Copy the bytes of `expr`'s type from its address to `dst_addr`.
  void Memcpy_(const Sigil& dst_addr, const ExprNode& expr);
};

// NOLINTBEGIN(cppcoreguidelines-special-member-functions):
// The base class already deletes copy and move operations.
// The destructor is defined out-of-class using `= default` because
// `QbeCodeGenContext` is an incomplete type in this header; it is not a custom
// destructor.
class QbeIrGenerator : public NonModifyingAstVisitor<QbeIrGenerator> {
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

  explicit QbeIrGenerator(std::ostream& output);
  ~QbeIrGenerator();

 private:
  struct CaseBlock {
    std::int64_t value{};
    Sigil label;
  };

  struct SwitchBlock {
    std::vector<CaseBlock> cases{};
    std::optional<Sigil> default_label;
    Sigil exit_label;

    explicit SwitchBlock(Sigil exit_label,
                         std::optional<Sigil> default_label = std::nullopt)
        : default_label{std::move(default_label)},
          exit_label{std::move(exit_label)} {}
  };

  struct JumpTargetContext {
    Sigil continue_target;
    Sigil break_target;
  };

  NonNullUniquePtr<QbeCodeGenContext> ctx_;
  QbeExprCodeGenerator expr_gen_;

  /// @brief Block-scope static variables whose `data` emission is deferred
  /// until the end of the translation unit (outside any function body).
  std::vector<const VarDeclNode * VITAMINC_NONNULL> deferred_static_vars_;

  std::vector<JumpTargetContext> jump_target_ctxs_{};
  std::optional<Sigil> return_target_;
  std::optional<Sigil> return_value_addr_;
  std::vector<SwitchBlock> switch_blocks_{};

  /// @brief Called by the code generation of `FuncDefNode` to allocate memory
  /// for the parameters. The value of the parameters are stored in their
  /// corresponding memory locations.
  void AllocMemForParams_(const std::vector<NonNullUniquePtr<ParamNode>>&);

  /// @brief Called by the code generation of `SwitchStmtNode` to generate the
  /// statement of its cases.
  void GenerateCases_(const SwitchStmtNode&);
  /// @brief Called by the code generation of `SwitchStmtNode` to generate the
  /// condition matching of the cases.
  void GenerateConditions_(const SwitchStmtNode&, const Sigil& first_cond_label,
                           const Sigil& ctrl);

  /// @brief Generates initializers recursively for a automatic-duration
  /// variable.
  /// @param base_addr Base address of the variable.
  /// @param offset Offset of the current subobject from the base address.
  void GenerateAutoInitializers_(const Type& type, ExprNode& init,
                                 const Sigil& base_addr, std::size_t offset);
  /// @brief Generates initializers recursively for a static-duration variable.
  /// @param offset Offset of the next position in the global data, updated
  /// during generation.
  void GenerateStaticInitializers_(const Type& type, ExprNode& init,
                                   std::size_t& offset);

  /// @brief Emits the QBE `data` definition for a static-duration variable.
  void EmitStaticVarData_(const VarDeclNode&);

  /// @brief Emits zero-initialized storage for a static-duration variable.
  /// @param size Size of the storage to zero-initialize.
  /// @param offset Offset of the next position in the static data, updated
  /// during emission.
  void WriteStaticZero_(std::size_t size, std::size_t& offset);
};

#endif  // VITAMINC_INCLUDE_CODEGEN_QBE_IR_GENERATOR_HPP_

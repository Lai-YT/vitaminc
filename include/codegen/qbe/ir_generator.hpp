#ifndef VITAMINC_INCLUDE_CODEGEN_QBE_IR_GENERATOR_HPP_
#define VITAMINC_INCLUDE_CODEGEN_QBE_IR_GENERATOR_HPP_

#include <fmt/core.h>

#include <cstddef>
#include <iosfwd>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "ast/ast.hpp"
#include "ast/visitor.hpp"
#include "codegen/qbe/sigil.hpp"
#include "support/type.hpp"
#include "support/unique_ptr.hpp"

class QbeContext;

// NOLINTBEGIN(cppcoreguidelines-special-member-functions):
// The base class already deletes copy and move operations.
// The destructor is defined out-of-class using `= default` because
// `QbeContext` is an incomplete type in this header; it is not a custom
// destructor.
class QbeIrGenerator
    : public NonModifyingAstVisitor<QbeIrGenerator,
                                    /*RetTy=*/std::optional<Sigil>> {
  // NOLINTEND(cppcoreguidelines-special-member-functions)
 public:
  /// @note Nodes other than `*ExprNode`s have no sigils and are expected to
  /// return `std::nullopt`.
  using RetTy = std::optional<Sigil>;

  RetTy VisitDeclStmt(const DeclStmtNode&);
  RetTy VisitLoopInit(const LoopInitNode&);
  RetTy VisitVarDecl(const VarDeclNode&);
  RetTy VisitRecordDecl(const RecordDeclNode&);
  RetTy VisitField(const FieldNode&);
  RetTy VisitFuncDecl(const FuncDeclNode&);
  RetTy VisitParam(const ParamNode&);
  RetTy VisitCompoundStmt(const CompoundStmtNode&);
  RetTy VisitExternDecl(const ExternDeclNode&);
  RetTy VisitTransUnit(const TransUnitNode&);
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
  RetTy VisitPostfixArithExpr(const PostfixArithExprNode&);
  RetTy VisitRecordMemExpr(const RecordMemExprNode&);
  RetTy VisitUnaryExpr(const UnaryExprNode&);
  RetTy VisitCastExpr(const CastExprNode&);
  RetTy VisitBinaryExpr(const BinaryExprNode&);
  RetTy VisitSimpleAssignmentExpr(const SimpleAssignmentExprNode&);

  QbeIrGenerator(std::ostream& output);
  ~QbeIrGenerator();

 private:
  std::ostream& output_;
  /// @note To allow output to buffers.
  std::ostream* VITAMINC_NONNULL cur_output_ = &output_;
  std::unordered_map<std::size_t, Sigil> agg_types_;
  NonNullUniquePtr<QbeContext> ctx_;
  std::vector<std::string> str_literals_;
  /// @brief Block-scope static variables whose `data` emission is deferred
  /// until the end of the translation unit (outside any function body).
  std::vector<const VarDeclNode * VITAMINC_NONNULL> deferred_static_vars_;
  /// @brief Unique IR names for block-scope static variables
  /// (`Linkage::kNone`).
  std::unordered_map<const VarDeclNode * VITAMINC_NONNULL, std::string>
      static_var_names_;
  std::size_t static_var_counter_ = 0;

  const std::string& GetStaticVarName_(const VarDeclNode& decl) const {
    return (decl.linkage == Linkage::kNone) ? static_var_names_.at(&decl)
                                            : decl.id;
  }

  Sigil RegisterStrLiteral_(std::string val);

  /// @brief Returns the aggregate type corresponding to the given record type,
  /// creating it if it does not exist.
  Sigil GetOrCreateAggregateType_(const RecordType&);

  static constexpr auto kIndentStr = "\t";

  /// @brief Writes a single instruction with newline.
  /// @note The instruction is indented.
  template <typename... T>
  void WriteInstr_(fmt::format_string<T...> format, T&&... args) {
    Write_(kIndentStr);
    Write_(format, std::forward<T>(args)...);
    Write_("\n");
  }

  /// @brief Writes the definition of a label with newline.
  void WriteLabel_(const Sigil& label) {
    Write_("{}\n", label);
  }

  /// @brief Writes the `# ` comment with newline.
  template <typename... T>
  void WriteComment_(fmt::format_string<T...> format, T&&... args) {
    Write_("# ");
    Write_(format, std::forward<T>(args)...);
    Write_("\n");
  }

  /// @brief Writes the formatted string to `output`; can be used to write
  /// multiple instructions and labels at once. The format is fully specified by
  /// the user.
  /// @note This is a convenience function to avoid having to pass `output`
  /// everywhere.
  template <typename... T>
  void Write_(fmt::format_string<T...> format,
              T&&... args) {  // NOLINT(cppcoreguidelines-missing-std-forward):
                              // `make_format_args` takes lvalue references.
    VWrite_(format, fmt::make_format_args(args...));
  }

  /// @note This function is not meant to be used directly.
  void VWrite_(fmt::string_view format, fmt::format_args args);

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

  /// @brief Copy the bytes of `expr`'s type from its address to `dst_addr`.
  void Memcpy_(const Sigil& dst_addr, const ExprNode& expr);
  /// @param len In bytes.
  void Memcpy_(const Sigil& dst_addr, const Sigil& src_addr, std::size_t len) {
    WriteInstr_("blit {}, {}, {}", src_addr, dst_addr, len);
  }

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

  /// @brief Returns the QBE parameter/argument type string for `type`.
  std::string GetParamArgType_(const Type& type);
};

#endif  // VITAMINC_INCLUDE_CODEGEN_QBE_IR_GENERATOR_HPP_

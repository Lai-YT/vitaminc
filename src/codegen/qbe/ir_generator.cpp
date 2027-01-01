#include "codegen/qbe/ir_generator.hpp"

#include <fmt/core.h>
#include <fmt/ostream.h>

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#include "ast/ast.hpp"
#include "ast/visitor.hpp"
#include "codegen/qbe/sigil.hpp"
#include "support/operator.hpp"
#include "support/type.hpp"
#include "support/unique_ptr.hpp"

namespace {

char GetWidthSuffix(std::size_t width) {
  switch (width) {
    case 1:
      return 'b';
    case 2:
      return 'h';
    case 4:
      return 'w';
    case 8:
      return 'l';
    default:
      assert(false);
  }
}

/// @brief Returns the QBE operation suffix corresponding to the type's width.
///
/// @return `b`, `h`, `w`, or `l`.
char GetWidthSuffix(const Type& type) {
  return GetWidthSuffix(type.size());
}

char GetSignSuffix(bool is_signed) {
  if (is_signed) {
    return 's';
  }
  return 'u';
}

/// @brief Returns the QBE signedness suffix for an integer type.
///
/// @return `s` for signed types or `u` for unsigned types.
char GetSignSuffix(const Type& type) {
  assert(type.IsInteger());
  return (GetSignSuffix(type.IsSigned()));
}

std::string GetBinaryOperator(BinaryOperator op, bool is_unsigned = false,
                              bool is_64bit = false) {
  const auto suffix = std::string{GetWidthSuffix(is_64bit ? 8 : 4)};
  switch (op) {
    case BinaryOperator::kAdd:
      return "add";
    case BinaryOperator::kSub:
      return "sub";
    case BinaryOperator::kMul:
      return "mul";
    case BinaryOperator::kDiv:
      return is_unsigned ? "udiv" : "div";
    case BinaryOperator::kMod:
      return is_unsigned ? "urem" : "rem";
    case BinaryOperator::kGt:
      return (is_unsigned ? "cugt" : "csgt") + suffix;
    case BinaryOperator::kGte:
      return (is_unsigned ? "cuge" : "csge") + suffix;
    case BinaryOperator::kLt:
      return (is_unsigned ? "cult" : "cslt") + suffix;
    case BinaryOperator::kLte:
      return (is_unsigned ? "cule" : "csle") + suffix;
    case BinaryOperator::kEq:
      return "ceq" + suffix;
    case BinaryOperator::kNeq:
      return "cne" + suffix;
    case BinaryOperator::kAnd:
      return "and";
    case BinaryOperator::kXor:
      return "xor";
    case BinaryOperator::kOr:
      return "or";
    case BinaryOperator::kShl:
      return "shl";
    // NOTE: Arithmetic shift right (sar) is akin to dividing by a power of two
    // for non-negative numbers. For negatives, it's implementation-defined, so
    // we opt for arithmetic shifting.
    case BinaryOperator::kShr:
      return is_unsigned ? "shr" : "sar";
    default:
      return "Unknown";
  }
}

/// @brief Returns the QBE store instruction for the given type.
///
/// Store instructions are selected according to the type's width.
std::string GetStoreOp(const Type& type) {
  return std::string{"store"} + GetWidthSuffix(type);
}

/// @brief Returns the QBE load instruction for the given type.
///
/// Narrow integer types require sign or zero extension to the QBE word width.
std::string GetLoadOp(const Type& type) {
  if (type.size() == 8) {
    return "loadl";
  }
  if (type.Is<ShortType>()) {
    return "loadsh";
  }
  if (type.Is<UShortType>()) {
    return "loaduh";
  }
  if (type.IsCharacter()) {
    return type.IsSigned() ? "loadsb" : "loadub";
  }
  return "loadw";
}

/// @brief Returns the QBE register type used to represent the given type.
///
/// Arrays, functions, and records are represented using long-sized
/// addresses. Scalar values use the word or long register type according
/// to their width.
std::string GetRegType(const Type& type) {
  return (type.Is<ArrType, FuncType, RecordType>() || type.size() == 8) ? "l"
                                                                        : "w";
}
/// @brief Returns the QBE integer extension suffix for the given type.
///
/// Combines the signedness prefix and width suffix, producing `sb`, `ub`,
/// `sh`, or `uh`.
std::string GetExtSuffix(const Type& type) {
  return std::string{GetSignSuffix(type)} + GetWidthSuffix(type);
}

std::size_t GetAlignment(const Type& type) {
  if (const auto* arr_type = type.As<ArrType>()) {
    return GetAlignment(arr_type->element_type());
  }
  if (type.Is<RecordType>()) {
    // NOTE: packed
    return 1;
  }
  return type.size();
}

/// @note `str` should be null-terminated.
std::string EscapeString(std::string_view str) {
  std::string escaped;
  for (char c : str) {
    switch (c) {
      case '\a':
        escaped += "\\a";
        break;
      case '\b':
        escaped += "\\b";
        break;
      case '\f':
        escaped += "\\f";
        break;
      case '\n':
        escaped += "\\n";
        break;
      case '\r':
        escaped += "\\r";
        break;
      case '\t':
        escaped += "\\t";
        break;
      case '\v':
        escaped += "\\v";
        break;
      case '\\':
        escaped += "\\\\";
        break;
      case '"':
        escaped += "\\\"";
        break;
      case '\0':
        escaped += "\\0";
        break;
      default:
        escaped += c;
        break;
    }
  }
  return escaped;
}

/// @brief Format a constant expression as a QBE typed value.
/// @return Formatted QBE value, e.g. "w 4" (word with value 4).
std::string FormatConstant(const ExprNode& init) {
  const auto val_str =
      init.type->IsUnsigned()
          ? std::to_string(static_cast<std::uint64_t>(*init.int_const_val))
          : std::to_string(static_cast<std::int64_t>(*init.int_const_val));

  return fmt::format("{} {}", GetWidthSuffix(*init.type), val_str);
}

}  // namespace

class QbeCodeGenContext {
 public:
  explicit QbeCodeGenContext(std::ostream& output) : output_{output} {}

  int NextLocalNum() {
    return next_local_num_++;
  }

  int NextLabelNum() {
    return next_label_num_++;
  }

  /// @note A placeholder function scope temporary sigil for the void type that
  /// should never be used.
  Sigil InvalidVoidSigil() {
    return Sigil::CreateFuncScopeTemp(-1);
  }

  Sigil GetSigilOfDecl(const DeclNode& decl) const {
    return decl_to_sigil_.at(&decl);
  }

  void SetSigilOfDecl(const DeclNode& decl, Sigil s) {
    decl_to_sigil_.insert_or_assign(&decl, std::move(s));
  }

  /// @return A function scope temporary sigil with the next local number taken.
  Sigil CreateNextFuncScopeTempSigil() {
    return Sigil::CreateFuncScopeTemp(NextLocalNum());
  }

  const std::string& GetStaticVarName(const VarDeclNode& decl) const {
    return (decl.linkage == Linkage::kNone) ? static_var_names_.at(&decl)
                                            : decl.id;
  }

  void RegisterBlockScopeStaticVar(const VarDeclNode& decl) {
    static_var_names_.emplace(
        &decl, fmt::format("{}.{}", decl.id, static_var_counter_++));
  }

  Sigil RegisterStrLiteral(std::string val) {
    const int id = static_cast<int>(str_literals_.size());
    str_literals_.push_back(std::move(val));
    return Sigil::CreateGlobalPointer("str", id);
  }

  /// @brief Returns the aggregate type corresponding to the given record type,
  /// creating it if it does not exist.
  Sigil GetOrCreateAggregateType(const RecordType& type) {
    // Aggregate types are represented as byte sequences.
    if (!agg_types_.count(type.size())) {
      (void)agg_types_.emplace(
          type.size(),
          Sigil::CreateAggregateType("agg", static_cast<int>(type.size())));
    }
    return agg_types_.at(type.size());
  }

  /// @brief Returns the QBE parameter/argument type string for `type`.
  std::string GetParamArgType(const Type& type) {
    if (const auto* record_type = type.As<RecordType>()) {
      return GetOrCreateAggregateType(*record_type).Repr();
    }
    return GetRegType(type);
  }

  /// @brief Buffers subsequent writes so top-level definitions can be emitted
  /// before function bodies.
  void BeginBodyBuffer() {
    body_buf_.str("");
    body_buf_.clear();
    cur_output_ = &body_buf_;
  }

  void EmitAggTypesAndStrLiterals() {
    cur_output_ = &output_;

    for (const auto& [size, sigil] : agg_types_) {
      Write("type {} = align 1 {{ b {} }}\n", sigil, size);
    }

    for (auto i = std::size_t{0}; i < str_literals_.size(); ++i) {
      Write("data {} = align 1 {{ b \"{}\", }}\n",
            Sigil::CreateGlobalPointer("str", static_cast<int>(i)),
            EscapeString(str_literals_.at(i)));
    }
  }

  void FlushBodyBuffer() {
    output_ << body_buf_.str();
  }

  /// @brief Writes the definition of a label with newline.
  void WriteLabel(const Sigil& label) {
    Write("{}\n", label);
  }

  /// @param len In bytes.
  void Memcpy(const Sigil& dst_addr, const Sigil& src_addr, std::size_t len) {
    WriteInstr("blit {}, {}, {}", src_addr, dst_addr, len);
  }

  template <typename... T>
  void WriteInstr(fmt::format_string<T...> format, T&&... args) {
    Write("\t");
    Write(format, std::forward<T>(args)...);
    Write("\n");
  }

  /// @brief Writes the `# ` comment with newline.
  template <typename... T>
  void WriteComment(fmt::format_string<T...> format, T&&... args) {
    Write("# ");
    Write(format, std::forward<T>(args)...);
    Write("\n");
  }

  /// @brief Writes the formatted string to `output`; can be used to write
  /// multiple instructions and labels at once. The format is fully specified by
  /// the user.
  /// @note This is a convenience function to avoid having to pass `output`
  /// everywhere.
  template <typename... T>
  void Write(fmt::format_string<T...> format,
             T&&... args) {  // NOLINT(cppcoreguidelines-missing-std-forward):
                             // `make_format_args` takes lvalue references.
    VWrite_(format, fmt::make_format_args(args...));
  }

 private:
  void VWrite_(fmt::string_view format, fmt::format_args args) {
    fmt::vprint(*cur_output_, format, args);
  }

  // NOLINTNEXTLINE(cppcoreguidelines-avoid-const-or-ref-data-members)
  std::ostream& output_;
  /// @note To allow output to buffers.
  std::ostream* VITAMINC_NONNULL cur_output_ = &output_;
  std::ostringstream body_buf_;
  std::unordered_map<std::size_t, Sigil> agg_types_;
  std::vector<std::string> str_literals_;
  /// @brief Unique IR names for block-scope static variables
  /// (`Linkage::kNone`).
  std::unordered_map<const VarDeclNode * VITAMINC_NONNULL, std::string>
      static_var_names_;
  std::size_t static_var_counter_ = 0;

  /// @brief Temporary index under a scope.
  int next_local_num_ = 1;
  int next_label_num_ = 1;
  std::map<const DeclNode*, Sigil> decl_to_sigil_{};
};

QbeIrGenerator::QbeIrGenerator(std::ostream& output)
    : ctx_{MakeNonNullUniquePtr<QbeCodeGenContext>(output)}, expr_gen_{*ctx_} {}

QbeIrGenerator::~QbeIrGenerator() = default;

void QbeIrGenerator::VisitDeclStmt(const DeclStmtNode& decl_stmt) {
  for (const auto& decl : decl_stmt.decls) {
    Visit(*decl);
  }
}

namespace {
void WriteStaticZero(QbeCodeGenContext& ctx, std::size_t size,
                     std::size_t& offset) {
  if (size == 0) {
    return;
  }

  ctx.Write("z {}", size);
  ctx.Write(", ");
  offset += size;
}
}  // namespace

class QbeStaticInitializerGenerator
    : public NonModifyingAstVisitor<QbeStaticInitializerGenerator, void,
                                    const Type&, std::size_t&> {
 public:
  explicit QbeStaticInitializerGenerator(QbeCodeGenContext& ctx) : ctx_{ctx} {}

  void VisitAstNode(const AstNode&, const Type&, std::size_t&) {
    assert(false && "QbeStaticInitializerGenerator only visits ExprNode");
  }

  void VisitInitListExpr(const InitListExprNode& init_list, const Type& type,
                         std::size_t& offset) {
    const auto& inits = init_list.inits;
    assert(!inits.empty() && "unexpected empty initializer list");

    if (const auto* arr_type = type.As<ConstBoundArrType>()) {
      if (arr_type->element_type().IsCharacter() && inits.size() == 1 &&
          inits.front()->kind == AstNode::NodeKind::kStrLiteralExpr) {
        Visit(*inits.front(), type, offset);
        return;
      }

      const auto elem_size = arr_type->element_type().size();

      for (auto i = std::size_t{0}; i < arr_type->len(); ++i) {
        if (i < inits.size()) {
          Visit(*inits.at(i), arr_type->element_type(), offset);
        } else {
          WriteStaticZero(ctx_, elem_size, offset);
        }
      }

      return;
    }

    if (const auto* record_type = type.As<RecordType>()) {
      const auto& fields = record_type->fields();
      assert(!fields.empty());

      if (record_type->Is<UnionType>()) {
        // A union initializes only its first member.
        const auto& field_type = fields.front()->type;
        Visit(*inits.front(), *field_type, offset);

        // Fill the remaining union storage.
        assert(record_type->size() >= field_type->size());
        WriteStaticZero(ctx_, record_type->size() - field_type->size(), offset);
        return;
      }

      // Struct initialization.
      for (auto i = std::size_t{0}; i < record_type->SlotCount(); ++i) {
        const auto& field = fields.at(i);
        if (i < inits.size()) {
          Visit(*inits.at(i), *field->type, offset);
        } else {
          WriteStaticZero(ctx_, field->type->size(), offset);
        }
      }

      return;
    }

    // Support brace-enclosed scalar initialization, e.g. int x = {1}.
    assert(inits.size() == 1);
    Visit(*inits.front(), type, offset);
  }

  void VisitCastExpr(const CastExprNode& cast_expr, const Type& type,
                     std::size_t& offset) {
    if (cast_expr.expr->type->Is<ArrType, FuncType>()) {
      Visit(*cast_expr.expr, type, offset);
      return;
    }
    VisitExpr(cast_expr, type, offset);
  }

  void VisitStrLiteralExpr(const StrLiteralExprNode& str_lit, const Type& type,
                           std::size_t& offset) {
    if (const auto* arr_type = type.As<ConstBoundArrType>()) {
      std::string bytes = str_lit.val;
      bytes.push_back('\0');
      const auto write_len = std::min(arr_type->len(), bytes.size());
      ctx_.Write("b \"{}\", ",
                 EscapeString(std::string_view{bytes}.substr(0, write_len)));
      offset += write_len;
      if (arr_type->len() > write_len) {
        WriteStaticZero(ctx_, arr_type->len() - write_len, offset);
      }
      return;
    }

    const auto ptr = ctx_.RegisterStrLiteral(str_lit.val + '\0');
    ctx_.Write("l {}, ", ptr);
    offset += type.size();
  }

  void VisitExpr(const ExprNode& init, const Type& type, std::size_t& offset) {
    // Scalar initialization.
    ctx_.Write("{}", FormatConstant(init));
    ctx_.Write(", ");
    offset += type.size();
  }

 private:
  QbeCodeGenContext& ctx_;
};

class QbeAutoInitializerGenerator
    : public NonModifyingAstVisitor<QbeAutoInitializerGenerator, void,
                                    const Type&, const Sigil&, std::size_t> {
 public:
  QbeAutoInitializerGenerator(QbeCodeGenContext& ctx,
                              QbeExprCodeGenerator& expr_gen)
      : ctx_{ctx}, expr_gen_{expr_gen} {}

  void VisitAstNode(const AstNode&, const Type&, const Sigil&, std::size_t) {
    assert(false && "QbeAutoInitializerGenerator only visits ExprNode");
  }

  void VisitInitListExpr(const InitListExprNode& init_list, const Type& type,
                         const Sigil& base_addr, std::size_t offset) {
    const auto& inits = init_list.inits;
    assert(!inits.empty() && "unexpected empty initializer list");

    if (const auto* arr_type = type.As<ConstBoundArrType>()) {
      if (arr_type->element_type().IsCharacter() && inits.size() == 1 &&
          inits.front()->kind == AstNode::NodeKind::kStrLiteralExpr) {
        Visit(*inits.front(), type, base_addr, offset);
        return;
      }

      for (auto i = std::size_t{0}; i < arr_type->len(); ++i) {
        const auto elem_offset = offset + i * arr_type->element_type().size();

        if (i < inits.size()) {
          Visit(*inits.at(i), arr_type->element_type(), base_addr, elem_offset);
        } else {
          // Zero-initialize omitted elements.
          const auto elem_addr = GetAddr_(base_addr, elem_offset);
          ctx_.WriteInstr("{} 0, {}", GetStoreOp(arr_type->element_type()),
                          elem_addr);
        }
      }

      return;
    }

    if (const auto* record_type = type.As<RecordType>()) {
      const auto& fields = record_type->fields();
      assert(!fields.empty());

      if (record_type->Is<UnionType>()) {
        // A union initializes only its first member.
        Visit(*inits.front(), *fields.front()->type, base_addr,
              offset + record_type->OffsetOf(0));
        return;
      }

      // Struct initialization.
      for (auto i = std::size_t{0}; i < record_type->SlotCount(); ++i) {
        const auto& field = fields.at(i);
        const auto field_offset = offset + record_type->OffsetOf(i);

        if (i < inits.size()) {
          Visit(*inits.at(i), *field->type, base_addr, field_offset);
        } else {
          // Zero-initialize omitted fields.
          const auto field_addr = GetAddr_(base_addr, field_offset);
          ctx_.WriteInstr("{} 0, {}", GetStoreOp(*field->type), field_addr);
        }
      }

      return;
    }

    // Support brace-enclosed scalar initialization.
    assert(inits.size() == 1);
    Visit(*inits.front(), type, base_addr, offset);
  }

  void VisitStrLiteralExpr(const StrLiteralExprNode& str_lit, const Type& type,
                           const Sigil& base_addr, std::size_t offset) {
    if (const auto* arr_type = type.As<ConstBoundArrType>()) {
      const auto dest_addr = GetAddr_(base_addr, offset);
      const auto copy_len = std::min(arr_type->len(), str_lit.val.size() + 1);
      const auto str_ptr = ctx_.RegisterStrLiteral(str_lit.val + '\0');
      ctx_.Memcpy(dest_addr, str_ptr, copy_len);
      for (auto i = copy_len; i < arr_type->len(); ++i) {
        const auto elem_addr = GetAddr_(base_addr, offset + i);
        ctx_.WriteInstr("storeb 0, {}", elem_addr);
      }
      return;
    }
    VisitExpr(str_lit, type, base_addr, offset);
  }

  void VisitExpr(const ExprNode& init, const Type& type, const Sigil& base_addr,
                 std::size_t offset) {
    const auto dest_addr = GetAddr_(base_addr, offset);

    // Initialization by copying another record.
    if (type.Is<RecordType>()) {
      // C structs are trivially copyable through memcpy.
      ctx_.Memcpy(dest_addr, expr_gen_.Visit(init).value(), init.type->size());
    } else {
      // Scalar initialization.
      ctx_.WriteInstr("{} {}, {}", GetStoreOp(type),
                      expr_gen_.Visit(init).value(), dest_addr);
    }
  }

 private:
  Sigil GetAddr_(const Sigil& base_addr, std::size_t offset) {
    if (offset == 0) {
      return base_addr;
    }

    const auto addr = ctx_.CreateNextFuncScopeTempSigil();
    ctx_.WriteInstr("{} =l add {}, {}", addr, base_addr, offset);
    return addr;
  }

  QbeCodeGenContext& ctx_;
  QbeExprCodeGenerator& expr_gen_;
};

void QbeIrGenerator::EmitStaticVarData_(const VarDeclNode& decl) {
  if (decl.linkage == Linkage::kExternal) {
    ctx_->Write("export ");
  }
  ctx_->Write("data {} = align {} {{ ",
              Sigil::CreateGlobalPointer(ctx_->GetStaticVarName(decl)),
              GetAlignment(*decl.type));

  const auto type_size = decl.type->size();
  if (decl.init) {
    std::size_t offset = 0;
    QbeStaticInitializerGenerator{*ctx_}.Visit(*decl.init, *decl.type, offset);
    assert(offset <= type_size);
    WriteStaticZero(*ctx_, type_size - offset, offset);
  } else {
    ctx_->Write("z {}", type_size);
  }

  ctx_->Write(" }}\n");
}

void QbeIrGenerator::VisitVarDecl(const VarDeclNode& decl) {
  if (decl.storage_duration == StorageDuration::kStatic) {
    if (!decl.IsDefinition()) {
      return;
    }
    if (decl.linkage == Linkage::kNone) {
      // Block-scope static variables cannot be emitted inside a function body.
      ctx_->RegisterBlockScopeStaticVar(decl);
      deferred_static_vars_.push_back(&decl);
    } else {
      EmitStaticVarData_(decl);
    }
    return;
  }

  auto base_addr = ctx_->CreateNextFuncScopeTempSigil();
  ctx_->WriteInstr("{} =l alloc{} {}", base_addr, GetAlignment(*decl.type),
                   decl.type->size());

  // 6.7.9 Initialization
  // 10. If an object that has automatic storage duration is not initialized
  // explicitly, its value is indeterminate.
  if (decl.init) {
    QbeAutoInitializerGenerator{*ctx_, expr_gen_}.Visit(*decl.init, *decl.type,
                                                        base_addr, 0);
  }

  ctx_->SetSigilOfDecl(decl, std::move(base_addr));
}

void QbeIrGenerator::VisitRecordDecl(const RecordDeclNode& record_decl) {
  /* Do nothing because this node only declares a type. */
}

void QbeIrGenerator::VisitField(const FieldNode& field) {
  /* Do nothing because this node only declares a member type in a record. */
}

void QbeIrGenerator::VisitFuncDecl(const FuncDeclNode& func_decl) {
  if (!func_decl.IsDefinition()) {
    // Function declaration is not required in QBE IR.
    return;
  }

  int label_num = ctx_->NextLabelNum();
  // Parameter allocations go after the start label and before the body.
  auto start_label = Sigil::CreateBlockLabel("start", label_num);
  auto body_label = Sigil::CreateBlockLabel("body", label_num);
  // NOTE: A `ret` instuction is required to always be followed by `}`.
  // The `return` statement cannot emit a `ret` directly but instead, jump to
  // this label.
  auto ret_label = Sigil::CreateBlockLabel("ret", label_num);

  const auto& ret_type = func_decl.type->As<FuncType>()->return_type();
  if (func_decl.linkage == Linkage::kExternal) {
    ctx_->Write("export\n");
  }
  if (ret_type.Is<VoidType>()) {
    ctx_->Write("function ${}(", func_decl.id);
  } else {
    ctx_->Write("function {} ${}(", GetRegType(ret_type), func_decl.id);
  }
  for (const auto& param : func_decl.parameters) {
    Visit(*param);
    if (param != func_decl.parameters.back()) {
      ctx_->Write(", ");
    }
  }
  if (func_decl.type->As<FuncType>()->IsVariadic()) {
    ctx_->Write(", ...");
  }
  ctx_->Write(") {{\n");
  ctx_->WriteLabel(start_label);
  if (ret_type.Is<VoidType>()) {
    return_target_ = ret_label;
    return_value_addr_ = ctx_->InvalidVoidSigil();
    AllocMemForParams_(func_decl.parameters);
    ctx_->WriteLabel(body_label);
    Visit(*func_decl.body);
    ctx_->WriteLabel(ret_label);
    ctx_->WriteInstr("ret");
  } else {
    // Allocate a return-value slot for return statement(s) to place value in.
    const auto ret_val_addr = ctx_->CreateNextFuncScopeTempSigil();
    // XXX: What about record types?
    const int alloc_size = ret_type.Is<PtrType>() ? 8 : 4;
    ctx_->WriteInstr("{} =l alloc{} {}", ret_val_addr, alloc_size, alloc_size);
    return_target_ = ret_label;
    return_value_addr_ = ret_val_addr;
    AllocMemForParams_(func_decl.parameters);
    ctx_->WriteLabel(body_label);
    Visit(*func_decl.body);
    ctx_->WriteLabel(ret_label);
    const auto ret = ctx_->CreateNextFuncScopeTempSigil();
    ctx_->WriteInstr("{} ={} {} {}", ret, GetRegType(ret_type),
                     GetLoadOp(ret_type), ret_val_addr);
    ctx_->WriteInstr("ret {}", ret);
  }
  ctx_->Write("}}\n");
}

void QbeIrGenerator::VisitParam(const ParamNode& parameter) {
  auto id = ctx_->CreateNextFuncScopeTempSigil();
  ctx_->Write("{} {}", ctx_->GetParamArgType(*parameter.type), id);
  ctx_->SetSigilOfDecl(parameter, std::move(id));
}

void QbeIrGenerator::AllocMemForParams_(
    const std::vector<NonNullUniquePtr<ParamNode>>& parameters) {
  for (const auto& param : parameters) {
    const auto id = ctx_->GetSigilOfDecl(*param);
    auto reg = ctx_->CreateNextFuncScopeTempSigil();
    ctx_->WriteInstr("{} =l alloc{} {}", reg, GetAlignment(*param->type),
                     param->type->size());

    // NOTE: Struct/union parameters are passed by the address on the caller's
    // stack. The callee is expected to copy them to its own stack.
    if (param->type->Is<RecordType>()) {
      ctx_->Memcpy(reg, id, param->type->size());
    } else {
      ctx_->WriteInstr("{} {}, {}", GetStoreOp(*param->type), id, reg);
    }
    // Update to store the new number.
    ctx_->SetSigilOfDecl(*param, std::move(reg));
  }
}

void QbeIrGenerator::VisitLoopInit(const LoopInitNode& loop_init) {
  std::visit([this](auto&& clause) { Visit(*clause); }, loop_init.clause);
}

void QbeIrGenerator::VisitCompoundStmt(const CompoundStmtNode& compound_stmt) {
  // Note: CompoundStmtNode cannot output the correct label to its own block
  // because it doesn't know whether it is a if statement body or a function.
  // Thus, by moving label creation to an upper level, each block can have its
  // correct starting label.
  for (const auto& stmt : compound_stmt.stmts) {
    Visit(*stmt);
  }
}

void QbeIrGenerator::VisitExternDecl(const ExternDeclNode& extern_decl) {
  std::visit([this](auto&& extern_decl) { Visit(*extern_decl); },
             extern_decl.decl);
}

void QbeIrGenerator::VisitTransUnit(const TransUnitNode& trans_unit) {
  // Buffer the translation unit body so aggregate `type` definitions can be
  // emitted at the top of the QBE IR file before any function references them.
  ctx_->BeginBodyBuffer();

  for (const auto& extern_decl : trans_unit.extern_decls) {
    Visit(*extern_decl);
  }

  ctx_->EmitAggTypesAndStrLiterals();

  for (const auto* var_decl : deferred_static_vars_) {
    EmitStaticVarData_(*var_decl);
  }

  ctx_->FlushBodyBuffer();
}

void QbeIrGenerator::VisitIfStmt(const IfStmtNode& if_stmt) {
  auto predicate = expr_gen_.Visit(*if_stmt.predicate).value();
  int label_num = ctx_->NextLabelNum();
  auto then_label = Sigil::CreateBlockLabel("if_then", label_num);
  auto else_label = Sigil::CreateBlockLabel("if_else", label_num);
  auto end_label = Sigil::CreateBlockLabel("if_end", label_num);

  // Jumps to "then" if the predicate is true (non-zero), else jumps to "else".
  // If no "else" exists, falls through to "end".
  // If "else" exists, a second jump is needed after executing "then" to skip
  // it, as the generated code for "else" follows immediately after "then".
  ctx_->WriteComment("if");
  ctx_->Write("\tjnz {}, {}, ", predicate, then_label);
  if (if_stmt.or_else) {
    ctx_->Write("{}\n", else_label);
  } else {
    ctx_->Write("{}\n", end_label);
  }

  ctx_->WriteLabel(then_label);
  Visit(*if_stmt.then);
  if (if_stmt.or_else) {
    // Skip the "else" part after executing "then".
    ctx_->WriteInstr("jmp {}\n", end_label);
    ctx_->WriteLabel(else_label);
    Visit(*if_stmt.or_else);
  }
  ctx_->WriteLabel(end_label);
}

void QbeIrGenerator::VisitWhileStmt(const WhileStmtNode& while_stmt) {
  int label_num = ctx_->NextLabelNum();
  const auto label_prefix =
      std::string{while_stmt.is_do_while ? "do_" : "while_"};
  auto body_label = Sigil::CreateBlockLabel(label_prefix + "body", label_num);
  auto pred_label = Sigil::CreateBlockLabel(label_prefix + "pred", label_num);
  auto end_label = Sigil::CreateBlockLabel(label_prefix + "end", label_num);

  // A while statement's predicate is evaluated "before" the body statement,
  // whereas a do-while statement's predicate is evaluated "after" the body
  // statement. In the generated code for a while statement, there is an
  // unconditional jump at the end of the body to jump back to the predicate.
  // For a do-while statement, it only needs one conditional jump.
  if (!while_stmt.is_do_while) {
    ctx_->WriteLabel(pred_label);
    auto predicate = expr_gen_.Visit(*while_stmt.predicate).value();
    ctx_->WriteInstr("jnz {}, {}, {}", predicate, body_label, end_label);
  }
  ctx_->WriteLabel(body_label);
  jump_target_ctxs_.push_back({pred_label, end_label});
  Visit(*while_stmt.loop_body);
  jump_target_ctxs_.pop_back();
  if (!while_stmt.is_do_while) {
    ctx_->WriteInstr("jmp {}", pred_label);
  } else {
    ctx_->WriteLabel(pred_label);
    auto predicate = expr_gen_.Visit(*while_stmt.predicate).value();
    ctx_->WriteInstr("jnz {}, {}, {}", predicate, body_label, end_label);
  }
  ctx_->WriteLabel(end_label);
}

void QbeIrGenerator::VisitForStmt(const ForStmtNode& for_stmt) {
  int label_num = ctx_->NextLabelNum();

  // A for loop consists of three clauses: loop initialization, predicate, and a
  // step: for (init; pred; step) { body; }

  auto pred_label = Sigil::CreateBlockLabel("for_pred", label_num);
  auto body_label = Sigil::CreateBlockLabel("for_body", label_num);
  auto step_label = Sigil::CreateBlockLabel("for_step", label_num);
  auto end_label = Sigil::CreateBlockLabel("for_end", label_num);

  // A for statement's loop initialization is the first clause to execute,
  // whereas a for statement's predicate specifies evaluation made before each
  // iteration. A step is an operation that is performed after each iteration.
  // Skip predicate generation if it is a null expression.
  ctx_->WriteComment("loop init");
  Visit(*for_stmt.loop_init);
  ctx_->WriteLabel(pred_label);
  auto predicate = expr_gen_.Visit(*for_stmt.predicate);
  if (!dynamic_cast<NullExprNode*>((for_stmt.predicate).get())) {
    ctx_->WriteInstr("jnz {}, {}, {}", predicate.value(), body_label,
                     end_label);
  }
  ctx_->WriteLabel(body_label);
  jump_target_ctxs_.push_back({step_label, end_label});
  Visit(*for_stmt.loop_body);
  jump_target_ctxs_.pop_back();
  ctx_->WriteLabel(step_label);
  expr_gen_.Visit(*for_stmt.step);
  ctx_->WriteInstr("jmp {}", pred_label);
  ctx_->WriteLabel(end_label);
}

void QbeIrGenerator::VisitReturnStmt(const ReturnStmtNode& ret_stmt) {
  if (ret_stmt.expr) {
    auto ret = expr_gen_.Visit(*ret_stmt.expr).value();
    ctx_->WriteInstr("{} {}, {}", GetStoreOp(*ret_stmt.expr->type), ret,
                     (*return_value_addr_));
  }
  ctx_->WriteInstr("jmp {}", (*return_target_));
  ctx_->WriteLabel(
      Sigil::CreateBlockLabel("after_return", ctx_->NextLabelNum()));
}

void QbeIrGenerator::VisitGotoStmt(const GotoStmtNode& goto_stmt) {
  ctx_->WriteInstr("jmp {}", Sigil::CreateBlockLabel(goto_stmt.label));
}

void QbeIrGenerator::VisitBreakStmt(const BreakStmtNode& break_stmt) {
  ctx_->WriteInstr("jmp {}", jump_target_ctxs_.back().break_target);
}

void QbeIrGenerator::VisitContinueStmt(const ContinueStmtNode& continue_stmt) {
  ctx_->WriteInstr("jmp {}", jump_target_ctxs_.back().continue_target);
}

namespace {

/// @brief The label of the next condition depends on whether we've already
/// handled the last one and whether there is a default label.
Sigil GetNextCondLabel(QbeCodeGenContext& ctx, bool is_last_cond,
                       const std::optional<Sigil>& default_label,
                       const Sigil& exit_label) {
  if (is_last_cond && default_label) {
    return *default_label;
  }
  if (is_last_cond) {
    return exit_label;
  }
  return Sigil::CreateBlockLabel("switch_cond", ctx.NextLabelNum());
}

}  // namespace

void QbeIrGenerator::VisitSwitchStmt(const SwitchStmtNode& switch_stmt) {
  // The structure of a switch statement, including the labeled statements
  // inside, is represented in the following pseudo IR:
  //
  // %1 = ... ctrl ...
  //  jmp @cond.1
  // # { The enclosing curly brace of the switch statement.
  //  ... unreachable code ...
  // @case.2:
  //  ... body ...
  //  jmp @exit  # break
  // @case.3:
  //  ... body ...
  // @default.4:
  //  ... body ...
  // @case.5:
  //  ... body ...
  //  jmp @exit  # break
  // # } The enclosing curly brace of the switch statement.
  // # The jmp is intentionally placed, so that the conditions are never touch
  // # twice.
  // # A label to avoid invalid consecutive jumps.
  // @switch_bottom.6
  //  jmp @exit
  // @cond.1:
  //  %2 =w ... case expr ...
  //  %3 =w ceqw %1, %2
  //  jnz %3, @case.2, @cond.7
  // @cond.7:
  //  %4 =w ... case expr ...
  //  %5 =w ceqw %1, %4
  //  jnz %5, @case.3, @cond.8
  // @cond.8:
  //  %8 =w ... case expr ...
  //  %9 =w ceqw %1, %8
  // # If no case matches, jump to the default case.
  // # If no default case exists, jump to the exit label instead.
  //  jnz %9, @case.5, @default.4
  // @exit:
  // ... statements after the switch statement ...
  //
  // The first part contains the case labels and the default label, while the
  // second part contains the conditions matching the control expression
  // with the case expressions.
  // The switch statement first jumps to the second part, which then jumps back
  // to the first part. This ensures that each part is executed only once.
  // NOTE:
  // (1) Case labels are generated first to collect information needed for
  //     the conditions.
  // (2) Evaluation of case expressions is done in the condition part.

  ctx_->WriteComment("switch");
  const auto ctrl = expr_gen_.Visit(*switch_stmt.ctrl).value();
  auto cond_label =
      Sigil::CreateBlockLabel("switch_cond", ctx_->NextLabelNum());
  ctx_->WriteInstr("jmp {}", cond_label);

  switch_blocks_.emplace_back(
      Sigil::CreateBlockLabel("switch_exit", ctx_->NextLabelNum()));
  GenerateCases_(switch_stmt);
  GenerateConditions_(switch_stmt, cond_label, ctrl);

  ctx_->WriteLabel(switch_blocks_.back().exit_label);
  switch_blocks_.pop_back();
}

void QbeIrGenerator::GenerateCases_(const SwitchStmtNode& switch_stmt) {
  jump_target_ctxs_.push_back({
      // FIXME: The break statement only jumps to the exit label; there's no
      // appropriate entry label to set here.
      switch_blocks_.back().exit_label,
      switch_blocks_.back().exit_label,
  });
  Visit(*switch_stmt.stmt);
  jump_target_ctxs_.pop_back();
  ctx_->WriteLabel(
      Sigil::CreateBlockLabel("switch_bottom", ctx_->NextLabelNum()));
  ctx_->WriteInstr("jmp {}", switch_blocks_.back().exit_label);
}

void QbeIrGenerator::GenerateConditions_(const SwitchStmtNode& switch_stmt,
                                         const Sigil& first_cond_label,
                                         const Sigil& ctrl) {
  auto cond_label = first_cond_label;
  for (auto i = std::size_t{0}, e = switch_blocks_.back().cases.size(); i < e;
       ++i) {
    ctx_->WriteLabel(cond_label);
    const auto& case_block = switch_blocks_.back().cases.at(i);
    const auto expr = Sigil::CreateIntegerConstant(
        case_block.value, switch_stmt.ctrl->type->IsUnsigned());
    const auto match = ctx_->CreateNextFuncScopeTempSigil();
    ctx_->WriteInstr("{} =w {} {}, {}", match,
                     GetBinaryOperator(BinaryOperator::kEq, false,
                                       switch_stmt.ctrl->type->size() == 8),
                     ctrl, expr);
    const auto is_last_cond = i == e - 1;
    cond_label = GetNextCondLabel(*ctx_, is_last_cond,
                                  switch_blocks_.back().default_label,
                                  switch_blocks_.back().exit_label);
    ctx_->WriteInstr("jnz {}, {}, {}", match, case_block.label, cond_label);
  }
}

void QbeIrGenerator::VisitIdLabeledStmt(
    const IdLabeledStmtNode& id_labeled_stmt) {
  ctx_->WriteLabel(Sigil::CreateBlockLabel(id_labeled_stmt.label));
  Visit(*id_labeled_stmt.stmt);
}

void QbeIrGenerator::VisitCaseStmt(const CaseStmtNode& case_stmt) {
  // The evaluation of the case expression is done in the condition part.
  auto case_label =
      Sigil::CreateBlockLabel("switch_case", ctx_->NextLabelNum());
  ctx_->WriteLabel(case_label);
  switch_blocks_.back().cases.push_back(
      CaseBlock{case_stmt.expr->int_const_val.value(), case_label});
  Visit(*case_stmt.stmt);
}

void QbeIrGenerator::VisitDefaultStmt(const DefaultStmtNode& default_stmt) {
  auto default_label =
      Sigil::CreateBlockLabel("switch_default", ctx_->NextLabelNum());
  ctx_->WriteLabel(default_label);
  switch_blocks_.back().default_label = default_label;
  Visit(*default_stmt.stmt);
}

void QbeIrGenerator::VisitExprStmt(const ExprStmtNode& expr_stmt) {
  expr_gen_.Visit(*expr_stmt.expr);
}

std::optional<Sigil> QbeExprCodeGenerator::VisitInitListExpr(
    const InitListExprNode& init_expr) {
  // The initializer list itself has no value. Only its individual initializers
  // are relevant, so they should be visited directly.
  assert(false);
}

std::optional<Sigil> QbeExprCodeGenerator::VisitNullExpr(
    const NullExprNode& null_expr) {
  /* do nothing */
  return std::nullopt;
}

std::optional<Sigil> QbeExprCodeGenerator::VisitIdExpr(
    const IdExprNode& id_expr) {
  // The id expression acts as a constant expression.
  if (id_expr.const_expr) {
    return Visit(*id_expr.const_expr);
  }

  if (id_expr.type->Is<FuncType>()) {
    return Sigil::CreateGlobalPointer(id_expr.id);
  }

  if (id_expr.IsLvalue() || id_expr.type->Is<ArrType, RecordType>()) {
    if (id_expr.decl_ref->storage_duration == StorageDuration::kStatic) {
      return Sigil::CreateGlobalPointer(
          ctx_.GetStaticVarName(*id_expr.decl_ref));
    }
    return ctx_.GetSigilOfDecl(*id_expr.decl_ref);
  }

  if (id_expr.decl_ref->storage_duration == StorageDuration::kStatic) {
    auto reg = ctx_.CreateNextFuncScopeTempSigil();
    ctx_.WriteInstr(
        "{} ={} {} {}", reg, GetRegType(*id_expr.type),
        GetLoadOp(*id_expr.type),
        Sigil::CreateGlobalPointer(ctx_.GetStaticVarName(*id_expr.decl_ref)));
    return reg;
  } else {
    const auto addr = ctx_.GetSigilOfDecl(*id_expr.decl_ref);
    auto reg = ctx_.CreateNextFuncScopeTempSigil();
    ctx_.WriteInstr("{} ={} {} {}", reg, GetRegType(*id_expr.type),
                    GetLoadOp(*id_expr.type), addr);
    return reg;
  }
}

std::optional<Sigil> QbeExprCodeGenerator::VisitIntConstExpr(
    const IntConstExprNode& int_expr) {
  return Sigil::CreateIntegerConstant(int_expr.val,
                                      int_expr.type->IsUnsigned());
}

std::optional<Sigil> QbeExprCodeGenerator::VisitStrLiteralExpr(
    const StrLiteralExprNode& str_expr) {
  return ctx_.RegisterStrLiteral(str_expr.val + '\0');
}

std::optional<Sigil> QbeExprCodeGenerator::VisitArrSubExpr(
    const ArrSubExprNode& arr_sub_expr) {
  const auto base_addr = Visit(*arr_sub_expr.arr).value();
  const auto index = Visit(*arr_sub_expr.index).value();

  // Arrays would have decayed to pointers.
  const auto* ptr_type = arr_sub_expr.arr->type->As<PtrType>();
  assert(ptr_type);

  const auto ext_index = ctx_.CreateNextFuncScopeTempSigil();
  ctx_.WriteInstr("{} =l extsw {}", ext_index, index);

  const auto offset = ctx_.CreateNextFuncScopeTempSigil();
  ctx_.WriteInstr("{} =l mul {}, {}", offset, ext_index,
                  ptr_type->base_type().size());

  auto res_addr = ctx_.CreateNextFuncScopeTempSigil();
  ctx_.WriteInstr("{} =l add {}, {}", res_addr, base_addr, offset);

  if (arr_sub_expr.IsLvalue() ||
      arr_sub_expr.type->Is<ArrType, FuncType, RecordType>()) {
    return res_addr;
  }

  // load value from res_addr
  auto res = ctx_.CreateNextFuncScopeTempSigil();
  ctx_.WriteInstr("{} ={} {} {}", res, GetRegType(*arr_sub_expr.type),
                  GetLoadOp(*arr_sub_expr.type), res_addr);
  return res;
}

std::optional<Sigil> QbeExprCodeGenerator::VisitCondExpr(
    const CondExprNode& cond_expr) {
  const auto predicate = Visit(*cond_expr.predicate).value();
  // The second operand is evaluated only if the first compares unequal to
  // 0; the third operand is evaluated only if the first compares equal to
  // 0; the result is the value of the second or third operand (whichever is
  // evaluated).
  const int label_num = ctx_.NextLabelNum();
  auto then_label = Sigil::CreateBlockLabel("cond_then", label_num);
  auto else_label = Sigil::CreateBlockLabel("cond_else", label_num);
  auto end_label = Sigil::CreateBlockLabel("cond_end", label_num);
  const auto predicate_res = ctx_.CreateNextFuncScopeTempSigil();
  ctx_.WriteInstr("{} =w {} {}, 0", predicate_res,
                  GetBinaryOperator(BinaryOperator::kNeq, false,
                                    cond_expr.predicate->type->size() == 8),
                  predicate);
  ctx_.WriteInstr("jnz {}, {}, {}", predicate_res, then_label, else_label);
  const bool is_void = cond_expr.type->Is<VoidType>();
  auto res =
      is_void ? ctx_.InvalidVoidSigil() : ctx_.CreateNextFuncScopeTempSigil();
  ctx_.WriteLabel(then_label);
  const auto then = Visit(*cond_expr.then);
  if (!is_void) {
    ctx_.WriteInstr("{} ={} copy {}", res, GetRegType(*cond_expr.type),
                    then.value());
  }
  ctx_.WriteInstr("jmp {}", end_label);
  ctx_.WriteLabel(else_label);
  const auto or_else = Visit(*cond_expr.or_else);
  if (!is_void) {
    ctx_.WriteInstr("{} ={} copy {}", res, GetRegType(*cond_expr.type),
                    or_else.value());
  }
  ctx_.WriteLabel(end_label);
  return is_void ? std::nullopt : std::optional{res};
}

std::optional<Sigil> QbeExprCodeGenerator::VisitFuncCallExpr(
    const FuncCallExprNode& call_expr) {
  const auto func = Visit(*call_expr.func_expr).value();

  // Evaluate the arguments.
  std::vector<Sigil> arg_sigils{};
  arg_sigils.reserve(call_expr.args.size());
  for (const auto& arg : call_expr.args) {
    arg_sigils.push_back(Visit(*arg).value());
  }

  const bool is_void = call_expr.type->Is<VoidType>();
  auto res =
      is_void ? ctx_.InvalidVoidSigil() : ctx_.CreateNextFuncScopeTempSigil();
  ctx_.Write("\t");
  if (is_void) {
    // Call the void function through its address.
    ctx_.Write("call {}(", func);
  } else {
    // Call the function through its address.
    ctx_.Write("{} ={} call {}(", res, GetRegType(*call_expr.type), func);
  }
  // Traverse the argument number along with the argument to get the type.
  // NOTE: Struct/union parameters are passed by the address on the caller's
  // stack. The callee is expected to copy them to its own stack.
  for (auto i = size_t{0}, e = arg_sigils.size(); i < e; ++i) {
    ctx_.Write("{} {}", ctx_.GetParamArgType(*call_expr.args.at(i)->type),
               arg_sigils.at(i));
    if (i != e - 1) {
      ctx_.Write(", ");
    }
  }
  ctx_.Write(")\n");
  return is_void ? std::nullopt : std::optional{res};
}

std::optional<Sigil> QbeExprCodeGenerator::VisitPostfixArithExpr(
    const PostfixArithExprNode& postfix_expr) {
  // The result of the postfix ++ operator is the value of the operand. As a
  // side effect, the value of the operand object is incremented (that is, the
  // value 1 of the appropriate type is added to it).
  // The postfix -- operator is analogous to the postfix ++ operator, except
  // that the value of the operand is decremented (that is, the value 1 of the
  // appropriate type is subtracted from it).
  const auto& operand = postfix_expr.operand;
  const auto addr = Visit(*operand).value();
  auto expr = ctx_.CreateNextFuncScopeTempSigil();
  ctx_.WriteInstr("{} ={} {} {}", expr, GetRegType(*operand->type),
                  GetLoadOp(*operand->type), addr);

  auto res = ctx_.CreateNextFuncScopeTempSigil();
  const auto arith_op = postfix_expr.op == PostfixOperator::kIncr
                            ? BinaryOperator::kAdd
                            : BinaryOperator::kSub;
  if (const auto* ptr_type = operand->type->As<PtrType>()) {
    ctx_.WriteInstr("{} =l {} {}, {}", res, GetBinaryOperator(arith_op), expr,
                    ptr_type->base_type().size());
  } else {
    ctx_.WriteInstr("{} ={} {} {}, 1", res, GetRegType(*operand->type),
                    GetBinaryOperator(arith_op), expr);
    if (operand->type->IsCharacter() ||
        operand->type->Is<ShortType, UShortType>()) {
      // QBE performs word arithmetic.
      // Sign-extend the result to normalize its representation.
      const auto trunc = ctx_.CreateNextFuncScopeTempSigil();
      ctx_.WriteInstr("{} =w ext{} {}", trunc, GetExtSuffix(*operand->type),
                      res);
      res = trunc;
    }
  }
  ctx_.WriteInstr("{} {}, {}", GetStoreOp(*operand->type), res, addr);
  return expr;
}

std::optional<Sigil> QbeExprCodeGenerator::VisitRecordMemExpr(
    const RecordMemExprNode& mem_expr) {
  auto base_addr = Visit(*mem_expr.expr).value();

  const RecordType* record_type = nullptr;
  if (mem_expr.op == PostfixOperator::kArrow) {
    const auto* ptr_type = mem_expr.expr->type->As<PtrType>();
    assert(ptr_type);
    record_type = ptr_type->base_type().As<RecordType>();
  } else {
    record_type = mem_expr.expr->type->As<RecordType>();
  }

  auto res_addr = ctx_.CreateNextFuncScopeTempSigil();
  ctx_.WriteInstr("{} =l add {}, {}", res_addr, base_addr,
                  record_type->OffsetOf(mem_expr.id));

  if (mem_expr.IsLvalue() ||
      mem_expr.type->Is<ArrType, FuncType, RecordType>()) {
    return res_addr;
  }

  auto res = ctx_.CreateNextFuncScopeTempSigil();
  ctx_.WriteInstr("{} ={} {} {}", res, GetRegType(*mem_expr.type),
                  GetLoadOp(*mem_expr.type), res_addr);
  return res;
}

std::optional<Sigil> QbeExprCodeGenerator::VisitUnaryExpr(
    const UnaryExprNode& unary_expr) {
  // Non-null if the operand of the unary expression is an expression.
  const auto* operand =
      std::get_if<NonNullUniquePtr<ExprNode>>(&unary_expr.operand);

  switch (unary_expr.op) {
    case UnaryOperator::kIncr:
    case UnaryOperator::kDecr: {
      // Equivalent to i += 1 or i -= 1.
      // `operand` is an lvalue, so `Visit` produced its address once.
      auto addr = Visit(**operand).value();
      const auto expr = ctx_.CreateNextFuncScopeTempSigil();
      ctx_.WriteInstr("{} ={} {} {}", expr, GetRegType(*(*operand)->type),
                      GetLoadOp(*(*operand)->type), addr);

      auto res = ctx_.CreateNextFuncScopeTempSigil();
      const auto arith_op = unary_expr.op == UnaryOperator::kIncr
                                ? BinaryOperator::kAdd
                                : BinaryOperator::kSub;
      if (const auto* ptr_type = (*operand)->type->As<PtrType>()) {
        ctx_.WriteInstr("{} =l {} {}, {}", res, GetBinaryOperator(arith_op),
                        expr, ptr_type->base_type().size());
      } else {
        ctx_.WriteInstr("{} ={} {} {}, 1", res, GetRegType(*(*operand)->type),
                        GetBinaryOperator(arith_op), expr);
        if ((*operand)->type->IsCharacter() ||
            (*operand)->type->Is<ShortType, UShortType>()) {
          const auto trunc = ctx_.CreateNextFuncScopeTempSigil();
          ctx_.WriteInstr("{} =w ext{} {}", trunc,
                          GetExtSuffix(*(*operand)->type), res);
          res = trunc;
        }
      }

      ctx_.WriteInstr("{} {}, {}", GetStoreOp(*(*operand)->type), res, addr);
      return res;
    }
    case UnaryOperator::kPos:
      return Visit(**operand);
    case UnaryOperator::kNeg: {
      const auto expr = Visit(**operand).value();
      auto res = ctx_.CreateNextFuncScopeTempSigil();
      ctx_.WriteInstr("{} ={} neg {}", res, GetRegType(*unary_expr.type), expr);
      return res;
    }
    case UnaryOperator::kNot: {
      // Is 0 if the value of its operand compares unequal to 0, 1 if the value
      // of its operand compares equal to 0.
      // The expression !E is equivalent to (0 == E).
      const auto expr = Visit(**operand).value();
      auto res = ctx_.CreateNextFuncScopeTempSigil();
      ctx_.WriteInstr("{} =w {} {}, 0", res,
                      GetBinaryOperator(BinaryOperator::kEq, false,
                                        (*operand)->type->size() == 8),
                      expr);
      return res;
    }
    case UnaryOperator::kBitComp: {
      const auto expr = Visit(**operand).value();
      auto res = ctx_.CreateNextFuncScopeTempSigil();
      // Exclusive or with all ones to flip the bits.
      ctx_.WriteInstr("{} ={} xor {}, -1", res, GetRegType(*unary_expr.type),
                      expr);
      return res;
    }
    case UnaryOperator::kAddr:
      // `operand` is an lvalue (or function designator), which evaluates to its
      // address.
      return Visit(**operand);
    case UnaryOperator::kDeref: {
      auto addr = Visit(**operand).value();

      if ((*operand)->type->IsFuncPtr()) {
        // No-op; the function itself also evaluates to the address.
        return addr;
      }

      if (unary_expr.IsLvalue() ||
          unary_expr.type->Is<ArrType, FuncType, RecordType>()) {
        return addr;
      }

      auto res = ctx_.CreateNextFuncScopeTempSigil();
      // The result might yet be another pointer if the operand is a pointer to
      // a pointer.
      ctx_.WriteInstr("{} ={} {} {}", res, GetRegType(*unary_expr.type),
                      GetLoadOp(*unary_expr.type), addr);
      return res;
    }
    case UnaryOperator::kSizeof: {
      auto res = ctx_.CreateNextFuncScopeTempSigil();
      const auto& operand_type = std::visit(
          [](auto&& operand) -> Type& {
            using T = std::decay_t<decltype(operand)>;
            if constexpr (std::is_same_v<T, NonNullUniquePtr<ExprNode>>) {
              return *operand->type;

            } else if constexpr (std::is_same_v<T, NonNullUniquePtr<Type>>) {
              return *operand;
            }
          },
          unary_expr.operand);
      return Sigil::CreateIntegerConstant(
          static_cast<std::int64_t>(operand_type.size()));
    }
  }

  assert(false);
}

std::optional<Sigil> QbeExprCodeGenerator::VisitCastExpr(
    const CastExprNode& cast_expr) {
  // Could be an null if the expression has type void.
  auto val = Visit(*cast_expr.expr);

  const auto& src = cast_expr.expr->type->Decay();
  const auto& dst = cast_expr.type->Decay();

  if (dst->Is<VoidType>()) {
    return std::nullopt;
  }

  // Is a cast to the same type or a decay cast.
  if (src->IsEqual(*dst)) {
    return val;
  }

  // Pointers are effectively 64-bit unsigned int.
  if ((src->IsInteger() || src->Is<PtrType>()) &&
      (dst->IsInteger() || dst->Is<PtrType>())) {
    auto is_unsigned = [](const Type& type) {
      return type.IsUnsigned() || type.Is<PtrType>();
    };
    // Integer widening.
    if (src->size() < dst->size()) {
      auto res = ctx_.CreateNextFuncScopeTempSigil();

      if (src->size() < 4) {
        // Extend narrow integers to the QBE word width first.
        auto word = ctx_.CreateNextFuncScopeTempSigil();
        ctx_.WriteInstr("{} =w ext{} {}", word, GetExtSuffix(*src),
                        val.value());

        if (dst->size() == 8) {
          // Extend the word to the QBE long width.
          ctx_.WriteInstr("{} =l ext{}w {}", res,
                          GetSignSuffix(!is_unsigned(*src)), word);
          return res;
        }

        return word;
      }

      // Extend a 32-bit integer to 64 bits.
      ctx_.WriteInstr("{} =l ext{}w {}", res, GetSignSuffix(*src), val.value());
      return res;
    }

    // Integer narrowing.
    if (src->size() > dst->size()) {
      auto res = ctx_.CreateNextFuncScopeTempSigil();

      if (dst->size() <= 2) {
        // Narrow integers are represented using QBE's word width.
        auto narrow_src = val.value();

        if (src->size() == 8) {
          // Discard the upper 32 bits.
          narrow_src = ctx_.CreateNextFuncScopeTempSigil();
          ctx_.WriteInstr("{} =w copy {}", narrow_src, val.value());
        }

        // Normalize the resulting value according to the destination type.
        ctx_.WriteInstr("{} =w ext{} {}", res, GetExtSuffix(*dst), narrow_src);
        return res;
      }

      // Truncate a 64-bit integer to the QBE word width.
      ctx_.WriteInstr("{} =w copy {}", res, val.value());
      return res;
    }

    // Same-width conversions do not require an instruction.
    return val;
  }

  assert(false);
}

std::optional<Sigil> QbeExprCodeGenerator::VisitBinaryExpr(
    const BinaryExprNode& bin_expr) {
  auto lhs_op_rhs = [&]() {
    auto res = ctx_.CreateNextFuncScopeTempSigil();
    const auto lhs = Visit(*bin_expr.lhs).value();
    const auto rhs = Visit(*bin_expr.rhs).value();
    const bool is_unsigned =
        bin_expr.lhs->type->IsUnsigned() || bin_expr.type->IsUnsigned();
    ctx_.WriteInstr("{} ={} {} {}, {}", res, GetRegType(*bin_expr.type),
                    GetBinaryOperator(bin_expr.op, is_unsigned,
                                      bin_expr.lhs->type->size() == 8),
                    lhs, rhs);
    return res;
  };
  switch (bin_expr.op) {
    case BinaryOperator::kComma:
      // For the comma operator, the value of its left operand is not used and
      // can be eliminated if it has no side effects or if its definition is
      // immediately dead. However, we leave these optimizations to QBE.
      (void)Visit(*bin_expr.lhs);
      return Visit(*bin_expr.rhs);
    case BinaryOperator::kLand:
    case BinaryOperator::kLor: {
      // Due to the lack of direct support for logical operators in QBE, we
      // implement logical expressions using comparison and jump instructions.

      // The && operator shall yield 1 if both of its operands compare unequal
      // to 0; otherwise, it yields 0; The || operator shall yield 1 if either
      // of its operands compare unequal to 0; otherwise, it yields 0.
      const int label_num = ctx_.NextLabelNum();
      const auto rhs_label = Sigil::CreateBlockLabel("logic_rhs", label_num);
      // Early exit after evaluating the first operand.
      const auto short_circuit_label =
          Sigil::CreateBlockLabel("short_circuit", label_num);
      const auto end_label = Sigil::CreateBlockLabel("logic_end", label_num);
      const auto lhs_res = ctx_.CreateNextFuncScopeTempSigil();
      // (&& operator) If the first operand compares equal to 0, the second
      // operand is not evaluated. (|| operator)  If the first operand compares
      // unequal to 0, the second operand is not evaluated.
      const auto lhs = Visit(*bin_expr.lhs).value();
      auto op = bin_expr.op == BinaryOperator::kLand ? BinaryOperator::kNeq
                                                     : BinaryOperator::kEq;
      ctx_.WriteInstr(
          "{} =w {} {}, 0", lhs_res,
          GetBinaryOperator(op, false, bin_expr.lhs->type->size() == 8), lhs);
      ctx_.WriteInstr("jnz {}, {}, {}", lhs_res, rhs_label,
                      short_circuit_label);
      ctx_.WriteLabel(rhs_label);
      auto res = ctx_.CreateNextFuncScopeTempSigil();
      const auto rhs = Visit(*bin_expr.rhs).value();
      ctx_.WriteInstr("{} =w {} {}, 0", res,
                      GetBinaryOperator(BinaryOperator::kNeq, false,
                                        bin_expr.rhs->type->size() == 8),
                      rhs);
      ctx_.WriteInstr("jmp {}", end_label);
      ctx_.WriteLabel(short_circuit_label);
      ctx_.WriteInstr("{} =w copy {}", res,
                      bin_expr.op == BinaryOperator::kLand ? 0 : 1);
      ctx_.WriteLabel(end_label);
      return res;
    }
    case BinaryOperator::kAdd: {
      const auto* lhs = bin_expr.lhs.get();
      const auto* rhs = bin_expr.rhs.get();
      // Is pointer arithmetic: (int + ptr) or (ptr + int).
      if (lhs->type->Is<PtrType>() || rhs->type->Is<PtrType>()) {
        // Normalize pointer to lhs.
        if (rhs->type->Is<PtrType>()) {
          std::swap(lhs, rhs);
        }
        const auto ptr = Visit(*lhs).value();
        auto ext_index = Visit(*rhs).value();
        if (rhs->type->size() != 8) {
          const auto extended = ctx_.CreateNextFuncScopeTempSigil();
          ctx_.WriteInstr("{} =l ext{}w {}", extended,
                          GetSignSuffix(*rhs->type), ext_index);
          ext_index = extended;
        }

        const auto offset = ctx_.CreateNextFuncScopeTempSigil();
        const auto base_size = lhs->type->As<PtrType>()->base_type().size();
        ctx_.WriteInstr("{} =l mul {}, {}", offset, ext_index, base_size);
        auto res = ctx_.CreateNextFuncScopeTempSigil();
        ctx_.WriteInstr("{} =l {} {}, {}", res, GetBinaryOperator(bin_expr.op),
                        ptr, offset);
        return res;
      }

      return lhs_op_rhs();
    }
    case BinaryOperator::kSub: {
      const auto* lhs = bin_expr.lhs.get();
      const auto* rhs = bin_expr.rhs.get();
      // Is pointer arithmetic.
      if (const auto* lhs_ptr_type = lhs->type->As<PtrType>()) {
        // Handle (ptr - int).
        if (rhs->type->IsInteger()) {
          const auto ptr = Visit(*lhs).value();
          auto ext_index = Visit(*rhs).value();
          if (rhs->type->size() != 8) {
            const auto extended = ctx_.CreateNextFuncScopeTempSigil();
            ctx_.WriteInstr("{} =l ext{}w {}", extended,
                            GetSignSuffix(*rhs->type), ext_index);
            ext_index = extended;
          }

          const auto offset = ctx_.CreateNextFuncScopeTempSigil();
          ctx_.WriteInstr("{} =l mul {}, {}", offset, ext_index,
                          lhs_ptr_type->base_type().size());
          auto res = ctx_.CreateNextFuncScopeTempSigil();
          ctx_.WriteInstr("{} =l {} {}, {}", res,
                          GetBinaryOperator(bin_expr.op), ptr, offset);
          return res;
        }
        // Handle (ptr - ptr).
        if (rhs->type->Is<PtrType>()) {
          // [addr(lhs) - addr(rhs)] / base_size
          const auto lhs_addr = Visit(*lhs).value();
          const auto rhs_addr = Visit(*rhs).value();
          const auto addr_diff = ctx_.CreateNextFuncScopeTempSigil();
          ctx_.WriteInstr("{} =l {} {}, {}", addr_diff,
                          GetBinaryOperator(bin_expr.op), lhs_addr, rhs_addr);
          auto res = ctx_.CreateNextFuncScopeTempSigil();
          ctx_.WriteInstr("{} =l {} {}, {}", res,
                          GetBinaryOperator(BinaryOperator::kDiv), addr_diff,
                          lhs_ptr_type->base_type().size());
          return res;
        }
        assert(false);
      }

      return lhs_op_rhs();
    }
    default:
      return lhs_op_rhs();
  }
}

std::optional<Sigil> QbeExprCodeGenerator::VisitSimpleAssignmentExpr(
    const SimpleAssignmentExprNode& assign_expr) {
  auto lhs_addr = Visit(*assign_expr.lhs).value();
  if (assign_expr.type->Is<RecordType>()) {
    // C structs are trivially copyable through memcpy.
    Memcpy_(lhs_addr, *assign_expr.rhs);
    return lhs_addr;
  } else {
    auto rhs = Visit(*assign_expr.rhs).value();
    ctx_.WriteInstr("{} {}, {}", GetStoreOp(*assign_expr.lhs->type), rhs,
                    lhs_addr);
    return rhs;
  }
}

void QbeExprCodeGenerator::Memcpy_(const Sigil& dst_addr,
                                   const ExprNode& expr) {
  auto src_addr = Visit(expr).value();
  ctx_.Memcpy(dst_addr, src_addr, expr.type->size());
}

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
#include <utility>
#include <variant>
#include <vector>

#include "ast/ast.hpp"
#include "codegen/qbe/sigil.hpp"
#include "support/operator.hpp"
#include "support/type.hpp"
#include "support/unique_ptr.hpp"

namespace {

std::string GetBinaryOperator(BinaryOperator op, bool is_unsigned = false) {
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
      return is_unsigned ? "cugtw" : "csgtw";
    case BinaryOperator::kGte:
      return is_unsigned ? "cugew" : "csgew";
    case BinaryOperator::kLt:
      return is_unsigned ? "cultw" : "csltw";
    case BinaryOperator::kLte:
      return is_unsigned ? "culew" : "cslew";
    case BinaryOperator::kEq:
      return "ceqw";
    case BinaryOperator::kNeq:
      return "cnew";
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

std::string GetStoreOp(const Type& type) {
  if (type.Is<PtrType>()) {
    return "storel";
  }
  if (type.IsCharacter()) {
    return "storeb";
  }
  return "storew";
}

std::string GetLoadOp(const Type& type) {
  if (type.Is<PtrType>()) {
    return "loadl";
  }
  if (type.IsCharacter()) {
    return "loadsb";
  }
  return "loadw";
}

std::string GetRegType(const Type& type) {
  return type.Is<PtrType, ArrType, FuncType, RecordType>() ? "l" : "w";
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

/// @brief Every expression generates a value of a specific sigil.
/// Such value should be stored, so can propagate to later uses.
class PrevSigilRecorder {
 public:
  void RecordPrevExprSigil(Sigil s) {
    prev_expr_sigil_ = std::move(s);
  }

  /// @note The sigil can only be gotten once.
  /// This is to reduce the possibility of getting obsolete sigil.
  Sigil TakePrevExprSigil() {
    assert(prev_expr_sigil_);
    return *std::exchange(prev_expr_sigil_, std::nullopt);
  }

 private:
  std::optional<Sigil> prev_expr_sigil_ = std::nullopt;
};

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
std::string FormatQBEConstant(const ExprNode& init) {
  if (init.type->IsCharacter()) {
    return "b " + std::to_string(*init.int_const_val);
  }
  if (init.type->Is<Int32Type, UInt32Type, EnumType>()) {
    return "w " + std::to_string(*init.int_const_val);
  }
  assert(false);
}

/// @brief Associates a case value expression with its entry label.
struct CaseBlock {
  std::int64_t value;
  Sigil label;
};

/// @brief A switch block consists of multiple cases, an optional default
/// label, and an exit label.
struct SwitchBlock {
  std::vector<CaseBlock> cases{};
  std::optional<Sigil> default_label;
  Sigil exit_label;

  explicit SwitchBlock(Sigil exit_label,
                       std::optional<Sigil> default_label = std::nullopt)
      : default_label{std::move(default_label)},
        exit_label{std::move(exit_label)} {}
};

}  // namespace

class QbeContext {
 public:
  /// @brief Returns the next local number and increment it by 1. The first
  /// number will be 1.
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

  void RecordPrevExprSigil(Sigil sigil) {
    num_recorder_.RecordPrevExprSigil(std::move(sigil));
  }
  /// @note The sigil can only be gotten once.
  /// This is to reduce the possibility of getting obsolete number.
  Sigil TakePrevExprSigil() {
    return num_recorder_.TakePrevExprSigil();
  }

  void PushJumpTargetContext(Sigil continue_target, Sigil break_target) {
    jump_target_ctxs_.push_back(
        {std::move(continue_target), std::move(break_target)});
  }

  const Sigil& CurrentContinueTarget() const {
    assert(!jump_target_ctxs_.empty());
    return jump_target_ctxs_.back().continue_target;
  }

  const Sigil& CurrentBreakTarget() const {
    assert(!jump_target_ctxs_.empty());
    return jump_target_ctxs_.back().break_target;
  }

  void PopJumpTargetContext() {
    assert(!jump_target_ctxs_.empty());
    jump_target_ctxs_.pop_back();
  }

  void SetReturnTarget(Sigil target, Sigil value_addr) {
    return_target_ = std::move(target);
    return_value_addr_ = std::move(value_addr);
  }

  const Sigil& CurrentReturnTarget() const {
    assert(return_target_);
    return *return_target_;
  }

  Sigil CurrentReturnValueAddr() const {
    assert(return_value_addr_);
    return *return_value_addr_;
  }

  void PushSwitchBlock(SwitchBlock switch_block) {
    switch_blocks_.push_back(std::move(switch_block));
  }

  /// @note The returned reference is valid only until the switch block stack is
  /// modified.
  SwitchBlock& CurrentSwitchBlock() {
    assert(!switch_blocks_.empty());
    return switch_blocks_.back();
  }

  void PopSwitchBlock() {
    assert(!switch_blocks_.empty());
    switch_blocks_.pop_back();
  }

 private:
  /// @brief temporary index under a scope
  int next_local_num_ = 1;
  int next_label_num_ = 1;

  PrevSigilRecorder num_recorder_{};

  std::map<const DeclNode*, Sigil> decl_to_sigil_{};

  struct JumpTargetContext {
    Sigil continue_target;
    Sigil break_target;
  };

  /// @note Blocks that allows jumping within or out of it should add its labels
  /// to this list.
  std::vector<JumpTargetContext> jump_target_ctxs_{};
  std::optional<Sigil> return_target_;
  std::optional<Sigil> return_value_addr_;

  /// @brief The shared states passed around during the generation of a switch.
  /// @note To allow nested switch statements, the information is stacked.
  std::vector<SwitchBlock> switch_blocks_{};
};

QbeIrGenerator::QbeIrGenerator(std::ostream& output)
    : output_{output}, ctx_{MakeNonNullUniquePtr<QbeContext>()} {}

QbeIrGenerator::~QbeIrGenerator() = default;

void QbeIrGenerator::Visit(const DeclStmtNode& decl_stmt) {
  for (const auto& decl : decl_stmt.decls) {
    decl->Accept(*this);
  }
}

Sigil QbeIrGenerator::RegisterStrLiteral_(std::string val) {
  // An incrementing unique id.
  const int id = static_cast<int>(str_literals_.size());
  str_literals_.push_back(std::move(val));
  return Sigil::CreateGlobalPointer("str", id);
}

void QbeIrGenerator::WriteStaticZero_(std::size_t size, std::size_t& offset) {
  if (size == 0) {
    return;
  }

  Write_("z {}", size);
  Write_(", ");
  offset += size;
}

void QbeIrGenerator::GenerateStaticInitializers_(const Type& type,
                                                 ExprNode& init,
                                                 std::size_t& offset) {
  if (auto* init_list = dynamic_cast<InitListExprNode*>(&init)) {
    const auto& inits = init_list->inits;

    if (const auto* arr_type = type.As<ConstBoundArrType>()) {
      if (arr_type->element_type().IsCharacter() && inits.size() == 1 &&
          dynamic_cast<StrLiteralExprNode*>(inits.front().get())) {
        return GenerateStaticInitializers_(type, *inits.front(), offset);
      }

      const auto elem_size = arr_type->element_type().size();

      for (auto i = std::size_t{0}; i < arr_type->len(); ++i) {
        if (i < inits.size()) {
          GenerateStaticInitializers_(arr_type->element_type(), *inits.at(i),
                                      offset);
        } else {
          WriteStaticZero_(elem_size, offset);
        }
      }

      return;
    }

    if (const auto* record_type = type.As<RecordType>()) {
      const auto& fields = record_type->fields();
      assert(!fields.empty());

      if (record_type->Is<UnionType>()) {
        // A union initializes only its first member.
        const auto& field = fields.front();

        if (!inits.empty()) {
          GenerateStaticInitializers_(*field->type, *inits.front(), offset);
        } else {
          WriteStaticZero_(field->type->size(), offset);
        }

        // Fill the remaining union storage.
        WriteStaticZero_(record_type->size() - offset, offset);
        return;
      }

      // Struct initialization.
      for (auto i = std::size_t{0}; i < record_type->SlotCount(); ++i) {
        const auto& field = fields.at(i);
        if (i < inits.size()) {
          GenerateStaticInitializers_(*field->type, *inits.at(i), offset);
        } else {
          WriteStaticZero_(field->type->size(), offset);
        }
      }

      return;
    }

    // Support brace-enclosed scalar initialization, e.g. int x = {1}.
    assert(inits.size() == 1);
    GenerateStaticInitializers_(type, *inits.front(), offset);
    return;
  }

  if (const auto* cast_expr = dynamic_cast<const CastExprNode*>(&init);
      cast_expr && cast_expr->expr->type->Is<ArrType, FuncType>()) {
    GenerateStaticInitializers_(type, *cast_expr->expr, offset);
    return;
  }

  if (const auto* str_lit = dynamic_cast<const StrLiteralExprNode*>(&init)) {
    if (const auto* arr_type = type.As<ConstBoundArrType>()) {
      std::string bytes = str_lit->val;
      bytes.push_back('\0');
      const auto write_len = std::min(arr_type->len(), bytes.size());
      Write_("b \"{}\", ",
             EscapeString(std::string_view{bytes}.substr(0, write_len)));
      offset += write_len;
      if (arr_type->len() > write_len) {
        WriteStaticZero_(arr_type->len() - write_len, offset);
      }
      return;
    }

    const auto ptr = RegisterStrLiteral_(str_lit->val + '\0');
    Write_("l {}, ", ptr);
    offset += type.size();
    return;
  }

  // Scalar initialization.
  Write_("{}", FormatQBEConstant(init));
  Write_(", ");
  offset += type.size();
}

void QbeIrGenerator::GenerateAutoInitializers_(const Type& type, ExprNode& init,
                                               const Sigil& base_addr,
                                               std::size_t offset) {
  auto get_addr = [&](std::size_t offset) {
    if (offset == 0) {
      return base_addr;
    }

    const auto addr = ctx_->CreateNextFuncScopeTempSigil();
    WriteInstr_("{} =l add {}, {}", addr, base_addr, offset);
    return addr;
  };

  if (auto* init_list = dynamic_cast<InitListExprNode*>(&init)) {
    const auto& inits = init_list->inits;

    if (const auto* arr_type = type.As<ConstBoundArrType>()) {
      if (arr_type->element_type().IsCharacter() && inits.size() == 1 &&
          dynamic_cast<StrLiteralExprNode*>(inits.front().get())) {
        return GenerateAutoInitializers_(type, *inits.front(), base_addr,
                                         offset);
      }

      // 6.7.9 Initialization
      // 10. If an object that has automatic storage duration is not initialized
      // explicitly, its value is indeterminate.
      if (inits.empty()) {
        return;
      }

      for (auto i = std::size_t{0}; i < arr_type->len(); ++i) {
        const auto elem_offset = offset + i * arr_type->element_type().size();

        if (i < inits.size()) {
          GenerateAutoInitializers_(arr_type->element_type(), *inits.at(i),
                                    base_addr, elem_offset);
        } else {
          // Zero-initialize omitted elements.
          const auto elem_addr = get_addr(elem_offset);
          WriteInstr_("{} 0, {}", GetStoreOp(arr_type->element_type()),
                      elem_addr);
        }
      }

      return;
    }

    if (const auto* record_type = type.As<RecordType>()) {
      const auto& fields = record_type->fields();

      if (inits.empty()) {
        return;
      }

      if (record_type->Is<UnionType>()) {
        // A union initializes only its first member.
        assert(!fields.empty());

        if (!inits.empty()) {
          GenerateAutoInitializers_(*fields.front()->type, *inits.front(),
                                    base_addr,
                                    offset + record_type->OffsetOf(0));
        }

        return;
      }

      // Struct initialization.
      for (auto i = std::size_t{0}; i < record_type->SlotCount(); ++i) {
        const auto& field = fields.at(i);
        const auto field_offset = offset + record_type->OffsetOf(i);

        if (i < inits.size()) {
          GenerateAutoInitializers_(*field->type, *inits.at(i), base_addr,
                                    field_offset);
        } else {
          // Zero-initialize omitted fields.
          const auto field_addr = get_addr(field_offset);
          WriteInstr_("{} 0, {}", GetStoreOp(*field->type), field_addr);
        }
      }

      return;
    }

    // Support brace-enclosed scalar initialization.
    assert(inits.size() == 1);
    GenerateAutoInitializers_(type, *inits.front(), base_addr, offset);
    return;
  }

  const auto dest_addr = get_addr(offset);

  if (const auto* str_lit = dynamic_cast<const StrLiteralExprNode*>(&init)) {
    if (const auto* arr_type = type.As<ConstBoundArrType>()) {
      const auto copy_len = std::min(arr_type->len(), str_lit->val.size() + 1);
      const auto str_ptr = RegisterStrLiteral_(str_lit->val + '\0');
      Memcpy_(dest_addr, str_ptr, copy_len);
      for (auto i = copy_len; i < arr_type->len(); ++i) {
        const auto elem_addr = get_addr(offset + i);
        WriteInstr_("storeb 0, {}", elem_addr);
      }
      return;
    }
  }

  // Initialization by copying another record.
  if (type.Is<RecordType>()) {
    // C structs are trivially copyable through memcpy.
    Memcpy_(dest_addr, init);
  } else {
    // Scalar initialization.
    init.Accept(*this);
    const Sigil init = ctx_->TakePrevExprSigil();

    WriteInstr_("{} {}, {}", GetStoreOp(type), init, dest_addr);
  }
}

void QbeIrGenerator::EmitStaticVarData_(const VarDeclNode& decl) {
  if (decl.linkage == Linkage::kExternal) {
    Write_("export ");
  }
  Write_("data {} = align {} {{ ",
         Sigil::CreateGlobalPointer(GetStaticVarName_(decl)),
         GetAlignment(*decl.type));

  const auto type_size = decl.type->size();
  if (decl.init) {
    std::size_t offset = 0;
    GenerateStaticInitializers_(*decl.type, *decl.init, offset);
    assert(offset <= type_size);
    WriteStaticZero_(type_size - offset, offset);
  } else {
    Write_("z {}", type_size);
  }

  Write_(" }}\n");
}

void QbeIrGenerator::Visit(const VarDeclNode& decl) {
  if (decl.storage_duration == StorageDuration::kStatic) {
    if (!decl.IsDefinition()) {
      return;
    }
    if (decl.linkage == Linkage::kNone) {
      // Block-scope static variables cannot be emitted inside a function body.
      static_var_names_.emplace(
          &decl, fmt::format("{}.{}", decl.id, static_var_counter_++));
      deferred_static_vars_.push_back(&decl);
    } else {
      EmitStaticVarData_(decl);
    }
    return;
  }

  auto base_addr = ctx_->CreateNextFuncScopeTempSigil();
  WriteInstr_("{} =l alloc{} {}", base_addr, GetAlignment(*decl.type),
              decl.type->size());

  if (decl.init) {
    GenerateAutoInitializers_(*decl.type, *decl.init, base_addr, 0);
  }

  ctx_->SetSigilOfDecl(decl, std::move(base_addr));
}

void QbeIrGenerator::Visit(const RecordDeclNode& record_decl) {
  /* Do nothing because this node only declares a type. */
}

void QbeIrGenerator::Visit(const FieldNode& field) {
  /* Do nothing because this node only declares a member type in a record. */
}

void QbeIrGenerator::Memcpy_(const Sigil& dst_addr, const ExprNode& expr) {
  expr.Accept(*this);
  auto src_addr = ctx_->TakePrevExprSigil();
  Memcpy_(dst_addr, src_addr, expr.type->size());
}

void QbeIrGenerator::Visit(const FuncDeclNode& func_decl) {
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
    Write_("export\n");
  }
  if (ret_type.Is<VoidType>()) {
    Write_("function ${}(", func_decl.id);
  } else {
    Write_("function {} ${}(", GetRegType(ret_type), func_decl.id);
  }
  for (const auto& param : func_decl.parameters) {
    param->Accept(*this);
    if (param != func_decl.parameters.back()) {
      Write_(", ");
    }
  }
  if (func_decl.type->As<FuncType>()->IsVariadic()) {
    Write_(", ...");
  }
  Write_(") {{\n");
  WriteLabel_(start_label);
  if (ret_type.Is<VoidType>()) {
    ctx_->SetReturnTarget(ret_label, ctx_->InvalidVoidSigil());
    AllocMemForParams_(func_decl.parameters);
    WriteLabel_(body_label);
    func_decl.body->Accept(*this);
    WriteLabel_(ret_label);
    WriteInstr_("ret");
  } else {
    // Allocate a return-value slot for return statement(s) to place value in.
    const auto ret_val_addr = ctx_->CreateNextFuncScopeTempSigil();
    const int alloc_size = ret_type.Is<PtrType>() ? 8 : 4;
    WriteInstr_("{} =l alloc{} {}", ret_val_addr, alloc_size, alloc_size);
    ctx_->SetReturnTarget(ret_label, ret_val_addr);
    AllocMemForParams_(func_decl.parameters);
    WriteLabel_(body_label);
    func_decl.body->Accept(*this);
    WriteLabel_(ret_label);
    const auto ret = ctx_->CreateNextFuncScopeTempSigil();
    WriteInstr_("{} ={} {} {}", ret, GetRegType(ret_type), GetLoadOp(ret_type),
                ret_val_addr);
    WriteInstr_("ret {}", ret);
  }
  Write_("}}\n");
}

void QbeIrGenerator::Visit(const ParamNode& parameter) {
  auto id = ctx_->CreateNextFuncScopeTempSigil();
  Write_("{} {}", GetParamArgType_(*parameter.type), id);
  ctx_->SetSigilOfDecl(parameter, std::move(id));
}

void QbeIrGenerator::AllocMemForParams_(
    const std::vector<NonNullUniquePtr<ParamNode>>& parameters) {
  for (const auto& param : parameters) {
    const auto id = ctx_->GetSigilOfDecl(*param);
    auto reg = ctx_->CreateNextFuncScopeTempSigil();
    WriteInstr_("{} =l alloc{} {}", reg, GetAlignment(*param->type),
                param->type->size());

    // NOTE: Struct/union parameters are passed by the address on the caller's
    // stack. The callee is expected to copy them to its own stack.
    if (param->type->Is<RecordType>()) {
      Memcpy_(reg, id, param->type->size());
    } else {
      WriteInstr_("{} {}, {}", GetStoreOp(*param->type), id, reg);
    }
    // Update to store the new number.
    ctx_->SetSigilOfDecl(*param, std::move(reg));
  }
}

void QbeIrGenerator::Visit(const LoopInitNode& loop_init) {
  std::visit([this](auto&& clause) { clause->Accept(*this); },
             loop_init.clause);
}

void QbeIrGenerator::Visit(const CompoundStmtNode& compound_stmt) {
  // Note: CompoundStmtNode cannot output the correct label to its own block
  // because it doesn't know whether it is a if statement body or a function.
  // Thus, by moving label creation to an upper level, each block can have its
  // correct starting label.
  for (const auto& stmt : compound_stmt.stmts) {
    stmt->Accept(*this);
  }
}

void QbeIrGenerator::Visit(const ExternDeclNode& extern_decl) {
  std::visit([this](auto&& extern_decl) { extern_decl->Accept(*this); },
             extern_decl.decl);
}

void QbeIrGenerator::Visit(const TransUnitNode& trans_unit) {
  // Buffer the translation unit body so aggregate `type` definitions can be
  // emitted at the top of the QBE IR file before any function references them.
  std::ostringstream body_buf;
  cur_output_ = &body_buf;

  for (const auto& extern_decl : trans_unit.extern_decls) {
    extern_decl->Accept(*this);
  }

  cur_output_ = &output_;

  for (const auto& [size, sigil] : agg_types_) {
    Write_("type {} = align 1 {{ b {} }}\n", sigil, size);
  }

  for (auto i = std::size_t{0}; i < str_literals_.size(); ++i) {
    // The size at the time being registered is used as the id.
    Write_("data {} = align 1 {{ b \"{}\", }}\n",
           Sigil::CreateGlobalPointer("str", static_cast<int>(i)),
           EscapeString(str_literals_.at(i)));
  }

  for (const auto* var_decl : deferred_static_vars_) {
    EmitStaticVarData_(*var_decl);
  }

  output_ << body_buf.str();
}

void QbeIrGenerator::Visit(const IfStmtNode& if_stmt) {
  if_stmt.predicate->Accept(*this);
  auto predicate = ctx_->TakePrevExprSigil();
  int label_num = ctx_->NextLabelNum();
  auto then_label = Sigil::CreateBlockLabel("if_then", label_num);
  auto else_label = Sigil::CreateBlockLabel("if_else", label_num);
  auto end_label = Sigil::CreateBlockLabel("if_end", label_num);

  // Jumps to "then" if the predicate is true (non-zero), else jumps to "else".
  // If no "else" exists, falls through to "end".
  // If "else" exists, a second jump is needed after executing "then" to skip
  // it, as the generated code for "else" follows immediately after "then".
  WriteComment_("if");
  Write_("{}jnz {}, {}, ", kIndentStr, predicate, then_label);
  if (if_stmt.or_else) {
    Write_("{}\n", else_label);
  } else {
    Write_("{}\n", end_label);
  }

  WriteLabel_(then_label);
  if_stmt.then->Accept(*this);
  if (if_stmt.or_else) {
    // Skip the "else" part after executing "then".
    WriteInstr_("jmp {}\n", end_label);
    WriteLabel_(else_label);
    if_stmt.or_else->Accept(*this);
  }
  WriteLabel_(end_label);
}

void QbeIrGenerator::Visit(const WhileStmtNode& while_stmt) {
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
    WriteLabel_(pred_label);
    while_stmt.predicate->Accept(*this);
    auto predicate = ctx_->TakePrevExprSigil();
    WriteInstr_("jnz {}, {}, {}", predicate, body_label, end_label);
  }
  WriteLabel_(body_label);
  ctx_->PushJumpTargetContext(pred_label, end_label);
  while_stmt.loop_body->Accept(*this);
  ctx_->PopJumpTargetContext();
  if (!while_stmt.is_do_while) {
    WriteInstr_("jmp {}", pred_label);
  } else {
    WriteLabel_(pred_label);
    while_stmt.predicate->Accept(*this);
    auto predicate = ctx_->TakePrevExprSigil();
    WriteInstr_("jnz {}, {}, {}", predicate, body_label, end_label);
  }
  WriteLabel_(end_label);
}

void QbeIrGenerator::Visit(const ForStmtNode& for_stmt) {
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
  WriteComment_("loop init");
  for_stmt.loop_init->Accept(*this);
  WriteLabel_(pred_label);
  for_stmt.predicate->Accept(*this);
  if (!dynamic_cast<NullExprNode*>((for_stmt.predicate).get())) {
    auto predicate = ctx_->TakePrevExprSigil();
    WriteInstr_("jnz {}, {}, {}", predicate, body_label, end_label);
  }
  WriteLabel_(body_label);
  ctx_->PushJumpTargetContext(step_label, end_label);
  for_stmt.loop_body->Accept(*this);
  ctx_->PopJumpTargetContext();
  WriteLabel_(step_label);
  for_stmt.step->Accept(*this);
  WriteInstr_("jmp {}", pred_label);
  WriteLabel_(end_label);
}

void QbeIrGenerator::Visit(const ReturnStmtNode& ret_stmt) {
  if (ret_stmt.expr) {
    ret_stmt.expr->Accept(*this);
    auto ret = ctx_->TakePrevExprSigil();
    WriteInstr_("{} {}, {}", GetStoreOp(*ret_stmt.expr->type), ret,
                ctx_->CurrentReturnValueAddr());
  }
  WriteInstr_("jmp {}", ctx_->CurrentReturnTarget());
  WriteLabel_(Sigil::CreateBlockLabel("after_return", ctx_->NextLabelNum()));
}

void QbeIrGenerator::Visit(const GotoStmtNode& goto_stmt) {
  WriteInstr_("jmp {}", Sigil::CreateBlockLabel(goto_stmt.label));
}

void QbeIrGenerator::Visit(const BreakStmtNode& break_stmt) {
  WriteInstr_("jmp {}", ctx_->CurrentBreakTarget());
}

void QbeIrGenerator::Visit(const ContinueStmtNode& continue_stmt) {
  WriteInstr_("jmp {}", ctx_->CurrentContinueTarget());
}

namespace {

/// @brief The label of the next condition depends on whether we've already
/// handled the last one and whether there is a default label.
Sigil GetNextCondLabel(QbeContext& ctx, bool is_last_cond,
                       const std::optional<Sigil>& default_label) {
  if (is_last_cond && default_label) {
    return *default_label;
  }
  if (is_last_cond) {
    return ctx.CurrentSwitchBlock().exit_label;
  }
  return Sigil::CreateBlockLabel("switch_cond", ctx.NextLabelNum());
}

}  // namespace

void QbeIrGenerator::Visit(const SwitchStmtNode& switch_stmt) {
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

  WriteComment_("switch");
  switch_stmt.ctrl->Accept(*this);
  const auto ctrl = ctx_->TakePrevExprSigil();
  auto cond_label =
      Sigil::CreateBlockLabel("switch_cond", ctx_->NextLabelNum());
  WriteInstr_("jmp {}", cond_label);

  ctx_->PushSwitchBlock(SwitchBlock{
      Sigil::CreateBlockLabel("switch_exit", ctx_->NextLabelNum())});
  GenerateCases_(switch_stmt);
  GenerateConditions_(switch_stmt, cond_label, ctrl);

  WriteLabel_(ctx_->CurrentSwitchBlock().exit_label);
  ctx_->PopSwitchBlock();
}

void QbeIrGenerator::GenerateCases_(const SwitchStmtNode& switch_stmt) {
  ctx_->PushJumpTargetContext(
      // FIXME: The break statement only jumps to the exit label; there's no
      // appropriate entry label to set here.
      ctx_->CurrentSwitchBlock().exit_label,
      ctx_->CurrentSwitchBlock().exit_label);
  switch_stmt.stmt->Accept(*this);
  ctx_->PopJumpTargetContext();
  WriteLabel_(Sigil::CreateBlockLabel("switch_bottom", ctx_->NextLabelNum()));
  WriteInstr_("jmp {}", ctx_->CurrentSwitchBlock().exit_label);
}

void QbeIrGenerator::GenerateConditions_(const SwitchStmtNode& switch_stmt,
                                         const Sigil& first_cond_label,
                                         const Sigil& ctrl) {
  auto cond_label = first_cond_label;
  for (auto i = std::size_t{0}, e = ctx_->CurrentSwitchBlock().cases.size();
       i < e; ++i) {
    WriteLabel_(cond_label);
    const auto& case_block = ctx_->CurrentSwitchBlock().cases.at(i);
    const auto expr = Sigil::CreateIntegerConstant(case_block.value);
    const auto match = ctx_->CreateNextFuncScopeTempSigil();
    WriteInstr_("{} =w ceqw {}, {}", match, ctrl, expr);
    const auto is_last_cond = i == e - 1;
    cond_label = GetNextCondLabel(*ctx_, is_last_cond,
                                  ctx_->CurrentSwitchBlock().default_label);
    WriteInstr_("jnz {}, {}, {}", match, case_block.label, cond_label);
  }
}

void QbeIrGenerator::Visit(const IdLabeledStmtNode& id_labeled_stmt) {
  WriteLabel_(Sigil::CreateBlockLabel(id_labeled_stmt.label));
  id_labeled_stmt.stmt->Accept(*this);
}

void QbeIrGenerator::Visit(const CaseStmtNode& case_stmt) {
  // The evaluation of the case expression is done in the condition part.
  auto case_label =
      Sigil::CreateBlockLabel("switch_case", ctx_->NextLabelNum());
  WriteLabel_(case_label);
  assert(case_stmt.expr->int_const_val);
  ctx_->CurrentSwitchBlock().cases.push_back(
      CaseBlock{*case_stmt.expr->int_const_val, case_label});
  case_stmt.stmt->Accept(*this);
}

void QbeIrGenerator::Visit(const DefaultStmtNode& default_stmt) {
  auto default_label =
      Sigil::CreateBlockLabel("switch_default", ctx_->NextLabelNum());
  WriteLabel_(default_label);
  ctx_->CurrentSwitchBlock().default_label = default_label;
  default_stmt.stmt->Accept(*this);
}

void QbeIrGenerator::Visit(const ExprStmtNode& expr_stmt) {
  expr_stmt.expr->Accept(*this);
}

void QbeIrGenerator::Visit(const InitListExprNode& init_expr) {
  // The initializer list itself has no value. Only its individual initializers
  // are relevant, so they should be visited directly.
  assert(false);
}

void QbeIrGenerator::Visit(const NullExprNode& null_expr) {
  /* do nothing */
}

void QbeIrGenerator::Visit(const IdExprNode& id_expr) {
  // The id expression acts as a constant expression.
  if (id_expr.const_expr) {
    id_expr.const_expr->Accept(*this);
    return;
  }

  if (id_expr.type->Is<FuncType>()) {
    ctx_->RecordPrevExprSigil(Sigil::CreateGlobalPointer(id_expr.id));
    return;
  }

  if (id_expr.IsLvalue() || id_expr.type->Is<ArrType, RecordType>()) {
    if (id_expr.decl_ref->storage_duration == StorageDuration::kStatic) {
      ctx_->RecordPrevExprSigil(
          Sigil::CreateGlobalPointer(GetStaticVarName_(*id_expr.decl_ref)));
      return;
    }
    ctx_->RecordPrevExprSigil(ctx_->GetSigilOfDecl(*id_expr.decl_ref));
    return;
  }

  if (id_expr.decl_ref->storage_duration == StorageDuration::kStatic) {
    auto reg = ctx_->CreateNextFuncScopeTempSigil();
    WriteInstr_(
        "{} ={} {} {}", reg, GetRegType(*id_expr.type),
        GetLoadOp(*id_expr.type),
        Sigil::CreateGlobalPointer(GetStaticVarName_(*id_expr.decl_ref)));
    ctx_->RecordPrevExprSigil(std::move(reg));
  } else {
    const auto addr = ctx_->GetSigilOfDecl(*id_expr.decl_ref);
    auto reg = ctx_->CreateNextFuncScopeTempSigil();
    WriteInstr_("{} ={} {} {}", reg, GetRegType(*id_expr.type),
                GetLoadOp(*id_expr.type), addr);
    ctx_->RecordPrevExprSigil(std::move(reg));
  }
}

void QbeIrGenerator::Visit(const IntConstExprNode& int_expr) {
  auto int_const_val = Sigil::CreateIntegerConstant(int_expr.val);
  ctx_->RecordPrevExprSigil(std::move(int_const_val));
}

void QbeIrGenerator::Visit(const StrLiteralExprNode& str_expr) {
  auto ptr = RegisterStrLiteral_(str_expr.val + '\0');
  ctx_->RecordPrevExprSigil(std::move(ptr));
}

void QbeIrGenerator::Visit(const ArrSubExprNode& arr_sub_expr) {
  arr_sub_expr.arr->Accept(*this);
  const auto base_addr = ctx_->TakePrevExprSigil();
  arr_sub_expr.index->Accept(*this);
  const auto index = ctx_->TakePrevExprSigil();

  // Arrays would have decayed to pointers.
  const auto* ptr_type = arr_sub_expr.arr->type->As<PtrType>();
  assert(ptr_type);

  const auto ext_index = ctx_->CreateNextFuncScopeTempSigil();
  WriteInstr_("{} =l extsw {}", ext_index, index);

  const auto offset = ctx_->CreateNextFuncScopeTempSigil();
  WriteInstr_("{} =l mul {}, {}", offset, ext_index,
              ptr_type->base_type().size());

  auto res_addr = ctx_->CreateNextFuncScopeTempSigil();
  WriteInstr_("{} =l add {}, {}", res_addr, base_addr, offset);

  if (arr_sub_expr.IsLvalue() ||
      arr_sub_expr.type->Is<ArrType, FuncType, RecordType>()) {
    ctx_->RecordPrevExprSigil(std::move(res_addr));
    return;
  }

  // load value from res_addr
  auto res = ctx_->CreateNextFuncScopeTempSigil();
  WriteInstr_("{} ={} {} {}", res, GetRegType(*arr_sub_expr.type),
              GetLoadOp(*arr_sub_expr.type), res_addr);
  ctx_->RecordPrevExprSigil(std::move(res));
}

void QbeIrGenerator::Visit(const CondExprNode& cond_expr) {
  cond_expr.predicate->Accept(*this);
  const auto predicate = ctx_->TakePrevExprSigil();
  // The second operand is evaluated only if the first compares unequal to
  // 0; the third operand is evaluated only if the first compares equal to
  // 0; the result is the value of the second or third operand (whichever is
  // evaluated).
  const int label_num = ctx_->NextLabelNum();
  auto then_label = Sigil::CreateBlockLabel("cond_then", label_num);
  auto else_label = Sigil::CreateBlockLabel("cond_else", label_num);
  auto end_label = Sigil::CreateBlockLabel("cond_end", label_num);
  const auto predicate_res = ctx_->CreateNextFuncScopeTempSigil();
  WriteInstr_("{} =w {} {}, 0", predicate_res,
              GetBinaryOperator(BinaryOperator::kNeq), predicate);
  WriteInstr_("jnz {}, {}, {}", predicate_res, then_label, else_label);
  const bool is_void = cond_expr.type->Is<VoidType>();
  auto res =
      is_void ? ctx_->InvalidVoidSigil() : ctx_->CreateNextFuncScopeTempSigil();
  WriteLabel_(then_label);
  cond_expr.then->Accept(*this);
  if (!is_void) {
    const auto then = ctx_->TakePrevExprSigil();
    WriteInstr_("{} ={} copy {}", res, GetRegType(*cond_expr.type), then);
  }
  WriteInstr_("jmp {}", end_label);
  WriteLabel_(else_label);
  cond_expr.or_else->Accept(*this);
  if (!is_void) {
    const auto or_else = ctx_->TakePrevExprSigil();
    WriteInstr_("{} ={} copy {}", res, GetRegType(*cond_expr.type), or_else);
  }
  WriteLabel_(end_label);
  if (!is_void) {
    ctx_->RecordPrevExprSigil(std::move(res));
  }
}

void QbeIrGenerator::Visit(const FuncCallExprNode& call_expr) {
  call_expr.func_expr->Accept(*this);
  const auto func = ctx_->TakePrevExprSigil();

  // Evaluate the arguments.
  std::vector<Sigil> arg_nums{};
  for (const auto& arg : call_expr.args) {
    arg->Accept(*this);
    arg_nums.push_back(ctx_->TakePrevExprSigil());
  }

  const bool is_void = call_expr.type->Is<VoidType>();
  auto res =
      is_void ? ctx_->InvalidVoidSigil() : ctx_->CreateNextFuncScopeTempSigil();
  Write_(kIndentStr);
  if (is_void) {
    // Call the void function through its address.
    Write_("call {}(", func);
  } else {
    // Call the function through its address.
    Write_("{} ={} call {}(", res, GetRegType(*call_expr.type), func);
  }
  // Traverse the argument number along with the argument to get the type.
  // NOTE: Struct/union parameters are passed by the address on the caller's
  // stack. The callee is expected to copy them to its own stack.
  for (auto i = size_t{0}, e = arg_nums.size(); i < e; ++i) {
    Write_("{} {}", GetParamArgType_(*call_expr.args.at(i)->type),
           arg_nums.at(i));
    if (i != e - 1) {
      Write_(", ");
    }
  }
  Write_(")\n");
  if (!is_void) {
    ctx_->RecordPrevExprSigil(std::move(res));
  }
}

void QbeIrGenerator::Visit(const PostfixArithExprNode& postfix_expr) {
  // The result of the postfix ++ operator is the value of the operand. As a
  // side effect, the value of the operand object is incremented (that is, the
  // value 1 of the appropriate type is added to it).
  // The postfix -- operator is analogous to the postfix ++ operator, except
  // that the value of the operand is decremented (that is, the value 1 of the
  // appropriate type is subtracted from it).
  const auto& operand = postfix_expr.operand;
  operand->Accept(*this);
  const auto addr = ctx_->TakePrevExprSigil();
  const auto expr = ctx_->CreateNextFuncScopeTempSigil();
  WriteInstr_("{} ={} {} {}", expr, GetRegType(*operand->type),
              GetLoadOp(*operand->type), addr);
  ctx_->RecordPrevExprSigil(expr);

  auto res = ctx_->CreateNextFuncScopeTempSigil();
  const auto arith_op = postfix_expr.op == PostfixOperator::kIncr
                            ? BinaryOperator::kAdd
                            : BinaryOperator::kSub;
  if (const auto* ptr_type = operand->type->As<PtrType>()) {
    WriteInstr_("{} =l {} {}, {}", res, GetBinaryOperator(arith_op), expr,
                ptr_type->base_type().size());
  } else {
    WriteInstr_("{} =w {} {}, 1", res, GetBinaryOperator(arith_op), expr);
    if (operand->type->IsCharacter()) {
      // QBE performs word arithmetic without preserving the 8-bit width of
      // char. Sign-extend the result to normalize its representation.
      const auto trunc = ctx_->CreateNextFuncScopeTempSigil();
      WriteInstr_("{} =w extsb {}", trunc, res);
      res = trunc;
    }
  }
  WriteInstr_("{} {}, {}", GetStoreOp(*operand->type), res, addr);
}

void QbeIrGenerator::Visit(const RecordMemExprNode& mem_expr) {
  mem_expr.expr->Accept(*this);
  auto base_addr = ctx_->TakePrevExprSigil();

  const RecordType* record_type = nullptr;
  if (mem_expr.op == PostfixOperator::kArrow) {
    const auto* ptr_type = mem_expr.expr->type->As<PtrType>();
    assert(ptr_type);
    record_type = ptr_type->base_type().As<RecordType>();
  } else {
    record_type = mem_expr.expr->type->As<RecordType>();
  }

  auto res_addr = ctx_->CreateNextFuncScopeTempSigil();
  WriteInstr_("{} =l add {}, {}", res_addr, base_addr,
              record_type->OffsetOf(mem_expr.id));

  if (mem_expr.IsLvalue() ||
      mem_expr.type->Is<ArrType, FuncType, RecordType>()) {
    ctx_->RecordPrevExprSigil(std::move(res_addr));
    return;
  }

  auto res = ctx_->CreateNextFuncScopeTempSigil();
  WriteInstr_("{} ={} {} {}", res, GetRegType(*mem_expr.type),
              GetLoadOp(*mem_expr.type), res_addr);
  ctx_->RecordPrevExprSigil(std::move(res));
}

void QbeIrGenerator::Visit(const UnaryExprNode& unary_expr) {
  if (const auto* operand =
          std::get_if<NonNullUniquePtr<ExprNode>>(&unary_expr.operand)) {
    (*operand)->Accept(*this);
  }

  switch (unary_expr.op) {
    case UnaryOperator::kIncr:
    case UnaryOperator::kDecr: {
      // Equivalent to i += 1 or i -= 1.
      // `operand` is an lvalue, so `Accept` produced its address once.
      auto addr = ctx_->TakePrevExprSigil();
      const auto& operand =
          *std::get<NonNullUniquePtr<ExprNode>>(unary_expr.operand);
      const auto expr = ctx_->CreateNextFuncScopeTempSigil();
      WriteInstr_("{} ={} {} {}", expr, GetRegType(*operand.type),
                  GetLoadOp(*operand.type), addr);

      auto res = ctx_->CreateNextFuncScopeTempSigil();
      const auto arith_op = unary_expr.op == UnaryOperator::kIncr
                                ? BinaryOperator::kAdd
                                : BinaryOperator::kSub;
      if (const auto* ptr_type = operand.type->As<PtrType>()) {
        WriteInstr_("{} =l {} {}, {}", res, GetBinaryOperator(arith_op), expr,
                    ptr_type->base_type().size());
      } else {
        WriteInstr_("{} =w {} {}, 1", res, GetBinaryOperator(arith_op), expr);
        if (operand.type->IsCharacter()) {
          const auto trunc = ctx_->CreateNextFuncScopeTempSigil();
          WriteInstr_("{} =w extsb {}", trunc, res);
          res = trunc;
        }
      }

      WriteInstr_("{} {}, {}", GetStoreOp(*operand.type), res, addr);
      ctx_->RecordPrevExprSigil(std::move(res));
    } break;
    case UnaryOperator::kPos:
      // Do nothing.
      break;
    case UnaryOperator::kNeg: {
      const auto expr = ctx_->TakePrevExprSigil();
      auto res = ctx_->CreateNextFuncScopeTempSigil();
      WriteInstr_("{} =w neg {}", res, expr);
      ctx_->RecordPrevExprSigil(std::move(res));
    } break;
    case UnaryOperator::kNot: {
      // Is 0 if the value of its operand compares unequal to 0, 1 if the value
      // of its operand compares equal to 0.
      // The expression !E is equivalent to (0 == E).
      const auto expr = ctx_->TakePrevExprSigil();
      auto res = ctx_->CreateNextFuncScopeTempSigil();
      WriteInstr_("{} =w {} {}, 0", res, GetBinaryOperator(BinaryOperator::kEq),
                  expr);
      ctx_->RecordPrevExprSigil(std::move(res));
    } break;
    case UnaryOperator::kBitComp: {
      const auto expr = ctx_->TakePrevExprSigil();
      auto res = ctx_->CreateNextFuncScopeTempSigil();
      // Exclusive or with all ones to flip the bits.
      WriteInstr_("{} =w xor {}, -1", res, expr);
      ctx_->RecordPrevExprSigil(std::move(res));
    } break;
    case UnaryOperator::kAddr: {
      // `operand` is an lvalue (or function designator), so `Accept` already
      // recorded its address.
    } break;
    case UnaryOperator::kDeref: {
      const auto& operand_type =
          std::get<NonNullUniquePtr<ExprNode>>(unary_expr.operand)->type;
      if (operand_type->IsFuncPtr()) {
        // No-op; the function itself also evaluates to the address.
        break;
      }

      auto reg = ctx_->TakePrevExprSigil();
      if (unary_expr.IsLvalue() ||
          unary_expr.type->Is<ArrType, FuncType, RecordType>()) {
        ctx_->RecordPrevExprSigil(std::move(reg));
        break;
      }

      auto res = ctx_->CreateNextFuncScopeTempSigil();
      // The result might yet be another pointer if the operand is a pointer to
      // a pointer.
      WriteInstr_("{} ={} {} {}", res, GetRegType(*unary_expr.type),
                  GetLoadOp(*unary_expr.type), reg);
      ctx_->RecordPrevExprSigil(std::move(res));
    } break;
    case UnaryOperator::kSizeof: {
      auto res = ctx_->CreateNextFuncScopeTempSigil();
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
      ctx_->RecordPrevExprSigil(Sigil::CreateIntegerConstant(
          static_cast<std::int64_t>(operand_type.size())));
    } break;
    default:
      break;
  }
}

void QbeIrGenerator::Visit(const CastExprNode& cast_expr) {
  cast_expr.expr->Accept(*this);

  const auto& src = cast_expr.expr->type->Decay();
  const auto& dst = cast_expr.type->Decay();
  if (dst->Is<VoidType>()) {
    if (!src->Is<VoidType>()) {
      (void)ctx_->TakePrevExprSigil();
    }
    return;
  }

  // Is a cast to the same type or a decay cast.
  if (src->IsEqual(*dst)) {
    return;
  }

  auto val = ctx_->TakePrevExprSigil();

  if (src->IsInteger() && dst->IsInteger()) {
    const auto src_bytes = src->size();
    const auto dst_bytes = dst->size();
    if (src_bytes < dst_bytes) {
      auto res = ctx_->CreateNextFuncScopeTempSigil();
      if (src->IsSigned()) {
        WriteInstr_("{} ={} extsb {}", res, GetRegType(*dst), val);
      } else {
        WriteInstr_("{} ={} extub {}", res, GetRegType(*dst), val);
      }
      ctx_->RecordPrevExprSigil(std::move(res));
    } else {
      // Truncation are handled implicitly.
      ctx_->RecordPrevExprSigil(std::move(val));
    }
    return;
  }

  // Extend non-pointer integer values to 64 bits when converting them to
  // pointers.
  if (src->IsInteger() && dst->Is<PtrType>()) {
    auto res = ctx_->CreateNextFuncScopeTempSigil();
    const auto* ext_op = cast_expr.expr->type->IsUnsigned() ? "extuw" : "extsw";
    WriteInstr_("{} =l {} {}", res, ext_op, val);
    ctx_->RecordPrevExprSigil(std::move(res));
    return;
  }
  if (src->Is<PtrType>() && dst->IsInteger()) {
    auto res = ctx_->CreateNextFuncScopeTempSigil();
    WriteInstr_("{} =w copy {}", res, val);
    ctx_->RecordPrevExprSigil(std::move(res));
    return;
  }
  if (src->Is<PtrType>() && dst->Is<PtrType>()) {
    ctx_->RecordPrevExprSigil(std::move(val));
    return;
  }
  assert(false);
}

void QbeIrGenerator::Visit(const BinaryExprNode& bin_expr) {
  auto lhs_op_rhs = [&]() {
    auto res = ctx_->CreateNextFuncScopeTempSigil();
    bin_expr.lhs->Accept(*this);
    const auto lhs = ctx_->TakePrevExprSigil();
    bin_expr.rhs->Accept(*this);
    const auto rhs = ctx_->TakePrevExprSigil();
    const bool is_unsigned =
        bin_expr.lhs->type->IsUnsigned() || bin_expr.type->IsUnsigned();
    WriteInstr_("{} =w {} {}, {}", res,
                GetBinaryOperator(bin_expr.op, is_unsigned), lhs, rhs);
    ctx_->RecordPrevExprSigil(std::move(res));
  };
  switch (bin_expr.op) {
    case BinaryOperator::kComma: {
      // For the comma operator, the value of its left operand is not used and
      // can be eliminated if it has no side effects or if its definition is
      // immediately dead. However, we leave these optimizations to QBE.
      bin_expr.lhs->Accept(*this);
      if (!bin_expr.lhs->type->Is<VoidType>()) {
        (void)ctx_->TakePrevExprSigil();
      }
      bin_expr.rhs->Accept(*this);
      if (!bin_expr.rhs->type->Is<VoidType>()) {
        auto rhs = ctx_->TakePrevExprSigil();
        ctx_->RecordPrevExprSigil(std::move(rhs));
      }
    } break;

    case BinaryOperator::kLand:
    case BinaryOperator::kLor: {
      // Due to the lack of direct support for logical operators in QBE, we
      // implement logical expressions using comparison and jump instructions.

      // The && operator shall yield 1 if both of its operands compare unequal
      // to 0; otherwise, it yields 0; The || operator shall yield 1 if either
      // of its operands compare unequal to 0; otherwise, it yields 0.
      const int label_num = ctx_->NextLabelNum();
      const auto rhs_label = Sigil::CreateBlockLabel("logic_rhs", label_num);
      // Early exit after evaluating the first operand.
      const auto short_circuit_label =
          Sigil::CreateBlockLabel("short_circuit", label_num);
      const auto end_label = Sigil::CreateBlockLabel("logic_end", label_num);
      const auto lhs_res = ctx_->CreateNextFuncScopeTempSigil();
      // (&& operator) If the first operand compares equal to 0, the second
      // operand is not evaluated. (|| operator)  If the first operand compares
      // unequal to 0, the second operand is not evaluated.
      bin_expr.lhs->Accept(*this);
      const auto lhs = ctx_->TakePrevExprSigil();
      WriteInstr_("{} =w {} {}, 0", lhs_res,
                  bin_expr.op == BinaryOperator::kLand
                      ? GetBinaryOperator(BinaryOperator::kNeq)
                      : GetBinaryOperator(BinaryOperator::kEq),
                  lhs);
      WriteInstr_("jnz {}, {}, {}", lhs_res, rhs_label, short_circuit_label);
      WriteLabel_(rhs_label);
      auto res = ctx_->CreateNextFuncScopeTempSigil();
      bin_expr.rhs->Accept(*this);
      const auto rhs = ctx_->TakePrevExprSigil();
      WriteInstr_("{} =w {} {}, 0", res,
                  GetBinaryOperator(BinaryOperator::kNeq), rhs);
      WriteInstr_("jmp {}", end_label);
      WriteLabel_(short_circuit_label);
      WriteInstr_("{} =w copy {}", res,
                  bin_expr.op == BinaryOperator::kLand ? 0 : 1);
      WriteLabel_(end_label);
      ctx_->RecordPrevExprSigil(std::move(res));
    } break;
    case BinaryOperator::kAdd: {
      const auto* lhs = bin_expr.lhs.get();
      const auto* rhs = bin_expr.rhs.get();
      // Is pointer arithmetic: (int + ptr) or (ptr + int).
      if (lhs->type->Is<PtrType>() || rhs->type->Is<PtrType>()) {
        // Normalize pointer to lhs.
        if (rhs->type->Is<PtrType>()) {
          std::swap(lhs, rhs);
        }
        lhs->Accept(*this);
        const auto ptr = ctx_->TakePrevExprSigil();
        rhs->Accept(*this);
        const auto index = ctx_->TakePrevExprSigil();
        const auto ext_index = ctx_->CreateNextFuncScopeTempSigil();
        WriteInstr_("{} =l extsw {}", ext_index, index);

        const auto offset = ctx_->CreateNextFuncScopeTempSigil();
        const auto base_size = lhs->type->As<PtrType>()->base_type().size();
        WriteInstr_("{} =l mul {}, {}", offset, ext_index, base_size);
        auto res = ctx_->CreateNextFuncScopeTempSigil();
        WriteInstr_("{} =l {} {}, {}", res, GetBinaryOperator(bin_expr.op), ptr,
                    offset);
        ctx_->RecordPrevExprSigil(std::move(res));
        break;
      }

      lhs_op_rhs();
    } break;
    case BinaryOperator::kSub: {
      const auto* lhs = bin_expr.lhs.get();
      const auto* rhs = bin_expr.rhs.get();
      // Is pointer arithmetic.
      if (const auto* lhs_ptr_type = lhs->type->As<PtrType>()) {
        // Handle (ptr - int).
        if (rhs->type->IsInteger()) {
          lhs->Accept(*this);
          const auto ptr = ctx_->TakePrevExprSigil();
          rhs->Accept(*this);
          const auto index = ctx_->TakePrevExprSigil();
          const auto ext_index = ctx_->CreateNextFuncScopeTempSigil();
          WriteInstr_("{} =l extsw {}", ext_index, index);

          const auto offset = ctx_->CreateNextFuncScopeTempSigil();
          WriteInstr_("{} =l mul {}, {}", offset, ext_index,
                      lhs_ptr_type->base_type().size());
          auto res = ctx_->CreateNextFuncScopeTempSigil();
          WriteInstr_("{} =l {} {}, {}", res, GetBinaryOperator(bin_expr.op),
                      ptr, offset);
          ctx_->RecordPrevExprSigil(std::move(res));
          break;
        }
        // Handle (ptr - ptr).
        if (rhs->type->Is<PtrType>()) {
          // [addr(lhs) - addr(rhs)] / base_size
          lhs->Accept(*this);
          const auto lhs_addr = ctx_->TakePrevExprSigil();
          rhs->Accept(*this);
          const auto rhs_addr = ctx_->TakePrevExprSigil();
          const auto addr_diff = ctx_->CreateNextFuncScopeTempSigil();
          WriteInstr_("{} =l {} {}, {}", addr_diff,
                      GetBinaryOperator(bin_expr.op), lhs_addr, rhs_addr);
          auto res = ctx_->CreateNextFuncScopeTempSigil();
          WriteInstr_("{} =l {} {}, {}", res,
                      GetBinaryOperator(BinaryOperator::kDiv), addr_diff,
                      lhs_ptr_type->base_type().size());
          ctx_->RecordPrevExprSigil(std::move(res));
          break;
        }
        assert(false);
      }

      lhs_op_rhs();
    } break;
    default:
      lhs_op_rhs();
  }
}

void QbeIrGenerator::Visit(const SimpleAssignmentExprNode& assign_expr) {
  assign_expr.lhs->Accept(*this);
  auto lhs_addr = ctx_->TakePrevExprSigil();
  if (assign_expr.type->Is<RecordType>()) {
    // C structs are trivially copyable through memcpy.
    Memcpy_(lhs_addr, *assign_expr.rhs);
    ctx_->RecordPrevExprSigil(std::move(lhs_addr));
  } else {
    assign_expr.rhs->Accept(*this);
    auto rhs = ctx_->TakePrevExprSigil();
    WriteInstr_("{} {}, {}", GetStoreOp(*assign_expr.lhs->type), rhs, lhs_addr);
    ctx_->RecordPrevExprSigil(std::move(rhs));
  }
}

Sigil QbeIrGenerator::GetOrCreateAggregateType_(const RecordType& type) {
  // Aggregate types are represented as byte sequences.
  if (!agg_types_.count(type.size())) {
    (void)agg_types_.emplace(
        type.size(),
        Sigil::CreateAggregateType("agg", static_cast<int>(type.size())));
  }
  return agg_types_.at(type.size());
}

std::string QbeIrGenerator::GetParamArgType_(const Type& type) {
  if (const auto* record_type = type.As<RecordType>()) {
    return GetOrCreateAggregateType_(*record_type).Repr();
  }
  return GetRegType(type);
}

void QbeIrGenerator::VWrite_(fmt::string_view format, fmt::format_args args) {
  fmt::vprint(*cur_output_, format, args);
}

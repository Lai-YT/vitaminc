#include "codegen/qbe/ir_generator.hpp"

#include <fmt/core.h>
#include <fmt/ostream.h>

#include <cassert>
#include <cstddef>
#include <functional>
#include <iosfwd>
#include <map>
#include <memory>
#include <optional>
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

// Since compiler-generated sigils are used more frequently, we include them
// directly.
using namespace qbe::compiler_generated;
namespace user_defined = qbe::user_defined;

namespace {

std::string GetBinaryOperator(BinaryOperator op) {
  switch (op) {
    case BinaryOperator::kAdd:
      return "add";
    case BinaryOperator::kSub:
      return "sub";
    case BinaryOperator::kMul:
      return "mul";
    case BinaryOperator::kDiv:
      return "div";
    case BinaryOperator::kMod:
      return "rem";
    // TODO: update comparison instructions with no data type, such as "gt".
    case BinaryOperator::kGt:
      return "csgtw";
    case BinaryOperator::kGte:
      return "csgew";
    case BinaryOperator::kLt:
      return "csltw";
    case BinaryOperator::kLte:
      return "cslew";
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
      return "sar";
    default:
      return "Unknown";
  }
}

/// @brief Every expression generates a temporary. The local number of such
/// temporary should be stored, so can propagate to later uses.
class PrevExprNumRecorder {
 public:
  void RecordPrevExprNum(int num) {
    prev_expr_num_ = num;
  }

  /// @note The local number can only be gotten once. This is to reduce the
  /// possibility of getting obsolete number.
  int TakePrevExprNum() {
    assert(prev_expr_num_ != kNoRecord);
    int tmp = prev_expr_num_;
    prev_expr_num_ = kNoRecord;
    return tmp;
  }

 private:
  static constexpr int kNoRecord = -1;
  int prev_expr_num_ = kNoRecord;
};

/// @brief Format a constant expression as a QBE typed value.
/// @return Formatted QBE value, e.g. "w 4" (word with value 4).
std::string FormatQBEConstant(const ExprNode& init) {
  // TODO: support other types, such as float, long, short
  if (init.type->Is<Int32Type>()) {
    return "w " + std::to_string(*init.int_const_val);
  }
  assert(false);
}

/// @brief Associates a case value expression with its entry label.
struct CaseBlock {
  int value;
  BlockLabel label;
};

/// @brief A switch block consists of multiple cases, an optional default
/// label, and an exit label.
struct SwitchBlock {
  std::vector<CaseBlock> cases{};
  std::optional<BlockLabel> default_label;
  BlockLabel exit_label;

  explicit SwitchBlock(BlockLabel exit_label,
                       std::optional<BlockLabel> default_label = std::nullopt)
      : default_label{std::move(default_label)},
        exit_label{std::move(exit_label)} {}
};

bool IsGlobalObject(const IdentifierReference& id_ref) {
  const auto* declaration =
      std::get_if<std::reference_wrapper<const DeclNode>>(&id_ref);
  return declaration && declaration->get().is_global;
}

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

  int GetNumOfDecl(const DeclNode& decl) const {
    return decl_to_num_.at(&decl);
  }

  int GetNumOfId(const IdentifierReference& id_ref) const {
    const auto* decl =
        std::get_if<std::reference_wrapper<const DeclNode>>(&id_ref);
    assert(decl);
    return GetNumOfDecl(decl->get());
  }

  void SetNumOfDecl(const DeclNode& decl, int num) {
    decl_to_num_[&decl] = num;
  }

  void RecordPrevExprNum(int num) {
    num_recorder_.RecordPrevExprNum(num);
  }
  /// @note The local number can only be gotten once. This is to reduce the
  /// possibility of getting obsolete number.
  int TakePrevExprNum() {
    return num_recorder_.TakePrevExprNum();
  }

  void PushJumpTargetContext(BlockLabel continue_target,
                             BlockLabel break_target) {
    jump_target_ctxs_.push_back(
        {std::move(continue_target), std::move(break_target)});
  }

  const BlockLabel& CurrentContinueTarget() const {
    assert(!jump_target_ctxs_.empty());
    return jump_target_ctxs_.back().continue_target;
  }

  const BlockLabel& CurrentBreakTarget() const {
    assert(!jump_target_ctxs_.empty());
    return jump_target_ctxs_.back().break_target;
  }

  void PopJumpTargetContext() {
    assert(!jump_target_ctxs_.empty());
    jump_target_ctxs_.pop_back();
  }

  void SetReturnTarget(BlockLabel target, int value_addr_num) {
    return_target_ = std::move(target);
    return_value_addr_num_ = value_addr_num;
  }

  const BlockLabel& CurrentReturnTarget() const {
    assert(return_target_);
    return *return_target_;
  }

  int CurrentReturnValueAddrNum() const {
    assert(return_value_addr_num_);
    return *return_value_addr_num_;
  }

  /// @brief Clears values collected for the next record designator.
  void ClearRecordDesignatorValues() {
    record_des_vals_.clear();
  }

  std::size_t RecordDesignatorValueCount() const {
    return record_des_vals_.size();
  }

  void AddRecordDesignatorValue(std::variant<std::string, int> val) {
    record_des_vals_.push_back(std::move(val));
  }

  /// @param i Zero-based index of the designator value.
  const std::variant<std::string, int>& GetRecordDesignatorValue(
      std::size_t i) const {
    return record_des_vals_.at(i);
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

  PrevExprNumRecorder num_recorder_{};

  std::map<const DeclNode*, int> decl_to_num_{};

  struct JumpTargetContext {
    BlockLabel continue_target;
    BlockLabel break_target;
  };

  /// @note Blocks that allows jumping within or out of it should add its labels
  /// to this list.
  std::vector<JumpTargetContext> jump_target_ctxs_{};
  std::optional<BlockLabel> return_target_;
  std::optional<int> return_value_addr_num_;

  /// @note Designator values that allows struct and union to designate the
  /// correct member or index for initialization.
  std::vector<std::variant<std::string, int>> record_des_vals_{};

  /// @brief The shared states passed around during the generation of a switch.
  /// @note To allow nested switch statements, the information is stacked.
  std::vector<SwitchBlock> switch_blocks_{};
};

QbeIrGenerator::QbeIrGenerator(std::ostream& output)
    : output_{output}, ctx_{std::make_unique<QbeContext>()} {}

QbeIrGenerator::~QbeIrGenerator() = default;

void QbeIrGenerator::Visit(const DeclStmtNode& decl_stmt) {
  for (const auto& decl : decl_stmt.decls) {
    decl->Accept(*this);
  }
}

void QbeIrGenerator::Visit(const VarDeclNode& decl) {
  if (decl.is_global) {
    // TODO: support different data types.
    if (decl.init) {
      Write_("export data {} = align {} {{ {} }}\n",
             user_defined::GlobalPointer{decl.id}, decl.type->size(),
             FormatQBEConstant(*decl.init));
    } else {
      // `z` in QBE stands for allocating n bytes of memory space.
      Write_("export data {0} = align {1} {{ z {1} }}\n",
             user_defined::GlobalPointer{decl.id}, decl.type->size());
    }
  } else {
    int id_num = ctx_->NextLocalNum();
    WriteInstr_("{0} =l alloc{1} {1}", FuncScopeTemp{id_num},
                decl.type->size());
    if (decl.init) {
      decl.init->Accept(*this);
      int init_num = ctx_->TakePrevExprNum();
      if (decl.init->type->Is<PtrType, FuncType>()) {
        WriteInstr_("storel {}, {}", FuncScopeTemp{init_num},
                    FuncScopeTemp{id_num});
      } else {
        WriteInstr_("storew {}, {}", FuncScopeTemp{init_num},
                    FuncScopeTemp{id_num});
      }
    }
    // Set up the number of the id so we know were to load it back.
    ctx_->SetNumOfDecl(decl, id_num);
  }
}

void QbeIrGenerator::Visit(const ArrDeclNode& arr_decl) {
  const auto* arr_type = arr_decl.type->As<ArrType>();
  assert(arr_type);
  auto arr_inits = std::vector<const InitExprNode*>(arr_type->len(), nullptr);
  auto next_index = std::size_t{0};
  for (const auto& arr_init : arr_decl.init_list) {
    auto index = next_index;
    if (!arr_init->des.empty()) {
      assert(arr_init->des.size() == 1);
      const auto* arr_des =
          dynamic_cast<const ArrDesNode*>(arr_init->des.front().get());
      assert(arr_des && arr_des->index->int_const_val);
      index = static_cast<std::size_t>(*arr_des->index->int_const_val);
    }
    arr_inits.at(index) = arr_init.get();
    next_index = index + 1;
  }

  if (arr_decl.is_global) {
    Write_("export data {} = align {} {{ ",
           user_defined::GlobalPointer{arr_decl.id},
           arr_type->element_type().size());
    for (auto i = std::size_t{0}; i < arr_type->len(); ++i) {
      const auto& arr_init = arr_inits.at(i);
      if (arr_init) {
        Write_("{}", FormatQBEConstant(*arr_init));
      } else if (arr_decl.init_list.empty()) {
        Write_("z {}", arr_type->element_type().size());
      } else {
        Write_("w 0");
      }
      if (i != arr_type->len() - 1) {
        Write_(", ");
      }
    }
    Write_(" }}\n");
  } else {
    int base_addr_num = ctx_->NextLocalNum();
    auto element_size = arr_type->element_type().size();
    WriteInstr_("{} =l alloc{} {}", FuncScopeTemp{base_addr_num}, element_size,
                arr_decl.type->size());
    ctx_->SetNumOfDecl(arr_decl, base_addr_num);

    // NOTE: Compiler will not set elements to 0 if `init_len` is 0.
    // 6.7.9 Initialization
    // 10. If an object that has automatic storage duration is not initialized
    // explicitly, its value is indeterminate.
    for (auto i = std::size_t{0}, e = arr_type->len();
         i < e && !arr_decl.init_list.empty(); ++i) {
      if (arr_inits.at(i)) {
        arr_inits.at(i)->expr->Accept(*this);
      }

      const int offset = ctx_->NextLocalNum();
      WriteInstr_("{} =l extsw {}", FuncScopeTemp{offset}, i * element_size);

      // res_addr = base_addr + offset
      const int res_addr_num = ctx_->NextLocalNum();
      WriteInstr_("{} =l add {}, {}", FuncScopeTemp{res_addr_num},
                  FuncScopeTemp{base_addr_num}, FuncScopeTemp{offset});

      if (arr_inits.at(i)) {
        int init_val_num = ctx_->TakePrevExprNum();
        WriteInstr_("storew {}, {}", FuncScopeTemp{init_val_num},
                    FuncScopeTemp{res_addr_num});
      } else {
        // set remaining elements as 0
        WriteInstr_("storew 0, {}", FuncScopeTemp{res_addr_num});
      }
    }
  }
}

void QbeIrGenerator::Visit(const RecordDeclNode& record_decl) {
  /* Do nothing because this node only declares a type. */
}

void QbeIrGenerator::Visit(const FieldNode& field) {
  /* Do nothing because this node only declares a member type in a record. */
}

void QbeIrGenerator::Memcpy_(int dst_addr_num, const ExprNode& expr) {
  const auto src_addr_num = GenerateLValueAddress_(expr);
  WriteInstr_("blit {}, {}, {}", FuncScopeTemp{src_addr_num},
              FuncScopeTemp{dst_addr_num}, expr.type->size());
}

namespace {

std::size_t GetInitIndex(const RecordType& record_type,
                         const InitExprNode& init, std::size_t default_index) {
  if (init.des.empty()) {
    return default_index;
  }

  // TODO: Support array index and nested designators.
  // NOTE: Only identifier designators are supported for now.
  assert(init.des.size() == 1);
  const auto* id_des = dynamic_cast<IdDesNode*>(init.des.front().get());
  assert(id_des);

  const auto& fields = record_type.fields();
  for (auto i = std::size_t{0}; i < fields.size(); ++i) {
    if (fields.at(i)->id == id_des->id) {
      return i;
    }
  }
  assert(0);
}

}  // namespace

void QbeIrGenerator::Visit(const RecordVarDeclNode& record_var_decl) {
  const auto* record_type = record_var_decl.type->As<RecordType>();
  assert(record_type);
  if (record_var_decl.is_global) {
    const auto* inits = std::get_if<std::vector<std::unique_ptr<InitExprNode>>>(
        &record_var_decl.inits);
    assert(inits);
    // TODO: Constant expressions are assumed to be int.
    std::vector<ExprNode*> init_values(record_type->SlotCount(), nullptr);
    for (auto i = std::size_t{0};
         i < record_type->SlotCount() && i < inits->size(); ++i) {
      // TODO: consider the case for union when there are multiple designators.
      const auto& init = inits->at(i);
      auto init_index = GetInitIndex(*record_type, *init, i);
      init_values.at(init_index) = init->expr.get();
    }
    // TODO: alignment
    Write_("export data {} = align 4 {{ ",
           user_defined::GlobalPointer{record_var_decl.id});
    for (auto i = std::size_t{0}; i < record_type->SlotCount(); ++i) {
      const auto* init_val = init_values.at(i);
      if (init_val) {
        Write_("{}", FormatQBEConstant(*init_val));
      } else {
        Write_("z {}", record_type->fields().at(i)->type->size());
      }
      if (i != record_type->SlotCount() - 1) {
        Write_(", ");
      }
    }
    Write_(" }}\n");
    return;
  }

  const auto base_addr = ctx_->NextLocalNum();
  // TODO: support different data types. We have `int` type for now.
  WriteInstr_("{} =l alloc4 {}", FuncScopeTemp{base_addr},
              record_var_decl.type->size());
  ctx_->SetNumOfDecl(record_var_decl, base_addr);

  if (const auto* init =
          std::get_if<std::unique_ptr<ExprNode>>(&record_var_decl.inits)) {
    // C structs are trivially copyable through memcpy.
    Memcpy_(base_addr, **init);
    return;
  }

  const auto& inits = std::get<std::vector<std::unique_ptr<InitExprNode>>>(
      record_var_decl.inits);

  if (record_type->Is<UnionType>()) {
    // Only the selected union member is initialized. All members share
    // the same starting address, regardless of their member indices.
    if (!inits.empty()) {
      const auto& init = inits.front();

      init->Accept(*this);
      const auto init_num = ctx_->TakePrevExprNum();

      const auto init_index = GetInitIndex(*record_type, *init, 0);
      const auto offset = record_type->OffsetOf(init_index);

      // res_addr = base_addr + offset
      const int res_addr_num = ctx_->NextLocalNum();
      WriteInstr_("{} =l add {}, {}", FuncScopeTemp{res_addr_num},
                  FuncScopeTemp{base_addr}, offset);
      if (init->type->Is<RecordType>()) {
        Memcpy_(res_addr_num, *init->expr);
      } else if (init->type->Is<PtrType>()) {
        WriteInstr_("storel {}, {}", FuncScopeTemp{init_num},
                    FuncScopeTemp{res_addr_num});
      } else {
        WriteInstr_("storew {}, {}", FuncScopeTemp{init_num},
                    FuncScopeTemp{res_addr_num});
      }
    }
    return;
  }
  // Only initialize members within the record's slot count.
  for (auto i = std::size_t{0};
       i < record_type->SlotCount() && i < inits.size(); ++i) {
    const auto& init = inits.at(i);

    init->Accept(*this);
    const auto init_num = ctx_->TakePrevExprNum();
    const auto init_index = GetInitIndex(*record_type, *init, i);

    const auto offset = record_type->OffsetOf(init_index);

    // res_addr = base_addr + offset
    const int res_addr_num = ctx_->NextLocalNum();
    WriteInstr_("{} =l add {}, {}", FuncScopeTemp{res_addr_num},
                FuncScopeTemp{base_addr}, offset);
    if (init->type->Is<RecordType>()) {
      Memcpy_(res_addr_num, *init->expr);
    } else if (init->type->Is<PtrType>()) {
      WriteInstr_("storel {}, {}", FuncScopeTemp{init_num},
                  FuncScopeTemp{res_addr_num});
    } else {
      WriteInstr_("storew {}, {}", FuncScopeTemp{init_num},
                  FuncScopeTemp{res_addr_num});
    }
  }
}

void QbeIrGenerator::Visit(const FuncDeclNode& func_decl) {
  if (!func_decl.is_definition) {
    // Function declaration is not required in QBE IR.
    return;
  }

  int label_num = ctx_->NextLabelNum();
  // Parameter allocations go after the start label and before the body.
  auto start_label = BlockLabel{"start", label_num};
  auto body_label = BlockLabel{"body", label_num};
  // NOTE: A `ret` instuction is required to always be followed by `}`.
  // The `return` statement cannot emit a `ret` directly but instead, jump to
  // this label.
  auto ret_label = BlockLabel{"ret", label_num};

  Write_("export\n");
  Write_("function w ${}(", func_decl.id);
  for (const auto& parameter : func_decl.parameters) {
    parameter->Accept(*this);
    if (parameter != func_decl.parameters.back()) {
      Write_(", ");
    }
  }
  if (func_decl.type->As<FuncType>()->IsVariadic()) {
    Write_(", ...");
  }
  Write_(") {{\n");
  WriteLabel_(start_label);
  // Allocate a return-value slot for return statement(s) to place value in.
  const int ret_val_addr_num = ctx_->NextLocalNum();
  WriteInstr_("{} =l alloc4 4", FuncScopeTemp{ret_val_addr_num});
  ctx_->SetReturnTarget(ret_label, ret_val_addr_num);
  AllocMemForParams_(func_decl.parameters);
  WriteLabel_(body_label);
  func_decl.body->Accept(*this);
  WriteLabel_(ret_label);
  const int ret_num = ctx_->NextLocalNum();
  WriteInstr_("{} =w loadw {}", FuncScopeTemp{ret_num},
              FuncScopeTemp{ret_val_addr_num});
  WriteInstr_("ret {}", FuncScopeTemp{ret_num});
  Write_("}}\n");
}

void QbeIrGenerator::Visit(const ParamNode& parameter) {
  int id_num = ctx_->NextLocalNum();
  // TODO: support different data types
  if (parameter.type->Is<PtrType>()) {
    Write_("l %.{}", id_num);
  } else {
    Write_("w %.{}", id_num);
  }
  ctx_->SetNumOfDecl(parameter, id_num);
}

void QbeIrGenerator::AllocMemForParams_(
    const std::vector<std::unique_ptr<ParamNode>>& parameters) {
  for (const auto& parameter : parameters) {
    int id_num = ctx_->GetNumOfDecl(*parameter);
    int reg_num = ctx_->NextLocalNum();
    WriteInstr_("{0} =l alloc{1} {1}", FuncScopeTemp{reg_num},
                parameter->type->size());
    if (parameter->type->Is<PtrType>()) {
      WriteInstr_("storel {}, {}", FuncScopeTemp{id_num},
                  FuncScopeTemp{reg_num});
    } else {
      WriteInstr_("storew {}, {}", FuncScopeTemp{id_num},
                  FuncScopeTemp{reg_num});
    }
    // Update to store the new number.
    ctx_->SetNumOfDecl(*parameter, reg_num);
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
  // Generate the data of builtin functions.
  Write_("data {} = align 1 {{ b \"%d\\012\\000\", }}\n",
         user_defined::GlobalPointer{"__builtin_print_format"});

  for (const auto& extern_decl : trans_unit.extern_decls) {
    extern_decl->Accept(*this);
  }
}

void QbeIrGenerator::Visit(const IfStmtNode& if_stmt) {
  if_stmt.predicate->Accept(*this);
  int predicate_num = ctx_->TakePrevExprNum();
  int label_num = ctx_->NextLabelNum();
  auto then_label = BlockLabel{"if_then", label_num};
  auto else_label = BlockLabel{"if_else", label_num};
  auto end_label = BlockLabel{"if_end", label_num};

  // Jumps to "then" if the predicate is true (non-zero), else jumps to "else".
  // If no "else" exists, falls through to "end".
  // If "else" exists, a second jump is needed after executing "then" to skip
  // it, as the generated code for "else" follows immediately after "then".
  WriteComment_("if");
  Write_("{}jnz {}, {}, ", kIndentStr, FuncScopeTemp{predicate_num},
         then_label);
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
  auto body_label = BlockLabel{label_prefix + "body", label_num};
  auto pred_label = BlockLabel{label_prefix + "pred", label_num};
  auto end_label = BlockLabel{label_prefix + "end", label_num};

  // A while statement's predicate is evaluated "before" the body statement,
  // whereas a do-while statement's predicate is evaluated "after" the body
  // statement. In the generated code for a while statement, there is an
  // unconditional jump at the end of the body to jump back to the predicate.
  // For a do-while statement, it only needs one conditional jump.
  if (!while_stmt.is_do_while) {
    WriteLabel_(pred_label);
    while_stmt.predicate->Accept(*this);
    int predicate_num = ctx_->TakePrevExprNum();
    WriteInstr_("jnz {}, {}, {}", FuncScopeTemp{predicate_num}, body_label,
                end_label);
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
    int predicate_num = ctx_->TakePrevExprNum();
    WriteInstr_("jnz {}, {}, {}", FuncScopeTemp{predicate_num}, body_label,
                end_label);
  }
  WriteLabel_(end_label);
}

void QbeIrGenerator::Visit(const ForStmtNode& for_stmt) {
  int label_num = ctx_->NextLabelNum();

  // A for loop consists of three clauses: loop initialization, predicate, and a
  // step: for (init; pred; step) { body; }

  auto pred_label = BlockLabel{"for_pred", label_num};
  auto body_label = BlockLabel{"for_body", label_num};
  auto step_label = BlockLabel{"for_step", label_num};
  auto end_label = BlockLabel{"for_end", label_num};

  // A for statement's loop initialization is the first clause to execute,
  // whereas a for statement's predicate specifies evaluation made before each
  // iteration. A step is an operation that is performed after each iteration.
  // Skip predicate generation if it is a null expression.
  WriteComment_("loop init");
  for_stmt.loop_init->Accept(*this);
  WriteLabel_(pred_label);
  for_stmt.predicate->Accept(*this);
  if (!dynamic_cast<NullExprNode*>((for_stmt.predicate).get())) {
    int predicate_num = ctx_->TakePrevExprNum();
    WriteInstr_("jnz {}, {}, {}", FuncScopeTemp{predicate_num}, body_label,
                end_label);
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
  ret_stmt.expr->Accept(*this);
  int ret_num = ctx_->TakePrevExprNum();
  WriteInstr_("storew {}, {}", FuncScopeTemp{ret_num},
              FuncScopeTemp{ctx_->CurrentReturnValueAddrNum()});
  WriteInstr_("jmp {}", ctx_->CurrentReturnTarget());
  WriteLabel_(BlockLabel{"after_return", ctx_->NextLabelNum()});
}

void QbeIrGenerator::Visit(const GotoStmtNode& goto_stmt) {
  WriteInstr_("jmp {}", user_defined::BlockLabel{goto_stmt.label});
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
BlockLabel GetNextCondLabel(QbeContext& ctx, bool is_last_cond,
                            const std::optional<BlockLabel>& default_label) {
  if (is_last_cond && default_label) {
    return *default_label;
  }
  if (is_last_cond) {
    return ctx.CurrentSwitchBlock().exit_label;
  }
  return {"switch_cond", ctx.NextLabelNum()};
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
  const auto ctrl_num = ctx_->TakePrevExprNum();
  auto cond_label = BlockLabel{"switch_cond", ctx_->NextLabelNum()};
  WriteInstr_("jmp {}", cond_label);

  ctx_->PushSwitchBlock(
      SwitchBlock{BlockLabel{"switch_exit", ctx_->NextLabelNum()}});
  GenerateCases_(switch_stmt);
  GenerateConditions_(switch_stmt, cond_label, ctrl_num);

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
  WriteLabel_(BlockLabel{"switch_bottom", ctx_->NextLabelNum()});
  WriteInstr_("jmp {}", ctx_->CurrentSwitchBlock().exit_label);
}

void QbeIrGenerator::GenerateConditions_(const SwitchStmtNode& switch_stmt,
                                         const BlockLabel& first_cond_label,
                                         int ctrl_num) {
  auto cond_label = first_cond_label;
  for (auto i = std::size_t{0}, e = ctx_->CurrentSwitchBlock().cases.size();
       i < e; ++i) {
    WriteLabel_(cond_label);
    const auto& case_block = ctx_->CurrentSwitchBlock().cases.at(i);
    const auto expr_num = ctx_->NextLocalNum();
    WriteInstr_("{} =w copy {}", FuncScopeTemp{expr_num}, case_block.value);
    const auto match_num = ctx_->NextLocalNum();
    WriteInstr_("{} =w ceqw {}, {}", FuncScopeTemp{match_num},
                FuncScopeTemp{ctrl_num}, FuncScopeTemp{expr_num});
    const auto is_last_cond = i == e - 1;
    cond_label = GetNextCondLabel(*ctx_, is_last_cond,
                                  ctx_->CurrentSwitchBlock().default_label);
    WriteInstr_("jnz {}, {}, {}", FuncScopeTemp{match_num}, case_block.label,
                cond_label);
  }
}

void QbeIrGenerator::Visit(const IdLabeledStmtNode& id_labeled_stmt) {
  WriteLabel_(user_defined::BlockLabel{id_labeled_stmt.label});
  id_labeled_stmt.stmt->Accept(*this);
}

void QbeIrGenerator::Visit(const CaseStmtNode& case_stmt) {
  // The evaluation of the case expression is done in the condition part.
  auto case_label = BlockLabel{"switch_case", ctx_->NextLabelNum()};
  WriteLabel_(case_label);
  assert(case_stmt.expr->int_const_val);
  ctx_->CurrentSwitchBlock().cases.push_back(
      CaseBlock{*case_stmt.expr->int_const_val, case_label});
  case_stmt.stmt->Accept(*this);
}

void QbeIrGenerator::Visit(const DefaultStmtNode& default_stmt) {
  auto default_label = BlockLabel{"switch_default", ctx_->NextLabelNum()};
  WriteLabel_(default_label);
  ctx_->CurrentSwitchBlock().default_label = default_label;
  default_stmt.stmt->Accept(*this);
}

void QbeIrGenerator::Visit(const ExprStmtNode& expr_stmt) {
  expr_stmt.expr->Accept(*this);
}

void QbeIrGenerator::Visit(const InitExprNode& init_expr) {
  for (const auto& des : init_expr.des) {
    des->Accept(*this);
  }
  init_expr.expr->Accept(*this);
}

void QbeIrGenerator::Visit(const ArrDesNode& arr_des) {
  assert(arr_des.index->int_const_val);
  ctx_->AddRecordDesignatorValue(*arr_des.index->int_const_val);
}

void QbeIrGenerator::Visit(const IdDesNode& id_des) {
  ctx_->AddRecordDesignatorValue(id_des.id);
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

  if (id_expr.type->Is<ArrType, FuncType>()) {
    const int addr_num = GenerateLValueAddress_(id_expr);
    ctx_->RecordPrevExprNum(addr_num);
    return;
  }

  if (IsGlobalObject(id_expr.id_ref)) {
    int reg_num = ctx_->NextLocalNum();
    if (id_expr.type->Is<PtrType>()) {
      WriteInstr_("{} =l loadl {}", FuncScopeTemp{reg_num},
                  user_defined::GlobalPointer{id_expr.id});
    } else {
      WriteInstr_("{} =w loadw {}", FuncScopeTemp{reg_num},
                  user_defined::GlobalPointer{id_expr.id});
    }
    ctx_->RecordPrevExprNum(reg_num);
  } else {
    /// @brief Plays the role of a "pointer". Its value has to be loaded to
    /// the register before use.
    int id_num = ctx_->GetNumOfId(id_expr.id_ref);
    int reg_num = ctx_->NextLocalNum();
    if (id_expr.type->Is<PtrType>()) {
      WriteInstr_("{} =l loadl {}", FuncScopeTemp{reg_num},
                  FuncScopeTemp{id_num});
    } else {
      WriteInstr_("{} =w loadw {}", FuncScopeTemp{reg_num},
                  FuncScopeTemp{id_num});
    }
    ctx_->RecordPrevExprNum(reg_num);
  }
}

void QbeIrGenerator::Visit(const IntConstExprNode& int_expr) {
  int num = ctx_->NextLocalNum();
  WriteInstr_("{} =w copy {}", FuncScopeTemp{num}, int_expr.val);
  ctx_->RecordPrevExprNum(num);
}

void QbeIrGenerator::Visit(const ArgExprNode& arg_expr) {
  arg_expr.arg->Accept(*this);
}

void QbeIrGenerator::Visit(const ArrSubExprNode& arr_sub_expr) {
  const int res_addr_num = GenerateLValueAddress_(arr_sub_expr);

  // load value from res_addr
  const int res_num = ctx_->NextLocalNum();
  if (arr_sub_expr.type->Is<PtrType, ArrType, FuncType>()) {
    WriteInstr_("{} =l loadl {}", FuncScopeTemp{res_num},
                FuncScopeTemp{res_addr_num});
  } else {
    WriteInstr_("{} =w loadw {}", FuncScopeTemp{res_num},
                FuncScopeTemp{res_addr_num});
  }
  ctx_->RecordPrevExprNum(res_num);
}

void QbeIrGenerator::Visit(const CondExprNode& cond_expr) {
  cond_expr.predicate->Accept(*this);
  const int first_num = ctx_->TakePrevExprNum();
  // The second operand is evaluated only if the first compares unequal to
  // 0; the third operand is evaluated only if the first compares equal to
  // 0; the result is the value of the second or third operand (whichever is
  // evaluated).
  const int label_num = ctx_->NextLabelNum();
  auto second_label = BlockLabel{"cond_second", label_num};
  auto third_label = BlockLabel{"cond_third", label_num};
  auto end_label = BlockLabel{"cond_end", label_num};
  const int first_res = ctx_->NextLocalNum();
  WriteInstr_("{} =w {} {}, 0", FuncScopeTemp{first_res},
              GetBinaryOperator(BinaryOperator::kNeq),
              FuncScopeTemp{first_num});
  WriteInstr_("jnz {}, {}, {}", FuncScopeTemp{first_res}, second_label,
              third_label);
  const int res_num = ctx_->NextLocalNum();
  WriteLabel_(second_label);
  cond_expr.then->Accept(*this);
  const int second_num = ctx_->TakePrevExprNum();
  WriteInstr_("{} =w copy {}", FuncScopeTemp{res_num},
              FuncScopeTemp{second_num});
  WriteInstr_("jmp {}", end_label);
  WriteLabel_(third_label);
  cond_expr.or_else->Accept(*this);
  const int third_num = ctx_->TakePrevExprNum();
  WriteInstr_("{} =w copy {}", FuncScopeTemp{res_num},
              FuncScopeTemp{third_num});
  WriteLabel_(end_label);
  ctx_->RecordPrevExprNum(res_num);
}

void QbeIrGenerator::Visit(const FuncCallExprNode& call_expr) {
  call_expr.func_expr->Accept(*this);
  const int func_num = ctx_->TakePrevExprNum();

  // Evaluate the arguments.
  std::vector<int> arg_nums{};
  for (const auto& arg : call_expr.args) {
    int arg_num = 0;
    if (arg->arg->type->Is<ArrType>()) {
      arg_num = GenerateLValueAddress_(*arg->arg);
    } else {
      arg->Accept(*this);
      arg_num = ctx_->TakePrevExprNum();
    }
    arg_nums.push_back(arg_num);
  }

  const int res_num = ctx_->NextLocalNum();
  Write_(kIndentStr);
  if (const auto* id_expr =
          dynamic_cast<IdExprNode*>(call_expr.func_expr.get());
      id_expr && id_expr->IsBuiltin(BuiltinKind::kPrint)) {
    Write_("{} =w call $printf(", FuncScopeTemp{res_num});
    Write_("l {}, ", user_defined::GlobalPointer{"__builtin_print_format"});
  } else {
    // Call the function through its address.
    Write_("{} =w call {}(", FuncScopeTemp{res_num}, FuncScopeTemp{func_num});
  }
  // Traverse the argument number along with the argument to get the type.
  for (auto i = size_t{0}, e = arg_nums.size(); i < e; ++i) {
    if (call_expr.args.at(i)->type->Is<PtrType>()) {
      Write_("l %.{}", arg_nums.at(i));
    } else {
      Write_("w %.{}", arg_nums.at(i));
    }
    if (i != e - 1) {
      Write_(", ");
    }
  }
  Write_(")\n");
  ctx_->RecordPrevExprNum(res_num);
}

void QbeIrGenerator::Visit(const PostfixArithExprNode& postfix_expr) {
  // The result of the postfix ++ operator is the value of the operand. As a
  // side effect, the value of the operand object is incremented (that is, the
  // value 1 of the appropriate type is added to it).
  // The postfix -- operator is analogous to the postfix ++ operator, except
  // that the value of the operand is decremented (that is, the value 1 of the
  // appropriate type is subtracted from it).
  postfix_expr.operand->Accept(*this);
  const int expr_num = ctx_->TakePrevExprNum();
  ctx_->RecordPrevExprNum(expr_num);

  const int res_num = ctx_->NextLocalNum();
  const auto arith_op = postfix_expr.op == PostfixOperator::kIncr
                            ? BinaryOperator::kAdd
                            : BinaryOperator::kSub;
  if (const auto* ptr_type = postfix_expr.operand->type->As<PtrType>()) {
    WriteInstr_("{} =l {} {}, {}", FuncScopeTemp{res_num},
                GetBinaryOperator(arith_op), FuncScopeTemp{expr_num},
                ptr_type->base_type().size());
  } else {
    WriteInstr_("{} =w {} {}, 1", FuncScopeTemp{res_num},
                GetBinaryOperator(arith_op), FuncScopeTemp{expr_num});
  }
  WriteInstr_("storew {}, {}", FuncScopeTemp{res_num},
              FuncScopeTemp{GenerateLValueAddress_(*postfix_expr.operand)});
}

void QbeIrGenerator::Visit(const RecordMemExprNode& mem_expr) {
  const int res_addr_num = GenerateLValueAddress_(mem_expr);

  const int res_num = ctx_->NextLocalNum();
  if (mem_expr.type->Is<PtrType, ArrType>()) {
    WriteInstr_("{} =l loadl {}", FuncScopeTemp{res_num},
                FuncScopeTemp{res_addr_num});
  } else {
    WriteInstr_("{} =w loadw {}", FuncScopeTemp{res_num},
                FuncScopeTemp{res_addr_num});
  }
  ctx_->RecordPrevExprNum(res_num);
}

void QbeIrGenerator::Visit(const UnaryExprNode& unary_expr) {
  if (const auto* operand =
          std::get_if<std::unique_ptr<ExprNode>>(&unary_expr.operand);
      operand && unary_expr.op != UnaryOperator::kAddr) {
    (*operand)->Accept(*this);
  }

  switch (unary_expr.op) {
    case UnaryOperator::kIncr:
    case UnaryOperator::kDecr: {
      // Equivalent to i += 1 or i -= 1.
      const int expr_num = ctx_->TakePrevExprNum();
      const int res_num = ctx_->NextLocalNum();
      const auto arith_op = unary_expr.op == UnaryOperator::kIncr
                                ? BinaryOperator::kAdd
                                : BinaryOperator::kSub;
      const auto& operand =
          *std::get<std::unique_ptr<ExprNode>>(unary_expr.operand);
      if (const auto* ptr_type = operand.type->As<PtrType>()) {
        WriteInstr_("{} =l {} {}, {}", FuncScopeTemp{res_num},
                    GetBinaryOperator(arith_op), FuncScopeTemp{expr_num},
                    ptr_type->base_type().size());
      } else {
        WriteInstr_("{} =w {} {}, 1", FuncScopeTemp{res_num},
                    GetBinaryOperator(arith_op), FuncScopeTemp{expr_num});
      }
      WriteInstr_("storew {}, {}", FuncScopeTemp{res_num},
                  FuncScopeTemp{GenerateLValueAddress_(operand)});
      ctx_->RecordPrevExprNum(res_num);
    } break;
    case UnaryOperator::kPos:
      // Do nothing.
      break;
    case UnaryOperator::kNeg: {
      const int expr_num = ctx_->TakePrevExprNum();
      const int res_num = ctx_->NextLocalNum();
      WriteInstr_("{} =w neg {}", FuncScopeTemp{res_num},
                  FuncScopeTemp{expr_num});
      ctx_->RecordPrevExprNum(res_num);
    } break;
    case UnaryOperator::kNot: {
      // Is 0 if the value of its operand compares unequal to 0, 1 if the value
      // of its operand compares equal to 0.
      // The expression !E is equivalent to (0 == E).
      const int expr_num = ctx_->TakePrevExprNum();
      const int res_num = ctx_->NextLocalNum();
      WriteInstr_("{} =w {} {}, 0", FuncScopeTemp{res_num},
                  GetBinaryOperator(BinaryOperator::kEq),
                  FuncScopeTemp{expr_num});
      ctx_->RecordPrevExprNum(res_num);
    } break;
    case UnaryOperator::kBitComp: {
      const int expr_num = ctx_->TakePrevExprNum();
      const int res_num = ctx_->NextLocalNum();
      // Exclusive or with all ones to flip the bits.
      WriteInstr_("{} =w xor {}, -1", FuncScopeTemp{res_num},
                  FuncScopeTemp{expr_num});
      ctx_->RecordPrevExprNum(res_num);
    } break;
    case UnaryOperator::kAddr: {
      const auto& operand =
          std::get<std::unique_ptr<ExprNode>>(unary_expr.operand);
      const int addr_num = GenerateLValueAddress_(*operand);
      ctx_->RecordPrevExprNum(addr_num);
    } break;
    case UnaryOperator::kDeref: {
      const auto& operand_type =
          std::get<std::unique_ptr<ExprNode>>(unary_expr.operand)->type;
      // Is function pointer.
      if (const auto* ptr_type = operand_type->As<PtrType>();
          ptr_type && ptr_type->base_type().Is<FuncType>()) {
        // No-op; the function itself also evaluates to the address.
        break;
      }

      // Lhs can use res_num to map to the address, which reg_num currently
      // holds.
      const int reg_num = ctx_->TakePrevExprNum();
      const int res_num = ctx_->NextLocalNum();
      // The result might yet be another pointer if the operand is a pointer to
      // a pointer.
      if (unary_expr.type->Is<PtrType>()) {
        WriteInstr_("{} =l loadl {}", FuncScopeTemp{res_num},
                    FuncScopeTemp{reg_num});
      } else {
        WriteInstr_("{} =w loadw {}", FuncScopeTemp{res_num},
                    FuncScopeTemp{reg_num});
      }
      ctx_->RecordPrevExprNum(res_num);
    } break;
    case UnaryOperator::kSizeof: {
      int res_num = ctx_->NextLocalNum();
      const auto& operand_type = std::visit(
          [](auto&& operand) -> Type& {
            using T = std::decay_t<decltype(operand)>;
            if constexpr (std::is_same_v<T, std::unique_ptr<ExprNode>>) {
              return *operand->type;

            } else if constexpr (std::is_same_v<T, std::unique_ptr<Type>>) {
              return *operand;
            }
          },
          unary_expr.operand);
      WriteInstr_("{} =w copy {}", FuncScopeTemp{res_num}, operand_type.size());
      ctx_->RecordPrevExprNum(res_num);
    } break;
    default:
      break;
  }
}

void QbeIrGenerator::Visit(const BinaryExprNode& bin_expr) {
  auto lhs_op_rhs = [&]() {
    const int num = ctx_->NextLocalNum();
    bin_expr.lhs->Accept(*this);
    const int left_num = ctx_->TakePrevExprNum();
    bin_expr.rhs->Accept(*this);
    const int right_num = ctx_->TakePrevExprNum();
    // TODO: use the correct instruction for specific data type:
    // 1. signed or unsigned: currently only supports signed integers.
    // 2. QBE base data type 'w' | 'l' | 's' | 'd': currently only supports
    // 'w'.
    WriteInstr_("{} =w {} {}, {}", FuncScopeTemp{num},
                GetBinaryOperator(bin_expr.op), FuncScopeTemp{left_num},
                FuncScopeTemp{right_num});
    ctx_->RecordPrevExprNum(num);
  };
  switch (bin_expr.op) {
    case BinaryOperator::kComma: {
      // For the comma operator, the value of its left operand is not used and
      // can be eliminated if it has no side effects or if its definition is
      // immediately dead. However, we leave these optimizations to QBE.
      bin_expr.lhs->Accept(*this);
      (void)ctx_->TakePrevExprNum();
      bin_expr.rhs->Accept(*this);
      const int right_num = ctx_->TakePrevExprNum();
      ctx_->RecordPrevExprNum(right_num);
    } break;

    case BinaryOperator::kLand:
    case BinaryOperator::kLor: {
      // Due to the lack of direct support for logical operators in QBE, we
      // implement logical expressions using comparison and jump instructions.

      // The && operator shall yield 1 if both of its operands compare unequal
      // to 0; otherwise, it yields 0; The || operator shall yield 1 if either
      // of its operands compare unequal to 0; otherwise, it yields 0.
      const int label_num = ctx_->NextLabelNum();
      auto rhs_label = BlockLabel{"logic_rhs", label_num};
      // Early exit after evaluating the first operand.
      auto short_circuit_label = BlockLabel{"short_circuit", label_num};
      auto end_label = BlockLabel{"logic_end", label_num};
      const int left_res = ctx_->NextLocalNum();
      // (&& operator) If the first operand compares equal to 0, the second
      // operand is not evaluated. (|| operator)  If the first operand compares
      // unequal to 0, the second operand is not evaluated.
      bin_expr.lhs->Accept(*this);
      const int left_num = ctx_->TakePrevExprNum();
      WriteInstr_("{} =w {} {}, 0", FuncScopeTemp{left_res},
                  bin_expr.op == BinaryOperator::kLand
                      ? GetBinaryOperator(BinaryOperator::kNeq)
                      : GetBinaryOperator(BinaryOperator::kEq),
                  FuncScopeTemp{left_num});
      WriteInstr_("jnz {}, {}, {}", FuncScopeTemp{left_res}, rhs_label,
                  short_circuit_label);
      WriteLabel_(rhs_label);
      const int res_num = ctx_->NextLocalNum();
      bin_expr.rhs->Accept(*this);
      const int right_num = ctx_->TakePrevExprNum();
      WriteInstr_("{} =w {} {}, 0", FuncScopeTemp{res_num},
                  GetBinaryOperator(BinaryOperator::kNeq),
                  FuncScopeTemp{right_num});
      WriteInstr_("jmp {}", end_label);
      WriteLabel_(short_circuit_label);
      WriteInstr_("{} =w copy {}", FuncScopeTemp{res_num},
                  bin_expr.op == BinaryOperator::kLand ? 0 : 1);
      WriteLabel_(end_label);
      ctx_->RecordPrevExprNum(res_num);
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
        const auto ptr = ctx_->TakePrevExprNum();
        rhs->Accept(*this);
        const auto index = ctx_->TakePrevExprNum();
        const auto ext_index = ctx_->NextLocalNum();
        WriteInstr_("{} =l extsw {}", FuncScopeTemp{ext_index},
                    FuncScopeTemp{index});

        const auto offset = ctx_->NextLocalNum();
        const auto base_size = lhs->type->As<PtrType>()->base_type().size();
        WriteInstr_("{} =l mul {}, {}", FuncScopeTemp{offset},
                    FuncScopeTemp{ext_index}, base_size);
        const auto res = ctx_->NextLocalNum();
        WriteInstr_("{} =l {} {}, {}", FuncScopeTemp{res},
                    GetBinaryOperator(bin_expr.op), FuncScopeTemp{ptr},
                    FuncScopeTemp{offset});
        ctx_->RecordPrevExprNum(res);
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
          const auto ptr = ctx_->TakePrevExprNum();
          rhs->Accept(*this);
          const auto index = ctx_->TakePrevExprNum();
          const auto ext_index = ctx_->NextLocalNum();
          WriteInstr_("{} =l extsw {}", FuncScopeTemp{ext_index},
                      FuncScopeTemp{index});

          const auto offset = ctx_->NextLocalNum();
          WriteInstr_("{} =l mul {}, {}", FuncScopeTemp{offset},
                      FuncScopeTemp{ext_index},
                      lhs_ptr_type->base_type().size());
          const auto res = ctx_->NextLocalNum();
          WriteInstr_("{} =l {} {}, {}", FuncScopeTemp{res},
                      GetBinaryOperator(bin_expr.op), FuncScopeTemp{ptr},
                      FuncScopeTemp{offset});
          ctx_->RecordPrevExprNum(res);
          break;
        }
        // Handle (ptr - ptr).
        if (rhs->type->Is<PtrType>()) {
          // [addr(lhs) - addr(rhs)] / base_size
          lhs->Accept(*this);
          const auto lhs_addr = ctx_->TakePrevExprNum();
          rhs->Accept(*this);
          const auto rhs_addr = ctx_->TakePrevExprNum();
          const auto addr_diff = ctx_->NextLocalNum();
          WriteInstr_("{} =l {} {}, {}", FuncScopeTemp{addr_diff},
                      GetBinaryOperator(bin_expr.op), FuncScopeTemp{lhs_addr},
                      FuncScopeTemp{rhs_addr});
          const auto res = ctx_->NextLocalNum();
          WriteInstr_("{} =l {} {}, {}", FuncScopeTemp{res},
                      GetBinaryOperator(BinaryOperator::kDiv),
                      FuncScopeTemp{addr_diff},
                      lhs_ptr_type->base_type().size());
          ctx_->RecordPrevExprNum(res);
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
  const int lhs_addr_num = GenerateLValueAddress_(*assign_expr.lhs);
  assign_expr.rhs->Accept(*this);
  const int rhs_num = ctx_->TakePrevExprNum();
  if (assign_expr.lhs->type->Is<PtrType>()) {
    WriteInstr_("storel {}, {}", FuncScopeTemp{rhs_num},
                FuncScopeTemp{lhs_addr_num});
  } else {
    WriteInstr_("storew {}, {}", FuncScopeTemp{rhs_num},
                FuncScopeTemp{lhs_addr_num});
  }
  ctx_->RecordPrevExprNum(rhs_num);
}

int QbeIrGenerator::GenerateLValueAddress_(const ExprNode& expr) {
  if (const auto* id_expr = dynamic_cast<const IdExprNode*>(&expr)) {
    if (IsGlobalObject(id_expr->id_ref) || id_expr->type->Is<FuncType>()) {
      const int addr_num = ctx_->NextLocalNum();
      WriteInstr_("{} =l copy {}", FuncScopeTemp{addr_num},
                  user_defined::GlobalPointer{id_expr->id});
      return addr_num;
    }

    if (id_expr->type->Is<ArrType>()) {
      const int addr_num = ctx_->NextLocalNum();
      WriteInstr_("{} =l copy {}", FuncScopeTemp{addr_num},
                  FuncScopeTemp{ctx_->GetNumOfId(id_expr->id_ref)});
      return addr_num;
    }

    return ctx_->GetNumOfId(id_expr->id_ref);
  }

  if (const auto* arr_sub_expr = dynamic_cast<const ArrSubExprNode*>(&expr)) {
    int base_addr_num = 0;
    const Type* element_type = nullptr;
    if (const auto* arr_type = arr_sub_expr->arr->type->As<ArrType>()) {
      base_addr_num = GenerateLValueAddress_(*arr_sub_expr->arr);
      element_type = &arr_type->element_type();
    } else if (const auto* ptr_type = arr_sub_expr->arr->type->As<PtrType>()) {
      arr_sub_expr->arr->Accept(*this);
      base_addr_num = ctx_->TakePrevExprNum();
      element_type = &ptr_type->base_type();
    } else {
      assert(false);
      return 0;
    }

    arr_sub_expr->index->Accept(*this);
    const int index_num = ctx_->TakePrevExprNum();
    const int extended_num = ctx_->NextLocalNum();
    WriteInstr_("{} =l extsw {}", FuncScopeTemp{extended_num},
                FuncScopeTemp{index_num});

    const int offset_num = ctx_->NextLocalNum();
    WriteInstr_("{} =l mul {}, {}", FuncScopeTemp{offset_num},
                FuncScopeTemp{extended_num}, element_type->size());

    const int addr_num = ctx_->NextLocalNum();
    WriteInstr_("{} =l add {}, {}", FuncScopeTemp{addr_num},
                FuncScopeTemp{base_addr_num}, FuncScopeTemp{offset_num});
    return addr_num;
  }

  if (const auto* unary_expr = dynamic_cast<const UnaryExprNode*>(&expr);
      unary_expr && unary_expr->op == UnaryOperator::kDeref) {
    const auto& operand =
        std::get<std::unique_ptr<ExprNode>>(unary_expr->operand);
    operand->Accept(*this);
    return ctx_->TakePrevExprNum();
  }

  if (const auto* mem_expr = dynamic_cast<const RecordMemExprNode*>(&expr)) {
    int base_addr_num = 0;
    const RecordType* record_type = nullptr;
    if (mem_expr->op == PostfixOperator::kArrow) {
      mem_expr->expr->Accept(*this);
      base_addr_num = ctx_->TakePrevExprNum();
      const auto* ptr_type = mem_expr->expr->type->As<PtrType>();
      assert(ptr_type);
      record_type = ptr_type->base_type().As<RecordType>();
    } else {
      base_addr_num = GenerateLValueAddress_(*mem_expr->expr);
      record_type = mem_expr->expr->type->As<RecordType>();
    }

    const int addr_num = ctx_->NextLocalNum();
    WriteInstr_("{} =l add {}, {}", FuncScopeTemp{addr_num},
                FuncScopeTemp{base_addr_num},
                record_type->OffsetOf(mem_expr->id));
    return addr_num;
  }

  assert(false);
  return 0;
}

void QbeIrGenerator::VWrite_(fmt::string_view format, fmt::format_args args) {
  fmt::vprint(output_, format, args);
}

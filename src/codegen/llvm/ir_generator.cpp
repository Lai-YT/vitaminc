#include "codegen/llvm/ir_generator.hpp"

#include <llvm/ADT/ArrayRef.h>
#include <llvm/ADT/STLExtras.h>
#include <llvm/ADT/Twine.h>
#include <llvm/IR/Argument.h>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constant.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/GlobalValue.h>
#include <llvm/IR/GlobalVariable.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/InstrTypes.h>
#include <llvm/IR/Instruction.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Value.h>
#include <llvm/Support/Alignment.h>
#include <llvm/Support/Casting.h>

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "ast/ast.hpp"
#include "support/operator.hpp"
#include "support/type.hpp"

namespace {

/// @throw `std::runtime_error` if there's unrecognized binary operator.
llvm::Instruction::BinaryOps GetBinaryOperator(BinaryOperator op,
                                               bool is_unsigned) {
  switch (op) {
    case BinaryOperator::kAdd:
      return llvm::BinaryOperator::Add;
    case BinaryOperator::kSub:
      return llvm::BinaryOperator::Sub;
    case BinaryOperator::kMul:
      return llvm::BinaryOperator::Mul;
    case BinaryOperator::kDiv:
      return is_unsigned ? llvm::BinaryOperator::UDiv
                         : llvm::BinaryOperator::SDiv;
    case BinaryOperator::kMod:
      return is_unsigned ? llvm::BinaryOperator::URem
                         : llvm::BinaryOperator::SRem;
    case BinaryOperator::kAnd:
      return llvm::BinaryOperator::And;
    case BinaryOperator::kXor:
      return llvm::BinaryOperator::Xor;
    case BinaryOperator::kOr:
      return llvm::BinaryOperator::Or;
    case BinaryOperator::kShl:
      return llvm::BinaryOperator::Shl;
    // NOTE: Arithmetic shift right (AShr) is akin to dividing by a power of two
    // for non-negative numbers. For negatives, it's implementation-defined, so
    // we opt for arithmetic shifting.
    case BinaryOperator::kShr:
      return is_unsigned ? llvm::BinaryOperator::LShr
                         : llvm::BinaryOperator::AShr;
    default:
      throw std::runtime_error{"unrecognized binary operator!"};
  }
}

/// @note Comparison operators are not categorized as operator in LLVM. Thus, we
/// have this helper function to get the predicate of our comparison operator.
/// @throw `std::runtime_error` if there's unrecognized comparison operator.
llvm::CmpInst::Predicate GetCmpPredicate(BinaryOperator op, bool is_unsigned) {
  switch (op) {
    case BinaryOperator::kGt:
      return is_unsigned ? llvm::CmpInst::Predicate::ICMP_UGT
                         : llvm::CmpInst::Predicate::ICMP_SGT;
    case BinaryOperator::kGte:
      return is_unsigned ? llvm::CmpInst::Predicate::ICMP_UGE
                         : llvm::CmpInst::Predicate::ICMP_SGE;
    case BinaryOperator::kLt:
      return is_unsigned ? llvm::CmpInst::Predicate::ICMP_ULT
                         : llvm::CmpInst::Predicate::ICMP_SLT;
    case BinaryOperator::kLte:
      return is_unsigned ? llvm::CmpInst::Predicate::ICMP_ULE
                         : llvm::CmpInst::Predicate::ICMP_SLE;
    case BinaryOperator::kEq:
      return llvm::CmpInst::Predicate::ICMP_EQ;
    case BinaryOperator::kNeq:
      return llvm::CmpInst::Predicate::ICMP_NE;
    default:
      throw std::runtime_error{"unrecognized comparison operator!"};
  }
}

auto decl_to_val  // NOLINT(cppcoreguidelines-avoid-non-const-global-variables):
                  // Accessible only within this translation unit; declaring as
                  // a data member introduces unnecessary dependency.
    = std::map<const DeclNode*, llvm::Value*>{};

const DeclNode& GetDecl(const IdentifierReference& id_ref) {
  const auto* decl =
      std::get_if<std::reference_wrapper<const DeclNode>>(&id_ref);
  assert(decl);
  return decl->get();
}

bool IsGlobalObject(const IdentifierReference& id_ref) {
  const auto* decl =
      std::get_if<std::reference_wrapper<const DeclNode>>(&id_ref);
  return decl && decl->get().is_global;
}

/// @brief Every expression generates a LLVM object that is the subclass of
/// `llvm::Value`. This object is stored, so we can propagate to later use.
class PrevValueRecorder {
 public:
  void Record(llvm::Value* val) {
    prev_val_ = val;
  }

  llvm::Value* ValOfPrevExpr() {
    assert(prev_val_);
    return prev_val_;
  }

 private:
  llvm::Value* prev_val_ = nullptr;
};

auto
    val_recorder  // NOLINT(cppcoreguidelines-avoid-non-const-global-variables):
                  // Accessible only within this translation unit; declaring as
                  // a data member introduces unnecessary dependency.
    = PrevValueRecorder{};

struct LabelInfo {
  llvm::BasicBlock* entry;
  llvm::BasicBlock* exit;
  /// @brief This vector stores every `case` and `default` basic blocks of
  /// a switch case.
  /// The first element of a pair is the expression value
  /// of a case statement. It will be a `nullptr` if this is a default case.
  /// The second element of a pair is the label's basic block.
  std::vector<std::pair<llvm::Value*, llvm::BasicBlock*>> cases{};
};

/// @note Blocks that allows jumping within or out of it should add its labels
/// to this list.
auto
    labels_of_jumpable_blocks  // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)
    = std::vector<LabelInfo>{};

}  // namespace

void LLVMIRGenerator::Visit(const DeclStmtNode& decl_stmt) {
  for (const auto& decl : decl_stmt.decls) {
    decl->Accept(*this);
  }
}

llvm::Constant* LLVMIRGenerator::GenerateInitializers_(const Type& type,
                                                       ExprNode& init,
                                                       llvm::Value* addr) {
  const bool is_global = !addr;
  auto* llvm_type = builder_helper_.GetOrCreateLLVMType(type);

  if (const auto* init_list = dynamic_cast<InitListExprNode*>(&init)) {
    const auto& inits = init_list->inits;

    if (const auto* arr_type = type.As<ArrType>()) {
      if (arr_type->element_type().Is<CharType>() && inits.size() == 1 &&
          dynamic_cast<StrLiteralExprNode*>(inits.front().get())) {
        return GenerateInitializers_(type, *inits.front(), addr);
      }
      auto* elem_type =
          builder_helper_.GetOrCreateLLVMType(arr_type->element_type());

      // For global initialization.
      auto elems = std::vector<llvm::Constant*>{};

      for (auto i = std::size_t{0}; i < inits.size() && i < arr_type->len();
           ++i) {
        llvm::Value* elem_addr = nullptr;
        if (!is_global) {
          elem_addr =
              builder_.CreateConstInBoundsGEP2_32(llvm_type, addr, 0, i);
        }
        auto* elem = GenerateInitializers_(arr_type->element_type(),
                                           *inits.at(i), elem_addr);
        if (is_global) {
          assert(elem);
          elems.push_back(elem);
        }
      }
      // Fill omitted elements with zero.
      auto* zero = llvm::Constant::getNullValue(elem_type);
      for (auto i = inits.size(); i < arr_type->len(); ++i) {
        // A global array is always initialized to 0,
        // but a local array remains uninitialized if no values are provided.
        if (is_global) {
          elems.push_back(zero);
        } else if (!inits.empty()) {
          auto* elem_addr =
              builder_.CreateConstInBoundsGEP2_32(llvm_type, addr, 0, i);
          builder_.CreateStore(zero, elem_addr);
        }
      }

      if (is_global) {
        // The type is derived from the init values in case there are unions
        // with temporary storage type.
        auto* llvm_arr_type =
            llvm::ArrayType::get(elems.front()->getType(), arr_type->len());
        return llvm::ConstantArray::get(llvm_arr_type, elems);
      }
      return nullptr;
    }

    if (const auto* record_type = type.As<RecordType>()) {
      const auto& fields = record_type->fields();

      if (record_type->Is<UnionType>()) {
        // A union initializes only its first member.
        const auto& field = fields.front();
        auto* field_type = builder_helper_.GetOrCreateLLVMType(*field->type);

        if (is_global) {
          auto* init_val = llvm::Constant::getNullValue(field_type);
          if (!inits.empty()) {
            init_val =
                GenerateInitializers_(*field->type, *inits.front(), nullptr);
          }

          // LLVM requires a global initializer to have exactly the same type
          // as the global variable. Since the union's canonical LLVM type may
          // differ from the initialized member's type, construct a temporary
          // storage type matching the union's total size.
          //
          // The trailing byte array accounts for the remaining storage. Its
          // contents are undefined because they are not initialized by the
          // selected union member.
          const auto padding_size = record_type->size() - field->type->size();
          auto* padding_type =
              llvm::ArrayType::get(builder_.getInt8Ty(), padding_size);
          auto* padding = llvm::UndefValue::get(padding_type);

          auto* union_type = llvm::StructType::get(
              context_, {field_type, padding_type}, /*isPacked=*/true);

          return llvm::ConstantStruct::get(union_type, {init_val, padding});
        }

        if (!inits.empty()) {
          auto* field_addr = builder_.CreateStructGEP(
              llvm_type, addr, record_type->MemberIndex(field->id));
          GenerateInitializers_(*field->type, *inits.front(), field_addr);
        }

        return nullptr;
      }

      // Is struct.
      if (is_global) {
        auto init_vals = std::vector<llvm::Constant*>{};
        auto init_val_types = std::vector<llvm::Type*>{};
        for (auto i = std::size_t{0}; i < record_type->SlotCount(); ++i) {
          const auto& field = record_type->fields().at(i);
          if (i < inits.size()) {
            const auto& init = inits.at(i);
            auto* init_val =
                GenerateInitializers_(*field->type, *init, nullptr);
            init_vals.push_back(init_val);
            init_val_types.push_back(init_val->getType());
          } else {
            auto* field_type =
                builder_helper_.GetOrCreateLLVMType(*field->type);
            auto* init_val = llvm::Constant::getNullValue(field_type);
            init_vals.push_back(init_val);
            init_val_types.push_back(init_val->getType());
          }
        }
        // Derive the struct type from the initializer types to accommodate
        // unions whose initializer types use temporary storage types.
        return llvm::ConstantStruct::get(
            llvm::StructType::get(context_, init_val_types, /*isPacked=*/true),
            init_vals);
      }
      // Only initialize members within the record's slot count.
      for (auto i = std::size_t{0};
           i < record_type->SlotCount() && i < inits.size(); ++i) {
        const auto& init = inits.at(i);
        const auto& field = fields.at(i);

        auto* field_addr = builder_.CreateStructGEP(
            llvm_type, addr, record_type->MemberIndex(field->id));

        GenerateInitializers_(*field->type, *init, field_addr);
      }
      return nullptr;
    }

    // Support brace-enclosed initialization of a scalar, e.g. int x = {1}.
    assert(init_list->inits.size() == 1);
    return GenerateInitializers_(type, *init_list->inits.front(), addr);
  }

  if (const auto* str_lit = dynamic_cast<const StrLiteralExprNode*>(&init)) {
    if (const auto* arr_type = type.As<ArrType>()) {
      if (is_global) {
        std::string bytes = str_lit->val;
        bytes.push_back('\0');
        if (bytes.size() > arr_type->len()) {
          bytes.resize(arr_type->len());
        } else if (bytes.size() < arr_type->len()) {
          bytes.append(arr_type->len() - bytes.size(), '\0');
        }
        return llvm::ConstantDataArray::getString(context_, bytes,
                                                  /*AddNull=*/false);
      }

      const auto copy_len = std::min(arr_type->len(), str_lit->val.size() + 1);
      auto* global_str = builder_.CreateGlobalString(str_lit->val + '\0');
      builder_.CreateMemCpy(addr, llvm::MaybeAlign{1}, global_str,
                            llvm::MaybeAlign{1}, copy_len);
      if (arr_type->len() > copy_len) {
        auto* rest_ptr = builder_.CreateConstInBoundsGEP1_64(
            builder_.getInt8Ty(), addr, copy_len);
        builder_.CreateMemSet(rest_ptr, builder_.getInt8(0),
                              arr_type->len() - copy_len, llvm::MaybeAlign{1});
      }
      return nullptr;
    }

    // Char pointer.
    init.Accept(*this);
    auto* val = val_recorder.ValOfPrevExpr();
    if (is_global) {
      return llvm::dyn_cast<llvm::Constant>(val);
    }
    builder_.CreateStore(val, addr);
    return nullptr;
  }

  if (type.Is<RecordType>()) {
    assert(!is_global);
    // Is initialized as a copy of another record.
    // C structs are trivially copyable through memcpy.
    auto* init_val = GenerateLValueAddress_(init);
    // TODO: alignment
    builder_.CreateMemCpy(addr, llvm::MaybeAlign{}, init_val,
                          llvm::MaybeAlign{}, type.size());
  } else {
    // Scalar initialization.
    if (is_global) {
      assert(init.int_const_val);
      if (type.Is<CharType>()) {
        return builder_.getInt8(*init.int_const_val);
      }
      assert(type.IsInteger());
      return builder_.getInt32(*init.int_const_val);
    }
    init.Accept(*this);
    auto* val = val_recorder.ValOfPrevExpr();
    builder_.CreateStore(val, addr);
  }
  return nullptr;
}

void LLVMIRGenerator::Visit(const VarDeclNode& decl) {
  auto* var_type = builder_helper_.GetOrCreateLLVMType(*(decl.type));
  if (decl.is_global) {
    llvm::Constant* const_val = nullptr;
    if (decl.init) {
      const_val = GenerateInitializers_(*decl.type, *decl.init, nullptr);
    } else {
      const_val = llvm::Constant::getNullValue(var_type);
    }
    auto* global_var = llvm::dyn_cast<llvm::GlobalVariable>(
        module_.getOrInsertGlobal(decl.id, var_type));
    global_var->setInitializer(const_val);
    decl_to_val[&decl] = global_var;
  } else {
    auto* addr = builder_.CreateAlloca(var_type);
    if (decl.init) {
      const auto* init = decl.init.get();
      if (const auto* init_list = dynamic_cast<const InitListExprNode*>(init)) {
        init = init_list->inits.front().get();
      }
      init->Accept(*this);
      auto* val = val_recorder.ValOfPrevExpr();
      builder_.CreateStore(val, addr);
    }
    decl_to_val[&decl] = addr;
  }
}

void LLVMIRGenerator::Visit(const ArrDeclNode& arr_decl) {
  auto* type = builder_helper_.GetOrCreateLLVMType(*(arr_decl.type));
  assert(arr_decl.init);
  if (arr_decl.is_global) {
    auto* init =
        GenerateInitializers_(*(arr_decl.type), *arr_decl.init, nullptr);
    // The type is derived from the initializer in case there are unions
    // with temporary storage type.
    auto* global_arr = llvm::dyn_cast<llvm::GlobalVariable>(
        module_.getOrInsertGlobal(arr_decl.id, init->getType()));
    global_arr->setInitializer(init);
    decl_to_val[&arr_decl] = global_arr;
  } else {
    auto* addr = builder_.CreateAlloca(type);
    (void)GenerateInitializers_(*(arr_decl.type), *arr_decl.init, addr);
    decl_to_val[&arr_decl] = addr;
  }
}

void LLVMIRGenerator::Visit(const RecordDeclNode& record_decl) {
  /* Do nothing because this node only declares a type. */
}

void LLVMIRGenerator::Visit(const FieldNode& field) {
  /* Do nothing because this node only declares a member type in a record. */
}

void LLVMIRGenerator::Visit(const RecordVarDeclNode& record_var_decl) {
  auto* type = builder_helper_.GetOrCreateLLVMType(*record_var_decl.type);
  assert(record_var_decl.init);
  if (record_var_decl.is_global) {
    auto* initializer = GenerateInitializers_(*record_var_decl.type,
                                              *record_var_decl.init, nullptr);
    // The type is derived from the initializer in case there are unions
    // with temporary storage type.
    auto* global = llvm::dyn_cast<llvm::GlobalVariable>(
        module_.getOrInsertGlobal(record_var_decl.id, initializer->getType()));
    global->setInitializer(initializer);
    decl_to_val[&record_var_decl] = global;
  } else {
    auto* addr = builder_.CreateAlloca(type);
    (void)GenerateInitializers_(*record_var_decl.type, *record_var_decl.init,
                                addr);
    decl_to_val[&record_var_decl] = addr;
  }
}

void LLVMIRGenerator::Visit(const FuncDeclNode& func_decl) {
  // If there's already a declaration, insert the function body to it.
  // Otherwise, create one.
  auto* func = module_.getFunction(func_decl.id);
  if (!func) {
    // Explicit cast to llvm::FunctionType to avoid compiler error.
    auto* func_type = llvm::dyn_cast<llvm::FunctionType>(
        builder_helper_.GetOrCreateLLVMType(*(func_decl.type)));
    func = llvm::Function::Create(func_type, llvm::GlobalValue::ExternalLinkage,
                                  func_decl.id, module_);
  }

  if (!func_decl.is_definition) {
    return;
  }

  auto* body = llvm::BasicBlock::Create(context_, "body", func);
  builder_.SetInsertPoint(body);
  // Allocate space for parameters.
  for (auto [arg, parameter] : llvm::zip(func->args(), func_decl.parameters)) {
    parameter->Accept(*this);
    arg.setName(parameter->id);

    auto* addr = builder_.CreateAlloca(arg.getType());
    builder_.CreateStore(&arg, addr);
    decl_to_val[parameter.get()] = addr;
  }

  func_decl.body->Accept(*this);
  if (!builder_.GetInsertBlock()->getTerminator() &&
      func_decl.type->As<FuncType>()->return_type().Is<VoidType>()) {
    builder_.CreateRetVoid();
  }
}

void LLVMIRGenerator::Visit(const ParamNode& parameter) {
  /* Do nothing */
}

void LLVMIRGenerator::Visit(const LoopInitNode& loop_init) {
  std::visit([this](auto&& clause) { clause->Accept(*this); },
             loop_init.clause);
}

void LLVMIRGenerator::Visit(const CompoundStmtNode& compound_stmt) {
  for (const auto& stmt : compound_stmt.stmts) {
    stmt->Accept(*this);
  }
}
void LLVMIRGenerator::Visit(const ExternDeclNode& extern_decl) {
  std::visit([this](auto&& extern_decl) { extern_decl->Accept(*this); },
             extern_decl.decl);
}

void LLVMIRGenerator::Visit(const TransUnitNode& trans_unit) {
  // Generate builtin print function.
  auto arg = llvm::ArrayRef<llvm::Type*>{
      builder_helper_.GetOrCreateLLVMType(Int32Type{})};
  auto* builtin_print =
      llvm::FunctionType::get(builder_.getInt32Ty(), arg, false);
  llvm::Function::Create(builtin_print, llvm::Function::ExternalLinkage,
                         "__builtin_print", module_);

  // Generate printf function.
  auto* printf = llvm::FunctionType::get(
      builder_.getInt32Ty(), {builder_.getPtrTy()}, /* isVarArg */ true);
  llvm::Function::Create(printf, llvm::Function::ExternalLinkage, "printf",
                         module_);

  builder_.CreateGlobalString("%d\n", "__builtin_print_format", 0, &module_);

  for (const auto& extern_decl : trans_unit.extern_decls) {
    extern_decl->Accept(*this);
  }
}

void LLVMIRGenerator::Visit(const IfStmtNode& if_stmt) {
  if_stmt.predicate->Accept(*this);
  auto* predicate_val = val_recorder.ValOfPrevExpr();
  auto* func = builder_helper_.CurrFunc();
  auto* then_bb = llvm::BasicBlock::Create(context_, "if_then", func);
  auto* else_bb = if_stmt.or_else != nullptr
                      ? llvm::BasicBlock::Create(context_, "if_else", func)
                      : nullptr;
  auto* end_bb = llvm::BasicBlock::Create(context_, "if_end", func);

  auto* zero = llvm::Constant::getNullValue(predicate_val->getType());
  auto* predicate = builder_.CreateICmpNE(predicate_val, zero);
  builder_.CreateCondBr(predicate, then_bb,
                        if_stmt.or_else != nullptr ? else_bb : end_bb);
  builder_.SetInsertPoint(then_bb);
  if_stmt.then->Accept(*this);
  builder_helper_.CreateBrIfNoBrBefore(end_bb);

  if (if_stmt.or_else) {
    builder_.SetInsertPoint(else_bb);
    if_stmt.or_else->Accept(*this);
    builder_.CreateBr(end_bb);
  }
  builder_.SetInsertPoint(end_bb);
}

void LLVMIRGenerator::Visit(const WhileStmtNode& while_stmt) {
  auto label_prefix = std::string{while_stmt.is_do_while ? "do_" : "while_"};
  auto* func = builder_helper_.CurrFunc();
  auto* body_bb =
      llvm::BasicBlock::Create(context_, label_prefix + "body", func);
  auto* pred_bb =
      llvm::BasicBlock::Create(context_, label_prefix + "pred", func);
  auto* end_bb = llvm::BasicBlock::Create(context_, label_prefix + "end", func);

  // A while statement's predicate is evaluated "before" the body statement,
  // whereas a do-while statement's predicate is evaluated "after" the body
  // statement. In the generated code for a while statement, there is an
  // unconditional jump at the end of the body to jump back to the predicate.
  // For a do-while statement, it only needs one conditional jump.
  if (!while_stmt.is_do_while) {
    builder_.CreateBr(pred_bb);
    builder_.SetInsertPoint(pred_bb);
    while_stmt.predicate->Accept(*this);
    auto* predicate_val = val_recorder.ValOfPrevExpr();
    auto* zero = llvm::Constant::getNullValue(predicate_val->getType());
    auto* predicate = builder_.CreateICmpNE(predicate_val, zero);
    builder_.CreateCondBr(predicate, body_bb, end_bb);
  }

  // Connect entry basic block to body basic block.
  if (while_stmt.is_do_while) {
    builder_.CreateBr(body_bb);
  }
  builder_.SetInsertPoint(body_bb);
  labels_of_jumpable_blocks.push_back({.entry = pred_bb, .exit = end_bb});
  while_stmt.loop_body->Accept(*this);
  labels_of_jumpable_blocks.pop_back();
  builder_helper_.CreateBrIfNoBrBefore(pred_bb);

  if (while_stmt.is_do_while) {
    builder_.SetInsertPoint(pred_bb);
    while_stmt.predicate->Accept(*this);
    auto* predicate_val = val_recorder.ValOfPrevExpr();
    auto* zero = llvm::Constant::getNullValue(predicate_val->getType());
    auto* predicate = builder_.CreateICmpNE(predicate_val, zero);
    builder_.CreateCondBr(predicate, body_bb, end_bb);
  }
  builder_.SetInsertPoint(end_bb);
}

void LLVMIRGenerator::Visit(const ForStmtNode& for_stmt) {
  auto* func = builder_helper_.CurrFunc();
  auto* pred_bb = llvm::BasicBlock::Create(context_, "for_pred", func);
  auto* body_bb = llvm::BasicBlock::Create(context_, "for_body", func);
  auto* step_bb = llvm::BasicBlock::Create(context_, "for_step", func);
  auto* end_bb = llvm::BasicBlock::Create(context_, "for_end", func);

  for_stmt.loop_init->Accept(*this);
  builder_.CreateBr(pred_bb);
  builder_.SetInsertPoint(pred_bb);
  for_stmt.predicate->Accept(*this);
  if (!dynamic_cast<NullExprNode*>((for_stmt.predicate).get())) {
    auto* predicate_val = val_recorder.ValOfPrevExpr();
    auto* zero = llvm::Constant::getNullValue(predicate_val->getType());
    auto* predicate = builder_.CreateICmpNE(predicate_val, zero);
    builder_.CreateCondBr(predicate, body_bb, end_bb);
  }

  builder_.SetInsertPoint(body_bb);
  labels_of_jumpable_blocks.push_back({.entry = step_bb, .exit = end_bb});
  for_stmt.loop_body->Accept(*this);
  labels_of_jumpable_blocks.pop_back();
  builder_helper_.CreateBrIfNoBrBefore(step_bb);

  builder_.SetInsertPoint(step_bb);
  for_stmt.step->Accept(*this);
  builder_.CreateBr(pred_bb);
  builder_.SetInsertPoint(end_bb);
}

void LLVMIRGenerator::Visit(const ReturnStmtNode& ret_stmt) {
  if (ret_stmt.expr) {
    ret_stmt.expr->Accept(*this);
    auto* expr = val_recorder.ValOfPrevExpr();
    builder_.CreateRet(expr);
  } else {
    builder_.CreateRetVoid();
  }
}

void LLVMIRGenerator::Visit(const GotoStmtNode& goto_stmt) {
  llvm::BasicBlock* target_bb =
      builder_helper_.FindBBWithNameOf(goto_stmt.label);

  if (target_bb) {
    builder_.CreateBr(target_bb);
  } else {
    target_bb = llvm::BasicBlock::Create(context_, goto_stmt.label,
                                         builder_helper_.CurrFunc());
    builder_.CreateBr(target_bb);
  }
}

void LLVMIRGenerator::Visit(const BreakStmtNode& break_stmt) {
  assert(!labels_of_jumpable_blocks.empty());
  builder_helper_.CreateBrIfNoBrBefore(labels_of_jumpable_blocks.back().exit);
}

void LLVMIRGenerator::Visit(const ContinueStmtNode& continue_stmt) {
  assert(!labels_of_jumpable_blocks.empty());
  builder_helper_.CreateBrIfNoBrBefore(labels_of_jumpable_blocks.back().entry);
}

void LLVMIRGenerator::Visit(const SwitchStmtNode& switch_stmt) {
  switch_stmt.ctrl->Accept(*this);
  auto* ctrl = val_recorder.ValOfPrevExpr();
  auto* end_bb = llvm::BasicBlock::Create(context_, "switch_end",
                                          builder_helper_.CurrFunc());
  auto* sw = builder_.CreateSwitch(ctrl, nullptr);
  labels_of_jumpable_blocks.push_back({.entry = end_bb, .exit = end_bb});
  switch_stmt.stmt->Accept(*this);
  // Update cases and default label.
  auto switch_infos = labels_of_jumpable_blocks.back();
  for (auto i = std::size_t{0}, e = switch_infos.cases.size(); i < e; ++i) {
    auto case_info = switch_infos.cases.at(i);
    auto* curr_bb = case_info.second;
    if (!case_info.first) {  // default case
      sw->setDefaultDest(curr_bb);
    } else {
      auto* const_val = llvm::dyn_cast<llvm::ConstantInt>(case_info.first);
      assert(const_val);
      sw->addCase(const_val, curr_bb);
    }

    // NOTE: If BB has no terminator and has a next BB, add one branch to next
    // BB. If BB is the last BB, then branch to switch exit.
    if (i + 1 != e) {
      auto* next_bb = switch_infos.cases.at(i + 1).second;
      builder_helper_.CurrBBFallThroughNextBB(curr_bb, next_bb);
    } else {
      builder_helper_.CurrBBFallThroughNextBB(curr_bb, switch_infos.exit);
    }
  }
  labels_of_jumpable_blocks.pop_back();
  builder_helper_.CreateBrIfNoBrBefore(end_bb);
  builder_.SetInsertPoint(end_bb);
}

void LLVMIRGenerator::Visit(const IdLabeledStmtNode& id_labeled_stmt) {
  llvm::BasicBlock* target_bb =
      builder_helper_.FindBBWithNameOf(id_labeled_stmt.label);

  if (!target_bb) {
    target_bb = llvm::BasicBlock::Create(context_, id_labeled_stmt.label,
                                         builder_helper_.CurrFunc());
    builder_.SetInsertPoint(target_bb);
  } else {
    builder_.SetInsertPoint(target_bb);
  }

  id_labeled_stmt.stmt->Accept(*this);
}

void LLVMIRGenerator::Visit(const CaseStmtNode& case_stmt) {
  assert(case_stmt.expr->int_const_val);
  const auto value = *case_stmt.expr->int_const_val;
  auto* val = llvm::ConstantInt::get(builder_.getInt32Ty(), value, true);

  auto case_label = "case_" + std::to_string(value);
  auto* case_bb = llvm::BasicBlock::Create(context_, case_label,
                                           builder_helper_.CurrFunc());

  builder_.SetInsertPoint(case_bb);
  case_stmt.stmt->Accept(*this);

  assert(!labels_of_jumpable_blocks.empty());
  labels_of_jumpable_blocks.back().cases.emplace_back(val, case_bb);
}

void LLVMIRGenerator::Visit(const DefaultStmtNode& default_stmt) {
  auto* default_bb =
      llvm::BasicBlock::Create(context_, "default", builder_helper_.CurrFunc());
  builder_.SetInsertPoint(default_bb);
  default_stmt.stmt->Accept(*this);

  assert(!labels_of_jumpable_blocks.empty());
  labels_of_jumpable_blocks.back().cases.emplace_back(nullptr, default_bb);
}

void LLVMIRGenerator::Visit(const ExprStmtNode& expr_stmt) {
  expr_stmt.expr->Accept(*this);
}

void LLVMIRGenerator::Visit(const InitListExprNode& init_expr) {
  // The initializer list itself has no value. Only its individual initializers
  // are relevant, so they should be visited directly.
  assert(false);
}

void LLVMIRGenerator::Visit(const NullExprNode& null_expr) {
  /* do nothing */
}

void LLVMIRGenerator::Visit(const IdExprNode& id_expr) {
  if (id_expr.type->Is<FuncType, ArrType>()) {
    auto* addr = GenerateLValueAddress_(id_expr);
    val_recorder.Record(addr);
    return;
  }

  if (id_expr.const_expr) {
    id_expr.const_expr->Accept(*this);
    return;
  }

  auto* id_val = decl_to_val.at(&GetDecl(id_expr.id_ref));
  auto* id_type = builder_helper_.GetOrCreateLLVMType(*(id_expr.type));
  auto* res = builder_.CreateLoad(id_type, id_val);
  val_recorder.Record(res);
}

void LLVMIRGenerator::Visit(const IntConstExprNode& int_expr) {
  // NOTE: LLVM Constant does not generate IR code, it can be used directly.
  auto* val = llvm::ConstantInt::get(
      builder_helper_.GetOrCreateLLVMType(*int_expr.type), int_expr.val, true);
  val_recorder.Record(val);
}

void LLVMIRGenerator::Visit(const StrLiteralExprNode& str_expr) {
  val_recorder.Record(
      builder_.CreateGlobalString(str_expr.val + '\0', "", 0, &module_));
}

void LLVMIRGenerator::Visit(const ArgExprNode& arg_expr) {
  arg_expr.arg->Accept(*this);
}

void LLVMIRGenerator::Visit(const ArrSubExprNode& arr_sub_expr) {
  auto* res_addr = GenerateLValueAddress_(arr_sub_expr);
  if (arr_sub_expr.type->Is<ArrType, FuncType>()) {
    val_recorder.Record(res_addr);
    return;
  }
  llvm::Type* elem_type = nullptr;
  if (const auto* arr_type = arr_sub_expr.arr->type->As<ArrType>()) {
    elem_type = builder_helper_.GetOrCreateLLVMType(arr_type->element_type());
  } else if (const auto* ptr_type = arr_sub_expr.arr->type->As<PtrType>()) {
    elem_type = builder_helper_.GetOrCreateLLVMType(ptr_type->base_type());
  } else {
    assert(false);
  }
  auto* res_val = builder_.CreateLoad(elem_type, res_addr);
  val_recorder.Record(res_val);
}

void LLVMIRGenerator::Visit(const CondExprNode& cond_expr) {
  cond_expr.predicate->Accept(*this);
  auto* predicate_val = val_recorder.ValOfPrevExpr();
  auto* func = builder_helper_.CurrFunc();
  // The second operand is evaluated only if the first compares unequal to
  // 0; the third operand is evaluated only if the first compares equal to
  // 0; the result is the value of the second or third operand (whichever is
  // evaluated).
  auto* second_bb = llvm::BasicBlock::Create(context_, "cond_second", func);
  auto* third_bb = llvm::BasicBlock::Create(context_, "cond_third", func);
  auto* end_bb = llvm::BasicBlock::Create(context_, "cond_end", func);

  auto* zero = llvm::Constant::getNullValue(predicate_val->getType());
  auto* predicate = builder_.CreateICmpNE(predicate_val, zero);
  builder_.CreateCondBr(predicate, second_bb, third_bb);

  const bool is_void = cond_expr.type->Is<VoidType>();
  builder_.SetInsertPoint(second_bb);
  cond_expr.then->Accept(*this);
  auto* second_val = is_void ? nullptr : val_recorder.ValOfPrevExpr();
  builder_.CreateBr(end_bb);

  builder_.SetInsertPoint(third_bb);
  cond_expr.or_else->Accept(*this);
  auto* third_val = is_void ? nullptr : val_recorder.ValOfPrevExpr();
  builder_.CreateBr(end_bb);

  builder_.SetInsertPoint(end_bb);
  if (!is_void) {
    // NOTE: Since we do not know which operand will be executed in runtime, we
    // create a Phi node to merge both values.
    auto* phi_res = builder_.CreatePHI(
        builder_helper_.GetOrCreateLLVMType(*cond_expr.type), 2);
    phi_res->addIncoming(second_val, second_bb);
    phi_res->addIncoming(third_val, third_bb);
    val_recorder.Record(phi_res);
  }
}

void LLVMIRGenerator::Visit(const FuncCallExprNode& call_expr) {
  // Evaluate the arguments.
  std::vector<llvm::Value*> arg_vals{};
  for (const auto& arg : call_expr.args) {
    arg->Accept(*this);
    auto* arg_val = val_recorder.ValOfPrevExpr();
    arg_vals.push_back(arg_val);
  }

  call_expr.func_expr->Accept(*this);
  auto* val = val_recorder.ValOfPrevExpr();
  const auto* id_expr =
      dynamic_cast<const IdExprNode*>(call_expr.func_expr.get());
  if (id_expr && id_expr->IsBuiltin(BuiltinKind::kPrint)) {
    auto* printf = module_.getFunction("printf");
    std::vector<llvm::Value*> print_args{};
    // NOTE: set AllowInternal true to get internal linkage global variable
    auto* print_format =
        module_.getGlobalVariable("__builtin_print_format", true);
    assert(print_format);
    print_args.push_back(print_format);
    print_args.insert(print_args.end(), arg_vals.begin(), arg_vals.end());
    auto* return_res = builder_.CreateCall(printf, print_args);
    val_recorder.Record(return_res);
  } else if (auto* func = llvm::dyn_cast<llvm::Function>(val)) {
    auto* called_func = module_.getFunction(func->getName());
    auto* return_res = builder_.CreateCall(called_func, arg_vals);
    if (!call_expr.type->Is<VoidType>()) {
      val_recorder.Record(return_res);
    }
  } else if (val->getType()->isPointerTy()) {
    llvm::Type* expr_type = nullptr;
    if (auto* ptr_type = call_expr.func_expr->type->As<PtrType>()) {
      expr_type = builder_helper_.GetOrCreateLLVMType(ptr_type->base_type());
    } else {
      // If the expression is a dereferenced function pointer, the type of the
      // value diverges from the type of the expression, with the former being a
      // pointer type and the latter being a function type.
      assert(call_expr.func_expr->type->Is<FuncType>());
      expr_type =
          builder_helper_.GetOrCreateLLVMType(*(call_expr.func_expr->type));
    }

    auto* func_type = llvm::dyn_cast<llvm::FunctionType>(expr_type);
    assert(func_type);
    auto* return_res = builder_.CreateCall(func_type, val, arg_vals);
    if (!call_expr.type->Is<VoidType>()) {
      val_recorder.Record(return_res);
    }
  }
}

void LLVMIRGenerator::Visit(const PostfixArithExprNode& postfix_expr) {
  // Equivalent to ({tmp = i; i +- = 1; tmp;}).
  postfix_expr.operand->Accept(*this);
  auto* operand = val_recorder.ValOfPrevExpr();
  llvm::Value* res = nullptr;
  if (const auto* operand_type = postfix_expr.operand->type->As<PtrType>()) {
    auto index = postfix_expr.op == PostfixOperator::kIncr ? 1 : -1;
    auto* base_type =
        builder_helper_.GetOrCreateLLVMType(operand_type->base_type());
    res = builder_.CreateGEP(base_type, operand, {builder_.getInt32(index)});
  } else {
    auto arith_op = postfix_expr.op == PostfixOperator::kIncr
                        ? BinaryOperator::kAdd
                        : BinaryOperator::kSub;
    auto* one = llvm::ConstantInt::get(operand->getType(), 1);
    res = builder_.CreateBinOp(
        GetBinaryOperator(arith_op, postfix_expr.type->IsUnsigned()), operand,
        one);
  }
  builder_.CreateStore(res, GenerateLValueAddress_(*postfix_expr.operand));
  val_recorder.Record(operand);
}

void LLVMIRGenerator::Visit(const RecordMemExprNode& mem_expr) {
  auto* res_addr = GenerateLValueAddress_(mem_expr);
  if (mem_expr.type->Is<ArrType, FuncType>()) {
    val_recorder.Record(res_addr);
    return;
  }
  auto* res_val = builder_.CreateLoad(
      builder_helper_.GetOrCreateLLVMType(*mem_expr.type), res_addr);
  val_recorder.Record(res_val);
}

void LLVMIRGenerator::Visit(const UnaryExprNode& unary_expr) {
  if (const auto* operand =
          std::get_if<std::unique_ptr<ExprNode>>(&unary_expr.operand);
      operand && unary_expr.op != UnaryOperator::kAddr) {
    (*operand)->Accept(*this);
  }

  switch (unary_expr.op) {
    case UnaryOperator::kIncr:
    case UnaryOperator::kDecr: {
      // Equivalent to i += 1 or i -= 1.
      auto* val = val_recorder.ValOfPrevExpr();
      auto& operand = *std::get<std::unique_ptr<ExprNode>>(unary_expr.operand);
      llvm::Value* res = nullptr;
      if (const auto* operand_type = operand.type->As<PtrType>()) {
        auto index = unary_expr.op == UnaryOperator::kIncr ? 1 : -1;
        auto* base_type =
            builder_helper_.GetOrCreateLLVMType(operand_type->base_type());
        res = builder_.CreateGEP(base_type, val, {builder_.getInt32(index)});
      } else {
        auto arith_op = unary_expr.op == UnaryOperator::kIncr
                            ? BinaryOperator::kAdd
                            : BinaryOperator::kSub;
        auto* one = llvm::ConstantInt::get(val->getType(), 1);
        res = builder_.CreateBinOp(
            GetBinaryOperator(arith_op, operand.type->IsUnsigned()), val, one);
      }
      builder_.CreateStore(res, GenerateLValueAddress_(operand));
      val_recorder.Record(res);
    } break;
    case UnaryOperator::kPos: {
      /* Do nothing. */
    } break;
    case UnaryOperator::kNeg: {
      auto* operand = val_recorder.ValOfPrevExpr();
      auto* zero = llvm::ConstantInt::get(operand->getType(), 0, true);
      auto* res = builder_.CreateSub(zero, operand);
      val_recorder.Record(res);
    } break;
    case UnaryOperator::kNot: {
      auto* operand = val_recorder.ValOfPrevExpr();
      auto* zero = llvm::Constant::getNullValue(operand->getType());
      auto* cmp = builder_.CreateICmpEQ(operand, zero);
      auto* res = builder_.CreateZExt(cmp, builder_.getInt32Ty());
      val_recorder.Record(res);
    } break;
    case UnaryOperator::kBitComp: {
      auto* operand = val_recorder.ValOfPrevExpr();
      auto* all_ones = llvm::ConstantInt::get(operand->getType(), -1, true);
      auto* res = builder_.CreateXor(operand, all_ones);
      val_recorder.Record(res);
    } break;
    case UnaryOperator::kAddr: {
      const auto& operand =
          std::get<std::unique_ptr<ExprNode>>(unary_expr.operand);
      auto* addr = GenerateLValueAddress_(*operand);
      val_recorder.Record(addr);
    } break;
    case UnaryOperator::kDeref: {
      const auto& operand_type =
          std::get<std::unique_ptr<ExprNode>>(unary_expr.operand)->type;
      if (operand_type->IsFuncPtr()) {
        // No-op; the value is still the function itself.
        break;
      }

      auto* operand = val_recorder.ValOfPrevExpr();
      auto* res = builder_.CreateLoad(
          builder_helper_.GetOrCreateLLVMType(*(unary_expr.type)), operand);
      val_recorder.Record(res);
    } break;
    case UnaryOperator::kSizeof: {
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
      auto* size = llvm::ConstantInt::get(
          builder_helper_.GetOrCreateLLVMType(*unary_expr.type),
          operand_type.size());
      val_recorder.Record(size);
    } break;
    default:
      break;
  }
}

void LLVMIRGenerator::Visit(const CastExprNode& cast_expr) {
  cast_expr.expr->Accept(*this);
  if (cast_expr.type->Is<VoidType>()) {
    if (!cast_expr.expr->type->Is<VoidType>()) {
      (void)val_recorder.ValOfPrevExpr();
    }
    return;
  }
  auto* val = val_recorder.ValOfPrevExpr();
  auto* src = val->getType();
  auto* dst = builder_helper_.GetOrCreateLLVMType(*cast_expr.type);

  if (src == dst) {
    val_recorder.Record(val);
    return;
  }

  if (src->isIntegerTy() && dst->isIntegerTy()) {
    const auto src_bits = src->getIntegerBitWidth();
    const auto dst_bits = dst->getIntegerBitWidth();
    if (src_bits < dst_bits) {
      val = cast_expr.expr->type->IsUnsigned() ? builder_.CreateZExt(val, dst)
                                               : builder_.CreateSExt(val, dst);
    } else if (src_bits > dst_bits) {
      val = builder_.CreateTrunc(val, dst);
    }
    val_recorder.Record(val);
    return;
  }

  if (src->isPointerTy() && dst->isIntegerTy()) {
    val_recorder.Record(builder_.CreatePtrToInt(val, dst));
    return;
  }
  if (src->isIntegerTy() && dst->isPointerTy()) {
    val_recorder.Record(builder_.CreateIntToPtr(val, dst));
    return;
  }
  if (src->isPointerTy() && dst->isPointerTy()) {
    val_recorder.Record(val);
    return;
  }
  assert(false);
}

void LLVMIRGenerator::Visit(const BinaryExprNode& bin_expr) {
  auto lhs_binop_rhs = [&]() {
    bin_expr.lhs->Accept(*this);
    auto* lhs_val = val_recorder.ValOfPrevExpr();
    bin_expr.rhs->Accept(*this);
    auto* rhs_val = val_recorder.ValOfPrevExpr();
    auto* res = builder_.CreateBinOp(
        GetBinaryOperator(bin_expr.op, bin_expr.type->IsUnsigned()), lhs_val,
        rhs_val);
    val_recorder.Record(res);
  };
  switch (bin_expr.op) {
    case BinaryOperator::kComma: {
      // For the comma operator, the value of its left operand is not used, so
      // we passed right hand side operand to the upper level.
      bin_expr.lhs->Accept(*this);
      if (!bin_expr.lhs->type->Is<VoidType>()) {
        (void)val_recorder.ValOfPrevExpr();
      }
      bin_expr.rhs->Accept(*this);
      if (!bin_expr.rhs->type->Is<VoidType>()) {
        auto* rhs_val = val_recorder.ValOfPrevExpr();
        val_recorder.Record(rhs_val);
      }
    } break;
    case BinaryOperator::kLand:
    case BinaryOperator::kLor: {
      auto* func = builder_helper_.CurrFunc();
      auto* rhs_bb = llvm::BasicBlock::Create(context_, "logic_rhs", func);
      auto* short_circuit_bb =
          llvm::BasicBlock::Create(context_, "short_circuit", func);
      auto* end_bb = llvm::BasicBlock::Create(context_, "logic_end", func);
      bin_expr.lhs->Accept(*this);
      auto* lhs_val = val_recorder.ValOfPrevExpr();
      auto* lhs_zero = llvm::Constant::getNullValue(lhs_val->getType());
      auto* lhs_res =
          builder_.CreateCmp(bin_expr.op == BinaryOperator::kLand
                                 ? llvm::CmpInst::Predicate::ICMP_NE
                                 : llvm::CmpInst::Predicate::ICMP_EQ,
                             lhs_val, lhs_zero);
      builder_.CreateCondBr(lhs_res, rhs_bb, short_circuit_bb);
      builder_.SetInsertPoint(rhs_bb);
      bin_expr.rhs->Accept(*this);
      auto* rhs_val = val_recorder.ValOfPrevExpr();
      auto* rhs_zero = llvm::Constant::getNullValue(rhs_val->getType());
      auto* rhs_res = builder_.CreateICmpNE(rhs_val, rhs_zero);
      builder_.CreateBr(end_bb);
      builder_.SetInsertPoint(short_circuit_bb);
      auto* false_val = llvm::ConstantInt::getFalse(context_);
      auto* true_val = llvm::ConstantInt::getTrue(context_);
      auto* short_circuit_res =
          bin_expr.op == BinaryOperator::kLand ? false_val : true_val;
      builder_.CreateBr(end_bb);
      builder_.SetInsertPoint(end_bb);
      // Merge results from rhs and short_circuit_res.
      auto* phi_res = builder_.CreatePHI(builder_.getInt1Ty(), 2);
      phi_res->addIncoming(rhs_res, rhs_bb);
      phi_res->addIncoming(short_circuit_res, short_circuit_bb);
      val_recorder.Record(builder_.CreateZExt(
          phi_res, builder_helper_.GetOrCreateLLVMType(*bin_expr.type)));
    } break;
    case BinaryOperator::kGt:
    case BinaryOperator::kGte:
    case BinaryOperator::kLt:
    case BinaryOperator::kLte:
    case BinaryOperator::kEq:
    case BinaryOperator::kNeq: {
      bin_expr.lhs->Accept(*this);
      auto* lhs_val = val_recorder.ValOfPrevExpr();
      bin_expr.rhs->Accept(*this);
      auto* rhs_val = val_recorder.ValOfPrevExpr();
      auto* cmp = builder_.CreateCmp(
          GetCmpPredicate(bin_expr.op, bin_expr.lhs->type->IsUnsigned()),
          lhs_val, rhs_val);
      val_recorder.Record(builder_.CreateZExt(
          cmp, builder_helper_.GetOrCreateLLVMType(*bin_expr.type)));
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
        auto* ptr = val_recorder.ValOfPrevExpr();
        rhs->Accept(*this);
        auto* index = val_recorder.ValOfPrevExpr();
        auto* base_type = builder_helper_.GetOrCreateLLVMType(
            lhs->type->As<PtrType>()->base_type());
        auto* res = builder_.CreateGEP(base_type, ptr, {index});
        val_recorder.Record(res);
        break;
      }

      lhs_binop_rhs();
    } break;
    case BinaryOperator::kSub: {
      const auto* lhs = bin_expr.lhs.get();
      const auto* rhs = bin_expr.rhs.get();
      // Is pointer arithmetic.
      if (lhs->type->Is<PtrType>()) {
        // Handle (ptr - int).
        if (rhs->type->IsInteger()) {
          lhs->Accept(*this);
          auto* ptr = val_recorder.ValOfPrevExpr();
          rhs->Accept(*this);
          auto* index = val_recorder.ValOfPrevExpr();
          index = builder_.CreateMul(index, builder_.getInt32(-1));
          auto* base_type = builder_helper_.GetOrCreateLLVMType(
              lhs->type->As<PtrType>()->base_type());
          auto* res = builder_.CreateGEP(base_type, ptr, {index});
          val_recorder.Record(res);
          break;
        }
        // Handle (ptr - ptr).
        if (rhs->type->Is<PtrType>()) {
          // [addr(lhs) - addr(rhs)] / base_size
          lhs->Accept(*this);
          auto* lhs_addr = val_recorder.ValOfPrevExpr();
          rhs->Accept(*this);
          auto* rhs_addr = val_recorder.ValOfPrevExpr();
          auto* lhs_addr_to_int =
              builder_.CreatePtrToInt(lhs_addr, builder_.getInt64Ty());
          auto* rhs_addr_to_int =
              builder_.CreatePtrToInt(rhs_addr, builder_.getInt64Ty());
          auto* addr_diff =
              builder_.CreateSub(lhs_addr_to_int, rhs_addr_to_int);
          const auto base_size = lhs->type->As<PtrType>()->base_type().size();
          // "exact" because the byte difference must be a multiple of the base
          // size.
          auto* res64 =
              builder_.CreateExactSDiv(addr_diff, builder_.getInt64(base_size));
          auto* res = builder_.CreateTrunc(
              res64, builder_helper_.GetOrCreateLLVMType(*bin_expr.type));
          val_recorder.Record(res);
          break;
        }
        assert(false);
      }

      lhs_binop_rhs();
    } break;
    default:
      lhs_binop_rhs();
  }
}

void LLVMIRGenerator::Visit(const SimpleAssignmentExprNode& assign_expr) {
  auto* lhs_addr = GenerateLValueAddress_(*assign_expr.lhs);
  if (assign_expr.type->Is<RecordType>()) {
    // C structs are trivially copyable through memcpy.
    auto* init_val = GenerateLValueAddress_(*assign_expr.rhs);
    // TODO: alignment
    builder_.CreateMemCpy(lhs_addr, llvm::MaybeAlign{}, init_val,
                          llvm::MaybeAlign{}, assign_expr.type->size());
    // TODO: the expression has the record as its value
  } else {
    assign_expr.rhs->Accept(*this);
    auto* rhs = val_recorder.ValOfPrevExpr();
    builder_.CreateStore(rhs, lhs_addr);
    val_recorder.Record(rhs);
  }
}

llvm::Value* LLVMIRGenerator::GenerateLValueAddress_(const ExprNode& expr) {
  if (const auto* id_expr = dynamic_cast<const IdExprNode*>(&expr)) {
    if (id_expr->type->Is<FuncType>()) {
      auto* func = module_.getFunction(id_expr->id);
      assert(func);
      return func;
    }

    if (IsGlobalObject(id_expr->id_ref)) {
      return module_.getGlobalVariable(id_expr->id);
    }

    if (const auto* arr_type = id_expr->type->As<ArrType>()) {
      auto* alloca = decl_to_val.at(&GetDecl(id_expr->id_ref));
      auto* gep_type = builder_helper_.GetOrCreateLLVMType(*arr_type);
      auto* zero = builder_.getInt32(0);
      return builder_.CreateGEP(gep_type, alloca, {zero, zero});
    }

    return decl_to_val.at(&GetDecl(id_expr->id_ref));
  }

  if (const auto* str_expr = dynamic_cast<const StrLiteralExprNode*>(&expr)) {
    return builder_.CreateGlobalString(str_expr->val + '\0');
  }

  if (const auto* arr_sub_expr = dynamic_cast<const ArrSubExprNode*>(&expr)) {
    llvm::Value* base_addr = nullptr;
    arr_sub_expr->index->Accept(*this);
    auto* index = val_recorder.ValOfPrevExpr();
    auto idx_list = std::vector<llvm::Value*>{};
    llvm::Type* gep_type = nullptr;
    if (const auto* arr_type = arr_sub_expr->arr->type->As<ArrType>()) {
      base_addr = GenerateLValueAddress_(*arr_sub_expr->arr);
      gep_type = builder_helper_.GetOrCreateLLVMType(*arr_type);
      idx_list = {builder_.getInt32(0), index};
    } else if (const auto* ptr_type = arr_sub_expr->arr->type->As<PtrType>()) {
      arr_sub_expr->arr->Accept(*this);
      base_addr = val_recorder.ValOfPrevExpr();
      gep_type = builder_helper_.GetOrCreateLLVMType(ptr_type->base_type());
      idx_list = {index};
    } else {
      assert(false);
    }
    return builder_.CreateGEP(gep_type, base_addr, idx_list);
  }

  if (const auto* unary_expr = dynamic_cast<const UnaryExprNode*>(&expr);
      unary_expr && unary_expr->op == UnaryOperator::kDeref) {
    const auto& operand =
        std::get<std::unique_ptr<ExprNode>>(unary_expr->operand);
    assert(operand->type->Is<PtrType>());
    operand->Accept(*this);
    return val_recorder.ValOfPrevExpr();
  }

  if (const auto* mem_expr = dynamic_cast<const RecordMemExprNode*>(&expr)) {
    llvm::Value* base_addr = nullptr;
    const Type* record_type = nullptr;
    if (mem_expr->op == PostfixOperator::kArrow) {
      mem_expr->expr->Accept(*this);
      base_addr = val_recorder.ValOfPrevExpr();
      const auto* ptr_type = mem_expr->expr->type->As<PtrType>();
      assert(ptr_type);
      record_type = &ptr_type->base_type();
    } else {
      base_addr = GenerateLValueAddress_(*mem_expr->expr);
      record_type = mem_expr->expr->type.get();
    }

    auto index = record_type->As<RecordType>()->MemberIndex(mem_expr->id);
    return builder_.CreateStructGEP(
        builder_helper_.GetOrCreateLLVMType(*record_type), base_addr, index);
  }

  assert(false);
  return nullptr;
}

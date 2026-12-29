#include "codegen/llvm/ir_generator.hpp"

#include <llvm/ADT/STLExtras.h>
#include <llvm/ADT/Twine.h>
#include <llvm/IR/Argument.h>
#include <llvm/IR/Attributes.h>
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
#include <llvm/TargetParser/Host.h>

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iosfwd>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "ast/ast.hpp"
#include "codegen/llvm/ir_builder_helper.hpp"
#include "support/operator.hpp"
#include "support/type.hpp"
#include "support/unique_ptr.hpp"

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

LlvmIrGenerator::LlvmIrGenerator(std::ostream& output,
                                 const std::string& filename)
    : output_{output},
      context_{},
      builder_{llvm::IRBuilder<>(context_)},
      module_{llvm::Module(filename, context_)},
      builder_helper_{LLVMIRBuilderHelper(builder_)} {
  module_.setTargetTriple(llvm::sys::getDefaultTargetTriple());
}

llvm::Value* LlvmIrGenerator::VisitDeclStmt(const DeclStmtNode& decl_stmt) {
  for (const auto& decl : decl_stmt.decls) {
    (void)Visit(*decl);
  }
  return nullptr;
}

llvm::Constant* LlvmIrGenerator::GenerateInitializers_(const Type& type,
                                                       ExprNode& init,
                                                       llvm::Value* addr) {
  const bool is_global = !addr;
  auto* llvm_type = builder_helper_.GetOrCreateLLVMType(type);

  if (const auto* init_list = dynamic_cast<InitListExprNode*>(&init)) {
    const auto& inits = init_list->inits;
    assert(!inits.empty() && "unexpected empty initializer list");

    if (const auto* arr_type = type.As<ConstBoundArrType>()) {
      if (arr_type->element_type().IsCharacter() && inits.size() == 1 &&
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
        } else {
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
          auto* init_val =
              GenerateInitializers_(*field->type, *inits.front(), nullptr);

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

        auto* field_addr = builder_.CreateStructGEP(
            llvm_type, addr, record_type->MemberIndex(field->id));
        GenerateInitializers_(*field->type, *inits.front(), field_addr);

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
    assert(inits.size() == 1);
    return GenerateInitializers_(type, *inits.front(), addr);
  }

  if (const auto* cast_expr = dynamic_cast<const CastExprNode*>(&init);
      cast_expr && cast_expr->expr->type->Is<ArrType, FuncType>()) {
    return GenerateInitializers_(type, *cast_expr->expr, addr);
  }

  if (const auto* str_lit = dynamic_cast<const StrLiteralExprNode*>(&init)) {
    if (const auto* arr_type = type.As<ConstBoundArrType>()) {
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
    auto* val = Visit(init);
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
    auto* init_val = Visit(init);
    // TODO: alignment
    builder_.CreateMemCpy(addr, llvm::MaybeAlign{}, init_val,
                          llvm::MaybeAlign{}, type.size());
  } else {
    // Scalar initialization.
    if (is_global) {
      assert(init.int_const_val);
      if (type.IsCharacter()) {
        return builder_.getInt8(*init.int_const_val);
      }
      assert(type.IsInteger());
      return builder_.getInt32(*init.int_const_val);
    }
    auto* val = Visit(init);
    builder_.CreateStore(val, addr);
  }
  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitVarDecl(const VarDeclNode& decl) {
  auto* type = builder_helper_.GetOrCreateLLVMType(*decl.type);

  if (decl.storage_duration == StorageDuration::kStatic) {
    const auto linkage = (decl.linkage == Linkage::kExternal)
                             ? llvm::GlobalValue::ExternalLinkage
                             : llvm::GlobalValue::InternalLinkage;
    const std::string ir_name =
        (decl.linkage == Linkage::kNone)
            ? decl.id + "." + std::to_string(static_var_counter_++)
            : decl.id;

    if (decl.IsDefinition()) {
      auto* init = decl.init
                       ? GenerateInitializers_(*decl.type, *decl.init, nullptr)
                       : llvm::Constant::getNullValue(type);

      auto* global = llvm::dyn_cast<llvm::GlobalVariable>(
          module_.getOrInsertGlobal(ir_name, init->getType()));
      // The initializer may have a different storage type for unions, or an
      // earlier `extern` declaration may have used an incomplete array type.
      if (global->getValueType() != init->getType()) {
        auto* new_global = new llvm::GlobalVariable(module_, init->getType(),
                                                    false, linkage, init);
        new_global->takeName(global);
        global->replaceAllUsesWith(new_global);
        global->eraseFromParent();
        global = new_global;
      } else {
        global->setInitializer(init);
        global->setLinkage(linkage);
      }
      decl_to_val_[&decl] = global;
    } else {
      auto* global = llvm::dyn_cast<llvm::GlobalVariable>(
          module_.getOrInsertGlobal(ir_name, type));
      global->setLinkage(linkage);
      decl_to_val_[&decl] = global;
    }
  } else {
    auto* addr = builder_.CreateAlloca(type);

    if (decl.init) {
      (void)GenerateInitializers_(*decl.type, *decl.init, addr);
    }

    decl_to_val_[&decl] = addr;
  }
  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitRecordDecl(
    const RecordDeclNode& record_decl) {
  /* Do nothing because this node only declares a type. */
  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitField(const FieldNode& field) {
  /* Do nothing because this node only declares a member type in a record. */
  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitFuncDecl(const FuncDeclNode& func_decl) {
  // NOTE: Struct/union parameters are passed by the address on the caller's
  // stack. The callee is expected to copy them to its own stack.

  // If there's already a declaration, insert the function body to it.
  // Otherwise, create one.
  auto* func = module_.getFunction(func_decl.id);
  if (!func) {
    auto* func_type = llvm::dyn_cast<llvm::FunctionType>(
        builder_helper_.GetOrCreateLLVMType(*(func_decl.type)));
    const auto linkage = (func_decl.linkage == Linkage::kInternal)
                             ? llvm::GlobalValue::InternalLinkage
                             : llvm::GlobalValue::ExternalLinkage;
    func = llvm::Function::Create(func_type, linkage, func_decl.id, module_);
    for (std::size_t i = 0; i < func_decl.parameters.size(); ++i) {
      const auto& param_type = *func_decl.parameters.at(i)->type;
      if (param_type.Is<RecordType>()) {
        auto* record_type = builder_helper_.GetOrCreateLLVMType(param_type);
        func->addParamAttr(
            i, llvm::Attribute::getWithByValType(context_, record_type));
        func->addParamAttr(
            i, llvm::Attribute::getWithAlignment(context_, llvm::Align(1)));
      }
    }
  }

  if (!func_decl.IsDefinition()) {
    return nullptr;
  }

  auto* body = llvm::BasicBlock::Create(context_, "body", func);
  builder_.SetInsertPoint(body);
  // Allocate space for parameters.
  for (auto [arg, parameter] : llvm::zip(func->args(), func_decl.parameters)) {
    (void)Visit(*parameter);
    arg.setName(parameter->id);

    auto* param_type = builder_helper_.GetOrCreateLLVMType(*parameter->type);
    auto* addr = builder_.CreateAlloca(param_type);
    if (parameter->type->Is<RecordType>()) {
      // Copy the struct/union to the callee's stack.
      builder_.CreateMemCpy(addr, llvm::MaybeAlign{}, &arg, llvm::MaybeAlign{},
                            parameter->type->size());
    } else {
      builder_.CreateStore(&arg, addr);
    }
    decl_to_val_[parameter.get()] = addr;
  }

  (void)Visit(*func_decl.body);
  if (!builder_.GetInsertBlock()->getTerminator() &&
      func_decl.type->As<FuncType>()->return_type().Is<VoidType>()) {
    builder_.CreateRetVoid();
  }
  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitParam(const ParamNode& parameter) {
  /* Do nothing */
  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitLoopInit(const LoopInitNode& loop_init) {
  std::visit([this](auto&& clause) { (void)Visit(*clause); }, loop_init.clause);
  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitCompoundStmt(
    const CompoundStmtNode& compound_stmt) {
  for (const auto& stmt : compound_stmt.stmts) {
    (void)Visit(*stmt);
  }
  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitExternDecl(
    const ExternDeclNode& extern_decl) {
  std::visit([this](auto&& extern_decl) { (void)Visit(*extern_decl); },
             extern_decl.decl);
  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitTransUnit(const TransUnitNode& trans_unit) {
  for (const auto& extern_decl : trans_unit.extern_decls) {
    (void)Visit(*extern_decl);
  }
  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitIfStmt(const IfStmtNode& if_stmt) {
  auto* predicate_val = Visit(*if_stmt.predicate);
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
  (void)Visit(*if_stmt.then);
  builder_helper_.CreateBrIfNoBrBefore(end_bb);

  if (if_stmt.or_else) {
    builder_.SetInsertPoint(else_bb);
    (void)Visit(*if_stmt.or_else);
    builder_.CreateBr(end_bb);
  }
  builder_.SetInsertPoint(end_bb);

  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitWhileStmt(const WhileStmtNode& while_stmt) {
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
    auto* predicate_val = Visit(*while_stmt.predicate);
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
  (void)Visit(*while_stmt.loop_body);
  labels_of_jumpable_blocks.pop_back();
  builder_helper_.CreateBrIfNoBrBefore(pred_bb);

  if (while_stmt.is_do_while) {
    builder_.SetInsertPoint(pred_bb);
    auto* predicate_val = Visit(*while_stmt.predicate);
    auto* zero = llvm::Constant::getNullValue(predicate_val->getType());
    auto* predicate = builder_.CreateICmpNE(predicate_val, zero);
    builder_.CreateCondBr(predicate, body_bb, end_bb);
  }
  builder_.SetInsertPoint(end_bb);

  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitForStmt(const ForStmtNode& for_stmt) {
  auto* func = builder_helper_.CurrFunc();
  auto* pred_bb = llvm::BasicBlock::Create(context_, "for_pred", func);
  auto* body_bb = llvm::BasicBlock::Create(context_, "for_body", func);
  auto* step_bb = llvm::BasicBlock::Create(context_, "for_step", func);
  auto* end_bb = llvm::BasicBlock::Create(context_, "for_end", func);

  (void)Visit(*for_stmt.loop_init);
  builder_.CreateBr(pred_bb);
  builder_.SetInsertPoint(pred_bb);
  auto* predicate_val = Visit(*for_stmt.predicate);
  if (!dynamic_cast<NullExprNode*>((for_stmt.predicate).get())) {
    assert(predicate_val);
    auto* zero = llvm::Constant::getNullValue(predicate_val->getType());
    auto* predicate = builder_.CreateICmpNE(predicate_val, zero);
    builder_.CreateCondBr(predicate, body_bb, end_bb);
  }

  builder_.SetInsertPoint(body_bb);
  labels_of_jumpable_blocks.push_back({.entry = step_bb, .exit = end_bb});
  (void)Visit(*for_stmt.loop_body);
  labels_of_jumpable_blocks.pop_back();
  builder_helper_.CreateBrIfNoBrBefore(step_bb);

  builder_.SetInsertPoint(step_bb);
  (void)Visit(*for_stmt.step);
  builder_.CreateBr(pred_bb);
  builder_.SetInsertPoint(end_bb);

  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitReturnStmt(const ReturnStmtNode& ret_stmt) {
  if (ret_stmt.expr) {
    auto* expr = Visit(*ret_stmt.expr);
    builder_.CreateRet(expr);
  } else {
    builder_.CreateRetVoid();
  }

  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitGotoStmt(const GotoStmtNode& goto_stmt) {
  llvm::BasicBlock* target_bb =
      builder_helper_.FindBBWithNameOf(goto_stmt.label);

  if (target_bb) {
    builder_.CreateBr(target_bb);
  } else {
    target_bb = llvm::BasicBlock::Create(context_, goto_stmt.label,
                                         builder_helper_.CurrFunc());
    builder_.CreateBr(target_bb);
  }

  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitBreakStmt(const BreakStmtNode& break_stmt) {
  assert(!labels_of_jumpable_blocks.empty());
  builder_helper_.CreateBrIfNoBrBefore(labels_of_jumpable_blocks.back().exit);
  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitContinueStmt(
    const ContinueStmtNode& continue_stmt) {
  assert(!labels_of_jumpable_blocks.empty());
  builder_helper_.CreateBrIfNoBrBefore(labels_of_jumpable_blocks.back().entry);
  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitSwitchStmt(
    const SwitchStmtNode& switch_stmt) {
  auto* ctrl = Visit(*switch_stmt.ctrl);
  auto* end_bb = llvm::BasicBlock::Create(context_, "switch_end",
                                          builder_helper_.CurrFunc());
  auto* sw = builder_.CreateSwitch(ctrl, end_bb);
  labels_of_jumpable_blocks.push_back({.entry = end_bb, .exit = end_bb});
  (void)Visit(*switch_stmt.stmt);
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

  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitIdLabeledStmt(
    const IdLabeledStmtNode& id_labeled_stmt) {
  llvm::BasicBlock* target_bb =
      builder_helper_.FindBBWithNameOf(id_labeled_stmt.label);

  if (!target_bb) {
    target_bb = llvm::BasicBlock::Create(context_, id_labeled_stmt.label,
                                         builder_helper_.CurrFunc());
    builder_.SetInsertPoint(target_bb);
  } else {
    builder_.SetInsertPoint(target_bb);
  }

  (void)Visit(*id_labeled_stmt.stmt);

  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitCaseStmt(const CaseStmtNode& case_stmt) {
  assert(case_stmt.expr->int_const_val);
  const auto value = *case_stmt.expr->int_const_val;
  auto* val = llvm::ConstantInt::get(builder_.getInt32Ty(), value, true);

  auto case_label = "case_" + std::to_string(value);
  auto* case_bb = llvm::BasicBlock::Create(context_, case_label,
                                           builder_helper_.CurrFunc());

  builder_.SetInsertPoint(case_bb);
  (void)Visit(*case_stmt.stmt);

  assert(!labels_of_jumpable_blocks.empty());
  labels_of_jumpable_blocks.back().cases.emplace_back(val, case_bb);

  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitDefaultStmt(
    const DefaultStmtNode& default_stmt) {
  auto* default_bb =
      llvm::BasicBlock::Create(context_, "default", builder_helper_.CurrFunc());
  builder_.SetInsertPoint(default_bb);
  (void)Visit(*default_stmt.stmt);

  assert(!labels_of_jumpable_blocks.empty());
  labels_of_jumpable_blocks.back().cases.emplace_back(nullptr, default_bb);

  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitExprStmt(const ExprStmtNode& expr_stmt) {
  (void)Visit(*expr_stmt.expr);
  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitInitListExpr(
    const InitListExprNode& init_expr) {
  // The initializer list itself has no value. Only its individual initializers
  // are relevant, so they should be visited directly.
  assert(false);
}

llvm::Value* LlvmIrGenerator::VisitNullExpr(const NullExprNode& null_expr) {
  /* do nothing */
  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitIdExpr(const IdExprNode& id_expr) {
  if (id_expr.const_expr) {
    return Visit(*id_expr.const_expr);
  }

  if (id_expr.type->Is<FuncType>()) {
    auto* func = module_.getFunction(id_expr.id);
    assert(func);
    return func;
  }

  llvm::Value* id_val = decl_to_val_.at(id_expr.decl_ref);
  if (id_expr.IsLvalue() || id_expr.type->Is<ArrType, RecordType>()) {
    if (id_expr.decl_ref->storage_duration != StorageDuration::kStatic &&
        id_expr.type->Is<ArrType>()) {
      auto* gep_type = builder_helper_.GetOrCreateLLVMType(*id_expr.type);
      auto* zero = builder_.getInt32(0);
      id_val = builder_.CreateGEP(gep_type, id_val, {zero, zero});
    }
    return id_val;
  }

  auto* id_type = builder_helper_.GetOrCreateLLVMType(*(id_expr.type));
  return builder_.CreateLoad(id_type, id_val);
}

llvm::Value* LlvmIrGenerator::VisitIntConstExpr(
    const IntConstExprNode& int_expr) {
  // NOTE: LLVM Constant does not generate IR code, it can be used directly.
  return llvm::ConstantInt::get(
      builder_helper_.GetOrCreateLLVMType(*int_expr.type), int_expr.val, true);
}

llvm::Value* LlvmIrGenerator::VisitStrLiteralExpr(
    const StrLiteralExprNode& str_expr) {
  return builder_.CreateGlobalString(str_expr.val + '\0', "", 0, &module_);
}

llvm::Value* LlvmIrGenerator::VisitArrSubExpr(
    const ArrSubExprNode& arr_sub_expr) {
  auto* index = Visit(*arr_sub_expr.index);
  auto* base_addr = Visit(*arr_sub_expr.arr);

  // Arrays would have decayed to pointers.
  const auto* ptr_type = arr_sub_expr.arr->type->As<PtrType>();
  assert(ptr_type);
  auto* base_type = builder_helper_.GetOrCreateLLVMType(ptr_type->base_type());
  auto* res_addr = builder_.CreateGEP(base_type, base_addr, {index});

  if (arr_sub_expr.IsLvalue() ||
      arr_sub_expr.type->Is<ArrType, FuncType, RecordType>()) {
    return res_addr;
  }

  return builder_.CreateLoad(base_type, res_addr);
}

llvm::Value* LlvmIrGenerator::VisitCondExpr(const CondExprNode& cond_expr) {
  auto* predicate_val = Visit(*cond_expr.predicate);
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
  auto* second_val = Visit(*cond_expr.then);
  builder_.CreateBr(end_bb);

  builder_.SetInsertPoint(third_bb);
  auto* third_val = Visit(*cond_expr.or_else);
  builder_.CreateBr(end_bb);

  builder_.SetInsertPoint(end_bb);
  if (!is_void) {
    // NOTE: Since we do not know which operand will be executed in runtime, we
    // create a Phi node to merge both values.
    auto* phi_type = cond_expr.type->Is<RecordType>()
                         ? builder_.getPtrTy()
                         : builder_helper_.GetOrCreateLLVMType(*cond_expr.type);
    auto* phi_res = builder_.CreatePHI(phi_type, 2);
    phi_res->addIncoming(second_val, second_bb);
    phi_res->addIncoming(third_val, third_bb);
    return phi_res;
  }
  return nullptr;
}

llvm::Value* LlvmIrGenerator::VisitFuncCallExpr(
    const FuncCallExprNode& call_expr) {
  // Evaluate the arguments.
  std::vector<llvm::Value*> arg_vals{};
  for (const auto& arg : call_expr.args) {
    auto* arg_val = Visit(*arg);
    arg_vals.push_back(arg_val);
  }

  auto* func_addr = Visit(*call_expr.func_expr);

  const auto* ptr_type = call_expr.func_expr->type->As<PtrType>();
  assert(ptr_type);
  auto* func_type = llvm::dyn_cast<llvm::FunctionType>(
      builder_helper_.GetOrCreateLLVMType(ptr_type->base_type()));
  assert(func_type);
  auto* call_inst = builder_.CreateCall(func_type, func_addr, arg_vals);
  // NOTE: Struct/union parameters are passed by the address on the caller's
  // stack. The callee is expected to copy them to its own stack.
  for (std::size_t i = 0; i < call_expr.args.size(); ++i) {
    const auto& arg_type = *call_expr.args.at(i)->type;
    if (arg_type.Is<RecordType>()) {
      auto* record_llvm_type = builder_helper_.GetOrCreateLLVMType(arg_type);
      call_inst->addParamAttr(
          i, llvm::Attribute::getWithByValType(context_, record_llvm_type));
      call_inst->addParamAttr(
          i, llvm::Attribute::getWithAlignment(context_, llvm::Align(1)));
    }
  }
  return call_expr.type->Is<VoidType>() ? nullptr : call_inst;
}

llvm::Value* LlvmIrGenerator::VisitPostfixArithExpr(
    const PostfixArithExprNode& postfix_expr) {
  // Equivalent to ({tmp = i; i +- = 1; tmp;}).
  auto* addr = Visit(*postfix_expr.operand);
  auto* operand = builder_.CreateLoad(
      builder_helper_.GetOrCreateLLVMType(*postfix_expr.operand->type), addr);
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
  builder_.CreateStore(res, addr);
  return operand;
}

llvm::Value* LlvmIrGenerator::VisitRecordMemExpr(
    const RecordMemExprNode& mem_expr) {
  auto* base_addr = Visit(*mem_expr.expr);
  const Type* record_type = nullptr;
  if (mem_expr.op == PostfixOperator::kArrow) {
    const auto* ptr_type = mem_expr.expr->type->As<PtrType>();
    assert(ptr_type);
    record_type = &ptr_type->base_type();
  } else {
    record_type = mem_expr.expr->type.get();
  }

  auto index = record_type->As<RecordType>()->MemberIndex(mem_expr.id);
  auto* res_addr = builder_.CreateStructGEP(
      builder_helper_.GetOrCreateLLVMType(*record_type), base_addr, index);

  if (mem_expr.IsLvalue() ||
      mem_expr.type->Is<ArrType, FuncType, RecordType>()) {
    return res_addr;
  }

  return builder_.CreateLoad(
      builder_helper_.GetOrCreateLLVMType(*mem_expr.type), res_addr);
}

llvm::Value* LlvmIrGenerator::VisitUnaryExpr(const UnaryExprNode& unary_expr) {
  // Non-null if the operand of the unary expression is an expression.
  const auto* operand =
      std::get_if<NonNullUniquePtr<ExprNode>>(&unary_expr.operand);

  switch (unary_expr.op) {
    case UnaryOperator::kIncr:
    case UnaryOperator::kDecr: {
      // Equivalent to i += 1 or i -= 1.
      // `operand` is an lvalue, so `Visit` produced its address once.
      auto* addr = Visit(**operand);
      auto* val = builder_.CreateLoad(
          builder_helper_.GetOrCreateLLVMType(*(*operand)->type), addr);

      llvm::Value* res = nullptr;
      if (const auto* operand_type = (*operand)->type->As<PtrType>()) {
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
            GetBinaryOperator(arith_op, (*operand)->type->IsUnsigned()), val,
            one);
      }

      builder_.CreateStore(res, addr);
      return res;
    }
    case UnaryOperator::kPos:
      return Visit(**operand);
    case UnaryOperator::kNeg: {
      auto* val = Visit(**operand);
      auto* zero = llvm::ConstantInt::get(val->getType(), 0, true);
      return builder_.CreateSub(zero, val);
    } break;
    case UnaryOperator::kNot: {
      auto* val = Visit(**operand);
      auto* zero = llvm::Constant::getNullValue(val->getType());
      auto* cmp = builder_.CreateICmpEQ(val, zero);
      return builder_.CreateZExt(cmp, builder_.getInt32Ty());
    }
    case UnaryOperator::kBitComp: {
      auto* val = Visit(**operand);
      auto* all_ones = llvm::ConstantInt::get(val->getType(), -1, true);
      return builder_.CreateXor(val, all_ones);
    }
    case UnaryOperator::kAddr:
      // `operand` is an lvalue (or function designator), which evaluates to its
      // address.
      return Visit(**operand);
    case UnaryOperator::kDeref: {
      auto* addr = Visit(**operand);

      if ((*operand)->type->IsFuncPtr()) {
        // No-op; the value is still the function itself.
        return addr;
      }

      if (unary_expr.IsLvalue() ||
          unary_expr.type->Is<ArrType, FuncType, RecordType>()) {
        return addr;
      }
      return builder_.CreateLoad(
          builder_helper_.GetOrCreateLLVMType(*(unary_expr.type)), addr);
    }
    case UnaryOperator::kSizeof: {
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
      return llvm::ConstantInt::get(
          builder_helper_.GetOrCreateLLVMType(*unary_expr.type),
          operand_type.size());
    }
  }

  assert(false);
}

llvm::Value* LlvmIrGenerator::VisitCastExpr(const CastExprNode& cast_expr) {
  auto* val = Visit(*cast_expr.expr);

  if (cast_expr.type->Is<VoidType>()) {
    return nullptr;
  }

  auto* src = val->getType();
  auto* dst = builder_helper_.GetOrCreateLLVMType(*cast_expr.type);

  // Is a cast to the same type;
  // including pointer-to-pointer casts and decay casts.
  if (src == dst) {
    return val;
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
    return val;
  }

  if (src->isPointerTy() && dst->isIntegerTy()) {
    return builder_.CreatePtrToInt(val, dst);
  }
  if (src->isIntegerTy() && dst->isPointerTy()) {
    return builder_.CreateIntToPtr(val, dst);
  }
  assert(false);
}

llvm::Value* LlvmIrGenerator::VisitBinaryExpr(const BinaryExprNode& bin_expr) {
  auto lhs_binop_rhs = [&]() {
    auto* lhs_val = Visit(*bin_expr.lhs);
    auto* rhs_val = Visit(*bin_expr.rhs);
    return builder_.CreateBinOp(
        GetBinaryOperator(bin_expr.op, bin_expr.type->IsUnsigned()), lhs_val,
        rhs_val);
  };
  switch (bin_expr.op) {
    case BinaryOperator::kComma:
      // For the comma operator, the value of its left operand is not used, so
      // we passed right hand side operand to the upper level.
      (void)Visit(*bin_expr.lhs);
      return Visit(*bin_expr.rhs);
    case BinaryOperator::kLand:
    case BinaryOperator::kLor: {
      auto* func = builder_helper_.CurrFunc();
      auto* rhs_bb = llvm::BasicBlock::Create(context_, "logic_rhs", func);
      auto* short_circuit_bb =
          llvm::BasicBlock::Create(context_, "short_circuit", func);
      auto* end_bb = llvm::BasicBlock::Create(context_, "logic_end", func);
      auto* lhs_val = Visit(*bin_expr.lhs);
      auto* lhs_zero = llvm::Constant::getNullValue(lhs_val->getType());
      auto* lhs_res =
          builder_.CreateCmp(bin_expr.op == BinaryOperator::kLand
                                 ? llvm::CmpInst::Predicate::ICMP_NE
                                 : llvm::CmpInst::Predicate::ICMP_EQ,
                             lhs_val, lhs_zero);
      builder_.CreateCondBr(lhs_res, rhs_bb, short_circuit_bb);
      builder_.SetInsertPoint(rhs_bb);
      auto* rhs_val = Visit(*bin_expr.rhs);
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
      return builder_.CreateZExt(
          phi_res, builder_helper_.GetOrCreateLLVMType(*bin_expr.type));
    }
    case BinaryOperator::kGt:
    case BinaryOperator::kGte:
    case BinaryOperator::kLt:
    case BinaryOperator::kLte:
    case BinaryOperator::kEq:
    case BinaryOperator::kNeq: {
      auto* lhs_val = Visit(*bin_expr.lhs);
      auto* rhs_val = Visit(*bin_expr.rhs);
      auto* cmp = builder_.CreateCmp(
          GetCmpPredicate(bin_expr.op, bin_expr.lhs->type->IsUnsigned()),
          lhs_val, rhs_val);
      return builder_.CreateZExt(
          cmp, builder_helper_.GetOrCreateLLVMType(*bin_expr.type));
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
        auto* ptr = Visit(*lhs);
        auto* index = Visit(*rhs);
        auto* base_type = builder_helper_.GetOrCreateLLVMType(
            lhs->type->As<PtrType>()->base_type());
        return builder_.CreateGEP(base_type, ptr, {index});
      }

      return lhs_binop_rhs();
    }
    case BinaryOperator::kSub: {
      const auto* lhs = bin_expr.lhs.get();
      const auto* rhs = bin_expr.rhs.get();
      // Is pointer arithmetic.
      if (lhs->type->Is<PtrType>()) {
        // Handle (ptr - int).
        if (rhs->type->IsInteger()) {
          auto* ptr = Visit(*lhs);
          auto* index = Visit(*rhs);
          index = builder_.CreateMul(index, builder_.getInt32(-1));
          auto* base_type = builder_helper_.GetOrCreateLLVMType(
              lhs->type->As<PtrType>()->base_type());
          return builder_.CreateGEP(base_type, ptr, {index});
        }
        // Handle (ptr - ptr).
        if (rhs->type->Is<PtrType>()) {
          // [addr(lhs) - addr(rhs)] / base_size
          auto* lhs_addr = Visit(*lhs);
          auto* rhs_addr = Visit(*rhs);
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
          return builder_.CreateTrunc(
              res64, builder_helper_.GetOrCreateLLVMType(*bin_expr.type));
        }
        assert(false);
      }

      return lhs_binop_rhs();
    }
    default:
      return lhs_binop_rhs();
  }
}

llvm::Value* LlvmIrGenerator::VisitSimpleAssignmentExpr(
    const SimpleAssignmentExprNode& assign_expr) {
  auto* lhs_addr = Visit(*assign_expr.lhs);
  auto* rhs = Visit(*assign_expr.rhs);

  if (assign_expr.type->Is<RecordType>()) {
    // C structs are trivially copyable through memcpy.
    // TODO: alignment
    builder_.CreateMemCpy(lhs_addr, llvm::MaybeAlign{}, rhs, llvm::MaybeAlign{},
                          assign_expr.type->size());
    return lhs_addr;
  } else {
    builder_.CreateStore(rhs, lhs_addr);
    return rhs;
  }
}

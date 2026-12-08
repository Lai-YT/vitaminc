#include "codegen/llvm/ir_builder_helper.hpp"

#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Type.h>

#include <algorithm>
#include <cassert>
#include <stdexcept>
#include <string>
#include <vector>

#include "support/type.hpp"

bool HasTerminator(llvm::BasicBlock* bb) {
  for (auto& it : *bb) {
    if (it.isTerminator()) {
      return true;
    }
  }
  return false;
}

void LLVMIRBuilderHelper::CreateBrIfNoBrBefore(llvm::BasicBlock* next_bb) {
  auto* bb = builder_.GetInsertBlock();
  if (!HasTerminator(bb)) {
    builder_.CreateBr(next_bb);
  }
}

void LLVMIRBuilderHelper::CurrBBFallThroughNextBB(llvm::BasicBlock* curr_bb,
                                                  llvm::BasicBlock* next_bb) {
  if (!HasTerminator(curr_bb)) {
    builder_.SetInsertPoint(curr_bb);
    builder_.CreateBr(next_bb);
  }
}

llvm::BasicBlock* LLVMIRBuilderHelper::FindBBWithNameOf(const std::string& id) {
  auto* func = builder_.GetInsertBlock()->getParent();
  for (auto& bb_iter : *func) {
    if (bb_iter.getName() == id) {
      return &(bb_iter);
    }
  }
  return nullptr;
}

llvm::Function* LLVMIRBuilderHelper::CurrFunc() {
  return builder_.GetInsertBlock()->getParent();
}

llvm::Type* LLVMIRBuilderHelper::GetOrCreateLLVMType(const Type& type) {
  if (type.IsPrim()) {
    if (type.IsEqual(PrimitiveType::kInt)) {
      return builder_.getInt32Ty();
    }
    throw std::runtime_error{"unknown type in GetOrCreateLLVMType!"};
  } else if (type.IsPtr()) {
    return builder_.getPtrTy();
  } else if (type.IsArr()) {
    const auto* arr_type = dynamic_cast<const ArrType*>(&type);
    return llvm::ArrayType::get(GetOrCreateLLVMType(arr_type->element_type()),
                                arr_type->len());
  } else if (type.IsStruct()) {
    const auto* record_type = dynamic_cast<const RecordType*>(&type);
    // A prefix is needed to distinguish struct and union with the same name.
    const auto name = "struct_" + record_type->id();
    if (auto* struct_type =
            llvm::StructType::getTypeByName(builder_.getContext(), name)) {
      // Names should be unique; not checking field types.
      return struct_type;
    }
    // New type; create it.
    std::vector<llvm::Type*> field_types;
    for (const auto& field : record_type->fields()) {
      field_types.push_back(GetOrCreateLLVMType(*(field->type)));
    }
    return llvm::StructType::create(builder_.getContext(), field_types, name);
  } else if (type.IsUnion()) {
    const auto* record_type = dynamic_cast<const RecordType*>(&type);
    // A prefix is needed to distinguish struct and union with the same name.
    const auto name = "union_" + record_type->id();
    if (auto* struct_type =
            llvm::StructType::getTypeByName(builder_.getContext(), name)) {
      // Names should be unique; not checking field types.
      return struct_type;
    }
    // New type; create it.
    // A union is represented as a struct containing its largest field.
    const auto& fields = record_type->fields();
    auto largest_field = std::max_element(
        fields.begin(), fields.end(), [](const auto& lhs, const auto& rhs) {
          return lhs->type->size() < rhs->type->size();
        });

    std::vector<llvm::Type*> field_types;
    if (largest_field != fields.end()) {
      field_types.push_back(GetOrCreateLLVMType(*(*largest_field)->type));
    }
    return llvm::StructType::create(builder_.getContext(), field_types, name);
  } else if (type.IsEnum()) {
    return builder_.getInt32Ty();
  } else if (type.IsFunc()) {
    const auto& func_type = dynamic_cast<const FuncType&>(type);
    auto* return_type = GetOrCreateLLVMType(func_type.return_type());
    std::vector<llvm::Type*> param_types;
    for (const auto& param_type : func_type.param_types()) {
      param_types.push_back(GetOrCreateLLVMType(*param_type));
    }
    return llvm::FunctionType::get(return_type, param_types,
                                   func_type.IsVariadic());
  }

  assert(false);
  return nullptr;
}

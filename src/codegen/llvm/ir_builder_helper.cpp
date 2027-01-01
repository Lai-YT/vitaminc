#include "codegen/llvm/ir_builder_helper.hpp"

#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Type.h>

#include <algorithm>
#include <cassert>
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

// FIXME: Unnamed struct/union are alreadys recognized as the same because of
// the name-based lookup.
llvm::Type* LLVMIRBuilderHelper::GetOrCreateLLVMType(const Type& type) {
  if (type.Is<VoidType>()) {
    return builder_.getVoidTy();
  } else if (type.Is<ShortType, UShortType>()) {
    return builder_.getInt16Ty();
  } else if (type.Is<Int32Type, UInt32Type, EnumType>()) {
    return builder_.getInt32Ty();
  } else if (type.Is<LongType, ULongType, LongLongType, ULongLongType>()) {
    return builder_.getInt64Ty();
  } else if (type.IsCharacter()) {
    return builder_.getInt8Ty();
  } else if (type.Is<PtrType>()) {
    return builder_.getPtrTy();
  } else if (const auto* arr_type = type.As<ConstBoundArrType>()) {
    return llvm::ArrayType::get(GetOrCreateLLVMType(arr_type->element_type()),
                                arr_type->len());
  } else if (const auto* arr_type = type.As<UnboundedArrType>()) {
    // External declarations such as `extern int arr[];` use `[0 x T]` until a
    // definition provides the concrete bound.
    return llvm::ArrayType::get(GetOrCreateLLVMType(arr_type->element_type()),
                                0);
  } else if (const auto* struct_type = type.As<StructType>()) {
    // A prefix is needed to distinguish struct and union with the same name.
    const auto name =
        "struct." + (struct_type->IsUnnamed() ? "anon" : struct_type->id());
    if (auto* struct_type =
            llvm::StructType::getTypeByName(builder_.getContext(), name)) {
      // Names should be unique; not checking field types.
      return struct_type;
    }
    // New type; create it.
    std::vector<llvm::Type*> field_types;
    for (const auto& field : struct_type->fields()) {
      field_types.push_back(GetOrCreateLLVMType(*(field->type)));
    }
    return llvm::StructType::create(builder_.getContext(), field_types, name,
                                    /*isPacked=*/true);
  } else if (const auto* union_type = type.As<UnionType>()) {
    // A prefix is needed to distinguish struct and union with the same name.
    const auto name =
        "union." + (union_type->IsUnnamed() ? "anon" : union_type->id());
    if (auto* struct_type =
            llvm::StructType::getTypeByName(builder_.getContext(), name)) {
      // Names should be unique; not checking field types.
      return struct_type;
    }
    // New type; create it.
    // A union is represented as a struct containing its largest field.
    const auto& fields = union_type->fields();
    auto largest_field = std::max_element(
        fields.begin(), fields.end(), [](const auto& lhs, const auto& rhs) {
          return lhs->type->size() < rhs->type->size();
        });

    std::vector<llvm::Type*> field_types;
    if (largest_field != fields.end()) {
      field_types.push_back(GetOrCreateLLVMType(*(*largest_field)->type));
    }
    return llvm::StructType::create(builder_.getContext(), field_types, name,
                                    /*isPacked=*/true);
  } else if (const auto* func_type = type.As<FuncType>()) {
    auto* return_type = GetOrCreateLLVMType(func_type->return_type());
    std::vector<llvm::Type*> param_types;
    for (const auto& param_type : func_type->param_types()) {
      // Struct/union parameters are passed by the address on the caller's
      // stack.
      param_types.push_back(param_type->Is<RecordType>()
                                ? builder_.getPtrTy()
                                : GetOrCreateLLVMType(*param_type));
    }
    return llvm::FunctionType::get(return_type, param_types,
                                   func_type->IsVariadic());
  }

  assert(false);
  return nullptr;
}

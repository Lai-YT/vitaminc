#include "support/type.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iterator>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

bool Type::IsFuncPtr() const noexcept {
  if (const auto* ptr = this->As<PtrType>()) {
    return ptr->base_type().Is<FuncType>();
  }
  return false;
}

bool Type::IsVoidPtr() const noexcept {
  if (const auto* ptr = this->As<PtrType>()) {
    return ptr->base_type().Is<VoidType>();
  }
  return false;
}

bool Type::IsObject() const noexcept {
  return !Is<FuncType>() && !IsIncomplete();
}

bool Type::IsCharacter() const noexcept {
  return Is<CharType, UCharType, SCharType>();
}

bool Type::IsInteger() const noexcept {
  return Is<Int32Type, UInt32Type, EnumType>() || IsCharacter();
}

bool Type::IsArithmetic() const noexcept {
  return IsInteger();
}

bool Type::IsReal() const noexcept {
  return IsInteger();
}

bool Type::IsScalar() const noexcept {
  return IsArithmetic() || Is<PtrType>();
}

bool Type::IsSigned() const noexcept {
  return Is<CharType, SCharType, Int32Type, EnumType>();
}

bool Type::IsUnsigned() const noexcept {
  return Is<UCharType, UInt32Type>();
}

bool UnknownType::IsEqual(const Type& that) const noexcept {
  assert(false);
}

std::size_t UnknownType::size() const {
  assert(false);
}

std::string UnknownType::ToString() const {
  return "unknown";
}

std::unique_ptr<Type> UnknownType::Clone() const {
  return std::make_unique<UnknownType>();
}

bool Int32Type::IsEqual(const Type& that) const noexcept {
  return that.Is<Int32Type>();
}

std::size_t Int32Type::size() const {
  return 4;
}

std::string Int32Type::ToString() const {
  return "int";
}

std::unique_ptr<Type> Int32Type::Clone() const {
  return std::make_unique<Int32Type>();
}

bool Int32Type::ConvertibleHook_(const Type& that) const noexcept {
  return that.IsArithmetic();
}

bool UInt32Type::IsEqual(const Type& that) const noexcept {
  return that.Is<UInt32Type>();
}

std::size_t UInt32Type::size() const {
  return 4;
}

std::string UInt32Type::ToString() const {
  return "unsigned int";
}

std::unique_ptr<Type> UInt32Type::Clone() const {
  return std::make_unique<UInt32Type>();
}

bool UInt32Type::ConvertibleHook_(const Type& that) const noexcept {
  return that.IsArithmetic();
}

bool CharType::IsEqual(const Type& that) const noexcept {
  return that.Is<CharType>();
}

std::size_t CharType::size() const {
  return 1;
}

std::string CharType::ToString() const {
  return "char";
}

std::unique_ptr<Type> CharType::Clone() const {
  return std::make_unique<CharType>();
}

bool CharType::ConvertibleHook_(const Type& that) const noexcept {
  return that.IsArithmetic();
}

bool UCharType::IsEqual(const Type& that) const noexcept {
  return that.Is<UCharType>();
}

std::size_t UCharType::size() const {
  return 1;
}

std::string UCharType::ToString() const {
  return "unsigned char";
}

std::unique_ptr<Type> UCharType::Clone() const {
  return std::make_unique<UCharType>();
}

bool UCharType::ConvertibleHook_(const Type& that) const noexcept {
  return that.IsArithmetic();
}

bool SCharType::IsEqual(const Type& that) const noexcept {
  return that.Is<SCharType>();
}

std::size_t SCharType::size() const {
  return 1;
}

std::string SCharType::ToString() const {
  return "signed char";
}

std::unique_ptr<Type> SCharType::Clone() const {
  return std::make_unique<SCharType>();
}

bool SCharType::ConvertibleHook_(const Type& that) const noexcept {
  return that.IsArithmetic();
}

bool VoidType::IsEqual(const Type& that) const noexcept {
  return that.Is<VoidType>();
}

std::size_t VoidType::size() const {
  assert(false);
}

std::string VoidType::ToString() const {
  return "void";
}

std::unique_ptr<Type> VoidType::Clone() const {
  return std::make_unique<VoidType>();
}

bool PtrType::IsEqual(const Type& that) const noexcept {
  const auto* that_ptr = that.As<PtrType>();
  if (!that_ptr) {
    return false;
  }

  const auto& lhs = *base_type_;
  const auto& rhs = *that_ptr->base_type_;

  if (lhs.IsIncomplete() || rhs.IsIncomplete()) {
    return lhs.IsIncomplete() && rhs.IsIncomplete() &&
           // XXX: Same struct/union type, same id.
           lhs.ToString() == rhs.ToString();
  }

  return lhs.IsEqual(rhs);
}

std::size_t PtrType::size() const {
  return 8;  // NOLINT(cppcoreguidelines-avoid-magic-numbers)
}

std::string PtrType::ToString() const {
  // For function pointer types, the '*' is placed between the return type and
  // the parameter list.
  if (const auto* base_func = base_type_->As<FuncType>()) {
    auto str = base_func->return_type().ToString() + " (*)(";
    for (auto i = std::size_t{0}, e = base_func->param_types().size(); i < e;
         ++i) {
      str += base_func->param_types().at(i)->ToString();
      if (i < e - 1) {
        str += ", ";
      }
    }
    str += ")";
    return str;
  }
  return base_type_->ToString() + "*";
}

std::unique_ptr<Type> PtrType::Clone() const {
  return std::make_unique<PtrType>(base_type_->Clone());
}

bool PtrType::ConvertibleHook_(const Type& that) const noexcept {
  if (const auto* that_ptr = that.As<PtrType>()) {
    return (base_type_->Is<VoidType>() &&
            !that_ptr->base_type().Is<FuncType>()) ||
           (that_ptr->base_type().Is<VoidType>() &&
            !base_type_->Is<FuncType>());
  }
  return false;
}

bool ArrType::IsEqual(const Type& that) const noexcept {
  const auto* that_arr = that.As<ArrType>();
  if (!that_arr) {
    return false;
  }

  // For two array types to be compatible, both shall have compatible element
  // types, and if both size specifiers are present, and are integer constant
  // expressions, then both size specifiers shall have the same constant
  // value.

  const auto& lhs = *element_type_;
  const auto& rhs = *that_arr->element_type_;

  if (IsIncomplete() || that_arr->IsIncomplete()) {
    return lhs.IsEqual(rhs);
  }

  return lhs.IsEqual(rhs) && len_ == that_arr->len_;
}

std::unique_ptr<Type> ArrType::Decay() const noexcept {
  return std::make_unique<PtrType>(element_type_->Clone());
}

bool ArrType::ConvertibleHook_(const Type& that) const noexcept {
  // An array type can be implicitly converted to a pointer to its element
  // type (or void*).
  return Decay()->IsConvertibleTo(that);
}

/// @note The size of an array is (size of base type) * (number of elements).
std::size_t ArrType::size() const {
  assert(!IsIncomplete());
  return element_type_->size() * len_;
}

std::string ArrType::ToString() const {
  if (IsIncomplete()) {
    return element_type_->ToString() + "[]";
  }
  return element_type_->ToString() + "[" + std::to_string(len_) + "]";
}

std::unique_ptr<Type> ArrType::Clone() const {
  return std::make_unique<ArrType>(element_type_->Clone(), len_);
}

std::size_t ArrType::len() const {
  return len_;
}

bool FuncType::IsEqual(const Type& that) const noexcept {
  if (const auto* that_func = that.As<FuncType>()) {
    if (that_func->param_types_.size() != param_types_.size()) {
      return false;
    }
    if (!that_func->return_type_->IsEqual(*return_type_)) {
      return false;
    }
    for (auto i = std::size_t{0}, e = param_types_.size(); i < e; ++i) {
      if (!that_func->param_types_.at(i)->IsEqual(*param_types_.at(i))) {
        return false;
      }
    }
    return that_func->is_variadic_ == is_variadic_;
  }
  return false;
}

std::unique_ptr<Type> FuncType::Decay() const noexcept {
  return std::make_unique<PtrType>(this->Clone());
}

bool FuncType::ConvertibleHook_(const Type& that) const noexcept {
  // A function type can be implicitly converted to a pointer to the function.
  if (const auto* that_ptr = that.As<PtrType>()) {
    return this->IsConvertibleTo(that_ptr->base_type());
  }
  return false;
}

std::size_t FuncType::size() const {
  assert(false);
}

std::string FuncType::ToString() const {
  auto str = return_type_->ToString() + " (";
  for (auto i = std::size_t{0}, e = param_types_.size(); i < e; ++i) {
    str += param_types_.at(i)->ToString();
    if (i < e - 1) {
      str += ", ";
    }
  }
  if (is_variadic_) {
    str += ", ...";
  }
  str += ")";
  return str;
}

std::unique_ptr<Type> FuncType::Clone() const {
  auto cloned_return_type = return_type_->Clone();
  auto cloned_param_types = std::vector<std::unique_ptr<Type>>{};
  for (const auto& param_type : param_types_) {
    cloned_param_types.push_back(param_type->Clone());
  }
  return std::make_unique<FuncType>(std::move(cloned_return_type),
                                    std::move(cloned_param_types),
                                    is_variadic_);
}

std::string StructType::id() const noexcept {
  return id_;
}

bool StructType::IsMember(const std::string& id) const noexcept {
  for (const auto& field : fields_) {
    if (field->id == id) {
      return true;
    }
  }

  return false;
}

const Type& StructType::MemberType(const std::string& id) const {
  for (const auto& field : fields_) {
    if (field->id == id) {
      return *field->type;
    }
  }

  throw std::runtime_error{"member not found in struct!"};
}

std::size_t StructType::MemberIndex(const std::string& id) const {
  for (auto i = std::size_t{0}, e = fields_.size(); i < e; ++i) {
    const auto& field = fields_.at(i);
    if (field->id == id) {
      return i;
    }
  }

  throw std::runtime_error{"member not found in struct!"};
}

std::size_t StructType::OffsetOf(const std::string& id) const {
  std::size_t offset = 0;
  for (auto i = std::size_t{0}, e = fields_.size(); i < e; ++i) {
    const auto& field = fields_.at(i);
    if (field->id == id) {
      return offset;
    }

    offset += field->type->size();
  }

  throw std::runtime_error{"member not found in struct!"};
}

std::size_t StructType::OffsetOf(const std::size_t index) const {
  if (index >= fields_.size()) {
    throw std::out_of_range{"index out of bound!"};
  }

  auto end = std::next(fields_.cbegin(), (long)index);
  return std::accumulate(
      fields_.cbegin(), end, std::size_t{0},
      [](auto&& size, auto&& field) { return size + field->type->size(); });
}

std::size_t StructType::SlotCount() const noexcept {
  return fields_.size();
}

bool StructType::IsEqual(const Type& that) const noexcept {
  // 6.2.7 Moreover, two structure, union, or enumerated types declared in
  // separate translation units are compatible if their tags and members satisfy
  // the following requirements: If one is declared with a tag, the other shall
  // be declared with the same tag. If both are complete types, then the
  // following additional requirements apply: there shall be a one-to-one
  // correspondence between their members such that each pair of corresponding
  // members are declared with compatible types, and such that if one member of
  // a corresponding pair is declared with a name, the other member is declared
  // with the same name. For two structures, corresponding members shall be
  // declared in the same order. For two structures or unions, corresponding
  // bit-fields shall have the same widths.
  const auto* that_struct = that.As<StructType>();
  if (!that_struct) {
    return false;
  }

  if (that_struct->id_ != id_) {
    return false;
  }

  if (that_struct->fields_.size() != fields_.size()) {
    return false;
  }

  for (auto i = std::size_t{0}, e = fields_.size(); i < e; ++i) {
    const auto& that_field = that_struct->fields_.at(i);
    const auto& field = fields_.at(i);
    if (that_field->id != field->id ||
        !that_field->type->IsEqual(*field->type)) {
      return false;
    }
  }
  return true;
}

std::size_t StructType::size() const {
  assert(!IsIncomplete());
  // TODO: There may be unnamed padding at the end of a structure or union.
  auto size = std::size_t{0};
  assert(!fields_.empty());
  for (const auto& field : fields_) {
    size += field->type->size();
  }
  return size;
}

std::string StructType::ToString() const {
  if (IsUnnamed()) {
    return "struct (unnamed)";
  }
  return "struct " + id_;
}

std::unique_ptr<Type> StructType::Clone() const {
  auto cloned_fields = std::vector<std::unique_ptr<Field>>{};
  for (const auto& field : fields_) {
    auto cloned_field =
        std::make_unique<Field>(field->id, field->type->Clone());
    cloned_fields.push_back(std::move(cloned_field));
  }
  return std::make_unique<StructType>(id_, std::move(cloned_fields));
}

std::string UnionType::id() const noexcept {
  return id_;
}

bool UnionType::IsMember(const std::string& id) const noexcept {
  for (const auto& field : fields_) {
    if (field->id == id) {
      return true;
    }
  }

  return false;
}

const Type& UnionType::MemberType(const std::string& id) const {
  for (const auto& field : fields_) {
    if (field->id == id) {
      return *field->type;
    }
  }

  throw std::runtime_error{"member not found in union!"};
}

std::size_t UnionType::MemberIndex(const std::string& id) const {
  for (auto i = std::size_t{0}, e = fields_.size(); i < e; ++i) {
    const auto& field = fields_.at(i);
    if (field->id == id) {
      return 0;
    }
  }

  throw std::runtime_error{"member not found in union!"};
}

std::size_t UnionType::OffsetOf(const std::string& id) const {
  return 0;
}

std::size_t UnionType::OffsetOf(const std::size_t index) const {
  return 0;
}

std::size_t UnionType::SlotCount() const noexcept {
  return fields_.size() > 0 ? 1 : 0;
}

bool UnionType::IsEqual(const Type& that) const noexcept {
  // 6.2.7 Moreover, two structure, union, or enumerated types declared in
  // separate translation units are compatible if their tags and members satisfy
  // the following requirements: If one is declared with a tag, the other shall
  // be declared with the same tag. If both are complete types, then the
  // following additional requirements apply: there shall be a one-to-one
  // correspondence between their members such that each pair of corresponding
  // members are declared with compatible types, and such that if one member of
  // a corresponding pair is declared with a name, the other member is declared
  // with the same name. For two structures, corresponding members shall be
  // declared in the same order. For two structures or unions, corresponding
  // bit-fields shall have the same widths.
  const auto* that_union = that.As<UnionType>();
  if (!that_union) {
    return false;
  }

  if (that_union->id_ != id_) {
    return false;
  }

  if (that_union->fields_.size() != fields_.size()) {
    return false;
  }

  for (auto i = std::size_t{0}, e = fields_.size(); i < e; ++i) {
    const auto& that_field = that_union->fields_.at(i);
    const auto& field = fields_.at(i);
    if (that_field->id != field->id ||
        !that_field->type->IsEqual(*field->type)) {
      return false;
    }
  }
  return true;
}

std::size_t UnionType::size() const {
  assert(!IsIncomplete());
  // The size of a union is sufficient to contain the largest of its members.
  // TODO: There may be unnamed padding at the end of a structure or union.
  auto size = std::size_t{0};
  for (const auto& field : fields_) {
    size = std::max(size, field->type->size());
  }
  return size;
}

std::string UnionType::ToString() const {
  if (IsUnnamed()) {
    return "union (unnamed)";
  }
  return "union " + id_;
}

std::unique_ptr<Type> UnionType::Clone() const {
  auto cloned_fields = std::vector<std::unique_ptr<Field>>{};
  for (const auto& field : fields_) {
    auto cloned_field =
        std::make_unique<Field>(field->id, field->type->Clone());
    cloned_fields.push_back(std::move(cloned_field));
  }
  return std::make_unique<UnionType>(id_, std::move(cloned_fields));
}

std::string EnumType::id() const noexcept {
  return id_;
}

bool EnumType::IsEqual(const Type& that) const noexcept {
  // 6.2.7 Moreover, two structure, union, or enumerated types declared in
  // separate translation units are compatible if their tags and members satisfy
  // the following requirements: If one is declared with a tag, the other shall
  // be declared with the same tag. If both are complete types, then the
  // following additional requirements apply: there shall be a one-to-one
  // correspondence between their members such that each pair of corresponding
  // members are declared with compatible types, and such that if one member of
  // a corresponding pair is declared with a name, the other member is declared
  // with the same name. ... For two enumerations, corresponding members shall
  // have the same values.
  if (const auto* that_enum = that.As<EnumType>()) {
    return that_enum->id_ == id_;
  }
  // TODO: compare enumerator values
  return false;
}

std::size_t EnumType::size() const {
  return Int32Type{}.size();
}

std::string EnumType::ToString() const {
  if (IsUnnamed()) {
    return "enum (unnamed)";
  }
  return "enum " + id_;
}

std::unique_ptr<Type> EnumType::Clone() const {
  return std::make_unique<EnumType>(id_);
}

bool EnumType::ConvertibleHook_(const Type& that) const noexcept {
  return that.IsArithmetic();
}

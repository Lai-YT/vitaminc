#include "support/type.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iterator>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "support/unique_ptr.hpp"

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
  return Is<ShortType, UShortType, Int32Type, UInt32Type, LongType, ULongType,
            LongLongType, ULongLongType, EnumType>() ||
         IsCharacter();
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
  return Is<CharType, SCharType, ShortType, Int32Type, LongType, LongLongType,
            EnumType>();
}

bool Type::IsUnsigned() const noexcept {
  return Is<UCharType, UShortType, UInt32Type, ULongType, ULongLongType>();
}

bool Type::Is64BitScalar() const noexcept {
  return IsScalar() &&
         size() == 8;  // NOLINT(cppcoreguidelines-avoid-magic-numbers)
}

int Type::IntegerRank() const noexcept {
  assert(IsInteger() && "not an integer type");

  if (IsCharacter()) {
    return 1;
  }
  if (Is<ShortType, UShortType>()) {
    return 2;
  }
  if (Is<Int32Type, UInt32Type, EnumType>()) {
    return 3;
  }
  if (Is<LongType, ULongType>()) {
    return 4;
  }
  if (Is<LongLongType, ULongLongType>()) {
    return 5;  // NOLINT(cppcoreguidelines-avoid-magic-numbers)
  }
  return 0;
}

bool UnknownType::IsEqual(const Type& that) const noexcept {
  assert(false && "UnknownType must be resolved before IsEqual");
  return false;
}

std::size_t UnknownType::size() const {
  assert(false && "cannot query size of an unknown type");
  return 0;
}

std::string UnknownType::ToString() const {
  return "unknown";
}

NonNullUniquePtr<Type> UnknownType::Clone() const {
  return MakeNonNullUniquePtr<UnknownType>();
}

bool ShortType::IsEqual(const Type& that) const noexcept {
  return that.Is<ShortType>();
}

std::size_t ShortType::size() const {
  return 2;
}

std::string ShortType::ToString() const {
  return "short";
}

NonNullUniquePtr<Type> ShortType::Clone() const {
  return MakeNonNullUniquePtr<ShortType>();
}

bool ShortType::ConvertibleHook_(const Type& that) const noexcept {
  return that.IsArithmetic();
}

bool UShortType::IsEqual(const Type& that) const noexcept {
  return that.Is<UShortType>();
}

std::size_t UShortType::size() const {
  return 2;
}

std::string UShortType::ToString() const {
  return "unsigned short";
}

NonNullUniquePtr<Type> UShortType::Clone() const {
  return MakeNonNullUniquePtr<UShortType>();
}

bool UShortType::ConvertibleHook_(const Type& that) const noexcept {
  return that.IsArithmetic();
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

NonNullUniquePtr<Type> Int32Type::Clone() const {
  return MakeNonNullUniquePtr<Int32Type>();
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

NonNullUniquePtr<Type> UInt32Type::Clone() const {
  return MakeNonNullUniquePtr<UInt32Type>();
}

bool UInt32Type::ConvertibleHook_(const Type& that) const noexcept {
  return that.IsArithmetic();
}

bool LongType::IsEqual(const Type& that) const noexcept {
  return that.Is<LongType>();
}

std::size_t LongType::size() const {
  return 8;  // NOLINT(cppcoreguidelines-avoid-magic-numbers)
}

std::string LongType::ToString() const {
  return "long";
}

NonNullUniquePtr<Type> LongType::Clone() const {
  return MakeNonNullUniquePtr<LongType>();
}

bool LongType::ConvertibleHook_(const Type& that) const noexcept {
  return that.IsArithmetic();
}

bool ULongType::IsEqual(const Type& that) const noexcept {
  return that.Is<ULongType>();
}

std::size_t ULongType::size() const {
  return 8;  // NOLINT(cppcoreguidelines-avoid-magic-numbers)
}

std::string ULongType::ToString() const {
  return "unsigned long";
}

NonNullUniquePtr<Type> ULongType::Clone() const {
  return MakeNonNullUniquePtr<ULongType>();
}

bool ULongType::ConvertibleHook_(const Type& that) const noexcept {
  return that.IsArithmetic();
}

bool LongLongType::IsEqual(const Type& that) const noexcept {
  return that.Is<LongLongType>();
}

std::size_t LongLongType::size() const {
  return 8;  // NOLINT(cppcoreguidelines-avoid-magic-numbers)
}

std::string LongLongType::ToString() const {
  return "long long";
}

NonNullUniquePtr<Type> LongLongType::Clone() const {
  return MakeNonNullUniquePtr<LongLongType>();
}

bool LongLongType::ConvertibleHook_(const Type& that) const noexcept {
  return that.IsArithmetic();
}

bool ULongLongType::IsEqual(const Type& that) const noexcept {
  return that.Is<ULongLongType>();
}

std::size_t ULongLongType::size() const {
  return 8;  // NOLINT(cppcoreguidelines-avoid-magic-numbers)
}

std::string ULongLongType::ToString() const {
  return "unsigned long long";
}

NonNullUniquePtr<Type> ULongLongType::Clone() const {
  return MakeNonNullUniquePtr<ULongLongType>();
}

bool ULongLongType::ConvertibleHook_(const Type& that) const noexcept {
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

NonNullUniquePtr<Type> CharType::Clone() const {
  return MakeNonNullUniquePtr<CharType>();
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

NonNullUniquePtr<Type> UCharType::Clone() const {
  return MakeNonNullUniquePtr<UCharType>();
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

NonNullUniquePtr<Type> SCharType::Clone() const {
  return MakeNonNullUniquePtr<SCharType>();
}

bool SCharType::ConvertibleHook_(const Type& that) const noexcept {
  return that.IsArithmetic();
}

bool VoidType::IsEqual(const Type& that) const noexcept {
  return that.Is<VoidType>();
}

std::size_t VoidType::size() const {
  assert(false && "cannot query size of void type");
  return 0;
}

std::string VoidType::ToString() const {
  return "void";
}

NonNullUniquePtr<Type> VoidType::Clone() const {
  return MakeNonNullUniquePtr<VoidType>();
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
    if (base_func->IsVariadic()) {
      str += ", ...";
    }
    str += ")";
    return str;
  }
  return base_type_->ToString() + "*";
}

NonNullUniquePtr<Type> PtrType::Clone() const {
  return MakeNonNullUniquePtr<PtrType>(base_type_->Clone());
}

bool PtrType::ConvertibleHook_(const Type& that) const noexcept {
  // 6.3.2.3 A pointer to void may be converted to or from a pointer to any
  // incomplete or object type.
  if (that.Is<PtrType>()) {
    return (IsVoidPtr() && !that.IsFuncPtr()) ||
           (that.IsVoidPtr() && !IsFuncPtr());
  }
  return false;
}

NonNullUniquePtr<Type> ArrType::Decay() const noexcept {
  return MakeNonNullUniquePtr<PtrType>(element_type_->Clone());
}

bool UnboundedArrType::IsEqual(const Type& that) const noexcept {
  const auto* that_arr = that.As<ArrType>();
  if (!that_arr) {
    return false;
  }
  // An incomplete array type is compatible with any array type having a
  // compatible element type.
  assert(!that_arr->Is<ExprBoundArrType>());
  return element_type().IsEqual(that_arr->element_type());
}

std::size_t UnboundedArrType::size() const {
  assert(false && "cannot query size of an unbounded array type");
  return 0;
}

std::string UnboundedArrType::ToString() const {
  return element_type().ToString() + "[]";
}

NonNullUniquePtr<Type> UnboundedArrType::Clone() const {
  return MakeNonNullUniquePtr<UnboundedArrType>(element_type().Clone());
}

bool ConstBoundArrType::IsEqual(const Type& that) const noexcept {
  const auto* that_arr = that.As<ArrType>();
  if (!that_arr) {
    return false;
  }
  assert(!that_arr->Is<ExprBoundArrType>());
  if (!element_type().IsEqual(that_arr->element_type())) {
    return false;
  }
  if (const auto* that_const = that_arr->As<ConstBoundArrType>()) {
    return len_ == that_const->len_;
  }
  // Compatible with `UnboundedArrType` of the same element type.
  return true;
}

/// @note The size of an array is (size of base type) * (number of elements).
std::size_t ConstBoundArrType::size() const {
  return element_type().size() * len_;
}

std::string ConstBoundArrType::ToString() const {
  return element_type().ToString() + "[" + std::to_string(len_) + "]";
}

NonNullUniquePtr<Type> ConstBoundArrType::Clone() const {
  return MakeNonNullUniquePtr<ConstBoundArrType>(element_type().Clone(), len_);
}

bool ExprBoundArrType::IsEqual(const Type&) const noexcept {
  assert(false && "ExprBoundArrType must be resolved before IsEqual");
  return false;
}

std::size_t ExprBoundArrType::size() const {
  assert(false && "ExprBoundArrType must be resolved before size");
  return 0;
}

std::string ExprBoundArrType::ToString() const {
  return element_type().ToString() + "[<expr>]";
}

NonNullUniquePtr<Type> ExprBoundArrType::Clone() const {
  return MakeNonNullUniquePtr<ExprBoundArrType>(element_type().Clone(),
                                                len_expr_);
}

bool ExprBoundArrType::IsIncomplete() const noexcept {
  assert(false && "ExprBoundArrType must be resolved before IsIncomplete");
  return true;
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

NonNullUniquePtr<Type> FuncType::Decay() const noexcept {
  return MakeNonNullUniquePtr<PtrType>(this->Clone());
}

std::size_t FuncType::size() const {
  assert(false && "cannot query size of a function type");
  return 0;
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

NonNullUniquePtr<Type> FuncType::Clone() const {
  auto cloned_return_type = return_type_->Clone();
  auto cloned_param_types = std::vector<NonNullUniquePtr<Type>>{};
  for (const auto& param_type : param_types_) {
    cloned_param_types.push_back(param_type->Clone());
  }
  return MakeNonNullUniquePtr<FuncType>(std::move(cloned_return_type),
                                        std::move(cloned_param_types),
                                        is_variadic_);
}

bool StructType::IsMember(const std::string& id) const noexcept {
  for (const auto& field : fields()) {
    if (field->id == id) {
      return true;
    }
  }

  return false;
}

const Type& StructType::MemberType(const std::string& id) const {
  for (const auto& field : fields()) {
    if (field->id == id) {
      return *field->type;
    }
  }

  throw std::runtime_error{"member not found in struct!"};
}

std::size_t StructType::MemberIndex(const std::string& id) const {
  const auto& field_list = fields();
  for (auto i = std::size_t{0}, e = field_list.size(); i < e; ++i) {
    const auto& field = field_list.at(i);
    if (field->id == id) {
      return i;
    }
  }

  throw std::runtime_error{"member not found in struct!"};
}

std::size_t StructType::OffsetOf(const std::string& id) const {
  std::size_t offset = 0;
  const auto& field_list = fields();
  for (auto i = std::size_t{0}, e = field_list.size(); i < e; ++i) {
    const auto& field = field_list.at(i);
    if (field->id == id) {
      return offset;
    }

    offset += field->type->size();
  }

  throw std::runtime_error{"member not found in struct!"};
}

std::size_t StructType::OffsetOf(const std::size_t index) const {
  const auto& field_list = fields();
  if (index >= field_list.size()) {
    throw std::out_of_range{"index out of bound!"};
  }

  auto end = std::next(field_list.cbegin(), (long)index);
  return std::accumulate(
      field_list.cbegin(), end, std::size_t{0},
      [](auto&& size, auto&& field) { return size + field->type->size(); });
}

std::size_t StructType::SlotCount() const noexcept {
  return fields().size();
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

  // Same underlying definition (also avoids infinite recursion on
  // self-referential structs).
  if (that_struct->body() == body()) {
    return true;
  }

  if (that_struct->id() != id()) {
    return false;
  }

  const auto& field_list = fields();
  const auto& that_field_list = that_struct->fields();
  if (that_field_list.size() != field_list.size()) {
    return false;
  }

  for (auto i = std::size_t{0}, e = field_list.size(); i < e; ++i) {
    const auto& that_field = that_field_list.at(i);
    const auto& field = field_list.at(i);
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
  const auto& field_list = fields();
  assert(!field_list.empty());
  for (const auto& field : field_list) {
    size += field->type->size();
  }
  return size;
}

std::string StructType::ToString() const {
  if (IsUnnamed()) {
    return "struct (unnamed)";
  }
  return "struct " + id();
}

NonNullUniquePtr<Type> StructType::Clone() const {
  // Share the underlying Body so completing a forward-declared struct updates
  // all cloned handles (e.g. pointers to incomplete structs) automatically.
  return MakeNonNullUniquePtr<StructType>(body());
}

bool UnionType::IsMember(const std::string& id) const noexcept {
  for (const auto& field : fields()) {
    if (field->id == id) {
      return true;
    }
  }

  return false;
}

const Type& UnionType::MemberType(const std::string& id) const {
  for (const auto& field : fields()) {
    if (field->id == id) {
      return *field->type;
    }
  }

  throw std::runtime_error{"member not found in union!"};
}

std::size_t UnionType::MemberIndex(const std::string& id) const {
  const auto& field_list = fields();
  for (auto i = std::size_t{0}, e = field_list.size(); i < e; ++i) {
    const auto& field = field_list.at(i);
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
  return fields().size() > 0 ? 1 : 0;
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

  // Same underlying definition (also avoids infinite recursion on
  // self-referential unions).
  if (that_union->body() == body()) {
    return true;
  }

  if (that_union->id() != id()) {
    return false;
  }

  const auto& field_list = fields();
  const auto& that_field_list = that_union->fields();
  if (that_field_list.size() != field_list.size()) {
    return false;
  }

  for (auto i = std::size_t{0}, e = field_list.size(); i < e; ++i) {
    const auto& that_field = that_field_list.at(i);
    const auto& field = field_list.at(i);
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
  for (const auto& field : fields()) {
    size = std::max(size, field->type->size());
  }
  return size;
}

std::string UnionType::ToString() const {
  if (IsUnnamed()) {
    return "union (unnamed)";
  }
  return "union " + id();
}

NonNullUniquePtr<Type> UnionType::Clone() const {
  // Share the underlying Body so completing a forward-declared union updates
  // all cloned handles (e.g. pointers to incomplete unions) automatically.
  return MakeNonNullUniquePtr<UnionType>(body());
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

NonNullUniquePtr<Type> EnumType::Clone() const {
  return MakeNonNullUniquePtr<EnumType>(id_);
}

bool EnumType::ConvertibleHook_(const Type& that) const noexcept {
  return that.IsArithmetic();
}

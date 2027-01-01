#ifndef VITAMINC_INCLUDE_SUPPORT_TYPE_HPP_
#define VITAMINC_INCLUDE_SUPPORT_TYPE_HPP_

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "support/unique_ptr.hpp"

struct ExprNode;

/// @brief The abstract base class for all types.
class Type {
 public:
  /// @return This type cast to `T`, or `nullptr` if the cast fails.
  template <typename T>
  T* VITAMINC_NULLABLE As() noexcept {
    return dynamic_cast<T*>(this);
  }
  /// @return This type cast to `const T`, or `nullptr` if the cast fails.
  template <typename T>
  const T* VITAMINC_NULLABLE As() const noexcept {
    return dynamic_cast<const T*>(this);
  }
  /// @return Whether this type can be dynamically cast to any of `T`.
  template <typename... T>
  bool Is() const noexcept {
    return (!!As<T>() || ...);
  }

  bool IsFuncPtr() const noexcept;
  bool IsVoidPtr() const noexcept;

  // 6.2.5 The three types char, signed char, and unsigned char are collectively
  // called the character types.
  bool IsCharacter() const noexcept;
  // 6.2.5 The type char, the signed and unsigned integer types, and the
  // enumerated types are collectively called integer types.
  bool IsInteger() const noexcept;
  // 6.2.5 Integer and floating types are collectively called arithmetic types.
  bool IsArithmetic() const noexcept;
  // 6.2.5 The integer and real floating types are collectively called real
  // types.
  bool IsReal() const noexcept;
  // 6.2.5 Arithmetic types and pointer types are collectively called scalar
  // types.
  bool IsScalar() const noexcept;

  // 6.2.5 Types are partitioned into object types (types that fully describe
  // objects), function types (types that describe functions), and incomplete
  // types (types that describe objects but lack information needed to determine
  // their sizes).
  bool IsObject() const noexcept;

  virtual bool IsIncomplete() const noexcept {
    return false;
  }

  bool IsSigned() const noexcept;
  bool IsUnsigned() const noexcept;

  /// @return Whether this is a 64-bit scalar type (64-bit integer or pointer).
  bool Is64BitScalar() const noexcept;
  /// @return The integer conversion rank (6.3.1.1p1).
  int IntegerRank() const noexcept;

  virtual bool IsEqual(const Type& that) const noexcept = 0;

  /// @note `that` is not necessarily convertible to `this`.
  /// @note Two types that are equal are always compatible.
  bool IsConvertibleTo(const Type& that) const noexcept {
    return IsEqual(that) || ConvertibleHook_(that);
  }

  /// @note Types that decay when using as parameters should implement their own
  /// decay rule.
  virtual NonNullUniquePtr<Type> Decay() const noexcept {
    return this->Clone();
  }

  virtual std::size_t size()  // NOLINT(readability-identifier-naming)
      const = 0;
  virtual std::string ToString() const = 0;
  virtual NonNullUniquePtr<Type> Clone() const = 0;

  virtual ~Type() = default;
  Type() = default;

  // Delete copy/move operations to avoid slicing.

  Type(const Type&) = delete;
  Type(Type&&) = delete;
  Type& operator=(const Type&) = delete;
  Type& operator=(Type&&) = delete;

 private:
  /// @note By default, types are only convertible to themselves. Derived types
  /// should override this hook to provide additional compatibility rules.
  virtual bool ConvertibleHook_(const Type& that) const noexcept {
    return false;
  }
};

class UnknownType : public Type {
 public:
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

 private:
  // @note Shouldn't be called.
  bool IsEqual(const Type& that) const noexcept override;
  // @note Shouldn't be called.
  std::size_t size() const override;
};

class VoidType : public Type {
 public:
  bool IsEqual(const Type& that) const noexcept override;
  bool IsIncomplete() const noexcept override {
    return true;
  }
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;
};

/// @brief A signed 16-bit integer type.
class ShortType : public Type {
 public:
  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

 private:
  bool ConvertibleHook_(const Type& that) const noexcept override;
};

/// @brief An unsigned 16-bit integer type.
class UShortType : public Type {
 public:
  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

 private:
  bool ConvertibleHook_(const Type& that) const noexcept override;
};

/// @brief A signed 32-bit integer type.
class Int32Type : public Type {
 public:
  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

 private:
  bool ConvertibleHook_(const Type& that) const noexcept override;
};

/// @brief An unsigned 32-bit integer type.
class UInt32Type : public Type {
 public:
  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

 private:
  bool ConvertibleHook_(const Type& that) const noexcept override;
};

/// @brief A signed 64-bit `long` integer type (LP64).
class LongType : public Type {
 public:
  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

 private:
  bool ConvertibleHook_(const Type& that) const noexcept override;
};

/// @brief An unsigned 64-bit `unsigned long` integer type (LP64).
class ULongType : public Type {
 public:
  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

 private:
  bool ConvertibleHook_(const Type& that) const noexcept override;
};

/// @brief A signed 64-bit `long long` integer type.
class LongLongType : public Type {
 public:
  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

 private:
  bool ConvertibleHook_(const Type& that) const noexcept override;
};

/// @brief An unsigned 64-bit `unsigned long long` integer type.
class ULongLongType : public Type {
 public:
  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

 private:
  bool ConvertibleHook_(const Type& that) const noexcept override;
};

/// @brief A plain char type implemented as signed.
class CharType : public Type {
 public:
  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

 private:
  bool ConvertibleHook_(const Type& that) const noexcept override;
};

class UCharType : public Type {
 public:
  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

 private:
  bool ConvertibleHook_(const Type& that) const noexcept override;
};

class SCharType : public Type {
 public:
  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

 private:
  bool ConvertibleHook_(const Type& that) const noexcept override;
};

class PtrType : public Type {
 public:
  explicit PtrType(NonNullUniquePtr<Type> base_type)
      : base_type_{std::move(base_type)} {}

  const Type& base_type()  // NOLINT(readability-identifier-naming)
      const noexcept {
    return *base_type_;
  }

  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

 private:
  bool ConvertibleHook_(const Type& that) const noexcept override;
  NonNullUniquePtr<Type> base_type_;
};

/// @brief Abstract base class for array types.
///
/// Subclasses distinguish the syntactic/semantic states of an array bound.
class ArrType : public Type {
 public:
  explicit ArrType(NonNullUniquePtr<Type> element_type)
      : element_type_{std::move(element_type)} {}

  const Type& element_type()  // NOLINT(readability-identifier-naming)
      const noexcept {
    return *element_type_;
  }

  NonNullUniquePtr<Type> Decay() const noexcept override;

 private:
  NonNullUniquePtr<Type> element_type_;
};

/// @brief An incomplete array type `T[]` with no bound specified.
class UnboundedArrType : public ArrType {
 public:
  explicit UnboundedArrType(NonNullUniquePtr<Type> element_type)
      : ArrType{std::move(element_type)} {}

  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

  bool IsIncomplete() const noexcept override {
    return true;
  }
};

/// @brief A complete array type `T[N]` with a positive constant bound.
class ConstBoundArrType : public ArrType {
 public:
  ConstBoundArrType(NonNullUniquePtr<Type> element_type, std::size_t len)
      : ArrType{std::move(element_type)}, len_{len} {
    assert(len_ > 0);
  }

  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

  bool IsIncomplete() const noexcept override {
    return false;
  }

  std::size_t len() const noexcept {  // NOLINT(readability-identifier-naming)
    return len_;
  }

 private:
  std::size_t len_;
};

/// @brief A parser-only array type `T[expr]` whose bound has not yet been
/// evaluated by `TypeChecker`.
class ExprBoundArrType : public ArrType {
 public:
  ExprBoundArrType(NonNullUniquePtr<Type> element_type,
                   std::shared_ptr<ExprNode> len_expr)
      : ArrType{std::move(element_type)}, len_expr_{std::move(len_expr)} {}

  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

  bool IsIncomplete() const noexcept override;

  const std::shared_ptr<ExprNode>&
  len_expr()  // NOLINT(readability-identifier-naming)
      const noexcept {
    return len_expr_;
  }

 private:
  // shared pointer is used to allow cloning.
  std::shared_ptr<ExprNode> len_expr_;
};

class FuncType : public Type {
 public:
  FuncType(NonNullUniquePtr<Type> return_type,
           std::vector<NonNullUniquePtr<Type>> param_types,
           bool is_variadic = false)
      : return_type_{std::move(return_type)},
        param_types_{std::move(param_types)},
        is_variadic_{is_variadic} {}

  const Type& return_type()  // NOLINT(readability-identifier-naming)
      const noexcept {
    return *return_type_;
  }

  // XXX: Consider exposing iterators for constness.
  const std::vector<NonNullUniquePtr<Type>>&
  param_types()  // NOLINT(readability-identifier-naming)
      const noexcept {
    return param_types_;
  }

  bool IsVariadic() const {
    return is_variadic_;
  }

  bool IsIncomplete() const noexcept override {
    // Functions are function type.
    return false;
  }

  bool IsEqual(const Type& that) const noexcept override;
  NonNullUniquePtr<Type> Decay() const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

 private:
  NonNullUniquePtr<Type> return_type_;
  std::vector<NonNullUniquePtr<Type>> param_types_;
  bool is_variadic_;
};

/// @brief Field stores the name and the type of a member in struct or union.
struct Field {
  std::string id;
  NonNullUniquePtr<Type> type;

  Field(std::string id, NonNullUniquePtr<Type> type)
      : id{std::move(id)}, type{std::move(type)} {}
};

class RecordType : public Type {
 public:
  /// @brief Shared underlying definition of a record type.
  /// @note Held via `std::shared_ptr` so that cloned `RecordType` handles
  /// (e.g., pointees of `PtrType` or elements of `ArrType` created while the
  /// record was still incomplete) automatically observe the completed fields
  /// when `Complete()` is called on any handle sharing the same `Body`.
  struct Body {
    std::string id;
    std::vector<NonNullUniquePtr<Field>> fields;

    Body(std::string id, std::vector<NonNullUniquePtr<Field>> fields)
        : id{std::move(id)}, fields{std::move(fields)} {}
  };

  /// @return The type id.
  std::string id()  // NOLINT(readability-identifier-naming)
      const noexcept {
    return body_->id;
  }
  bool IsUnnamed() const noexcept {
    return id().empty();
  }
  /// @return The fields of a record type.
  const std::vector<NonNullUniquePtr<Field>>&
  fields()  // NOLINT(readability-identifier-naming)
      const noexcept {
    return body_->fields;
  }
  bool IsIncomplete() const noexcept override {
    return body_->fields.empty();
  }
  /// @brief Populates the fields of an incomplete record type in place.
  /// @note Because all clones of a `RecordType` share the same `Body`, this
  /// completes every existing reference to this record type at once.
  void Complete(std::vector<NonNullUniquePtr<Field>> fields) {
    body_->fields = std::move(fields);
  }

  /// @brief Checks if `id` is a member of the record type.
  virtual bool IsMember(const std::string& id) const noexcept = 0;
  /// @return The type of a member in struct or union.
  /// @throw `std::runtime_error` if the `id` is not a member of the record.
  virtual const Type& MemberType(const std::string& id) const = 0;
  /// @note Every member in union shares the same index 0.
  /// @return The index of a member in struct or union.
  /// @throw `std::runtime_error` if the `id` is not a member of the record.
  virtual std::size_t MemberIndex(const std::string& id) const = 0;
  /// @note Every member in union shares the same offset 0.
  /// @return The type offset in the record based on `id`.
  /// @throw `std::runtime_error` if the `id` is not a member of the record.
  virtual std::size_t OffsetOf(const std::string& id) const = 0;
  /// @note Every member in union shares the same offset 0.
  /// @return The type offset in the record based on `index`.
  /// @throw `std::out_of_range` if the `index` is out of range.
  virtual std::size_t OffsetOf(std::size_t index) const = 0;
  /// @return The total number of members a record can hold.
  /// @note For union type, there's at most one slot.
  virtual std::size_t SlotCount() const noexcept = 0;

 protected:
  explicit RecordType(std::shared_ptr<Body> body) : body_{std::move(body)} {}

  const std::shared_ptr<Body>& body()  // NOLINT(readability-identifier-naming)
      const noexcept {
    return body_;
  }

 private:
  std::shared_ptr<Body> body_;
};

class StructType : public RecordType {
 public:
  /// @param id The identifier of the struct type. May be empty ("") for unnamed
  /// structs.
  StructType(std::string id, std::vector<NonNullUniquePtr<Field>> fields)
      : RecordType{std::make_shared<Body>(std::move(id), std::move(fields))} {}
  explicit StructType(std::shared_ptr<Body> body)
      : RecordType{std::move(body)} {}

  bool IsMember(const std::string& id) const noexcept override;
  const Type& MemberType(const std::string& id) const override;
  std::size_t MemberIndex(const std::string& id) const override;
  std::size_t OffsetOf(const std::string& id) const override;
  std::size_t OffsetOf(std::size_t index) const override;
  std::size_t SlotCount() const noexcept override;

  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;
};

class UnionType : public RecordType {
 public:
  /// @param id The identifier of the union type. May be empty ("") for unnamed
  /// unions.
  UnionType(std::string id, std::vector<NonNullUniquePtr<Field>> fields)
      : RecordType{std::make_shared<Body>(std::move(id), std::move(fields))} {}
  explicit UnionType(std::shared_ptr<Body> body)
      : RecordType{std::move(body)} {}

  bool IsMember(const std::string& id) const noexcept override;
  const Type& MemberType(const std::string& id) const override;
  std::size_t MemberIndex(const std::string& id) const override;
  std::size_t OffsetOf(const std::string& id) const override;
  std::size_t OffsetOf(std::size_t index) const override;
  std::size_t SlotCount() const noexcept override;

  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;
};

class EnumType : public Type {
 public:
  /// @param id The identifier of the enumeration type. May be empty ("") for
  /// unnamed enums.
  /// @note Enumerator constants are independent of the enum type itself, so
  /// their values are not stored in the type.
  EnumType(std::string id) : id_{std::move(id)} {}

  /// @return The type id.
  std::string id() const noexcept;  // NOLINT(readability-identifier-naming);
  bool IsUnnamed() const noexcept {
    return id().empty();
  }
  /// @brief Checks if `id` is an enumeration constant of the enumeration.
  bool IsEnumConst(const std::string& id) const noexcept;

  bool IsEqual(const Type& that) const noexcept override;
  std::size_t size() const override;
  std::string ToString() const override;
  NonNullUniquePtr<Type> Clone() const override;

 private:
  std::string id_;

  bool ConvertibleHook_(const Type& that) const noexcept override;
};

#endif  // VITAMINC_INCLUDE_SUPPORT_TYPE_HPP_

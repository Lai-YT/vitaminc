#ifndef VITAMINC_INCLUDE_SUPPORT_UNIQUE_PTR_HPP_
#define VITAMINC_INCLUDE_SUPPORT_UNIQUE_PTR_HPP_

#include <cassert>
#include <memory>
#include <type_traits>
#include <utility>

#if defined(__clang__)
#define VITAMINC_NONNULL _Nonnull
#define VITAMINC_NULLABLE _Nullable
#else
#define VITAMINC_NONNULL
#define VITAMINC_NULLABLE
#endif

/// @brief An owning pointer that may be null.
///
/// Provides exclusive ownership of a dynamically allocated object.
template <typename T>
using NullableUniquePtr = std::unique_ptr<T>;

/// @brief An owning pointer that is non-null while it owns an object.
///
/// Provides exclusive ownership of a dynamically allocated object.
/// A moved-from pointer becomes null and must not be dereferenced.
template <typename T>
class NonNullUniquePtr {
 public:
  NonNullUniquePtr(NonNullUniquePtr&&) noexcept = default;
  NonNullUniquePtr& operator=(NonNullUniquePtr&&) noexcept = default;

  template <typename U>
  friend class NonNullUniquePtr;

  /// @brief Constructs a non-null unique pointer from another pointer type.
  /// @tparam U The source element type, where U* is convertible to T*.
  /// @param other The source pointer; ownership is transferred.
  template <typename U,
            std::enable_if_t<std::is_convertible_v<U*, T*>, int> = 0>
  NonNullUniquePtr(NonNullUniquePtr<U>&& other) noexcept
      : ptr_{std::move(other).ptr_} {}

  /// @brief Assigns a non-null unique pointer of another pointer type.
  /// @tparam U The source element type, where U* is convertible to T*.
  /// @param other The source pointer; ownership is transferred.
  /// @return A reference to this pointer.
  template <typename U,
            std::enable_if_t<std::is_convertible_v<U*, T*>, int> = 0>
  NonNullUniquePtr& operator=(NonNullUniquePtr<U>&& other) noexcept {
    ptr_ = std::move(other).ptr_;
    return *this;
  }

  /// @brief Converts to a nullable unique pointer.
  /// @tparam U The destination element type, where T* is convertible to U*.
  /// @return A nullable unique pointer taking ownership of the object.
  template <typename U,
            std::enable_if_t<std::is_convertible_v<T*, U*>, int> = 0>
  operator NullableUniquePtr<U>() && noexcept {
    return std::move(ptr_);
  }

  NonNullUniquePtr(const NonNullUniquePtr&) = delete;
  NonNullUniquePtr& operator=(const NonNullUniquePtr&) = delete;

  ~NonNullUniquePtr() noexcept = default;

  T* VITAMINC_NONNULL get()  // NOLINT(readability-identifier-naming)
      const noexcept {
    return ptr_.get();
  }

  T& operator*() const noexcept {
    return *ptr_;
  }
  T* VITAMINC_NONNULL operator->() const noexcept {
    return ptr_.get();
  }

  explicit operator bool() const noexcept = delete;

 private:
  std::unique_ptr<T> ptr_;

  /// @note Make the constructor private to avoid constructing with a null
  /// pointer.
  explicit NonNullUniquePtr(std::unique_ptr<T> ptr) noexcept
      : ptr_{std::move(ptr)} {
    assert(ptr_ != nullptr);
  }

  template <typename U, typename... Args>
  friend NonNullUniquePtr<U> MakeNonNullUniquePtr(Args&&... args);

  template <typename U>
  friend NonNullUniquePtr<U> AsNonNullUniquePtr(
      NullableUniquePtr<U> ptr) noexcept;
};

/// @brief Creates a non-null unique pointer.
/// @return A non-null unique pointer owning the newly constructed object.
template <typename T, typename... Args>
NonNullUniquePtr<T> MakeNonNullUniquePtr(Args&&... args) {
  return NonNullUniquePtr<T>(std::make_unique<T>(std::forward<Args>(args)...));
}

/// @brief Creates a nullable unique pointer.
/// @return A unique pointer owning the newly constructed object.
template <typename T, typename... Args>
NullableUniquePtr<T> MakeNullableUniquePtr(Args&&... args) {
  return std::make_unique<T>(std::forward<Args>(args)...);
}

/// @brief Converts a nullable unique pointer to a non-null unique pointer.
/// @param ptr The pointer to convert; must not be null.
/// @return A non-null unique pointer taking ownership of the object.
template <typename T>
inline NonNullUniquePtr<T> AsNonNullUniquePtr(
    NullableUniquePtr<T> ptr) noexcept {
  assert(ptr != nullptr);
  return NonNullUniquePtr<T>(std::move(ptr));
}

/// @brief Equality operator for non-null unique pointers, compares the owned
/// pointers.
template <typename T, typename U>
inline bool operator==(const NonNullUniquePtr<T>& x,
                       const NonNullUniquePtr<U>& y) noexcept {
  return x.get() == y.get();
}

/// @brief Inequality operator for non-null unique pointers, compares the owned
/// pointers.
template <typename T, typename U>
inline bool operator!=(const NonNullUniquePtr<T>& x,
                       const NonNullUniquePtr<U>& y) noexcept {
  return x.get() != y.get();
}

#endif  // VITAMINC_INCLUDE_SUPPORT_UNIQUE_PTR_HPP_

#ifndef VITAMINC_INCLUDE_CODEGEN_QBE_SIGIL_HPP_
#define VITAMINC_INCLUDE_CODEGEN_QBE_SIGIL_HPP_

#include <fmt/core.h>
#include <fmt/format.h>

#include <cstdint>
#include <string>
#include <string_view>

class Sigil {
 private:
  enum class Prefix : std::uint8_t {
    /// @brief Block labels.
    kBlockLabel = '@',
    /// @brief Globals (represented by a pointer).
    kGlobalPointer = '$',
    /// @brief function-scope temporaries.
    kFuncScopeTemp = '%',
    /// @brief User-defined Aggregate Types.
    kAggregateType = ':',
    /// @brief Pure integer constant without a prefix.
    /// @note Not an original QBE sigil; added for convenience.
    kIntegerConstant,
  };

 public:
  static Sigil CreateBlockLabel(std::string_view name, int number) {
    return Sigil{Sigil::Prefix::kBlockLabel, name, number};
  }
  static Sigil CreateBlockLabel(std::string_view name) {
    return Sigil{Sigil::Prefix::kBlockLabel, name};
  }

  static Sigil CreateFuncScopeTemp(std::string_view name, int number) {
    return Sigil{Sigil::Prefix::kFuncScopeTemp, name, number};
  }
  static Sigil CreateFuncScopeTemp(int number) {
    return Sigil{Sigil::Prefix::kFuncScopeTemp, number};
  }

  static Sigil CreateGlobalPointer(std::string_view name, int number) {
    return Sigil{Sigil::Prefix::kGlobalPointer, name, number};
  }
  static Sigil CreateGlobalPointer(std::string_view name) {
    return Sigil{Sigil::Prefix::kGlobalPointer, name};
  }

  static Sigil CreateAggregateType(std::string_view name, int number) {
    return Sigil{Sigil::Prefix::kAggregateType, name, number};
  }
  static Sigil CreateAggregateType(std::string_view name) {
    return Sigil{Sigil::Prefix::kAggregateType, name};
  }

  static Sigil CreateIntegerConstant(std::int64_t int_const_val) {
    return Sigil{int_const_val};
  }

  std::string Repr() const {
    if (prefix_ == Prefix::kIntegerConstant) {
      return name_;
    }
    return fmt::format("{}{}", static_cast<char>(prefix_), name_);
  }

 private:
  /// @note No unique number because the name should already be unique.
  Sigil(Prefix prefix, std::string_view name) : prefix_{prefix}, name_{name} {}
  Sigil(Prefix preifx, std::string_view name, int number)
      : prefix_{preifx}, name_{fmt::format("{}.{}", name, number)} {}
  Sigil(Prefix prefix, int number) : Sigil{prefix, "", number} {}

  explicit Sigil(std::int64_t value)
      : prefix_{Prefix::kIntegerConstant}, name_{std::to_string(value)} {}

  Prefix prefix_;
  std::string name_;
};

template <>
struct fmt::formatter<Sigil> : fmt::formatter<std::string_view> {
  auto format(const Sigil& s,
              fmt::format_context& ctx) const -> decltype(ctx.out()) {
    return fmt::format_to(ctx.out(), "{}", s.Repr());
  }
};

#endif  // VITAMINC_INCLUDE_CODEGEN_QBE_SIGIL_HPP_

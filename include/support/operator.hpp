#ifndef VITAMINC_INCLUDE_SUPPORT_OPERATOR_HPP_
#define VITAMINC_INCLUDE_SUPPORT_OPERATOR_HPP_

#include <cstdint>

enum class BinaryOperator : std::uint8_t {
  kAdd,
  kSub,
  kMul,
  kDiv,
  kMod,
  kGt,
  kGte,
  kLt,
  kLte,
  kEq,
  kNeq,
  kAnd,
  kXor,
  kOr,
  kShl,
  kShr,
  kLor,
  kLand,
  kComma,
};

enum class UnaryOperator : std::uint8_t {
  kIncr,
  kDecr,
  kPos,
  kNeg,
  kAddr,
  kDeref,
  kNot,
  kBitComp,
  kSizeof,
};

enum class PostfixOperator : std::uint8_t {
  kIncr,
  kDecr,
  kDot,
  kArrow,
};

#endif  // VITAMINC_INCLUDE_SUPPORT_OPERATOR_HPP_

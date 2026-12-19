#ifndef VITAMINC_INCLUDE_DRIVER_OPTION_HPP_
#define VITAMINC_INCLUDE_DRIVER_OPTION_HPP_

#include <cstdint>

enum class EmitStage : std::uint8_t { kAst, kIr, kAsm, kObj, kExec };

enum class Target : std::uint8_t { kQbe, kLlvm };

struct CompileOptions {
  Target target;
  EmitStage stage;
};

#endif  // VITAMINC_INCLUDE_DRIVER_OPTION_HPP_

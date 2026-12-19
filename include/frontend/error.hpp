#ifndef VITAMINC_INCLUDE_FRONTEND_ERROR_HPP_
#define VITAMINC_INCLUDE_FRONTEND_ERROR_HPP_

#include <fmt/core.h>

#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>

#include "frontend/location.hpp"

// @brief Report an error message in the following format and exit.
//
// foo.c:10:4: x = y + 1;
//                 ^ <error message here>
template <typename... Args>
[[noreturn]] void ErrorAt(std::string_view filename, std::string_view content,
                          const Location& loc, fmt::format_string<Args...> fmt,
                          Args&&... args) {
  std::size_t pos = 0;
  for (int l = 1; l < loc.line; l++) {
    pos = content.find('\n', pos);
    assert(pos != decltype(content)::npos);
    ++pos;
  }

  auto end = content.find('\n', pos);
  if (end == std::string::npos) {
    end = content.size();
  }

  // Print out the line.
  auto prefix =
      fmt::format("{}:{}:{}: error: ", filename, loc.line, loc.column);
  std::cerr << prefix << content.substr(pos, end - pos) << '\n';

  // Show the error message.
  std::cerr << std::string(prefix.size() + loc.column - 1, ' ') << "^ "
            << fmt::format(fmt, std::forward<Args>(args)...) << '\n';

  std::exit(1);
}

#endif  // VITAMINC_INCLUDE_FRONTEND_ERROR_HPP_

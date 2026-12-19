#ifndef VITAMINC_INCLUDE_FRONTEND_LOCATION_HPP_
#define VITAMINC_INCLUDE_FRONTEND_LOCATION_HPP_

#include <ostream>

struct Location {
  int line;
  int column;

  /// @brief Constructs a source location.
  constexpr Location(int line, int column) : line{line}, column{column} {}

  /// @brief Creates an invalid location that does not correspond to an actual
  /// language construct.
  /// @return An invalid location represented by (0, 0).
  static constexpr Location Invalid() {
    return Location{0, 0};
  }

  /// @brief Checks whether the location is valid.
  /// @return True if the location is valid; false otherwise.
  constexpr bool IsValid() const {
    return line != 0 || column != 0;
  }

  /// @brief Outputs the location in the format "line:column", or "invalid loc"
  /// if the location is invalid.
  friend std::ostream& operator<<(std::ostream& os, const Location& loc) {
    if (!loc.IsValid()) {
      return os << "invalid loc";
    }
    return os << loc.line << ":" << loc.column;
  }
};

#endif  // VITAMINC_INCLUDE_FRONTEND_LOCATION_HPP_

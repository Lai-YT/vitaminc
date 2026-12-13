#ifndef LOCATION_HPP_
#define LOCATION_HPP_

#include <ostream>

struct Location {
  int line = 0;
  int column = 0;
};

/// @brief Outputs the location in the format "line:column", or "invalid loc" if
/// it does not correspond to an actual language construct.
inline std::ostream& operator<<(std::ostream& os, const Location& loc) {
  if (loc.line == 0 && loc.column == 0) {
    return os << "invalid loc";
  }
  return os << loc.line << ":" << loc.column;
}

#endif /* LOCATION_HPP_ */

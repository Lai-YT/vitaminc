#ifndef VITAMINC_INCLUDE_DRIVER_PROCESS_HPP_
#define VITAMINC_INCLUDE_DRIVER_PROCESS_HPP_

#include <string>
#include <vector>

// @brief Executes the command specified by `args` in a child process and waits
// for its termination.
// @return 0 on success or 1 if process creation, execution, waiting, or command
// execution fails.
int ExecuteAndWait(std::vector<std::string>& args);

#endif  // VITAMINC_INCLUDE_DRIVER_PROCESS_HPP_

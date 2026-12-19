#include "driver/process.hpp"

#include <sys/wait.h>
#include <unistd.h>

#include <cstdio>
#include <string>
#include <vector>

int ExecuteAndWait(std::vector<std::string>& args) {
  auto execute = [](std::vector<std::string>& args) {
    auto argv = std::vector<char*>{};
    for (auto& arg : args) {
      argv.push_back(arg.data());
    }
    argv.push_back(nullptr);

    execvp(argv.at(0), argv.data());

    // `exec*` returns on failure.
    std::perror("execvp");
    _exit(1);  // Don't trigger atexit handler.
  };

  auto wait = [](auto pid) {
    int status = 0;
    if (waitpid(pid, &status, /* is terminated */ 0) == -1) {
      std::perror("waitpid");
      return 1;
    }

    // NOLINTNEXTLINE(misc-include-cleaner): included in <sys/wait.h>
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
      return 1;
    }
    return 0;
  };

  auto pid = fork();
  if (pid < 0) {
    std::perror("fork");
    return 1;
  }

  if (/* is child */ pid == 0) {
    execute(args);
  }
  /* is parent */
  return wait(pid);
}

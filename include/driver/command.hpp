#ifndef VITAMINC_INCLUDE_DRIVER_COMMAND_HPP_
#define VITAMINC_INCLUDE_DRIVER_COMMAND_HPP_

#include <filesystem>
#include <string>
#include <vector>

#include "driver/filesystem.hpp"
#include "driver/option.hpp"
#include "support/unique_ptr.hpp"

/// @brief Represents an executable operation in the compilation process.
class Command {
 public:
  /// @brief Executes the command.
  /// @return 0 on success or 1 on failure.
  virtual int Execute() = 0;

  Command() = default;
  virtual ~Command() = default;

  // Delete copy/move operations to avoid slicing. [1]
  // And "You almost never want to copy or move polymorphic objects. They
  // generally live on the heap, and are accessed via (smart) pointers." [2]
  // [1]
  // https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rc-copy-virtual
  // [2] https://stackoverflow.com/a/54792149

  Command(const Command&) = delete;
  Command& operator=(const Command&) = delete;
  Command(Command&&) = delete;
  Command& operator=(Command&&) = delete;
};

class CompilePipeline {
 public:
  /// @brief Adds a command to the pipeline.
  void Add(NonNullUniquePtr<Command> command);

  /// @brief Creates and owns a temporary file.
  /// @return The path of the created temporary file.
  std::filesystem::path CreateTempFile(const std::string& ext);

  /// @brief Executes all commands in insertion order.
  /// @return 0 on success or 1 if any command fails.
  int Execute();

 private:
  std::vector<NonNullUniquePtr<Command>> commands_;
  std::vector<TempFile> temp_files_;
};

/// @brief Dumps the AST of a C file without compiling.
class DumpAstCommand : public Command {
 public:
  DumpAstCommand(std::filesystem::path input);

  int Execute() override;

 private:
  std::filesystem::path input_;
};

/// @brief Compiles a C file into the target IR.
class CompileCommand : public Command {
 public:
  CompileCommand(std::filesystem::path input, std::filesystem::path output,
                 Target target);

  int Execute() override;

 private:
  std::filesystem::path input_;
  std::filesystem::path output_;
  Target target_;
};

/// @brief Generates an assembly file from the target IR.
class CodeGenCommand : public Command {
 public:
  CodeGenCommand(std::filesystem::path input, std::filesystem::path output,
                 Target target);

  int Execute() override;

 private:
  std::filesystem::path input_;
  std::filesystem::path output_;
  Target target_;
};

/// @brief Assembles an assembly file into an object file.
class AssembleCommand : public Command {
 public:
  AssembleCommand(std::filesystem::path input, std::filesystem::path output);

  int Execute() override;

 private:
  std::filesystem::path input_;
  std::filesystem::path output_;
};

/// @brief Links object files into an executable.
class LinkCommand : public Command {
 public:
  LinkCommand(std::vector<std::filesystem::path> inputs,
              std::filesystem::path output);

  int Execute() override;

 private:
  std::vector<std::filesystem::path> inputs_;
  std::filesystem::path output_;
};

#endif  // VITAMINC_INCLUDE_DRIVER_COMMAND_HPP_

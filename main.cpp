/// @brief The VitaminC compiler driver.

#include <fmt/core.h>
// NOLINTNEXTLINE(modernize-deprecated-headers)
#include <stdlib.h>  // mkstemps
#include <sys/wait.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cxxopts.hpp>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "ast/ast.hpp"
#include "ast/ast_dumper.hpp"
#include "codegen/llvm/ir_generator.hpp"
#include "codegen/qbe/ir_generator.hpp"
#include "frontend/lexer.hpp"
#include "frontend/parser.hpp"
#include "frontend/type_checker.hpp"
#include "support/indenter.hpp"

enum class EmitStage : std::uint8_t { kAst, kIr, kAsm, kObj, kExec };

enum class Target : std::uint8_t { kQbe, kLlvm };

struct CompileOptions {
  Target target;
  EmitStage stage;
};

// @brief Executes the command specified by `args` in a child process and waits
// for its termination.
// @return 0 on success or 1 if process creation, execution, waiting, or command
// execution fails.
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

class TempFile {
 public:
  static TempFile Create(const std::string& ext = "") {
    std::error_code ec;
    const auto temp_dir = std::filesystem::temp_directory_path(ec);
    if (ec) {
      std::cerr << ec.message() << '\n';
      std::exit(1);
    }

    auto pattern = (temp_dir / ("XXXXXX" + ext)).string();
    int fd = mkstemps(pattern.data(), static_cast<int>(ext.size()));
    if (fd == -1) {
      std::perror("mkstemps");
      std::exit(1);
    }

    // Only need the file to be created, not the file descriptor.
    close(fd);
    return TempFile{std::move(pattern)};
  }

  const std::string& Path() const {
    return path_;
  }

  TempFile(const TempFile&) = delete;
  TempFile& operator=(const TempFile&) = delete;

  TempFile(TempFile&& that) noexcept : path_{std::exchange(that.path_, {})} {}

  TempFile& operator=(TempFile&& that) noexcept {
    if (this != &that) {
      std::error_code ec;
      std::filesystem::remove(path_, ec);
      path_ = std::exchange(that.path_, {});
    }
    return *this;
  }

  ~TempFile() noexcept {
    if (!path_.empty()) {
      std::error_code ec;
      std::filesystem::remove(path_, ec);
    }
  }

 private:
  std::string path_;

  /// @note Do not call the constructor directly; call the static constructor.
  explicit TempFile(std::string path) : path_{std::move(path)} {}
};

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
  void Add(std::unique_ptr<Command> command) {
    commands_.push_back(std::move(command));
  }

  /// @brief Creates and owns a temporary file.
  /// @return The path of the created temporary file.
  std::filesystem::path CreateTempFile(const std::string& ext) {
    temp_files_.push_back(TempFile::Create(ext));
    return temp_files_.back().Path();
  }

  /// @brief Executes all commands in insertion order.
  /// @return 0 on success or 1 if any command fails.
  int Execute() {
    for (const auto& command : commands_) {
      if (command->Execute() != 0) {
        return 1;
      }
    }
    return 0;
  }

 private:
  std::vector<std::unique_ptr<Command>> commands_;
  std::vector<TempFile> temp_files_;
};

/// @brief Dumps the AST of a C file without compiling.
class DumpAstCommand : public Command {
 public:
  DumpAstCommand(std::filesystem::path input) : input_{std::move(input)} {}

  int Execute() override {
    auto stream = std::fstream{input_, std::ios_base::in};
    if (!stream) {
      std::cerr << "error: cannot open input file: " << input_.string() << '\n';
      return 1;
    }

    auto lexer = Lexer{input_.filename(),
                       std::string{std::istreambuf_iterator<char>{stream}, {}}};

    auto parser = Parser{lexer};
    auto trans_unit = parser.Parse();

    TypeChecker type_checker{std::string{lexer.filename()},
                             std::string{lexer.content()}};
    trans_unit->Accept(type_checker);

    const auto max_level = 80u;
    AstDumper ast_dumper{Indenter{' ', Indenter::SizePerLevel{2},
                                  Indenter::MaxLevel{max_level}}};
    trans_unit->Accept(ast_dumper);

    return 0;
  }

 private:
  std::filesystem::path input_;
};

/// @brief Compiles a C file into the target IR.
class CompileCommand : public Command {
 public:
  CompileCommand(std::filesystem::path input, std::filesystem::path output,
                 Target target)
      : input_{std::move(input)}, output_{std::move(output)}, target_{target} {}

  int Execute() override {
    auto stream = std::fstream{input_, std::ios_base::in};
    if (!stream) {
      std::cerr << "error: cannot open input file: " << input_.string() << '\n';
      return 1;
    }

    auto lexer = Lexer{input_.filename(),
                       std::string{std::istreambuf_iterator<char>{stream}, {}}};

    auto parser = Parser{lexer};
    auto trans_unit = parser.Parse();

    TypeChecker type_checker{std::string{lexer.filename()},
                             std::string{lexer.content()}};
    trans_unit->Accept(type_checker);

    auto output_ir = std::ofstream{output_};
    if (!output_ir) {
      std::cerr << "error: cannot open output file: " << output_.string()
                << '\n';
      return 1;
    }

    switch (target_) {
      case Target::kQbe: {
        QbeIrGenerator code_generator{output_ir};
        trans_unit->Accept(code_generator);
        break;
      }

      case Target::kLlvm: {
        LlvmIrGenerator code_generator{output_ir, input_.stem().string()};
        trans_unit->Accept(code_generator);
        code_generator.PrintIR();
        break;
      }
    }

    return 0;
  }

 private:
  std::filesystem::path input_;
  std::filesystem::path output_;
  Target target_;
};

/// @brief Generates an assembly file from the target IR.
class CodeGenCommand : public Command {
 public:
  CodeGenCommand(std::filesystem::path input, std::filesystem::path output,
                 Target target)
      : input_{std::move(input)}, output_{std::move(output)}, target_{target} {}

  int Execute() override {
    auto create_command = [&]() {
      switch (target_) {
        case Target::kQbe:
          return std::vector<std::string>{"qbe", "-o", output_.string(),
                                          input_.string()};
        case Target::kLlvm:
          return std::vector<std::string>{"clang-18", "-S", "-o",
                                          output_.string(), input_.string()};
      }
      assert(false);
    };
    auto cmd = create_command();
    return ExecuteAndWait(cmd);
  }

 private:
  std::filesystem::path input_;
  std::filesystem::path output_;
  Target target_;
};

/// @brief Assembles an assembly file into an object file.
class AssembleCommand : public Command {
 public:
  AssembleCommand(std::filesystem::path input, std::filesystem::path output)
      : input_{std::move(input)}, output_{std::move(output)} {}

  int Execute() override {
    auto cmd = std::vector<std::string>{"clang-18", "-c", input_.string(), "-o",
                                        output_.string()};

    return ExecuteAndWait(cmd);
  }

 private:
  std::filesystem::path input_;
  std::filesystem::path output_;
};

/// @brief Links object files into an executable.
class LinkCommand : public Command {
 public:
  LinkCommand(std::vector<std::filesystem::path> inputs,
              std::filesystem::path output)
      : inputs_{std::move(inputs)}, output_{std::move(output)} {}

  int Execute() override {
    auto cmd = std::vector<std::string>{"clang-18", "-o", output_.string()};

    for (const auto& input : inputs_) {
      cmd.push_back(input.string());
    }

    return ExecuteAndWait(cmd);
  }

 private:
  std::vector<std::filesystem::path> inputs_;
  std::filesystem::path output_;
};

std::optional<CompilePipeline> CreatePipeline(
    const std::vector<std::filesystem::path>& inputs,
    const std::optional<std::filesystem::path>& output,
    CompileOptions options) {
  if (options.stage == EmitStage::kAst) {
    auto pipeline = CompilePipeline{};

    for (const auto& input : inputs) {
      if (input.extension() == ".c") {
        pipeline.Add(std::make_unique<DumpAstCommand>(input));
      } else {
        std::cerr << "warning: " << input.string() << ": input unused\n";
      }
    }

    return pipeline;
  }

  if (options.stage != EmitStage::kExec && output && inputs.size() > 1) {
    std::cerr
        << "error: cannot specify -o when generating multiple output files\n";
    return std::nullopt;
  }

  auto pipeline = CompilePipeline{};
  auto objs = std::vector<std::filesystem::path>{};

  auto get_target_ir_ext = [&]() {
    switch (options.target) {
      case Target::kQbe:
        return ".ssa";
      case Target::kLlvm:
        return ".ll";
    }
    assert(false);
  };
  auto make_output_path = [&](EmitStage stage,
                              const std::filesystem::path& stem,
                              const std::string& ext) {
    if (options.stage != stage) {
      return pipeline.CreateTempFile(ext);
    }
    if (output) {
      return *output;
    }
    auto s = stem;
    return s += ext;
  };

  for (auto input : inputs) {
    auto stem = input.stem();
    if (options.stage >= EmitStage::kIr) {
      if (input.extension() == ".c") {
        auto output_path =
            make_output_path(EmitStage::kIr, stem, get_target_ir_ext());
        pipeline.Add(std::make_unique<CompileCommand>(input, output_path,
                                                      options.target));
        input = output_path;
      } else if (options.stage == EmitStage::kIr) {
        std::cerr << "warning: " << input.string()
                  << ": 'compiler' input unused\n";
      }
    }

    if (options.stage >= EmitStage::kAsm) {
      if (input.extension() == get_target_ir_ext()) {
        auto output_path = make_output_path(EmitStage::kAsm, stem, ".s");
        pipeline.Add(std::make_unique<CodeGenCommand>(input, output_path,
                                                      options.target));
        input = output_path;
      } else if (options.stage == EmitStage::kAsm) {
        std::cerr << "warning: " << input.string()
                  << ": 'backend' input unused\n";
      }
    }

    if (options.stage >= EmitStage::kObj) {
      if (input.extension() == ".s") {
        auto output_path = make_output_path(EmitStage::kObj, stem, ".o");
        pipeline.Add(std::make_unique<AssembleCommand>(input, output_path));
        input = output_path;
      } else if (options.stage == EmitStage::kObj) {
        std::cerr << "warning: " << input.string()
                  << ": 'assembler' input unused\n";
      }

      if (input.extension() == ".o") {
        objs.push_back(input);
      } else {
        std::cerr << "error: " << input.string()
                  << ": file format not recognized\n";
        return std::nullopt;
      }
    }
  }

  if (options.stage >= EmitStage::kExec) {
    auto output_path = output.value_or("a.out");
    pipeline.Add(std::make_unique<LinkCommand>(std::move(objs), output_path));
  }

  return pipeline;
}

int main(  // NOLINT(bugprone-exception-escape): Using a big try-catch block to
           // catch all exceptions isn't reasonable.
    int argc, char** argv) {
  auto cmd_options = cxxopts::Options{
      argv[0],  // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic):
                // std::span is available in C++20.
      "A simple C compiler."};

  // clang-format off
  cmd_options.custom_help("[options] file...");
  cmd_options.add_options()
      ("d, dump-ast", "Dump the abstract syntax tree to standard output without generating IR", cxxopts::value<bool>()->default_value("false"))
      ("t, target", "Specify target IR", cxxopts::value<std::string>()->default_value("qbe"), "<qbe|llvm>")
      ("emit-ir", "Generate IR only; do not assemble or link", cxxopts::value<bool>()->default_value("false"))
      ("S", "Compile only; do not assemble or link", cxxopts::value<bool>()->default_value("false"))
      ("c", "Compile and assemble, but do not link", cxxopts::value<bool>()->default_value("false"))
      ("o, output", "Write output to <file>", cxxopts::value<std::string>(), "<file>")
      ("h, help", "Display available options")
      ;
  // clang-format on

  auto opts = cxxopts::ParseResult{};
  try {
    opts = cmd_options.parse(argc, argv);
  } catch (const cxxopts::exceptions::exception& e) {
    std::cerr << e.what() << '\n';
    std::exit(1);
  }

  if (opts.count("help")) {
    std::cerr << cmd_options.help() << '\n';
    std::exit(0);
  }

  auto stage = EmitStage::kExec;
  if (opts["dump-ast"].as<bool>()) {
    stage = EmitStage::kAst;
  } else if (opts["emit-ir"].as<bool>()) {
    stage = EmitStage::kIr;
  } else if (opts["S"].as<bool>()) {
    stage = EmitStage::kAsm;
  } else if (opts["c"].as<bool>()) {
    stage = EmitStage::kObj;
  }

  auto target = Target::kQbe;
  if (opts["target"].as<std::string>() == "qbe") {
    target = Target::kQbe;
  } else if (opts["target"].as<std::string>() == "llvm") {
    target = Target::kLlvm;
  } else {
    std::cerr << "error: unknown target: " << opts["target"].as<std::string>()
              << "'\n";
    std::exit(1);
  }

  const auto& args = opts.unmatched();
  if (args.empty()) {
    std::cerr << "error: no input files\n";
    std::exit(1);
  }

  auto inputs = std::vector<std::filesystem::path>{};
  for (const auto& arg : args) {
    inputs.emplace_back(arg);
  }

  const auto output =
      opts.count("output")
          ? std::optional<std::filesystem::path>{opts["output"]
                                                     .as<std::string>()}
          : std::nullopt;
  auto pipeline = CreatePipeline(inputs, output, CompileOptions{target, stage});
  if (!pipeline) {
    std::exit(1);
  }

  return pipeline->Execute();
}

#include <fmt/core.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cxxopts.hpp>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "ast/ast.hpp"
#include "ast/ast_dumper.hpp"
#include "codegen/llvm/ir_generator.hpp"
#include "codegen/qbe/ir_generator.hpp"
#include "frontend/type_checker.hpp"
#include "frontend/y.tab.hpp"
#include "support/scope.hpp"
#include "support/util.hpp"

extern FILE*
    yyin;  // NOLINT(cppcoreguidelines-avoid-non-const-global-variables):
           // flex read from this file pointer.
extern void yylex_destroy();  // NOLINT(readability-identifier-naming): extern
                              // from flex generated code.

enum class EmitStage : std::uint8_t { kAst, kIr, kAsm, kExec };

enum class Target : std::uint8_t { kQbe, kLLVM };

// @brief Executes the command specified by `args` in a child process and waits
// for its termination.
// @return 0 on success or 1 if process creation, execution, waiting, or command
// execution fails.
int ExecuteAndWait(std::vector<std::string>& args);

int Compile(std::unique_ptr<AstNode> trans_unit,
            const std::string& input_basename,
            const std::optional<std::string>& output_name, Target target,
            EmitStage stage);

int main(  // NOLINT(bugprone-exception-escape): Using a big try-catch block to
           // catch all exceptions isn't reasonable.
    int argc, char** argv)

{
  auto cmd_options = cxxopts::Options{
      argv[0],  // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic):
                // std::span is available in C++20.
      "A simple C compiler."};
  // clang-format off
  cmd_options.custom_help("[options] file");
  cmd_options.add_options()
      ("d, dump-ast", "Dump the abstract syntax tree to standard output without code generation", cxxopts::value<bool>()->default_value("false"))
      ("t, target", "Specify target IR", cxxopts::value<std::string>()->default_value("qbe"), "[qbe|llvm]")
      ("emit-ir", "Stop after generating IR", cxxopts::value<bool>()->default_value("false"))
      ("S", "Stop after generating assembly", cxxopts::value<bool>()->default_value("false"))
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
  }

  auto target = Target::kQbe;
  if (opts["target"].as<std::string>() == "qbe") {
    target = Target::kQbe;
  } else if (opts["target"].as<std::string>() == "llvm") {
    target = Target::kLLVM;
  } else {
    std::cerr << "unknown target" << '\n';
    std::exit(1);
  }

  const auto& args = opts.unmatched();
  if (args.size() == 0) {
    std::cerr << "no input files" << '\n';
    std::exit(1);
  }

  // TODO: support compiling multiple files
  if (args.size() > 1) {
    std::cerr << "cannot compile more than one input file" << '\n';
    std::exit(1);
  }

  const auto input_path = std::filesystem::path(args.at(0));
  auto input_file = std::unique_ptr<std::FILE, decltype(&std::fclose)>{
      fopen(input_path.c_str(), "r"), std::fclose};
  yyin = input_file.get();
  if (!yyin) {
    std::cerr << "cannot open input file" << '\n';
    std::exit(1);
  }

  /// @brief The root node of the translation unit.
  auto trans_unit = std::unique_ptr<AstNode>{};
  yy::parser parser{trans_unit};
  int ret = parser.parse();
  yylex_destroy();

  // 0 on success, 1 otherwise
  if (ret) {
    return ret;
  }

  // perform analyses and transformations on the ast
  auto scopes = ScopeStack{};
  TypeChecker type_checker{scopes};
  trans_unit->Accept(type_checker);

  if (stage == EmitStage::kAst) {
    const auto max_level = 80u;
    AstDumper ast_dumper{Indenter{' ', Indenter::SizePerLevel{2},
                                  Indenter::MaxLevel{max_level}}};
    trans_unit->Accept(ast_dumper);
    return 0;
  }

  const auto input_basename = input_path.stem();
  const auto output = opts.count("output")
                          ? std::optional{opts["output"].as<std::string>()}
                          : std::nullopt;
  return Compile(std::move(trans_unit), input_basename, output, target, stage);
}

template <typename EmitIr, typename EmitAsm>
int CompilePipeline(const std::optional<std::string>& output_name,
                    EmitStage last_stage, const std::string& ir_default,
                    const std::string& asm_default, const EmitIr& emit_ir,
                    const EmitAsm& emit_asm) {
  /// @return `output` if `this_stage` is the `last_stage` and `output` has a
  /// value, otherwise `default`.
  auto get_stage_filename_or_default =
      [last_stage](EmitStage this_stage,
                   const std::optional<std::string>& output,
                   const std::string& default_) {
        if (this_stage == last_stage && output.has_value()) {
          return output.value();
        }
        return default_;
      };

  const auto ir_name =
      get_stage_filename_or_default(EmitStage::kIr, output_name, ir_default);

  auto output_ir = std::ofstream{ir_name};
  emit_ir(output_ir);
  output_ir.close();

  if (last_stage == EmitStage::kIr) {
    return 0;
  }

  const auto asm_name =
      get_stage_filename_or_default(EmitStage::kAsm, output_name, asm_default);
  const auto asm_ret = emit_asm(ir_name, asm_name);
  if (last_stage == EmitStage::kAsm || asm_ret) {
    return asm_ret;
  }

  const auto exec_name =
      get_stage_filename_or_default(EmitStage::kExec, output_name, "a.out");
  auto cc_cmd = std::vector<std::string>{"clang-18", "-o", exec_name, asm_name};
  return ExecuteAndWait(cc_cmd);
}

int CompileQbe(std::unique_ptr<AstNode> trans_unit, const std::string& basename,
               const std::optional<std::string>& output_name, EmitStage stage) {
  auto emit_ir = [&](std::ostream& output_ir) {
    QbeIrGenerator code_generator{output_ir};
    trans_unit->Accept(code_generator);
  };

  auto emit_asm = [](const auto& ir_name, const auto& asm_name) {
    auto cmd = std::vector<std::string>{"qbe", "-o", asm_name, ir_name};
    return ExecuteAndWait(cmd);
  };

  return CompilePipeline(output_name, stage, fmt::format("{}.ssa", basename),
                         fmt::format("{}.qbe.s", basename), emit_ir, emit_asm);
}

int CompileLLVM(std::unique_ptr<AstNode> trans_unit,
                const std::string& basename,
                const std::optional<std::string>& output_name,
                EmitStage stage) {
  auto emit_ir = [&](std::ostream& output_ir) {
    LLVMIRGenerator code_generator{output_ir, basename};
    trans_unit->Accept(code_generator);
    code_generator.PrintIR();
  };

  auto emit_asm = [](const auto& ir_name, const auto& asm_name) {
    auto cmd =
        std::vector<std::string>{"clang-18", "-S", "-o", asm_name, ir_name};
    return ExecuteAndWait(cmd);
  };

  return CompilePipeline(output_name, stage, fmt::format("{}.ll", basename),
                         fmt::format("{}.llvm.s", basename), emit_ir, emit_asm);
}

int Compile(std::unique_ptr<AstNode> trans_unit,
            const std::string& input_basename,
            const std::optional<std::string>& output_name, Target target,
            EmitStage stage) {
  switch (target) {
    case Target::kQbe:
      return CompileQbe(std::move(trans_unit), input_basename, output_name,
                        stage);
    case Target::kLLVM:
      return CompileLLVM(std::move(trans_unit), input_basename, output_name,
                         stage);
  }
  return 1;
}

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
    std::exit(1);
  } else if (/* is child */ pid == 0) {
    execute(args);
  } else /* is parent */ {
    return wait(pid);
  }
  return 0;
}

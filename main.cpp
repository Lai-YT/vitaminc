/// @brief The VitaminC compiler driver.

#include <cassert>
#include <cstdlib>
#include <cxxopts.hpp>
#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "driver/command.hpp"
#include "driver/option.hpp"
#include "support/unique_ptr.hpp"

namespace {

std::optional<CompilePipeline> CreatePipeline(
    const std::vector<std::filesystem::path>& inputs,
    const std::optional<std::filesystem::path>& output, CompileOptions);

/// @brief Outputs error to unbuffered standard error.
std::ostream& ErrOut() {
  return std::cerr << "error: ";
}

/// @brief Outputs warning to buffered standard error.
std::ostream& WarnOut() {
  return std::clog << "warning: ";
}

}  // namespace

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
    ErrOut() << e.what() << '\n';
    std::exit(1);
  }

  if (opts.count("help")) {
    std::cout << cmd_options.help() << '\n';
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
    ErrOut() << "unknown target: " << opts["target"].as<std::string>() << "'\n";
    std::exit(1);
  }

  const auto& args = opts.unmatched();
  if (args.empty()) {
    ErrOut() << "no input files\n";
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

namespace {

std::optional<CompilePipeline> CreatePipeline(
    const std::vector<std::filesystem::path>& inputs,
    const std::optional<std::filesystem::path>& output,
    CompileOptions options) {
  if (options.stage == EmitStage::kAst) {
    auto pipeline = CompilePipeline{};

    for (const auto& input : inputs) {
      if (input.extension() == ".c") {
        pipeline.Add(MakeNonNullUniquePtr<DumpAstCommand>(input));
      } else {
        WarnOut() << input.string() << ": input unused\n";
      }
    }

    return pipeline;
  }

  if (options.stage != EmitStage::kExec && output && inputs.size() > 1) {
    ErrOut() << "cannot specify -o when generating multiple output files\n";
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
        pipeline.Add(MakeNonNullUniquePtr<CompileCommand>(input, output_path,
                                                          options.target));
        input = output_path;
      } else if (options.stage == EmitStage::kIr) {
        WarnOut() << input.string() << ": 'compiler' input unused\n";
      }
    }

    if (options.stage >= EmitStage::kAsm) {
      if (input.extension() == get_target_ir_ext()) {
        auto output_path = make_output_path(EmitStage::kAsm, stem, ".s");
        pipeline.Add(MakeNonNullUniquePtr<CodeGenCommand>(input, output_path,
                                                          options.target));
        input = output_path;
      } else if (options.stage == EmitStage::kAsm) {
        WarnOut() << input.string() << ": 'backend' input unused\n";
      }
    }

    if (options.stage >= EmitStage::kObj) {
      if (input.extension() == ".s") {
        auto output_path = make_output_path(EmitStage::kObj, stem, ".o");
        pipeline.Add(MakeNonNullUniquePtr<AssembleCommand>(input, output_path));
        input = output_path;
      } else if (options.stage == EmitStage::kObj) {
        WarnOut() << input.string() << ": 'assembler' input unused\n";
      }

      if (input.extension() == ".o") {
        objs.push_back(input);
      } else {
        ErrOut() << input.string() << ": file format not recognized\n";
        return std::nullopt;
      }
    }
  }

  if (options.stage >= EmitStage::kExec) {
    auto output_path = output.value_or("a.out");
    pipeline.Add(
        MakeNonNullUniquePtr<LinkCommand>(std::move(objs), output_path));
  }

  return pipeline;
}

}  // namespace

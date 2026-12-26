#include "driver/command.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "ast/ast.hpp"
#include "ast/ast_dumper.hpp"
#include "codegen/llvm/ir_generator.hpp"
#include "codegen/qbe/ir_generator.hpp"
#include "driver/filesystem.hpp"
#include "driver/option.hpp"
#include "driver/process.hpp"
#include "frontend/lexer.hpp"
#include "frontend/parser.hpp"
#include "frontend/type_checker.hpp"
#include "support/indenter.hpp"
#include "support/unique_ptr.hpp"

void CompilePipeline::Add(NonNullUniquePtr<Command> command) {
  commands_.push_back(std::move(command));
}

std::filesystem::path CompilePipeline::CreateTempFile(const std::string& ext) {
  temp_files_.push_back(TempFile::Create(ext));
  return temp_files_.back().Path();
}

int CompilePipeline::Execute() {
  for (const auto& command : commands_) {
    if (command->Execute() != 0) {
      return 1;
    }
  }
  return 0;
}

DumpAstCommand::DumpAstCommand(std::filesystem::path input)
    : input_{std::move(input)} {}

int DumpAstCommand::Execute() {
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
  AstDumper ast_dumper{
      Indenter{' ', Indenter::SizePerLevel{2}, Indenter::MaxLevel{max_level}}};
  trans_unit->Accept(ast_dumper);

  return 0;
}

CompileCommand::CompileCommand(std::filesystem::path input,
                               std::filesystem::path output, Target target)
    : input_{std::move(input)}, output_{std::move(output)}, target_{target} {}

int CompileCommand::Execute() {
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
    std::cerr << "error: cannot open output file: " << output_.string() << '\n';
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

CodeGenCommand::CodeGenCommand(std::filesystem::path input,
                               std::filesystem::path output, Target target)
    : input_{std::move(input)}, output_{std::move(output)}, target_{target} {}

int CodeGenCommand::Execute() {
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

AssembleCommand::AssembleCommand(std::filesystem::path input,
                                 std::filesystem::path output)
    : input_{std::move(input)}, output_{std::move(output)} {}

int AssembleCommand::Execute() {
  auto cmd = std::vector<std::string>{"clang-18", "-c", input_.string(), "-o",
                                      output_.string()};

  return ExecuteAndWait(cmd);
}

LinkCommand::LinkCommand(std::vector<std::filesystem::path> inputs,
                         std::filesystem::path output)
    : inputs_{std::move(inputs)}, output_{std::move(output)} {}

int LinkCommand::Execute() {
  auto cmd = std::vector<std::string>{"clang-18", "-o", output_.string()};

  for (const auto& input : inputs_) {
    cmd.push_back(input.string());
  }

  return ExecuteAndWait(cmd);
}

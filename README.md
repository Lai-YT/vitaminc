# VitaminC

[![CI](https://github.com/Lai-YT/vitaminc/actions/workflows/ci.yml/badge.svg)](https://github.com/Lai-YT/vitaminc/actions/workflows/ci.yml)

VitaminC 🍋 is an educational C compiler frontend written in C++. As a frontend, it generates [intermediate representations](https://en.wikipedia.org/wiki/Intermediate_representation) (IR). The compilation phases—lexer, parser, type checker, and IR generator—are carefully designed as individual classes.

## Features

This project demonstrates the implementation of a C compiler frontend and its integration with [LLVM](https://llvm.org/) and [QBE](https://c9x.me/compile/). It currently supports generating both [QBE IR](https://c9x.me/compile/) and [LLVM IR](https://llvm.org/docs/LangRef.html).

The compiler primarily targets C89, with the goal of ensuring that programs accepted by this compiler are also valid C89 programs. It is not intended to be a fully conforming C implementation, but aims to support the core language features and common programming patterns.

### Supported Features

- Statements: All C89 statement forms, including compound statements, selection statements, iteration statements, jump statements, and labeled statements.
- Expressions: C89 expression operators, including arithmetic, relational, logical, bitwise, assignment, conditional, comma, and cast expressions.
- Types:
  - Integer types: `char`, `signed char`, `unsigned char`, `int`, `unsigned int`, and `enum`.
  - Derived types: pointers, arrays, functions, structures, and unions.
  - Pointers to `void`, arrays, functions, enumerated types, and other supported types.
  - Integer promotions and the usual arithmetic conversions for supported integer types.
  - Declarations: Variable declarations, function declarations and definitions, and structure, union, and enumeration declarations.
- Initializers: Scalar initializers, string initializers, and nested initializer lists for arrays, structures, and unions.
- Literals: Integer constants, string literals, and character constants.

### Limitations

- Floating-point types and operations are not supported.
- `typedef` declarations are not supported.
- In-place structure and union type declarations within other structures or unions are not supported. Previously declared structure and union types can still be used as members.
- Storage class specifiers are not supported.
- Type qualifiers and function specifiers (e.g., `const`, `volatile`, and `inline`) are not supported.
- Integer and string literal suffixes are not supported.
- Octal and hexadecimal escape sequences in character constants are not supported, except for `\0`.
- Designated initializers are not supported.[^designator]
- Structure and union members are laid out without padding; they are effectively packed.

[^designator]: Designated initializers were previously implemented for simple cases. However, supporting nested designators involving structures, unions, and arrays would substantially increase implementation complexity, so the feature was dropped.

## Prerequisites

- A C++ compiler that supports C++17.
- [GNU Make](https://www.gnu.org/software/make/): for building the project.
- [QBE](https://c9x.me/compile/releases.html): for compiling QBE IR to assembly.
- [LLVM-18 and Clang-18](https://releases.llvm.org/): for generating LLVM IR, compiling it to assembly, and driving the assembler and linker.
- [cxxopts](https://github.com/jarro2783/cxxopts): for command-line argument parsing.
- [fmt](https://fmt.dev/latest/index.html): for modern C++ formatting.
- (test-only) [turnt](https://github.com/cucapra/turnt): for snapshot testing.

> [!NOTE]
> We provide installation scripts under the `scripts/` directory to install some of the prerequisites. You can run the corresponding script to install the prerequisites or to see what versions we are using.

## Build

To build the project, run the following command:

```console
make
```

This will generate an executable named `vitaminc`.

If you have _turnt_ installed, you can run the tests with:

```console
make test
```

## Usage

```console
$ ./vitaminc --help
A simple C compiler.
Usage:
  ./vitaminc [options] file...

  -d, --dump-ast           Dump the abstract syntax tree to standard output
                           without generating IR
  -t, --target <qbe|llvm>  Specify target IR (default: qbe)
      --emit-ir            Generate IR only; do not assemble or link
  -S                       Compile only; do not assemble or link
  -c                       Compile and assemble, but do not link
  -o, --output <file>      Write output to <file>
  -h, --help               Display available options
```

## Design

The compiler frontend consists of four main stages:

1. Lexical Analysis: A lexer scans the source code and produces a sequence of tokens.
2. Syntax Analysis: A hand-written recursive-descent parser consumes the tokens and constructs an Abstract Syntax Tree (AST).
3. Semantic Analysis: The type checker resolves types, manages scopes and symbol tables, and verifies that declarations and expressions satisfy the language's type constraints.
4. IR Generation: The IR generator traverses the AST and emits the selected intermediate representation (QBE IR or LLVM IR).

The compiler frontend does not perform optimization passes on the generated IR.
The remaining compilation stages are handled by external tools invoked through the compiler driver:

- Backend Code Generation: QBE or Clang/LLVM compiles the generated IR into assembly.
- Assembly: The assembler translates assembly code into object files.
- Linking: The linker combines object files and resolves external symbols to produce the final executable.

## License

This project is licensed under the [MIT License](LICENSE).

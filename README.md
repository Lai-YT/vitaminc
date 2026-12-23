# VitaminC

[![CI](https://github.com/Lai-YT/vitaminc/actions/workflows/ci.yml/badge.svg)](https://github.com/Lai-YT/vitaminc/actions/workflows/ci.yml)
[![codecov](https://codecov.io/gh/Lai-YT/vitaminc/graph/badge.svg?token=7D6GR3KA1K)](https://codecov.io/gh/Lai-YT/vitaminc)

VitaminC 🍋 is an educational C compiler frontend written in C++. As a frontend, it generates [intermediate representations](https://en.wikipedia.org/wiki/Intermediate_representation) (IR). The compilation phases—lexer, parser, type checker, and IR generator—are carefully designed as individual classes.

## Features

This project demonstrates the implementation of a C compiler frontend. It currently supports generating both [QBE IR](https://c9x.me/compile/) and [LLVM IR](https://llvm.org/docs/LangRef.html).

The compiler primarily targets C99, with the goal of ensuring that programs accepted by this compiler are also valid C99 programs. It is not intended to be a fully conforming C implementation, but aims to support the core language features and common programming patterns.

### Supported Features

- **Expressions:** Arithmetic, relational, logical, bitwise, assignment, conditional (`?:`), comma, and cast expressions, with integer promotions and the usual arithmetic conversions.
- **Statements:** Complete support for C99 statement forms, including `switch`, `do-while`, `goto`, and nested compound statements.
- **Type system:**
  - Integer types: `char`, `signed char`, `unsigned char`, `int`, `unsigned int`, and enumerations.
  - Derived types: pointers, arrays, functions, structures, and unions.
  - Arbitrarily nested combinations of supported derived types, including function pointers and pointers to arrays.
- **Declarations:** Variable and function declarations and definitions, as well as structure, union, and enumeration types. Supports `extern` and `static` storage-class specifiers[^auto-register], including linkage and storage-duration semantics.
- **Initialization:** Scalar and string initializers, as well as nested initializer lists for arrays, structures, and unions.
- **Constants:** Integer constants, character constants, and string literals.

[^auto-register]: `auto` and `register` are accepted but ignored. `auto` has no effect on storage duration or linkage, while `register` suggests register storage without requiring it. The additional semantic constraints imposed by `register` are not enforced.

### Limitations

- **Preprocessing:** Preprocessor directives such as `#include` and `#define` are not supported; source files must be preprocessed separately.[^preprocess]
- **Types:** Floating-point types and operations are not supported. Type qualifiers (`const`, `volatile`) and function specifiers (`inline`) are also unsupported.
- **Declarations:** `typedef` are unsupported. Tentative definitions are not supported. In-place structure and union type declarations within other structures or unions are unsupported, although previously declared types can be used as members.
- **Constants:** Integer and string literal suffixes are unsupported. Character constants do not support octal or hexadecimal escape sequences, except for `\0`.
- **Initializers:** Designated initializers are not supported.[^designator]
- **Memory layout:** Structure and union members are laid out without padding; they are effectively packed.
- **Optimization:** The compiler frontend does not perform optimization passes on the generated IR.

[^preprocess]: When using Clang for preprocessing, pass `-P` together with `-E` to suppress `#line` directives in the preprocessed output.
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

## Examples

The [`examples/`](examples/) directory contains sample programs demonstrating the compiler's language support and compilation capabilities.

- [Conway's Game of Life](examples/life/): A multi-file implementation demonstrating structures, arrays, function pointers, and linking multiple translation units.

## Design

The compiler frontend consists of four main stages:

1. **Lexical Analysis:** A lexer scans the source code and produces a sequence of tokens.
2. **Syntax Analysis:** A hand-written recursive-descent parser consumes the tokens and constructs an Abstract Syntax Tree (AST).
3. **Semantic Analysis:** The type checker resolves types, manages scopes and symbol tables, and verifies that declarations and expressions satisfy the language's type constraints.
4. **IR Generation:** The IR generator traverses the AST and emits the selected intermediate representation (QBE IR or LLVM IR).

The compiler frontend does not perform optimization passes on the generated IR.
The remaining compilation stages are handled by external tools invoked through the compiler driver:

- **Backend Code Generation:** QBE or Clang/LLVM compiles the generated IR into assembly.
- **Assembly:** The assembler translates assembly code into object files.
- **Linking:** The linker combines object files and resolves external symbols to produce the final executable.

## License

This project is licensed under the [MIT License](LICENSE).

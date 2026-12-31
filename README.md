# VitaminC 🍋

[![CI](https://github.com/Lai-YT/vitaminc/actions/workflows/ci.yml/badge.svg)](https://github.com/Lai-YT/vitaminc/actions/workflows/ci.yml)
[![codecov](https://codecov.io/gh/Lai-YT/vitaminc/graph/badge.svg?token=7D6GR3KA1K)](https://codecov.io/gh/Lai-YT/vitaminc)

An educational C compiler frontend written in C++17. Supports a subset of C99 and emits [QBE IR](https://c9x.me/compile/) or [LLVM IR](https://llvm.org/docs/LangRef.html). Organized into lexer, parser, type checker, and IR generator stages.

## Features

The compiler focuses on core C99 language features and common programming patterns rather than full standard conformance.

### Supported

- **Expressions:** Arithmetic, comparison, logical, bitwise, assignment, `?:`, comma, and casts; integer promotions and usual arithmetic conversions.
- **Statements:** All C99 forms, including `switch`, `do-while`, `goto`, and nested blocks.
- **Types:** Integer types (`char`, `signed char`, `unsigned char`, `int`, `unsigned int`, enums); pointers, arrays, functions, structs, and unions; arbitrary derived-type nesting.
- **Declarations:** Variables, functions, structs, unions, enums; `extern` and `static` storage classes.[^auto-register]
- **Initializers:** Scalars, strings, and nested array/struct/union initializer lists.
- **Constants:** Integer constants, character constants, and string literals.

[^auto-register]: `auto` and `register` are accepted but ignored. `register` constraints are not enforced.

### Known gaps

- **Preprocessor:** No preprocessing; preprocess input separately.[^preprocess]
- **Types:** No floating point, type qualifiers (`const`, `volatile`), or `inline`.
- **Declarations:** No `typedef`, tentative definitions, VLAs, or inline struct/union declarations inside other aggregates. Previously declared aggregate types are allowed as members.
- **Constants:** No integer/string suffixes. Character constants support standard characters and simple escapes; `\0` is the only numeric escape.
- **Initializers:** No designated initializers.[^designator]
- **Layout:** Struct/union members are packed (no padding).
- **Optimization:** No IR optimization passes.

[^preprocess]: With Clang, use `-E -P` to suppress `#line` directives.
[^designator]: Simple designated initializers were previously supported. Nested designators across structs, unions, and arrays were dropped due to implementation complexity.

## Dependencies

- C++17 compiler
- [GNU Make](https://www.gnu.org/software/make/)
- [QBE](https://c9x.me/compile/releases.html): QBE IR backend
- [LLVM 18 + Clang 18](https://releases.llvm.org/): LLVM IR backend, assembler, and linker driver
- [cxxopts](https://github.com/jarro2783/cxxopts): CLI parsing
- [fmt](https://fmt.dev/latest/index.html): formatting
- [FileCheck](https://llvm.org/docs/CommandGuide/FileCheck.html): tests only

Install scripts are in `scripts/`; run one to install a dependency or check the expected version.

## Build

```console
make
make test  # requires FileCheck
```

Build output: `./vitaminc`.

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

See [`examples/`](examples/) for sample inputs.

- [Conway's Game of Life](examples/life/) — multi-TU example using structs, arrays, function pointers, and linking.

## Design

The compiler frontend consists of four stages:

1. **Lexing:** Scan source code into tokens.
2. **Parsing:** A hand-written recursive-descent parser builds an AST.
3. **Semantic Analysis:** Resolve types, manage scopes and symbol tables, and validate declarations and expressions.
4. **IR Generation:** Traverse the AST and emit QBE IR or LLVM IR.

No IR optimization is performed by the frontend. Remaining stages are delegated to external tools through the compiler driver:

- **Codegen:** QBE or Clang/LLVM lowers IR to assembly.
- **Assembly:** Assemble into object files.
- **Linking:** Resolve external symbols and produce the executable.

## License

This project is licensed under the [MIT License](LICENSE).

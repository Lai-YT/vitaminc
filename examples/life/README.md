# Conway's Game of Life

A multi-file implementation of [Conway's Game of Life](https://en.wikipedia.org/wiki/Conway%27s_Game_of_Life), demonstrating the compiler's support for compiling multiple translation units and linking them into a single executable.

The simulation uses a two-dimensional grid and implements several initial patterns, including the R-pentomino, glider, blinker, and toad. It periodically displays the grid along with population statistics.

## Prerequisites

- `vitaminc` built from the project root.
- Clang 18, used to preprocess the source files.
- GNU Make.

## Build

Run `make` to preprocess each source file and compile the resulting translation units:

```console
make
```

This produces the `life` executable in the current directory.

## Run

```console
./life
```

The simulation runs for a fixed number of generations and periodically prints the grid, population, births, and deaths.

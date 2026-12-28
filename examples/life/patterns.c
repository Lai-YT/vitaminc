#include "life.h"

static void set_cell(struct Grid* grid, int x, int y) {
  if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT) {
    grid->cells[y][x] = ALIVE;
  }
}

/*
 * The R-pentomino is a small five-cell pattern
 * that evolves into a surprisingly complex
 * configuration.
 */
void seed_r_pentomino(struct Grid* grid) {
  int x = 15;
  int y = 8;

  set_cell(grid, x + 1, y);
  set_cell(grid, x + 2, y);
  set_cell(grid, x, y + 1);
  set_cell(grid, x + 1, y + 1);
  set_cell(grid, x + 1, y + 2);
}

/*
 * A glider moves diagonally across the grid.
 */
void seed_glider(struct Grid* grid) {
  int x = 42;
  int y = 3;

  set_cell(grid, x + 1, y);
  set_cell(grid, x + 2, y + 1);
  set_cell(grid, x, y + 2);
  set_cell(grid, x + 1, y + 2);
  set_cell(grid, x + 2, y + 2);
}

/*
 * A blinker is a period-2 oscillator.
 */
void seed_blinker(struct Grid* grid) {
  int x = 35;
  int y = 8;

  set_cell(grid, x, y);
  set_cell(grid, x + 1, y);
  set_cell(grid, x + 2, y);
}

/*
 * A toad is another period-2 oscillator.
 */
void seed_toad(struct Grid* grid) {
  int x = 42;
  int y = 13;

  set_cell(grid, x + 1, y);
  set_cell(grid, x + 2, y);
  set_cell(grid, x + 3, y);
  set_cell(grid, x, y + 1);
  set_cell(grid, x + 1, y + 1);
  set_cell(grid, x + 2, y + 1);
}

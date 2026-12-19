#include "life.h"

void clear_grid(struct Grid* grid) {
  for (int y = 0; y < HEIGHT; ++y) {
    for (int x = 0; x < WIDTH; ++x) {
      grid->cells[y][x] = DEAD;
    }
  }
}

void step_grid(struct Grid* current, struct Grid* next, int* births,
               int* deaths) {
  *births = 0;
  *deaths = 0;

  for (int y = 0; y < HEIGHT; ++y) {
    for (int x = 0; x < WIDTH; ++x) {
      int neighbors = 0;

      for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
          int nx = x + dx;
          int ny = y + dy;

          if (dx == 0 && dy == 0) {
            continue;
          }

          if (nx >= 0 && nx < WIDTH && ny >= 0 && ny < HEIGHT &&
              current->cells[ny][nx] == ALIVE) {
            ++neighbors;
          }
        }
      }

      enum CellState state = current->cells[y][x];

      if (state == ALIVE) {
        if (neighbors == 2 || neighbors == 3) {
          next->cells[y][x] = ALIVE;
        } else {
          next->cells[y][x] = DEAD;
          ++(*deaths);
        }
      } else {
        if (neighbors == 3) {
          next->cells[y][x] = ALIVE;
          ++(*births);
        } else {
          next->cells[y][x] = DEAD;
        }
      }
    }
  }
}

int count_population(struct Grid* grid) {
  int population = 0;

  for (int y = 0; y < HEIGHT; ++y) {
    for (int x = 0; x < WIDTH; ++x) {
      if (grid->cells[y][x] == ALIVE) {
        ++population;
      }
    }
  }

  return population;
}

void print_grid(struct Grid* grid, int generation) {
  printf("Generation %d\n", generation);
  puts("+------------------------------------------------------------+");

  for (int y = 0; y < HEIGHT; ++y) {
    putchar('|');

    for (int x = 0; x < WIDTH; ++x) {
      putchar(grid->cells[y][x] == ALIVE ? 'O' : ' ');
    }

    puts("|");
  }

  puts("+------------------------------------------------------------+");
}

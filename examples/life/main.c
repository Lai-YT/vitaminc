#include "life.h"

int main(void) {
  void (*patterns[4])(struct Grid*) = {
      seed_r_pentomino,
      seed_glider,
      seed_blinker,
      seed_toad,
  };
  char* names[4] = {
      "R-pentomino",
      "Glider",
      "Blinker",
      "Toad",
  };

  struct Grid current;
  struct Grid next;

  clear_grid(&current);
  clear_grid(&next);

  puts("Conway's Game of Life");
  puts("=====================");
  puts("Initial patterns:");

  for (int i = 0; i < 4; ++i) {
    printf("  - %s\n", names[i]);
    patterns[i](&current);
  }

  int population = count_population(&current);

  printf("\nInitial population: %d\n", population);
  print_grid(&current, 0);

  int births, deaths;
  for (int generation = 1; generation <= MAX_GENERATIONS; ++generation) {
    step_grid(&current, &next, &births, &deaths);

    current = next;

    population = count_population(&current);

    printf("Generation %d: population = %d, births = %d, deaths = %d\n",
           generation, population, births, deaths);

    if (generation % 10 == 0) {
      print_grid(&current, generation);
    }
  }

  puts("\nSimulation completed.");
  printf("Final population: %d\n", population);

  return 0;
}

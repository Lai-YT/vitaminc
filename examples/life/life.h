#ifndef LIFE_H_
#define LIFE_H_

int putchar(int);
int puts(char*);
int printf(char*, ...);

enum { WIDTH = 60, HEIGHT = 20, MAX_GENERATIONS = 40 };

enum CellState { DEAD, ALIVE };

struct Grid {
  // TODO: support integer constant expression in array declaration
  enum CellState cells[20][60];
};

/* Simulation engine. */
void clear_grid(struct Grid*);
void step_grid(struct Grid*, struct Grid*, int*, int*);
int count_population(struct Grid*);
void print_grid(struct Grid*, int);

/* Pattern generators. */
void seed_r_pentomino(struct Grid*);
void seed_glider(struct Grid*);
void seed_blinker(struct Grid*);
void seed_toad(struct Grid*);

#endif  // LIFE_H_

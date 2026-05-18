#ifndef DISPLAY_H
#define DISPLAY_H

#include "nonogram.h"

void display_banner(void);
void display_grid(const nonogram_t *grid);
void display_solution(const nonogram_t *grid);
void display_legend(void);
void display_menu(void);
void display_status(const nonogram_t *grid);

#endif

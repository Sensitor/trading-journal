#ifndef CONSOLE_GRID_VIEW_H
#define CONSOLE_GRID_VIEW_H

#include "nonogram.h"

/*
 * Visual rendering of a Nonogram in the console.
 *
 * Symbols are exposed so other parts of the console layer (the legend
 * in particular) stay in sync with what displayGrid actually prints.
 */

#define CELL_BLACK_CHAR  '#'
#define CELL_WHITE_CHAR  '.'

void displayGrid(Nonogram* nonogram);

#endif

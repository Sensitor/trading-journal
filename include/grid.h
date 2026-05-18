#ifndef GRID_H
#define GRID_H

#include "nonogram.h"

nono_status_t grid_create(nonogram_t *grid, int rows, int cols);
void          grid_destroy(nonogram_t *grid);

void          grid_reset_player(nonogram_t *grid);
nono_status_t grid_set_cell(nonogram_t *grid, int row, int col, cell_state_t state);
cell_state_t  grid_get_cell(const nonogram_t *grid, int row, int col);

int           grid_is_complete(const nonogram_t *grid);
int           grid_count_filled(const nonogram_t *grid);

nono_status_t constraint_set(constraint_t *c, const int *values, int count);
void          constraint_free(constraint_t *c);

int           constraint_total(const constraint_t *c);
int           constraint_min_length(const constraint_t *c);
int           constraint_validate_line(const constraint_t *c,
                                       const cell_state_t *line,
                                       int length);

#endif

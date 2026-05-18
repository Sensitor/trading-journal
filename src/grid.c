#include "grid.h"

#include <stdlib.h>
#include <string.h>

const char *nono_status_message(nono_status_t status)
{
    switch (status) {
        case NONO_OK:            return "ok";
        case NONO_ERR_IO:        return "input/output error";
        case NONO_ERR_FORMAT:    return "invalid file format";
        case NONO_ERR_MEMORY:    return "memory allocation failed";
        case NONO_ERR_DIMENSION: return "invalid grid dimension";
        case NONO_ERR_ARGUMENT:  return "invalid argument";
    }
    return "unknown error";
}

static cell_state_t **allocate_matrix(int rows, int cols)
{
    cell_state_t **m = calloc((size_t)rows, sizeof(*m));
    if (m == NULL) {
        return NULL;
    }
    for (int i = 0; i < rows; ++i) {
        m[i] = calloc((size_t)cols, sizeof(**m));
        if (m[i] == NULL) {
            for (int j = 0; j < i; ++j) {
                free(m[j]);
            }
            free(m);
            return NULL;
        }
    }
    return m;
}

static void free_matrix(cell_state_t **m, int rows)
{
    if (m == NULL) {
        return;
    }
    for (int i = 0; i < rows; ++i) {
        free(m[i]);
    }
    free(m);
}

nono_status_t grid_create(nonogram_t *grid, int rows, int cols)
{
    if (grid == NULL) {
        return NONO_ERR_ARGUMENT;
    }
    if (rows <= 0 || cols <= 0 ||
        rows > NONO_MAX_DIMENSION || cols > NONO_MAX_DIMENSION) {
        return NONO_ERR_DIMENSION;
    }

    memset(grid, 0, sizeof(*grid));
    grid->rows = rows;
    grid->cols = cols;

    grid->player   = allocate_matrix(rows, cols);
    grid->solution = allocate_matrix(rows, cols);
    if (grid->player == NULL || grid->solution == NULL) {
        grid_destroy(grid);
        return NONO_ERR_MEMORY;
    }

    grid->row_constraints = calloc((size_t)rows, sizeof(*grid->row_constraints));
    grid->col_constraints = calloc((size_t)cols, sizeof(*grid->col_constraints));
    if (grid->row_constraints == NULL || grid->col_constraints == NULL) {
        grid_destroy(grid);
        return NONO_ERR_MEMORY;
    }

    return NONO_OK;
}

void grid_destroy(nonogram_t *grid)
{
    if (grid == NULL) {
        return;
    }
    free_matrix(grid->player,   grid->rows);
    free_matrix(grid->solution, grid->rows);

    if (grid->row_constraints != NULL) {
        for (int i = 0; i < grid->rows; ++i) {
            constraint_free(&grid->row_constraints[i]);
        }
        free(grid->row_constraints);
    }
    if (grid->col_constraints != NULL) {
        for (int j = 0; j < grid->cols; ++j) {
            constraint_free(&grid->col_constraints[j]);
        }
        free(grid->col_constraints);
    }
    memset(grid, 0, sizeof(*grid));
}

void grid_reset_player(nonogram_t *grid)
{
    if (grid == NULL || grid->player == NULL) {
        return;
    }
    for (int i = 0; i < grid->rows; ++i) {
        memset(grid->player[i], CELL_EMPTY,
               (size_t)grid->cols * sizeof(*grid->player[i]));
    }
}

nono_status_t grid_set_cell(nonogram_t *grid, int row, int col, cell_state_t state)
{
    if (grid == NULL) {
        return NONO_ERR_ARGUMENT;
    }
    if (row < 0 || row >= grid->rows || col < 0 || col >= grid->cols) {
        return NONO_ERR_ARGUMENT;
    }
    grid->player[row][col] = state;
    return NONO_OK;
}

cell_state_t grid_get_cell(const nonogram_t *grid, int row, int col)
{
    if (grid == NULL ||
        row < 0 || row >= grid->rows ||
        col < 0 || col >= grid->cols) {
        return CELL_EMPTY;
    }
    return grid->player[row][col];
}

int grid_is_complete(const nonogram_t *grid)
{
    if (grid == NULL) {
        return 0;
    }

    cell_state_t line[NONO_MAX_DIMENSION];

    for (int i = 0; i < grid->rows; ++i) {
        for (int j = 0; j < grid->cols; ++j) {
            line[j] = grid->player[i][j];
        }
        if (!constraint_validate_line(&grid->row_constraints[i],
                                      line, grid->cols)) {
            return 0;
        }
    }
    for (int j = 0; j < grid->cols; ++j) {
        for (int i = 0; i < grid->rows; ++i) {
            line[i] = grid->player[i][j];
        }
        if (!constraint_validate_line(&grid->col_constraints[j],
                                      line, grid->rows)) {
            return 0;
        }
    }
    return 1;
}

int grid_count_filled(const nonogram_t *grid)
{
    if (grid == NULL) {
        return 0;
    }
    int n = 0;
    for (int i = 0; i < grid->rows; ++i) {
        for (int j = 0; j < grid->cols; ++j) {
            if (grid->player[i][j] == CELL_FILLED) {
                ++n;
            }
        }
    }
    return n;
}

nono_status_t constraint_set(constraint_t *c, const int *values, int count)
{
    if (c == NULL || (count > 0 && values == NULL) || count < 0) {
        return NONO_ERR_ARGUMENT;
    }
    constraint_free(c);
    if (count == 0) {
        return NONO_OK;
    }
    c->values = calloc((size_t)count, sizeof(*c->values));
    if (c->values == NULL) {
        return NONO_ERR_MEMORY;
    }
    memcpy(c->values, values, (size_t)count * sizeof(*c->values));
    c->count = count;
    return NONO_OK;
}

void constraint_free(constraint_t *c)
{
    if (c == NULL) {
        return;
    }
    free(c->values);
    c->values = NULL;
    c->count  = 0;
}

int constraint_total(const constraint_t *c)
{
    if (c == NULL) {
        return 0;
    }
    int total = 0;
    for (int i = 0; i < c->count; ++i) {
        total += c->values[i];
    }
    return total;
}

int constraint_min_length(const constraint_t *c)
{
    if (c == NULL || c->count == 0) {
        return 0;
    }
    return constraint_total(c) + c->count - 1;
}

int constraint_validate_line(const constraint_t *c,
                             const cell_state_t *line,
                             int length)
{
    if (c == NULL || line == NULL || length < 0) {
        return 0;
    }

    int  groups[NONO_MAX_DIMENSION];
    int  group_count = 0;
    int  current     = 0;

    for (int i = 0; i < length; ++i) {
        if (line[i] == CELL_FILLED) {
            ++current;
        } else if (current > 0) {
            if (group_count >= NONO_MAX_DIMENSION) {
                return 0;
            }
            groups[group_count++] = current;
            current = 0;
        }
    }
    if (current > 0) {
        if (group_count >= NONO_MAX_DIMENSION) {
            return 0;
        }
        groups[group_count++] = current;
    }

    if (group_count != c->count) {
        return 0;
    }
    for (int i = 0; i < group_count; ++i) {
        if (groups[i] != c->values[i]) {
            return 0;
        }
    }
    return 1;
}

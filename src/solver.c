#include "solver.h"

#include "grid.h"
#include "utils.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    int length;
    cell_state_t  current[NONO_MAX_DIMENSION];
    int           must_fill[NONO_MAX_DIMENSION];
    int           must_empty[NONO_MAX_DIMENSION];
    int           any_placement;
} line_work_t;

static int placement_compatible(const line_work_t *w, int pos, int len)
{
    for (int i = 0; i < len; ++i) {
        if (w->current[pos + i] == CELL_CROSS) {
            return 0;
        }
    }
    return 1;
}

static int gap_compatible(const line_work_t *w, int start, int end)
{
    for (int i = start; i < end; ++i) {
        if (w->current[i] == CELL_FILLED) {
            return 0;
        }
    }
    return 1;
}

static void record_placement(line_work_t *w,
                             const int *starts,
                             const int *sizes,
                             int        count)
{
    int filled[NONO_MAX_DIMENSION] = {0};

    for (int g = 0; g < count; ++g) {
        for (int i = 0; i < sizes[g]; ++i) {
            filled[starts[g] + i] = 1;
        }
    }

    for (int i = 0; i < w->length; ++i) {
        w->must_fill[i]  = w->must_fill[i]  &&  filled[i];
        w->must_empty[i] = w->must_empty[i] && !filled[i];
    }
    w->any_placement = 1;
}

static void enumerate(line_work_t *w,
                      const int   *sizes,
                      int          count,
                      int          group_index,
                      int          cursor,
                      int         *starts)
{
    if (group_index == count) {
        if (!gap_compatible(w, cursor, w->length)) {
            return;
        }
        record_placement(w, starts, sizes, count);
        return;
    }

    int remaining_min = 0;
    for (int i = group_index; i < count; ++i) {
        remaining_min += sizes[i];
        if (i > group_index) {
            remaining_min += 1;
        }
    }
    int max_start = w->length - remaining_min;

    for (int start = cursor; start <= max_start; ++start) {
        if (!gap_compatible(w, cursor, start)) {
            break;
        }
        if (!placement_compatible(w, start, sizes[group_index])) {
            continue;
        }
        int after = start + sizes[group_index];
        if (after < w->length && w->current[after] == CELL_FILLED) {
            continue;
        }
        starts[group_index] = start;
        enumerate(w, sizes, count, group_index + 1, after + 1, starts);
    }
}

static int solve_line(const constraint_t *c,
                      cell_state_t       *line,
                      int                 length,
                      int                *progress)
{
    line_work_t w;
    w.length = length;
    w.any_placement = 0;
    memcpy(w.current, line, (size_t)length * sizeof(*line));
    for (int i = 0; i < length; ++i) {
        w.must_fill[i]  = 1;
        w.must_empty[i] = 1;
    }

    int starts[NONO_MAX_DIMENSION];

    if (c->count == 0) {
        int ok = 1;
        for (int i = 0; i < length; ++i) {
            if (line[i] == CELL_FILLED) {
                ok = 0;
                break;
            }
        }
        if (!ok) {
            return 0;
        }
        for (int i = 0; i < length; ++i) {
            if (line[i] != CELL_CROSS) {
                line[i] = CELL_CROSS;
                if (progress != NULL) {
                    *progress = 1;
                }
            }
        }
        return 1;
    }

    enumerate(&w, c->values, c->count, 0, 0, starts);

    if (!w.any_placement) {
        return 0;
    }

    for (int i = 0; i < length; ++i) {
        if (w.must_fill[i] && line[i] != CELL_FILLED) {
            line[i] = CELL_FILLED;
            if (progress != NULL) {
                *progress = 1;
            }
        } else if (w.must_empty[i] && line[i] != CELL_CROSS) {
            line[i] = CELL_CROSS;
            if (progress != NULL) {
                *progress = 1;
            }
        }
    }
    return 1;
}

static int extract_row(const nonogram_t *grid, int row, cell_state_t *line)
{
    for (int j = 0; j < grid->cols; ++j) {
        line[j] = grid->player[row][j];
    }
    return grid->cols;
}

static void store_row(nonogram_t *grid, int row, const cell_state_t *line)
{
    for (int j = 0; j < grid->cols; ++j) {
        grid->player[row][j] = line[j];
    }
}

static int extract_col(const nonogram_t *grid, int col, cell_state_t *line)
{
    for (int i = 0; i < grid->rows; ++i) {
        line[i] = grid->player[i][col];
    }
    return grid->rows;
}

static void store_col(nonogram_t *grid, int col, const cell_state_t *line)
{
    for (int i = 0; i < grid->rows; ++i) {
        grid->player[i][col] = line[i];
    }
}

static int propagate(nonogram_t *grid)
{
    cell_state_t line[NONO_MAX_DIMENSION];
    int progress = 1;
    while (progress) {
        progress = 0;
        for (int i = 0; i < grid->rows; ++i) {
            int len = extract_row(grid, i, line);
            if (!solve_line(&grid->row_constraints[i], line, len, &progress)) {
                return 0;
            }
            store_row(grid, i, line);
        }
        for (int j = 0; j < grid->cols; ++j) {
            int len = extract_col(grid, j, line);
            if (!solve_line(&grid->col_constraints[j], line, len, &progress)) {
                return 0;
            }
            store_col(grid, j, line);
        }
    }
    return 1;
}

static int find_unknown(const nonogram_t *grid, int *row, int *col)
{
    for (int i = 0; i < grid->rows; ++i) {
        for (int j = 0; j < grid->cols; ++j) {
            if (grid->player[i][j] == CELL_EMPTY) {
                *row = i;
                *col = j;
                return 1;
            }
        }
    }
    return 0;
}

static cell_state_t **copy_player(const nonogram_t *grid)
{
    cell_state_t **copy = calloc((size_t)grid->rows, sizeof(*copy));
    if (copy == NULL) {
        return NULL;
    }
    for (int i = 0; i < grid->rows; ++i) {
        copy[i] = calloc((size_t)grid->cols, sizeof(**copy));
        if (copy[i] == NULL) {
            for (int k = 0; k < i; ++k) {
                free(copy[k]);
            }
            free(copy);
            return NULL;
        }
        memcpy(copy[i], grid->player[i],
               (size_t)grid->cols * sizeof(**copy));
    }
    return copy;
}

static void restore_player(nonogram_t *grid, cell_state_t **snapshot)
{
    for (int i = 0; i < grid->rows; ++i) {
        memcpy(grid->player[i], snapshot[i],
               (size_t)grid->cols * sizeof(**snapshot));
        free(snapshot[i]);
    }
    free(snapshot);
}

static int solve_recursive(nonogram_t *grid)
{
    if (!propagate(grid)) {
        return 0;
    }

    int row = 0;
    int col = 0;
    if (!find_unknown(grid, &row, &col)) {
        return 1;
    }

    cell_state_t **snapshot = copy_player(grid);
    if (snapshot == NULL) {
        return 0;
    }

    grid->player[row][col] = CELL_FILLED;
    if (solve_recursive(grid)) {
        for (int i = 0; i < grid->rows; ++i) {
            free(snapshot[i]);
        }
        free(snapshot);
        return 1;
    }

    restore_player(grid, snapshot);
    snapshot = copy_player(grid);
    if (snapshot == NULL) {
        return 0;
    }

    grid->player[row][col] = CELL_CROSS;
    if (solve_recursive(grid)) {
        for (int i = 0; i < grid->rows; ++i) {
            free(snapshot[i]);
        }
        free(snapshot);
        return 1;
    }

    restore_player(grid, snapshot);
    return 0;
}

nono_status_t solver_solve(nonogram_t *grid)
{
    if (grid == NULL) {
        return NONO_ERR_ARGUMENT;
    }
    if (!solve_recursive(grid)) {
        utils_log_error("no solution found from current state");
        return NONO_ERR_FORMAT;
    }
    return NONO_OK;
}

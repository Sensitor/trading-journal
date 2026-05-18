#include "display.h"

#include "grid.h"

#include <stdio.h>
#include <string.h>

#define CHAR_EMPTY  '.'
#define CHAR_FILLED '#'
#define CHAR_CROSS  'x'

static int max_row_constraint_count(const nonogram_t *grid)
{
    int max = 0;
    for (int i = 0; i < grid->rows; ++i) {
        if (grid->row_constraints[i].count > max) {
            max = grid->row_constraints[i].count;
        }
    }
    return max;
}

static int max_col_constraint_count(const nonogram_t *grid)
{
    int max = 0;
    for (int j = 0; j < grid->cols; ++j) {
        if (grid->col_constraints[j].count > max) {
            max = grid->col_constraints[j].count;
        }
    }
    return max;
}

static void render_grid(const nonogram_t *grid, cell_state_t **matrix)
{
    int header_rows = max_col_constraint_count(grid);
    int label_width = max_row_constraint_count(grid) * 3;
    if (label_width < 3) {
        label_width = 3;
    }

    for (int h = 0; h < header_rows; ++h) {
        printf("%*s ", label_width, "");
        printf("  ");
        for (int j = 0; j < grid->cols; ++j) {
            const constraint_t *c     = &grid->col_constraints[j];
            int                 index = c->count - (header_rows - h);
            if (index >= 0 && index < c->count) {
                printf("%2d", c->values[index]);
            } else {
                printf("  ");
            }
        }
        putchar('\n');
    }

    printf("%*s +", label_width, "");
    for (int j = 0; j < grid->cols; ++j) {
        fputs("--", stdout);
    }
    fputs("-+\n", stdout);

    for (int i = 0; i < grid->rows; ++i) {
        const constraint_t *c = &grid->row_constraints[i];
        char label[NONO_MAX_LINE];
        label[0] = '\0';
        size_t off = 0;
        if (c->count == 0) {
            off += (size_t)snprintf(label + off, sizeof(label) - off, "0");
        } else {
            for (int k = 0; k < c->count; ++k) {
                off += (size_t)snprintf(label + off, sizeof(label) - off,
                                        "%s%d", (k == 0 ? "" : ";"), c->values[k]);
            }
        }
        printf("%*s |", label_width, label);
        for (int j = 0; j < grid->cols; ++j) {
            char ch;
            switch (matrix[i][j]) {
                case CELL_FILLED: ch = CHAR_FILLED; break;
                case CELL_CROSS:  ch = CHAR_CROSS;  break;
                default:          ch = CHAR_EMPTY;  break;
            }
            printf(" %c", ch);
        }
        fputs(" |\n", stdout);
    }

    printf("%*s +", label_width, "");
    for (int j = 0; j < grid->cols; ++j) {
        fputs("--", stdout);
    }
    fputs("-+\n", stdout);

    putchar('\n');
    printf("Column indices: ");
    for (int j = 0; j < grid->cols; ++j) {
        printf("%-2d", (j + 1) % 100);
        if ((j + 1) % 10 == 0) {
            putchar(' ');
        }
    }
    putchar('\n');
}

void display_banner(void)
{
    puts("");
    puts("==============================================");
    puts("        N O N O G R A M    v" NONO_VERSION);
    puts("==============================================");
    puts("");
}

void display_grid(const nonogram_t *grid)
{
    if (grid == NULL) {
        return;
    }
    render_grid(grid, grid->player);
}

void display_solution(const nonogram_t *grid)
{
    if (grid == NULL) {
        return;
    }
    puts("--- solution ---");
    render_grid(grid, grid->solution);
}

void display_legend(void)
{
    puts("Legend:");
    printf("  '%c' = empty cell    '%c' = filled cell    '%c' = marked empty\n",
           CHAR_EMPTY, CHAR_FILLED, CHAR_CROSS);
}

void display_menu(void)
{
    puts("");
    puts("Actions:");
    puts("  f <row> <col>   fill a cell");
    puts("  x <row> <col>   mark a cell as empty (cross)");
    puts("  e <row> <col>   erase a cell");
    puts("  d               display the grid");
    puts("  c               check progress against the solution");
    puts("  r               reset the grid");
    puts("  s               save progress to a file");
    puts("  l               load progress from a file");
    puts("  a               solve automatically (bonus)");
    puts("  h               help");
    puts("  q               quit");
}

void display_status(const nonogram_t *grid)
{
    if (grid == NULL) {
        return;
    }
    int filled = grid_count_filled(grid);
    int total  = 0;
    for (int i = 0; i < grid->rows; ++i) {
        total += constraint_total(&grid->row_constraints[i]);
    }
    printf("Filled cells: %d / %d (target)\n", filled, total);
    if (grid_is_complete(grid)) {
        puts("Status: SOLVED!");
    } else {
        puts("Status: in progress");
    }
}

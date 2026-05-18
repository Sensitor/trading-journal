#include "file_io.h"
#include "grid.h"
#include "nonogram.h"
#include "solver.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int g_failed = 0;
static int g_total  = 0;

#define CHECK(cond)                                                            \
    do {                                                                       \
        ++g_total;                                                             \
        if (!(cond)) {                                                         \
            ++g_failed;                                                        \
            fprintf(stderr, "FAIL: %s:%d  %s\n", __FILE__, __LINE__, #cond);   \
        }                                                                      \
    } while (0)

static void test_grid_lifecycle(void)
{
    nonogram_t g;
    memset(&g, 0, sizeof(g));
    CHECK(grid_create(&g, 4, 5) == NONO_OK);
    CHECK(g.rows == 4);
    CHECK(g.cols == 5);
    CHECK(grid_set_cell(&g, 0, 0, CELL_FILLED) == NONO_OK);
    CHECK(grid_get_cell(&g, 0, 0) == CELL_FILLED);
    CHECK(grid_set_cell(&g, 5, 0, CELL_FILLED) == NONO_ERR_ARGUMENT);
    grid_destroy(&g);
}

static void test_constraint_helpers(void)
{
    constraint_t c;
    memset(&c, 0, sizeof(c));
    int values[] = {3, 1, 2};
    CHECK(constraint_set(&c, values, 3) == NONO_OK);
    CHECK(constraint_total(&c) == 6);
    CHECK(constraint_min_length(&c) == 8);

    cell_state_t line[9] = {
        CELL_FILLED, CELL_FILLED, CELL_FILLED, CELL_EMPTY,
        CELL_FILLED, CELL_EMPTY,  CELL_FILLED, CELL_FILLED,
        CELL_EMPTY
    };
    CHECK(constraint_validate_line(&c, line, 9));
    constraint_free(&c);
}

static void test_load_example(void)
{
    nonogram_t g;
    memset(&g, 0, sizeof(g));
    nono_status_t st = file_load_nono("examples/jad.nono", &g);
    CHECK(st == NONO_OK);
    if (st != NONO_OK) {
        return;
    }
    CHECK(g.rows == 4);
    CHECK(g.cols == 11);
    CHECK(g.solution[0][2] == CELL_FILLED);
    CHECK(g.solution[0][0] == CELL_EMPTY);
    CHECK(g.row_constraints[0].count == 3);
    CHECK(g.col_constraints[2].values[0] == 4);
    grid_destroy(&g);
}

static void test_save_then_load(void)
{
    nonogram_t g;
    memset(&g, 0, sizeof(g));
    CHECK(file_load_nono("examples/jad.nono", &g) == NONO_OK);

    grid_set_cell(&g, 0, 0, CELL_CROSS);
    grid_set_cell(&g, 0, 2, CELL_FILLED);

    const char *path = "saves/test_save.nono";
    CHECK(file_save_progress(path, &g) == NONO_OK);

    nonogram_t loaded;
    memset(&loaded, 0, sizeof(loaded));
    CHECK(file_load_progress(path, &loaded) == NONO_OK);
    CHECK(loaded.rows == g.rows);
    CHECK(loaded.cols == g.cols);
    CHECK(loaded.player[0][0] == CELL_CROSS);
    CHECK(loaded.player[0][2] == CELL_FILLED);
    CHECK(loaded.solution[0][2] == CELL_FILLED);

    grid_destroy(&g);
    grid_destroy(&loaded);
}

static void test_solver(void)
{
    nonogram_t g;
    memset(&g, 0, sizeof(g));
    CHECK(file_load_nono("examples/jad.nono", &g) == NONO_OK);
    grid_reset_player(&g);
    CHECK(solver_solve(&g) == NONO_OK);
    CHECK(grid_is_complete(&g));
    grid_destroy(&g);

    memset(&g, 0, sizeof(g));
    CHECK(file_load_nono("examples/letter_t.nono", &g) == NONO_OK);
    grid_reset_player(&g);
    CHECK(solver_solve(&g) == NONO_OK);
    CHECK(grid_is_complete(&g));
    grid_destroy(&g);

    memset(&g, 0, sizeof(g));
    CHECK(file_load_nono("examples/plus.nono", &g) == NONO_OK);
    grid_reset_player(&g);
    CHECK(solver_solve(&g) == NONO_OK);
    CHECK(grid_is_complete(&g));
    grid_destroy(&g);
}

int main(void)
{
    test_grid_lifecycle();
    test_constraint_helpers();
    test_load_example();
    test_save_then_load();
    test_solver();

    printf("\n%d/%d tests passed\n", g_total - g_failed, g_total);
    return g_failed == 0 ? 0 : 1;
}

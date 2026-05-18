#include "display.h"
#include "file_io.h"
#include "grid.h"
#include "input.h"
#include "nonogram.h"
#include "solver.h"
#include "utils.h"

#include <stdio.h>
#include <string.h>

static void print_usage(const char *prog)
{
    printf("Usage: %s <puzzle.nono>\n", prog);
    printf("       %s --solve <puzzle.nono>\n", prog);
    printf("       %s --version\n", prog);
}

static int apply_cell_action(nonogram_t *grid, action_t action)
{
    int row = 0;
    int col = 0;
    if (!input_read_coordinates(grid, &row, &col)) {
        return 0;
    }
    cell_state_t state = CELL_EMPTY;
    switch (action) {
        case ACTION_FILL:  state = CELL_FILLED; break;
        case ACTION_CROSS: state = CELL_CROSS;  break;
        case ACTION_ERASE: state = CELL_EMPTY;  break;
        default: return 0;
    }
    nono_status_t st = grid_set_cell(grid, row, col, state);
    if (st != NONO_OK) {
        utils_log_error("%s", nono_status_message(st));
        return 0;
    }
    return 1;
}

static void action_save(nonogram_t *grid)
{
    char path[NONO_PATH_MAX];
    if (!input_read_path("Save to file: ", path, sizeof(path))) {
        utils_log_info("save cancelled");
        return;
    }
    nono_status_t st = file_save_progress(path, grid);
    if (st != NONO_OK) {
        utils_log_error("could not save: %s", nono_status_message(st));
    } else {
        utils_log_info("progress saved to %s", path);
    }
}

static void action_load_progress(nonogram_t *grid)
{
    char path[NONO_PATH_MAX];
    if (!input_read_path("Load progress from file: ", path, sizeof(path))) {
        utils_log_info("load cancelled");
        return;
    }
    nonogram_t loaded;
    memset(&loaded, 0, sizeof(loaded));
    nono_status_t st = file_load_progress(path, &loaded);
    if (st != NONO_OK) {
        utils_log_error("could not load: %s", nono_status_message(st));
        return;
    }
    grid_destroy(grid);
    *grid = loaded;
    utils_log_info("progress loaded from %s", path);
}

static void action_reset(nonogram_t *grid)
{
    if (!input_confirm("Reset all progress?")) {
        return;
    }
    grid_reset_player(grid);
    utils_log_info("grid reset");
}

static void action_check(const nonogram_t *grid)
{
    if (grid_is_complete(grid)) {
        puts("Congratulations, the grid matches the solution!");
    } else {
        puts("Not yet solved. Keep going.");
    }
}

static void action_solve(nonogram_t *grid)
{
    if (!input_confirm("Run the automatic solver?")) {
        return;
    }
    grid_reset_player(grid);
    nono_status_t st = solver_solve(grid);
    if (st != NONO_OK) {
        utils_log_error("solver failed: %s", nono_status_message(st));
        return;
    }
    utils_log_info("solver finished");
    display_grid(grid);
}

static int game_loop(nonogram_t *grid)
{
    display_grid(grid);
    display_legend();
    display_menu();

    for (;;) {
        action_t action = input_read_action();
        switch (action) {
            case ACTION_QUIT:
                if (input_confirm("Quit without saving?")) {
                    return 0;
                }
                break;
            case ACTION_NONE:
                break;
            case ACTION_HELP:
                display_menu();
                display_legend();
                break;
            case ACTION_DISPLAY:
                display_grid(grid);
                display_status(grid);
                break;
            case ACTION_FILL:
            case ACTION_CROSS:
            case ACTION_ERASE:
                if (apply_cell_action(grid, action)) {
                    display_grid(grid);
                    if (action == ACTION_FILL && grid_is_complete(grid)) {
                        puts("You solved the nonogram. Great job!");
                    }
                }
                break;
            case ACTION_SAVE:
                action_save(grid);
                break;
            case ACTION_LOAD_PROGRESS:
                action_load_progress(grid);
                display_grid(grid);
                break;
            case ACTION_RESET:
                action_reset(grid);
                display_grid(grid);
                break;
            case ACTION_SOLVE:
                action_solve(grid);
                break;
            case ACTION_CHECK:
                action_check(grid);
                break;
        }
    }
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "--version") == 0) {
        printf("nonogram %s\n", NONO_VERSION);
        return 0;
    }

    int   solve_only = 0;
    const char *path = NULL;

    if (strcmp(argv[1], "--solve") == 0) {
        if (argc < 3) {
            print_usage(argv[0]);
            return 1;
        }
        solve_only = 1;
        path = argv[2];
    } else {
        path = argv[1];
    }

    nonogram_t grid;
    memset(&grid, 0, sizeof(grid));
    nono_status_t st = file_load_nono(path, &grid);
    if (st != NONO_OK) {
        utils_log_error("could not load '%s': %s", path, nono_status_message(st));
        return 2;
    }

    display_banner();
    utils_log_info("loaded puzzle %s (%dx%d)", path, grid.rows, grid.cols);

    int exit_code = 0;
    if (solve_only) {
        st = solver_solve(&grid);
        if (st != NONO_OK) {
            utils_log_error("solver failed: %s", nono_status_message(st));
            exit_code = 3;
        } else {
            display_grid(&grid);
            display_status(&grid);
        }
    } else {
        game_loop(&grid);
    }

    grid_destroy(&grid);
    return exit_code;
}

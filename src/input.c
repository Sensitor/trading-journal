#include "input.h"

#include "utils.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static int s_pending_row = -1;
static int s_pending_col = -1;

static int read_line(char *buffer, size_t size)
{
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }
    utils_rtrim(buffer);
    return 1;
}

static action_t map_action(char c)
{
    switch (c) {
        case 'f': case 'F': return ACTION_FILL;
        case 'x': case 'X': return ACTION_CROSS;
        case 'e': case 'E': return ACTION_ERASE;
        case 'd': case 'D': return ACTION_DISPLAY;
        case 's': case 'S': return ACTION_SAVE;
        case 'l': case 'L': return ACTION_LOAD_PROGRESS;
        case 'r': case 'R': return ACTION_RESET;
        case 'a': case 'A': return ACTION_SOLVE;
        case 'c': case 'C': return ACTION_CHECK;
        case 'h': case 'H': case '?': return ACTION_HELP;
        case 'q': case 'Q': return ACTION_QUIT;
        default: return ACTION_NONE;
    }
}

action_t input_read_action(void)
{
    char buffer[NONO_MAX_LINE];

    printf("> ");
    fflush(stdout);
    if (!read_line(buffer, sizeof(buffer))) {
        return ACTION_QUIT;
    }

    char *p = buffer;
    while (*p != '\0' && isspace((unsigned char)*p)) {
        ++p;
    }
    if (*p == '\0') {
        return ACTION_NONE;
    }

    action_t action = map_action(*p);
    ++p;
    while (*p != '\0' && isspace((unsigned char)*p)) {
        ++p;
    }

    s_pending_row = -1;
    s_pending_col = -1;

    if (action == ACTION_FILL || action == ACTION_CROSS || action == ACTION_ERASE) {
        if (*p != '\0') {
            int r = 0;
            int c = 0;
            if (sscanf(p, "%d %d", &r, &c) == 2) {
                s_pending_row = r - 1;
                s_pending_col = c - 1;
            }
        }
    }
    return action;
}

int input_read_coordinates(const nonogram_t *grid, int *row, int *col)
{
    if (grid == NULL || row == NULL || col == NULL) {
        return 0;
    }

    int r = s_pending_row;
    int c = s_pending_col;

    if (r < 0 || c < 0) {
        char buffer[NONO_MAX_LINE];
        printf("Coordinates (row col, 1-based): ");
        fflush(stdout);
        if (!read_line(buffer, sizeof(buffer))) {
            return 0;
        }
        if (sscanf(buffer, "%d %d", &r, &c) != 2) {
            utils_log_error("invalid coordinates");
            return 0;
        }
        r -= 1;
        c -= 1;
    }

    if (r < 0 || r >= grid->rows || c < 0 || c >= grid->cols) {
        utils_log_error("coordinates out of bounds (rows 1..%d, cols 1..%d)",
                        grid->rows, grid->cols);
        return 0;
    }
    *row = r;
    *col = c;
    return 1;
}

int input_read_path(const char *prompt, char *buffer, size_t size)
{
    if (buffer == NULL || size == 0) {
        return 0;
    }
    printf("%s", prompt);
    fflush(stdout);
    if (!read_line(buffer, size)) {
        return 0;
    }
    return buffer[0] != '\0';
}

int input_confirm(const char *prompt)
{
    char buffer[NONO_MAX_LINE];
    printf("%s [y/N]: ", prompt);
    fflush(stdout);
    if (!read_line(buffer, sizeof(buffer))) {
        return 0;
    }
    return buffer[0] == 'y' || buffer[0] == 'Y';
}

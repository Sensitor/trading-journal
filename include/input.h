#ifndef INPUT_H
#define INPUT_H

#include "nonogram.h"

typedef enum {
    ACTION_NONE = 0,
    ACTION_FILL,
    ACTION_CROSS,
    ACTION_ERASE,
    ACTION_DISPLAY,
    ACTION_SAVE,
    ACTION_LOAD_PROGRESS,
    ACTION_RESET,
    ACTION_SOLVE,
    ACTION_CHECK,
    ACTION_HELP,
    ACTION_QUIT
} action_t;

action_t input_read_action(void);
int      input_read_coordinates(const nonogram_t *grid, int *row, int *col);
int      input_read_path(const char *prompt, char *buffer, size_t size);
int      input_confirm(const char *prompt);

#endif

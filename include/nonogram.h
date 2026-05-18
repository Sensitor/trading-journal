#ifndef NONOGRAM_H
#define NONOGRAM_H

#include <stddef.h>

#define NONO_VERSION       "1.0.0"
#define NONO_MAX_DIMENSION 64
#define NONO_MAX_LINE      1024
#define NONO_PATH_MAX      512

typedef enum {
    CELL_EMPTY  = 0,
    CELL_FILLED = 1,
    CELL_CROSS  = 2
} cell_state_t;

typedef enum {
    NONO_OK = 0,
    NONO_ERR_IO,
    NONO_ERR_FORMAT,
    NONO_ERR_MEMORY,
    NONO_ERR_DIMENSION,
    NONO_ERR_ARGUMENT
} nono_status_t;

typedef struct {
    int *values;
    int  count;
} constraint_t;

typedef struct {
    int            rows;
    int            cols;
    cell_state_t **player;
    cell_state_t **solution;
    constraint_t  *row_constraints;
    constraint_t  *col_constraints;
    char           source_path[NONO_PATH_MAX];
} nonogram_t;

const char *nono_status_message(nono_status_t status);

#endif

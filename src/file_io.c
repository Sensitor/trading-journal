#include "file_io.h"

#include "grid.h"
#include "utils.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

typedef enum {
    SECTION_NONE = 0,
    SECTION_ROWS,
    SECTION_COLS,
    SECTION_GRID,
    SECTION_SOLUTION,
    SECTION_PROGRESS
} section_t;

static int read_meaningful_line(FILE *fp, char *buffer, size_t size)
{
    while (fgets(buffer, (int)size, fp) != NULL) {
        utils_rtrim(buffer);
        char *p = buffer;
        while (*p != '\0' && isspace((unsigned char)*p)) {
            ++p;
        }
        if (*p == '\0' || *p == '#') {
            continue;
        }
        if (p != buffer) {
            memmove(buffer, p, strlen(p) + 1);
        }
        return 1;
    }
    return 0;
}

static nono_status_t parse_constraint_line(const char *line, constraint_t *out)
{
    int values[NONO_MAX_DIMENSION];
    int count = 0;
    const char *p = line;

    while (*p != '\0') {
        while (*p != '\0' && isspace((unsigned char)*p)) {
            ++p;
        }
        if (*p == '\0') {
            break;
        }

        char *end = NULL;
        long  v   = strtol(p, &end, 10);
        if (end == p) {
            return NONO_ERR_FORMAT;
        }
        if (v < 0 || v > NONO_MAX_DIMENSION) {
            return NONO_ERR_FORMAT;
        }
        if (count >= NONO_MAX_DIMENSION) {
            return NONO_ERR_FORMAT;
        }
        if (!(count == 0 && v == 0)) {
            values[count++] = (int)v;
        } else {
            count = 0;
        }
        p = end;
        while (*p != '\0' && (isspace((unsigned char)*p) || *p == ';')) {
            ++p;
        }
    }
    return constraint_set(out, values, count);
}

static nono_status_t parse_grid_row(const char *line,
                                    cell_state_t *row,
                                    int cols,
                                    int allow_cross)
{
    int written = 0;
    for (const char *p = line; *p != '\0'; ++p) {
        if (isspace((unsigned char)*p)) {
            continue;
        }
        if (written >= cols) {
            return NONO_ERR_FORMAT;
        }
        switch (*p) {
            case '0':
            case '.':
                row[written++] = CELL_EMPTY;
                break;
            case '1':
            case '#':
                row[written++] = CELL_FILLED;
                break;
            case '2':
            case 'x':
            case 'X':
                if (!allow_cross) {
                    return NONO_ERR_FORMAT;
                }
                row[written++] = CELL_CROSS;
                break;
            default:
                return NONO_ERR_FORMAT;
        }
    }
    if (written != cols) {
        return NONO_ERR_FORMAT;
    }
    return NONO_OK;
}

static nono_status_t load_common(const char *path,
                                 nonogram_t *grid,
                                 int        *out_has_progress)
{
    if (path == NULL || grid == NULL) {
        return NONO_ERR_ARGUMENT;
    }

    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        return NONO_ERR_IO;
    }

    char  line[NONO_MAX_LINE];
    int   rows = 0;
    int   cols = 0;
    int   has_progress = 0;

    if (!read_meaningful_line(fp, line, sizeof(line))) {
        fclose(fp);
        return NONO_ERR_FORMAT;
    }
    if (sscanf(line, "%d %d", &rows, &cols) != 2) {
        fclose(fp);
        return NONO_ERR_FORMAT;
    }

    nono_status_t status = grid_create(grid, rows, cols);
    if (status != NONO_OK) {
        fclose(fp);
        return status;
    }

    section_t section          = SECTION_NONE;
    int       row_index        = 0;
    int       col_index        = 0;
    int       grid_index       = 0;
    int       progress_index   = 0;
    int       solution_present = 0;

    while (read_meaningful_line(fp, line, sizeof(line))) {
        if (strcasecmp(line, "ROWS") == 0) {
            section = SECTION_ROWS;
            row_index = 0;
            continue;
        }
        if (strcasecmp(line, "COLS") == 0) {
            section = SECTION_COLS;
            col_index = 0;
            continue;
        }
        if (strcasecmp(line, "GRID") == 0 || strcasecmp(line, "SOLUTION") == 0) {
            section = SECTION_SOLUTION;
            grid_index = 0;
            solution_present = 1;
            continue;
        }
        if (strcasecmp(line, "PROGRESS") == 0) {
            section = SECTION_PROGRESS;
            progress_index = 0;
            has_progress = 1;
            continue;
        }

        switch (section) {
            case SECTION_ROWS:
                if (row_index >= rows) {
                    status = NONO_ERR_FORMAT;
                    goto done;
                }
                status = parse_constraint_line(line,
                                               &grid->row_constraints[row_index++]);
                if (status != NONO_OK) {
                    goto done;
                }
                break;
            case SECTION_COLS:
                if (col_index >= cols) {
                    status = NONO_ERR_FORMAT;
                    goto done;
                }
                status = parse_constraint_line(line,
                                               &grid->col_constraints[col_index++]);
                if (status != NONO_OK) {
                    goto done;
                }
                break;
            case SECTION_SOLUTION:
                if (grid_index >= rows) {
                    status = NONO_ERR_FORMAT;
                    goto done;
                }
                status = parse_grid_row(line,
                                        grid->solution[grid_index++],
                                        cols, 0);
                if (status != NONO_OK) {
                    goto done;
                }
                break;
            case SECTION_PROGRESS:
                if (progress_index >= rows) {
                    status = NONO_ERR_FORMAT;
                    goto done;
                }
                status = parse_grid_row(line,
                                        grid->player[progress_index++],
                                        cols, 1);
                if (status != NONO_OK) {
                    goto done;
                }
                break;
            case SECTION_NONE:
            default:
                status = NONO_ERR_FORMAT;
                goto done;
        }
    }

    if (row_index != rows || col_index != cols || !solution_present || grid_index != rows) {
        status = NONO_ERR_FORMAT;
        goto done;
    }
    if (has_progress && progress_index != rows) {
        status = NONO_ERR_FORMAT;
        goto done;
    }

done:
    fclose(fp);
    if (status != NONO_OK) {
        grid_destroy(grid);
        return status;
    }

    strncpy(grid->source_path, path, sizeof(grid->source_path) - 1);
    grid->source_path[sizeof(grid->source_path) - 1] = '\0';

    if (out_has_progress != NULL) {
        *out_has_progress = has_progress;
    }
    return NONO_OK;
}

nono_status_t file_load_nono(const char *path, nonogram_t *grid)
{
    int progress = 0;
    nono_status_t st = load_common(path, grid, &progress);
    if (st == NONO_OK && !progress) {
        grid_reset_player(grid);
    }
    return st;
}

nono_status_t file_load_progress(const char *path, nonogram_t *grid)
{
    int progress = 0;
    nono_status_t st = load_common(path, grid, &progress);
    if (st == NONO_OK && !progress) {
        grid_reset_player(grid);
    }
    return st;
}

static void write_constraint(FILE *fp, const constraint_t *c)
{
    if (c->count == 0) {
        fputs("0\n", fp);
        return;
    }
    for (int i = 0; i < c->count; ++i) {
        if (i > 0) {
            fputc(';', fp);
        }
        fprintf(fp, "%d", c->values[i]);
    }
    fputc('\n', fp);
}

static void write_grid(FILE *fp,
                       cell_state_t **matrix,
                       int rows, int cols,
                       int progress_mode)
{
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            char c;
            switch (matrix[i][j]) {
                case CELL_FILLED: c = '1'; break;
                case CELL_CROSS:  c = progress_mode ? '2' : '0'; break;
                default:          c = '0'; break;
            }
            fputc(c, fp);
        }
        fputc('\n', fp);
    }
}

nono_status_t file_save_progress(const char *path, const nonogram_t *grid)
{
    if (path == NULL || grid == NULL) {
        return NONO_ERR_ARGUMENT;
    }
    FILE *fp = fopen(path, "w");
    if (fp == NULL) {
        return NONO_ERR_IO;
    }

    fprintf(fp, "# Nonogram save file (v%s)\n", NONO_VERSION);
    if (grid->source_path[0] != '\0') {
        fprintf(fp, "# source: %s\n", grid->source_path);
    }
    fprintf(fp, "%d %d\n", grid->rows, grid->cols);

    fputs("ROWS\n", fp);
    for (int i = 0; i < grid->rows; ++i) {
        write_constraint(fp, &grid->row_constraints[i]);
    }
    fputs("COLS\n", fp);
    for (int j = 0; j < grid->cols; ++j) {
        write_constraint(fp, &grid->col_constraints[j]);
    }
    fputs("SOLUTION\n", fp);
    write_grid(fp, grid->solution, grid->rows, grid->cols, 0);
    fputs("PROGRESS\n", fp);
    write_grid(fp, grid->player,   grid->rows, grid->cols, 1);

    fclose(fp);
    return NONO_OK;
}

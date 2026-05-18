#ifndef FILE_IO_H
#define FILE_IO_H

#include "nonogram.h"

nono_status_t file_load_nono(const char *path, nonogram_t *grid);
nono_status_t file_save_progress(const char *path, const nonogram_t *grid);
nono_status_t file_load_progress(const char *path, nonogram_t *grid);

#endif

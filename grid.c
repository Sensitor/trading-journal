#include "grid_internal.h"

#include "dimension_internal.h"

#include <stdlib.h>

Grid* createGrid(Dimension* dimension)
{
    if (dimension == NULL) {
        return NULL;
    }
    Grid* grid = (Grid*)malloc(sizeof(Grid));
    if (grid == NULL) {
        return NULL;
    }
    grid->width = dimension->width;
    grid->height = dimension->height;
    grid->pixels = NULL;

    if (grid->height == 0 || grid->width == 0) {
        return grid;
    }

    grid->pixels =
        (Pixel**)malloc((size_t)grid->height * sizeof(Pixel*));
    if (grid->pixels == NULL) {
        free(grid);
        return NULL;
    }

    for (unsigned char row = 0; row < grid->height; ++row) {
        grid->pixels[row] =
            (Pixel*)malloc((size_t)grid->width * sizeof(Pixel));
        if (grid->pixels[row] == NULL) {
            for (unsigned char freed = 0; freed < row; ++freed) {
                free(grid->pixels[freed]);
            }
            free(grid->pixels);
            free(grid);
            return NULL;
        }
        for (unsigned char column = 0; column < grid->width; ++column) {
            grid->pixels[row][column] = WHITE;
        }
    }
    return grid;
}

void deleteGrid(Grid* grid)
{
    if (grid == NULL) {
        return;
    }
    if (grid->pixels != NULL) {
        for (unsigned char row = 0; row < grid->height; ++row) {
            free(grid->pixels[row]);
        }
        free(grid->pixels);
    }
    free(grid);
}

void gridToggleXY(Grid* grid, unsigned char x, unsigned char y)
{
    if (grid == NULL || grid->pixels == NULL) {
        return;
    }
    if (x >= grid->width || y >= grid->height) {
        return;
    }
    grid->pixels[y][x] = (grid->pixels[y][x] == BLACK) ? WHITE : BLACK;
}

Pixel gridGetXY(Grid* grid, unsigned char x, unsigned char y)
{
    if (grid == NULL || grid->pixels == NULL) {
        return WHITE;
    }
    if (x >= grid->width || y >= grid->height) {
        return WHITE;
    }
    return grid->pixels[y][x];
}

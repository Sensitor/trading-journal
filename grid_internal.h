#ifndef GRID_INTERNAL_H
#define GRID_INTERNAL_H

#include "dimension.h"
#include "grid.h"
#include "pixel.h"

/*
 * Internal layout of the Grid. The width and height fields are kept
 * here so the grid can be freed and accessed without dragging the
 * Dimension object around at every call.
 */
struct Grid {
    unsigned char width;
    unsigned char height;
    Pixel** pixels;
};

Grid* createGrid(Dimension* dimension);
void deleteGrid(Grid* grid);
void gridToggleXY(Grid* grid, unsigned char x, unsigned char y);
Pixel gridGetXY(Grid* grid, unsigned char x, unsigned char y);

#endif

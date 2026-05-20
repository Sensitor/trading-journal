#include "nonogram.h"

#include "constraints_internal.h"
#include "dimension_internal.h"
#include "grid_internal.h"

#include <stdlib.h>

struct Nonogram {
    Dimension* dimension;
    Constraints* rows;     /* array of `height` Constraints */
    Constraints* columns;  /* array of `width`  Constraints */
    Grid* grid;
};

static Constraints* allocateConstraintsArray(unsigned char count)
{
    if (count == 0) {
        return NULL;
    }
    Constraints* array =
        (Constraints*)malloc((size_t)count * sizeof(Constraints));
    if (array == NULL) {
        return NULL;
    }
    for (unsigned char i = 0; i < count; ++i) {
        initConstraints(&array[i]);
    }
    return array;
}

static void releaseConstraintsArray(Constraints* array, unsigned char count)
{
    if (array == NULL) {
        return;
    }
    for (unsigned char i = 0; i < count; ++i) {
        clearConstraints(&array[i]);
    }
    free(array);
}

Nonogram* createNonogram(unsigned char width, unsigned char height)
{
    Nonogram* nonogram = (Nonogram*)malloc(sizeof(Nonogram));
    if (nonogram == NULL) {
        return NULL;
    }
    nonogram->dimension = NULL;
    nonogram->rows = NULL;
    nonogram->columns = NULL;
    nonogram->grid = NULL;

    nonogram->dimension = createDimension(width, height);
    if (nonogram->dimension == NULL) {
        deleteNonogram(nonogram);
        return NULL;
    }

    nonogram->rows = allocateConstraintsArray(height);
    if (height > 0 && nonogram->rows == NULL) {
        deleteNonogram(nonogram);
        return NULL;
    }

    nonogram->columns = allocateConstraintsArray(width);
    if (width > 0 && nonogram->columns == NULL) {
        deleteNonogram(nonogram);
        return NULL;
    }

    nonogram->grid = createGrid(nonogram->dimension);
    if (nonogram->grid == NULL) {
        deleteNonogram(nonogram);
        return NULL;
    }

    return nonogram;
}

void deleteNonogram(Nonogram* nonogram)
{
    if (nonogram == NULL) {
        return;
    }
    if (nonogram->grid != NULL) {
        deleteGrid(nonogram->grid);
    }
    if (nonogram->dimension != NULL) {
        const unsigned char width = nonogram->dimension->width;
        const unsigned char height = nonogram->dimension->height;
        releaseConstraintsArray(nonogram->rows, height);
        releaseConstraintsArray(nonogram->columns, width);
        deleteDimension(nonogram->dimension);
    } else {
        free(nonogram->rows);
        free(nonogram->columns);
    }
    free(nonogram);
}

void nonogramAddRowConstraint(Nonogram* nonogram,
                              unsigned char index,
                              unsigned char adjacentBlack)
{
    if (nonogram == NULL || nonogram->dimension == NULL) {
        return;
    }
    if (index >= nonogram->dimension->height) {
        return;
    }
    constraintsAddConstraint(&nonogram->rows[index], adjacentBlack);
}

void nonogramAddColumnConstraint(Nonogram* nonogram,
                                 unsigned char index,
                                 unsigned char adjacentBlack)
{
    if (nonogram == NULL || nonogram->dimension == NULL) {
        return;
    }
    if (index >= nonogram->dimension->width) {
        return;
    }
    constraintsAddConstraint(&nonogram->columns[index], adjacentBlack);
}

unsigned char nonogramGetWidth(Nonogram* nonogram)
{
    if (nonogram == NULL) {
        return 0;
    }
    return dimensionGetWidth(nonogram->dimension);
}

unsigned char nonogramGetHeight(Nonogram* nonogram)
{
    if (nonogram == NULL) {
        return 0;
    }
    return dimensionGetHeight(nonogram->dimension);
}

void nonogramToggleXY(Nonogram* nonogram,
                      unsigned char x,
                      unsigned char y)
{
    if (nonogram == NULL) {
        return;
    }
    gridToggleXY(nonogram->grid, x, y);
}

Pixel nonogramGetXY(Nonogram* nonogram,
                    unsigned char x,
                    unsigned char y)
{
    if (nonogram == NULL) {
        return WHITE;
    }
    return gridGetXY(nonogram->grid, x, y);
}

unsigned char nonogramRowsConstraintsGetSize(Nonogram* nonogram,
                                             unsigned char rowIndex)
{
    if (nonogram == NULL || nonogram->dimension == NULL) {
        return 0;
    }
    if (rowIndex >= nonogram->dimension->height) {
        return 0;
    }
    return constraintsGetSize(&nonogram->rows[rowIndex]);
}

unsigned char nonogramColumnsConstraintsGetSize(Nonogram* nonogram,
                                                unsigned char columnIndex)
{
    if (nonogram == NULL || nonogram->dimension == NULL) {
        return 0;
    }
    if (columnIndex >= nonogram->dimension->width) {
        return 0;
    }
    return constraintsGetSize(&nonogram->columns[columnIndex]);
}

unsigned char* nonogramRowsConstraintsToArray(Nonogram* nonogram,
                                              unsigned char rowIndex)
{
    if (nonogram == NULL || nonogram->dimension == NULL) {
        return NULL;
    }
    if (rowIndex >= nonogram->dimension->height) {
        return NULL;
    }
    return constraintsToArray(&nonogram->rows[rowIndex]);
}

unsigned char* nonogramColumnsConstraintsToArray(Nonogram* nonogram,
                                                 unsigned char columnIndex)
{
    if (nonogram == NULL || nonogram->dimension == NULL) {
        return NULL;
    }
    if (columnIndex >= nonogram->dimension->width) {
        return NULL;
    }
    return constraintsToArray(&nonogram->columns[columnIndex]);
}

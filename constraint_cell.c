#include "constraint_cell_internal.h"

#include <stdlib.h>

ConstraintCell* createConstraintCell(unsigned char adjacentBlack)
{
    ConstraintCell* cell = (ConstraintCell*)malloc(sizeof(ConstraintCell));
    if (cell == NULL) {
        return NULL;
    }
    cell->constraint.adjacentBlack = adjacentBlack;
    cell->next = NULL;
    return cell;
}

void deleteConstraintCell(ConstraintCell* old)
{
    free(old);
}

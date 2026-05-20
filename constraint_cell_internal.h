#ifndef CONSTRAINT_CELL_INTERNAL_H
#define CONSTRAINT_CELL_INTERNAL_H

#include "constraint.h"
#include "constraint_cell.h"

/*
 * Internal layout of a constraint cell (a node of the constraints linked list).
 * Included only by constraints.c and by tests that need direct access.
 */
struct ConstraintCell {
    Constraint constraint;
    ConstraintCell* next;
};

ConstraintCell* createConstraintCell(unsigned char adjacentBlack);
void deleteConstraintCell(ConstraintCell* old);

#endif

#ifndef CONSTRAINTS_INTERNAL_H
#define CONSTRAINTS_INTERNAL_H

#include "constraint_cell.h"
#include "constraints.h"

/*
 * Internal layout of Constraints (head of a singly linked list of
 * ConstraintCell). Included by constraints.c and by nonogram.c, which
 * stores arrays of value-type Constraints (one per row and one per
 * column) and therefore needs to know sizeof(Constraints).
 */
struct Constraints {
    ConstraintCell* head;
};

Constraints* createConstraints(void);
void deleteConstraints(Constraints* constraints);

/* In-place initialisation: clears the linked list head to NULL.       */
/* Used when an array of Constraints is allocated as a single block.   */
void initConstraints(Constraints* constraints);

/* Frees every cell of the linked list and resets head to NULL.        */
/* Does NOT free the Constraints struct itself.                        */
void clearConstraints(Constraints* constraints);

void constraintsAddConstraint(Constraints* constraints,
                              unsigned char adjacentBlack);
unsigned char constraintsGetSize(Constraints* constraints);
unsigned char* constraintsToArray(Constraints* constraints);

#endif

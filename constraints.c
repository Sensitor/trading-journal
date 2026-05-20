#include "constraints_internal.h"

#include "constraint_cell_internal.h"

#include <stdlib.h>

Constraints* createConstraints(void)
{
    Constraints* constraints = (Constraints*)malloc(sizeof(Constraints));
    if (constraints == NULL) {
        return NULL;
    }
    initConstraints(constraints);
    return constraints;
}

void initConstraints(Constraints* constraints)
{
    if (constraints == NULL) {
        return;
    }
    constraints->head = NULL;
}

void clearConstraints(Constraints* constraints)
{
    if (constraints == NULL) {
        return;
    }
    ConstraintCell* current = constraints->head;
    while (current != NULL) {
        ConstraintCell* next = current->next;
        deleteConstraintCell(current);
        current = next;
    }
    constraints->head = NULL;
}

void deleteConstraints(Constraints* constraints)
{
    if (constraints == NULL) {
        return;
    }
    clearConstraints(constraints);
    free(constraints);
}

void constraintsAddConstraint(Constraints* constraints,
                              unsigned char adjacentBlack)
{
    if (constraints == NULL) {
        return;
    }
    ConstraintCell* cell = createConstraintCell(adjacentBlack);
    if (cell == NULL) {
        return;
    }
    if (constraints->head == NULL) {
        constraints->head = cell;
        return;
    }
    ConstraintCell* tail = constraints->head;
    while (tail->next != NULL) {
        tail = tail->next;
    }
    tail->next = cell;
}

unsigned char constraintsGetSize(Constraints* constraints)
{
    if (constraints == NULL) {
        return 0;
    }
    unsigned char count = 0;
    for (ConstraintCell* cell = constraints->head;
         cell != NULL && count < (unsigned char)0xFF;
         cell = cell->next) {
        ++count;
    }
    return count;
}

unsigned char* constraintsToArray(Constraints* constraints)
{
    const unsigned char size = constraintsGetSize(constraints);
    if (size == 0) {
        return NULL;
    }
    unsigned char* values =
        (unsigned char*)malloc((size_t)size * sizeof(unsigned char));
    if (values == NULL) {
        return NULL;
    }
    unsigned char index = 0;
    for (ConstraintCell* cell = constraints->head;
         cell != NULL && index < size;
         cell = cell->next) {
        values[index++] = cell->constraint.adjacentBlack;
    }
    return values;
}

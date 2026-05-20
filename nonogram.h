#ifndef NONOGRAM_H
#define NONOGRAM_H

#include "pixel.h"

/*
 * Public Nonogram API. The struct layout is private to nonogram.c.
 */
typedef struct Nonogram Nonogram;

Nonogram* createNonogram(unsigned char width, unsigned char height);
void deleteNonogram(Nonogram* nonogram);

void nonogramAddRowConstraint(Nonogram* nonogram,
                              unsigned char index,
                              unsigned char adjacentBlack);
void nonogramAddColumnConstraint(Nonogram* nonogram,
                                 unsigned char index,
                                 unsigned char adjacentBlack);

unsigned char nonogramGetWidth(Nonogram* nonogram);
unsigned char nonogramGetHeight(Nonogram* nonogram);

void nonogramToggleXY(Nonogram* nonogram,
                      unsigned char x,
                      unsigned char y);
Pixel nonogramGetXY(Nonogram* nonogram,
                    unsigned char x,
                    unsigned char y);

unsigned char nonogramRowsConstraintsGetSize(Nonogram* nonogram,
                                             unsigned char rowIndex);
unsigned char nonogramColumnsConstraintsGetSize(Nonogram* nonogram,
                                                unsigned char columnIndex);

unsigned char* nonogramRowsConstraintsToArray(Nonogram* nonogram,
                                              unsigned char rowIndex);
unsigned char* nonogramColumnsConstraintsToArray(Nonogram* nonogram,
                                                 unsigned char columnIndex);

#endif

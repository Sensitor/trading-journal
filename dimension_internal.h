#ifndef DIMENSION_INTERNAL_H
#define DIMENSION_INTERNAL_H

#include "dimension.h"

struct Dimension {
    unsigned char width;
    unsigned char height;
};

Dimension* createDimension(unsigned char width, unsigned char height);
void deleteDimension(Dimension* dimension);

#endif

#include "dimension_internal.h"

#include <stdlib.h>

Dimension* createDimension(unsigned char width, unsigned char height)
{
    Dimension* dimension = (Dimension*)malloc(sizeof(Dimension));
    if (dimension == NULL) {
        return NULL;
    }
    dimension->width = width;
    dimension->height = height;
    return dimension;
}

void deleteDimension(Dimension* dimension)
{
    free(dimension);
}

unsigned char dimensionGetWidth(Dimension* dimension)
{
    if (dimension == NULL) {
        return 0;
    }
    return dimension->width;
}

unsigned char dimensionGetHeight(Dimension* dimension)
{
    if (dimension == NULL) {
        return 0;
    }
    return dimension->height;
}

#ifndef DIMENSION_H
#define DIMENSION_H

/*
 * Forward declaration of Dimension.
 * The struct layout lives in dimension_internal.h.
 */
typedef struct Dimension Dimension;

unsigned char dimensionGetWidth(Dimension* dimension);
unsigned char dimensionGetHeight(Dimension* dimension);

#endif

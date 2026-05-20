#ifndef SERVICES_H
#define SERVICES_H

#include "nonogram.h"

/*
 * Services layer.
 *
 * Owns the current Nonogram instance and exposes high-level operations
 * to the presentation layer (consoleIo). Every consumer interacts with
 * the puzzle only through these functions; the structure layer
 * (nonogram, grid, ...) is never touched directly.
 */

typedef enum {
    SERVICE_OK = 0,
    SERVICE_ERROR_IO,
    SERVICE_ERROR_FORMAT,
    SERVICE_ERROR_BOUNDS,
    SERVICE_ERROR_NO_PUZZLE,
    SERVICE_ERROR_MEMORY,
    SERVICE_ERROR_INVALID,
    SERVICE_ERROR_UNSOLVABLE
} serviceStatus;

/* Load a puzzle from a .nono file (constraints only, grid starts blank). */
serviceStatus servicesOpenPuzzle(const char* path);

/* Toggle a single cell. (x, y) are 0-based. */
serviceStatus servicesToggleCell(unsigned char x, unsigned char y);

/* Save the full current state (constraints + grid) to disk. */
serviceStatus servicesSaveProgress(const char* path);

/* Restore a previously saved progress file. */
serviceStatus servicesLoadProgress(const char* path);

/* Reset every cell of the current grid back to WHITE. */
serviceStatus servicesResetGrid(void);

/* Run the automatic solver against the current constraints. */
serviceStatus servicesSolvePuzzle(void);

int servicesIsPuzzleLoaded(void);
int servicesIsPuzzleSolved(void);

/* Read-only handle on the currently loaded puzzle (do not delete). */
Nonogram* servicesGetCurrentPuzzle(void);

/* Human-readable description of a status code. Never NULL. */
const char* servicesGetStatusMessage(serviceStatus status);

/* Release every resource held by the services layer. */
void servicesShutdown(void);

#endif

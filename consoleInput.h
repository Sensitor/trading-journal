#ifndef CONSOLE_INPUT_H
#define CONSOLE_INPUT_H

#include <stddef.h>

/*
 * Input helpers for the console layer.
 *
 * Every function reads from stdin and trims surrounding whitespace.
 * They return 0 on EOF or on an invalid value (after logging an error
 * via consoleDisplay) and a non-zero value on success.
 */

int readLine(char* buffer, size_t size);

int promptCoordinates(const char* args,
                      unsigned char* outX,
                      unsigned char* outY);

int promptPath(const char* label, char* buffer, size_t size);

int promptConfirmation(const char* message);

#endif

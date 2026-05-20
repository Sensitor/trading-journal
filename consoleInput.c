#include "consoleInput.h"

#include "consoleDisplay.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define PROMPT_BUFFER_SIZE  256
#define MAX_COORDINATE      255

static void trimWhitespace(char* buffer)
{
    size_t length = strlen(buffer);
    while (length > 0 && isspace((unsigned char)buffer[length - 1])) {
        buffer[--length] = '\0';
    }
    char* start = buffer;
    while (*start != '\0' && isspace((unsigned char)*start)) {
        ++start;
    }
    if (start != buffer) {
        memmove(buffer, start, strlen(start) + 1);
    }
}

int readLine(char* buffer, size_t size)
{
    if (buffer == NULL || size == 0) {
        return 0;
    }
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }
    trimWhitespace(buffer);
    return 1;
}

int promptCoordinates(const char* args,
                      unsigned char* outX,
                      unsigned char* outY)
{
    if (outX == NULL || outY == NULL) {
        return 0;
    }

    int x = -1;
    int y = -1;

    if (args != NULL && *args != '\0') {
        if (sscanf(args, "%d %d", &x, &y) != 2) {
            displayError("Expected: t <x> <y>");
            return 0;
        }
    } else {
        char buffer[PROMPT_BUFFER_SIZE];
        printf("Coordinates (x y, 1-based): ");
        fflush(stdout);
        if (!readLine(buffer, sizeof(buffer))) {
            return 0;
        }
        if (sscanf(buffer, "%d %d", &x, &y) != 2) {
            displayError("Invalid coordinates.");
            return 0;
        }
    }

    if (x <= 0 || y <= 0 || x > MAX_COORDINATE || y > MAX_COORDINATE) {
        displayError("Coordinates out of range.");
        return 0;
    }
    *outX = (unsigned char)(x - 1);
    *outY = (unsigned char)(y - 1);
    return 1;
}

int promptPath(const char* label, char* buffer, size_t size)
{
    if (buffer == NULL || size == 0) {
        return 0;
    }
    printf("%s", (label != NULL) ? label : "Path: ");
    fflush(stdout);
    if (!readLine(buffer, size)) {
        return 0;
    }
    return buffer[0] != '\0';
}

int promptConfirmation(const char* message)
{
    char buffer[PROMPT_BUFFER_SIZE];
    printf("%s [y/N]: ", (message != NULL) ? message : "Confirm?");
    fflush(stdout);
    if (!readLine(buffer, sizeof(buffer))) {
        return 0;
    }
    return buffer[0] == 'y' || buffer[0] == 'Y';
}

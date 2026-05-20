/*
 * Console I/O module.
 *
 * This file ONLY handles user interaction (reading commands and
 * rendering output). All puzzle logic, file I/O, solving, etc. is
 * delegated to the services layer.
 *
 * Expected services API (services.h) consumed by this module:
 *
 *   typedef enum {
 *       SERVICE_OK = 0,
 *       SERVICE_ERROR_IO,
 *       SERVICE_ERROR_FORMAT,
 *       SERVICE_ERROR_BOUNDS,
 *       SERVICE_ERROR_NO_PUZZLE,
 *       SERVICE_ERROR_MEMORY,
 *       SERVICE_ERROR_INVALID
 *   } serviceStatus;
 *
 *   serviceStatus servicesOpenPuzzle(const char* path);
 *   serviceStatus servicesToggleCell(unsigned char x, unsigned char y);
 *   serviceStatus servicesSaveProgress(const char* path);
 *   serviceStatus servicesLoadProgress(const char* path);
 *   serviceStatus servicesResetGrid(void);
 *   serviceStatus servicesSolvePuzzle(void);
 *   int           servicesIsPuzzleLoaded(void);
 *   int           servicesIsPuzzleSolved(void);
 *   Nonogram*     servicesGetCurrentPuzzle(void);
 *   const char*   servicesGetStatusMessage(serviceStatus status);
 */

#include "consoleIo.h"
#include "services.h"
#include "nonogram.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMMAND_BUFFER_SIZE       256
#define PATH_BUFFER_SIZE          512
#define CELL_BLACK_CHAR           '#'
#define CELL_WHITE_CHAR           '.'
#define HORIZONTAL_BORDER_CHAR    '-'
#define VERTICAL_BORDER_CHAR      '|'
#define CORNER_BORDER_CHAR        '+'

#define COMMAND_OPEN              'o'
#define COMMAND_TOGGLE            't'
#define COMMAND_DISPLAY           'd'
#define COMMAND_SAVE              's'
#define COMMAND_LOAD              'l'
#define COMMAND_RESET             'r'
#define COMMAND_SOLVE             'a'
#define COMMAND_CHECK             'c'
#define COMMAND_HELP              'h'
#define COMMAND_QUIT              'q'

/* ----- internal prototypes ------------------------------------------------ */

static void displayBanner(void);
static void displayMenu(void);
static void displayLegend(void);
static void displayInfo(const char* message);
static void displayError(const char* message);
static void displayServiceError(serviceStatus status);
static void displayGrid(Nonogram* nonogram);

static int  readCommandLine(char* buffer, size_t size);
static void stripLeadingSpaces(char* buffer);
static void stripTrailingWhitespace(char* buffer);

static int  promptCoordinates(const char* args,
                              unsigned char* outX,
                              unsigned char* outY);
static int  promptPath(const char* label, char* buffer, size_t size);
static int  promptConfirmation(const char* message);

static void handleOpen(const char* args);
static void handleToggle(const char* args);
static void handleSave(const char* args);
static void handleLoad(const char* args);
static void handleReset(void);
static void handleSolve(void);
static void handleCheck(void);
static void handleDisplay(void);

static unsigned char computeColumnHeaderHeight(Nonogram* nonogram);
static unsigned char computeRowLabelWidth(Nonogram* nonogram);
static void renderColumnHeaders(Nonogram* nonogram,
                                unsigned char headerHeight,
                                unsigned char labelWidth);
static void renderHorizontalBorder(Nonogram* nonogram,
                                   unsigned char labelWidth);
static void renderRowLabel(Nonogram* nonogram,
                           unsigned char rowIndex,
                           unsigned char labelWidth);
static void renderColumnIndices(Nonogram* nonogram,
                                unsigned char labelWidth);

/* ----- public entry point ------------------------------------------------- */

int runConsole(void)
{
    displayBanner();
    displayLegend();
    displayMenu();

    char buffer[COMMAND_BUFFER_SIZE];
    int running = 1;

    while (running) {
        printf("> ");
        fflush(stdout);

        if (!readCommandLine(buffer, sizeof(buffer))) {
            break;
        }
        if (buffer[0] == '\0') {
            continue;
        }

        const char command = (char)tolower((unsigned char)buffer[0]);
        const char* args = buffer + 1;
        while (*args != '\0' && isspace((unsigned char)*args)) {
            ++args;
        }

        switch (command) {
            case COMMAND_OPEN:    handleOpen(args);    break;
            case COMMAND_TOGGLE:  handleToggle(args);  break;
            case COMMAND_DISPLAY: handleDisplay();     break;
            case COMMAND_SAVE:    handleSave(args);    break;
            case COMMAND_LOAD:    handleLoad(args);    break;
            case COMMAND_RESET:   handleReset();       break;
            case COMMAND_SOLVE:   handleSolve();       break;
            case COMMAND_CHECK:   handleCheck();       break;
            case COMMAND_HELP:
                displayMenu();
                displayLegend();
                break;
            case COMMAND_QUIT:
                running = 0;
                break;
            default:
                displayError("Unknown command. Type 'h' for help.");
                break;
        }
    }

    displayInfo("Goodbye.");
    return 0;
}

/* ----- command handlers --------------------------------------------------- */

static void handleOpen(const char* args)
{
    char path[PATH_BUFFER_SIZE];
    if (args == NULL || *args == '\0') {
        if (!promptPath("Path to puzzle file: ", path, sizeof(path))) {
            displayInfo("Open cancelled.");
            return;
        }
    } else {
        strncpy(path, args, sizeof(path) - 1);
        path[sizeof(path) - 1] = '\0';
        stripTrailingWhitespace(path);
    }

    const serviceStatus status = servicesOpenPuzzle(path);
    if (status != SERVICE_OK) {
        displayServiceError(status);
        return;
    }
    displayInfo("Puzzle loaded.");
    displayGrid(servicesGetCurrentPuzzle());
}

static void handleToggle(const char* args)
{
    if (!servicesIsPuzzleLoaded()) {
        displayError("No puzzle loaded. Use 'o' to open one.");
        return;
    }

    unsigned char x = 0;
    unsigned char y = 0;
    if (!promptCoordinates(args, &x, &y)) {
        return;
    }

    const serviceStatus status = servicesToggleCell(x, y);
    if (status != SERVICE_OK) {
        displayServiceError(status);
        return;
    }
    displayGrid(servicesGetCurrentPuzzle());

    if (servicesIsPuzzleSolved()) {
        displayInfo("Puzzle solved. Well done!");
    }
}

static void handleSave(const char* args)
{
    if (!servicesIsPuzzleLoaded()) {
        displayError("No puzzle loaded.");
        return;
    }

    char path[PATH_BUFFER_SIZE];
    if (args == NULL || *args == '\0') {
        if (!promptPath("Save to file: ", path, sizeof(path))) {
            displayInfo("Save cancelled.");
            return;
        }
    } else {
        strncpy(path, args, sizeof(path) - 1);
        path[sizeof(path) - 1] = '\0';
        stripTrailingWhitespace(path);
    }

    const serviceStatus status = servicesSaveProgress(path);
    if (status != SERVICE_OK) {
        displayServiceError(status);
        return;
    }
    displayInfo("Progress saved.");
}

static void handleLoad(const char* args)
{
    char path[PATH_BUFFER_SIZE];
    if (args == NULL || *args == '\0') {
        if (!promptPath("Load from file: ", path, sizeof(path))) {
            displayInfo("Load cancelled.");
            return;
        }
    } else {
        strncpy(path, args, sizeof(path) - 1);
        path[sizeof(path) - 1] = '\0';
        stripTrailingWhitespace(path);
    }

    const serviceStatus status = servicesLoadProgress(path);
    if (status != SERVICE_OK) {
        displayServiceError(status);
        return;
    }
    displayInfo("Progress loaded.");
    displayGrid(servicesGetCurrentPuzzle());
}

static void handleReset(void)
{
    if (!servicesIsPuzzleLoaded()) {
        displayError("No puzzle loaded.");
        return;
    }
    if (!promptConfirmation("Reset the grid?")) {
        return;
    }
    const serviceStatus status = servicesResetGrid();
    if (status != SERVICE_OK) {
        displayServiceError(status);
        return;
    }
    displayInfo("Grid reset.");
    displayGrid(servicesGetCurrentPuzzle());
}

static void handleSolve(void)
{
    if (!servicesIsPuzzleLoaded()) {
        displayError("No puzzle loaded.");
        return;
    }
    if (!promptConfirmation("Run the automatic solver?")) {
        return;
    }
    const serviceStatus status = servicesSolvePuzzle();
    if (status != SERVICE_OK) {
        displayServiceError(status);
        return;
    }
    displayInfo("Solver finished.");
    displayGrid(servicesGetCurrentPuzzle());
}

static void handleCheck(void)
{
    if (!servicesIsPuzzleLoaded()) {
        displayError("No puzzle loaded.");
        return;
    }
    if (servicesIsPuzzleSolved()) {
        displayInfo("Puzzle is solved.");
    } else {
        displayInfo("Puzzle is not yet solved.");
    }
}

static void handleDisplay(void)
{
    if (!servicesIsPuzzleLoaded()) {
        displayError("No puzzle loaded.");
        return;
    }
    displayGrid(servicesGetCurrentPuzzle());
}

/* ----- input helpers ------------------------------------------------------ */

static int readCommandLine(char* buffer, size_t size)
{
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }
    stripTrailingWhitespace(buffer);
    stripLeadingSpaces(buffer);
    return 1;
}

static void stripLeadingSpaces(char* buffer)
{
    char* p = buffer;
    while (*p != '\0' && isspace((unsigned char)*p)) {
        ++p;
    }
    if (p != buffer) {
        memmove(buffer, p, strlen(p) + 1);
    }
}

static void stripTrailingWhitespace(char* buffer)
{
    size_t length = strlen(buffer);
    while (length > 0 && isspace((unsigned char)buffer[length - 1])) {
        buffer[--length] = '\0';
    }
}

static int promptCoordinates(const char* args,
                             unsigned char* outX,
                             unsigned char* outY)
{
    int x = -1;
    int y = -1;

    if (args != NULL && *args != '\0') {
        if (sscanf(args, "%d %d", &x, &y) != 2) {
            displayError("Expected: t <x> <y>");
            return 0;
        }
    } else {
        char buffer[COMMAND_BUFFER_SIZE];
        printf("Coordinates (x y, 1-based): ");
        fflush(stdout);
        if (!readCommandLine(buffer, sizeof(buffer))) {
            return 0;
        }
        if (sscanf(buffer, "%d %d", &x, &y) != 2) {
            displayError("Invalid coordinates.");
            return 0;
        }
    }

    if (x <= 0 || y <= 0 || x > 0xFF || y > 0xFF) {
        displayError("Coordinates out of range.");
        return 0;
    }
    *outX = (unsigned char)(x - 1);
    *outY = (unsigned char)(y - 1);
    return 1;
}

static int promptPath(const char* label, char* buffer, size_t size)
{
    printf("%s", label);
    fflush(stdout);
    if (!readCommandLine(buffer, size)) {
        return 0;
    }
    return buffer[0] != '\0';
}

static int promptConfirmation(const char* message)
{
    char buffer[COMMAND_BUFFER_SIZE];
    printf("%s [y/N]: ", message);
    fflush(stdout);
    if (!readCommandLine(buffer, sizeof(buffer))) {
        return 0;
    }
    return buffer[0] == 'y' || buffer[0] == 'Y';
}

/* ----- display helpers ---------------------------------------------------- */

static void displayBanner(void)
{
    puts("");
    puts("==============================================");
    puts("              N O N O G R A M");
    puts("==============================================");
    puts("");
}

static void displayMenu(void)
{
    puts("");
    puts("Commands:");
    puts("  o [path]      open a puzzle file");
    puts("  t <x> <y>     toggle cell at column x, row y (1-based)");
    puts("  d             display the current grid");
    puts("  c             check whether the puzzle is solved");
    puts("  r             reset the grid");
    puts("  s [path]      save progress to a file");
    puts("  l [path]      load progress from a file");
    puts("  a             solve automatically (bonus)");
    puts("  h             help");
    puts("  q             quit");
}

static void displayLegend(void)
{
    printf("Legend: '%c' black cell, '%c' white cell\n",
           CELL_BLACK_CHAR, CELL_WHITE_CHAR);
}

static void displayInfo(const char* message)
{
    printf("[info] %s\n", message);
}

static void displayError(const char* message)
{
    fprintf(stderr, "[error] %s\n", message);
}

static void displayServiceError(serviceStatus status)
{
    const char* text = servicesGetStatusMessage(status);
    if (text == NULL) {
        text = "service error";
    }
    displayError(text);
}

/* ----- grid rendering ----------------------------------------------------- */

static unsigned char computeColumnHeaderHeight(Nonogram* nonogram)
{
    unsigned char height = 0;
    const unsigned char width = nonogramGetWidth(nonogram);
    for (unsigned char column = 0; column < width; ++column) {
        const unsigned char size =
            nonogramColumnsConstraintsGetSize(nonogram, column);
        if (size > height) {
            height = size;
        }
    }
    return height;
}

static unsigned char computeRowLabelWidth(Nonogram* nonogram)
{
    unsigned char maxCharacters = 1;
    const unsigned char height = nonogramGetHeight(nonogram);

    for (unsigned char row = 0; row < height; ++row) {
        const unsigned char size =
            nonogramRowsConstraintsGetSize(nonogram, row);
        unsigned char characters = 0;
        if (size == 0) {
            characters = 1;
        } else {
            unsigned char* values =
                nonogramRowsConstraintsToArray(nonogram, row);
            if (values != NULL) {
                for (unsigned char i = 0; i < size; ++i) {
                    char tmp[8];
                    int written = snprintf(tmp, sizeof(tmp), "%u",
                                           (unsigned int)values[i]);
                    if (written > 0) {
                        characters = (unsigned char)(characters + written);
                    }
                    if (i + 1 < size) {
                        characters = (unsigned char)(characters + 1);
                    }
                }
                free(values);
            }
        }
        if (characters > maxCharacters) {
            maxCharacters = characters;
        }
    }
    return maxCharacters;
}

static void renderColumnHeaders(Nonogram* nonogram,
                                unsigned char headerHeight,
                                unsigned char labelWidth)
{
    const unsigned char width = nonogramGetWidth(nonogram);

    for (unsigned char headerRow = 0; headerRow < headerHeight; ++headerRow) {
        printf("%*s  ", (int)labelWidth, "");
        for (unsigned char column = 0; column < width; ++column) {
            const unsigned char size =
                nonogramColumnsConstraintsGetSize(nonogram, column);
            const int valueIndex = (int)size - (int)(headerHeight - headerRow);
            if (valueIndex >= 0 && (unsigned char)valueIndex < size) {
                unsigned char* values =
                    nonogramColumnsConstraintsToArray(nonogram, column);
                if (values != NULL) {
                    printf("%2u", (unsigned int)values[valueIndex]);
                    free(values);
                } else {
                    printf("  ");
                }
            } else {
                printf("  ");
            }
        }
        putchar('\n');
    }
}

static void renderHorizontalBorder(Nonogram* nonogram,
                                   unsigned char labelWidth)
{
    const unsigned char width = nonogramGetWidth(nonogram);
    printf("%*s %c", (int)labelWidth, "", CORNER_BORDER_CHAR);
    for (unsigned char column = 0; column < width; ++column) {
        putchar(HORIZONTAL_BORDER_CHAR);
        putchar(HORIZONTAL_BORDER_CHAR);
    }
    printf("-%c\n", CORNER_BORDER_CHAR);
}

static void renderRowLabel(Nonogram* nonogram,
                           unsigned char rowIndex,
                           unsigned char labelWidth)
{
    const unsigned char size =
        nonogramRowsConstraintsGetSize(nonogram, rowIndex);
    char label[COMMAND_BUFFER_SIZE];
    label[0] = '\0';
    size_t offset = 0;

    if (size == 0) {
        offset += (size_t)snprintf(label + offset,
                                   sizeof(label) - offset, "0");
    } else {
        unsigned char* values =
            nonogramRowsConstraintsToArray(nonogram, rowIndex);
        if (values != NULL) {
            for (unsigned char i = 0; i < size; ++i) {
                offset += (size_t)snprintf(label + offset,
                                           sizeof(label) - offset,
                                           "%s%u",
                                           (i == 0 ? "" : ";"),
                                           (unsigned int)values[i]);
            }
            free(values);
        }
    }
    printf("%*s %c", (int)labelWidth, label, VERTICAL_BORDER_CHAR);
}

static void renderColumnIndices(Nonogram* nonogram,
                                unsigned char labelWidth)
{
    const unsigned char width = nonogramGetWidth(nonogram);
    printf("%*s  ", (int)labelWidth, "");
    for (unsigned char column = 0; column < width; ++column) {
        printf("%-2u", (unsigned int)((column + 1) % 100));
    }
    putchar('\n');
}

static void displayGrid(Nonogram* nonogram)
{
    if (nonogram == NULL) {
        displayError("No grid to display.");
        return;
    }

    const unsigned char width  = nonogramGetWidth(nonogram);
    const unsigned char height = nonogramGetHeight(nonogram);
    const unsigned char headerHeight = computeColumnHeaderHeight(nonogram);
    unsigned char labelWidth = computeRowLabelWidth(nonogram);
    if (labelWidth < 3) {
        labelWidth = 3;
    }

    renderColumnHeaders(nonogram, headerHeight, labelWidth);
    renderHorizontalBorder(nonogram, labelWidth);

    for (unsigned char row = 0; row < height; ++row) {
        renderRowLabel(nonogram, row, labelWidth);
        for (unsigned char column = 0; column < width; ++column) {
            const Pixel pixel = nonogramGetXY(nonogram, column, row);
            const char  glyph = (pixel == BLACK)
                                ? CELL_BLACK_CHAR
                                : CELL_WHITE_CHAR;
            printf(" %c", glyph);
        }
        printf(" %c\n", VERTICAL_BORDER_CHAR);
    }

    renderHorizontalBorder(nonogram, labelWidth);
    putchar('\n');
    renderColumnIndices(nonogram, labelWidth);
}

#include "services.h"

#include "nonogram.h"
#include "pixel.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_BUFFER_SIZE       1024
#define MAX_DIMENSION          255
#define COMMENT_PREFIX         '#'
#define SECTION_ROWS_LABEL     "ROWS"
#define SECTION_COLS_LABEL     "COLS"
#define SECTION_GRID_LABEL     "GRID"
#define CELL_BLACK_TOKEN       '1'
#define CELL_WHITE_TOKEN       '0'

typedef enum {
    GRID_USAGE_IGNORE = 0,
    GRID_USAGE_APPLY
} gridUsage;

typedef enum {
    SECTION_NONE = 0,
    SECTION_ROWS,
    SECTION_COLS,
    SECTION_GRID
} parseSection;

typedef enum {
    SOLVER_UNKNOWN = 0,
    SOLVER_BLACK,
    SOLVER_WHITE
} solverCell;

static Nonogram* currentNonogram = NULL;

/* ---------- forward declarations ---------------------------------------- */

static int readMeaningfulLine(FILE* file, char* buffer, size_t size);
static void trimWhitespace(char* buffer);
static int compareIgnoreCase(const char* a, const char* b);

static serviceStatus parseHeader(const char* line,
                                 unsigned char* outHeight,
                                 unsigned char* outWidth);
static serviceStatus parseConstraintLine(const char* line,
                                         unsigned char* values,
                                         unsigned char* count);
static serviceStatus parseGridRow(const char* line,
                                  Pixel* row,
                                  unsigned char width);

static serviceStatus loadPuzzleFromFile(const char* path,
                                        gridUsage usage);
static serviceStatus writePuzzleToFile(const char* path);

static void setCellTo(unsigned char x, unsigned char y, Pixel target);
static void clearCurrentPuzzle(void);

static int validateLineAgainstConstraint(const Pixel* line,
                                         unsigned char length,
                                         const unsigned char* expected,
                                         unsigned char expectedSize);

static serviceStatus runSolver(void);
static int solverPropagate(solverCell* grid,
                           unsigned char width,
                           unsigned char height);
static int solverSolveLine(solverCell* line,
                           unsigned char length,
                           const unsigned char* constraint,
                           unsigned char constraintSize,
                           int* progress);
static int solverBacktrack(solverCell* grid,
                           unsigned char width,
                           unsigned char height);
static int solverFindUnknown(const solverCell* grid,
                             unsigned char width,
                             unsigned char height,
                             unsigned char* outX,
                             unsigned char* outY);
static solverCell* solverCloneGrid(const solverCell* grid,
                                   unsigned char width,
                                   unsigned char height);
static void solverApplyToNonogram(const solverCell* grid,
                                  unsigned char width,
                                  unsigned char height);

/* ---------- public API -------------------------------------------------- */

serviceStatus servicesOpenPuzzle(const char* path)
{
    if (path == NULL || path[0] == '\0') {
        return SERVICE_ERROR_INVALID;
    }
    return loadPuzzleFromFile(path, GRID_USAGE_IGNORE);
}

serviceStatus servicesLoadProgress(const char* path)
{
    if (path == NULL || path[0] == '\0') {
        return SERVICE_ERROR_INVALID;
    }
    return loadPuzzleFromFile(path, GRID_USAGE_APPLY);
}

serviceStatus servicesSaveProgress(const char* path)
{
    if (path == NULL || path[0] == '\0') {
        return SERVICE_ERROR_INVALID;
    }
    if (currentNonogram == NULL) {
        return SERVICE_ERROR_NO_PUZZLE;
    }
    return writePuzzleToFile(path);
}

serviceStatus servicesToggleCell(unsigned char x, unsigned char y)
{
    if (currentNonogram == NULL) {
        return SERVICE_ERROR_NO_PUZZLE;
    }
    if (x >= nonogramGetWidth(currentNonogram) ||
        y >= nonogramGetHeight(currentNonogram)) {
        return SERVICE_ERROR_BOUNDS;
    }
    nonogramToggleXY(currentNonogram, x, y);
    return SERVICE_OK;
}

serviceStatus servicesResetGrid(void)
{
    if (currentNonogram == NULL) {
        return SERVICE_ERROR_NO_PUZZLE;
    }
    const unsigned char width  = nonogramGetWidth(currentNonogram);
    const unsigned char height = nonogramGetHeight(currentNonogram);
    for (unsigned char y = 0; y < height; ++y) {
        for (unsigned char x = 0; x < width; ++x) {
            setCellTo(x, y, WHITE);
        }
    }
    return SERVICE_OK;
}

serviceStatus servicesSolvePuzzle(void)
{
    if (currentNonogram == NULL) {
        return SERVICE_ERROR_NO_PUZZLE;
    }
    return runSolver();
}

int servicesIsPuzzleLoaded(void)
{
    return currentNonogram != NULL ? 1 : 0;
}

int servicesIsPuzzleSolved(void)
{
    if (currentNonogram == NULL) {
        return 0;
    }
    const unsigned char width  = nonogramGetWidth(currentNonogram);
    const unsigned char height = nonogramGetHeight(currentNonogram);

    Pixel buffer[MAX_DIMENSION];

    for (unsigned char y = 0; y < height; ++y) {
        for (unsigned char x = 0; x < width; ++x) {
            buffer[x] = nonogramGetXY(currentNonogram, x, y);
        }
        unsigned char* expected =
            nonogramRowsConstraintsToArray(currentNonogram, y);
        const unsigned char size =
            nonogramRowsConstraintsGetSize(currentNonogram, y);
        const int valid =
            validateLineAgainstConstraint(buffer, width, expected, size);
        free(expected);
        if (!valid) {
            return 0;
        }
    }
    for (unsigned char x = 0; x < width; ++x) {
        for (unsigned char y = 0; y < height; ++y) {
            buffer[y] = nonogramGetXY(currentNonogram, x, y);
        }
        unsigned char* expected =
            nonogramColumnsConstraintsToArray(currentNonogram, x);
        const unsigned char size =
            nonogramColumnsConstraintsGetSize(currentNonogram, x);
        const int valid =
            validateLineAgainstConstraint(buffer, height, expected, size);
        free(expected);
        if (!valid) {
            return 0;
        }
    }
    return 1;
}

Nonogram* servicesGetCurrentPuzzle(void)
{
    return currentNonogram;
}

const char* servicesGetStatusMessage(serviceStatus status)
{
    switch (status) {
        case SERVICE_OK:                return "ok";
        case SERVICE_ERROR_IO:          return "input/output error";
        case SERVICE_ERROR_FORMAT:      return "invalid file format";
        case SERVICE_ERROR_BOUNDS:      return "coordinates out of bounds";
        case SERVICE_ERROR_NO_PUZZLE:   return "no puzzle loaded";
        case SERVICE_ERROR_MEMORY:      return "memory allocation failed";
        case SERVICE_ERROR_INVALID:     return "invalid argument";
        case SERVICE_ERROR_UNSOLVABLE:  return "no solution found";
    }
    return "unknown error";
}

void servicesShutdown(void)
{
    clearCurrentPuzzle();
}

/* ---------- internal: state management ---------------------------------- */

static void clearCurrentPuzzle(void)
{
    if (currentNonogram != NULL) {
        deleteNonogram(currentNonogram);
        currentNonogram = NULL;
    }
}

static void setCellTo(unsigned char x, unsigned char y, Pixel target)
{
    if (nonogramGetXY(currentNonogram, x, y) != target) {
        nonogramToggleXY(currentNonogram, x, y);
    }
}

/* ---------- internal: line validation ----------------------------------- */

static int validateLineAgainstConstraint(const Pixel* line,
                                         unsigned char length,
                                         const unsigned char* expected,
                                         unsigned char expectedSize)
{
    unsigned char groups[MAX_DIMENSION];
    unsigned char groupCount = 0;
    unsigned char current = 0;

    for (unsigned char i = 0; i < length; ++i) {
        if (line[i] == BLACK) {
            ++current;
        } else if (current > 0) {
            if (groupCount >= MAX_DIMENSION) {
                return 0;
            }
            groups[groupCount++] = current;
            current = 0;
        }
    }
    if (current > 0) {
        if (groupCount >= MAX_DIMENSION) {
            return 0;
        }
        groups[groupCount++] = current;
    }

    if (groupCount != expectedSize) {
        return 0;
    }
    for (unsigned char i = 0; i < groupCount; ++i) {
        if (groups[i] != expected[i]) {
            return 0;
        }
    }
    return 1;
}

/* ---------- internal: file parsing -------------------------------------- */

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

static int compareIgnoreCase(const char* a, const char* b)
{
    while (*a != '\0' && *b != '\0') {
        const int ca = tolower((unsigned char)*a);
        const int cb = tolower((unsigned char)*b);
        if (ca != cb) {
            return ca - cb;
        }
        ++a;
        ++b;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

static int readMeaningfulLine(FILE* file, char* buffer, size_t size)
{
    while (fgets(buffer, (int)size, file) != NULL) {
        trimWhitespace(buffer);
        if (buffer[0] == '\0' || buffer[0] == COMMENT_PREFIX) {
            continue;
        }
        return 1;
    }
    return 0;
}

static serviceStatus parseHeader(const char* line,
                                 unsigned char* outHeight,
                                 unsigned char* outWidth)
{
    int height = 0;
    int width = 0;
    if (sscanf(line, "%d %d", &height, &width) != 2) {
        return SERVICE_ERROR_FORMAT;
    }
    if (height <= 0 || width <= 0 ||
        height > MAX_DIMENSION || width > MAX_DIMENSION) {
        return SERVICE_ERROR_FORMAT;
    }
    *outHeight = (unsigned char)height;
    *outWidth  = (unsigned char)width;
    return SERVICE_OK;
}

static serviceStatus parseConstraintLine(const char* line,
                                         unsigned char* values,
                                         unsigned char* count)
{
    *count = 0;
    const char* cursor = line;

    while (*cursor != '\0') {
        while (*cursor != '\0' && isspace((unsigned char)*cursor)) {
            ++cursor;
        }
        if (*cursor == '\0') {
            break;
        }

        char* end = NULL;
        const long value = strtol(cursor, &end, 10);
        if (end == cursor) {
            return SERVICE_ERROR_FORMAT;
        }
        if (value < 0 || value > MAX_DIMENSION) {
            return SERVICE_ERROR_FORMAT;
        }
        if (*count >= MAX_DIMENSION) {
            return SERVICE_ERROR_FORMAT;
        }
        if (!(*count == 0 && value == 0)) {
            values[(*count)++] = (unsigned char)value;
        }
        cursor = end;
        while (*cursor != '\0' &&
               (isspace((unsigned char)*cursor) || *cursor == ';')) {
            ++cursor;
        }
    }
    return SERVICE_OK;
}

static serviceStatus parseGridRow(const char* line,
                                  Pixel* row,
                                  unsigned char width)
{
    unsigned char written = 0;
    for (const char* cursor = line; *cursor != '\0'; ++cursor) {
        if (isspace((unsigned char)*cursor)) {
            continue;
        }
        if (written >= width) {
            return SERVICE_ERROR_FORMAT;
        }
        if (*cursor == CELL_BLACK_TOKEN) {
            row[written++] = BLACK;
        } else if (*cursor == CELL_WHITE_TOKEN) {
            row[written++] = WHITE;
        } else {
            return SERVICE_ERROR_FORMAT;
        }
    }
    if (written != width) {
        return SERVICE_ERROR_FORMAT;
    }
    return SERVICE_OK;
}

static serviceStatus loadPuzzleFromFile(const char* path, gridUsage usage)
{
    FILE* file = fopen(path, "r");
    if (file == NULL) {
        return SERVICE_ERROR_IO;
    }

    char line[LINE_BUFFER_SIZE];
    if (!readMeaningfulLine(file, line, sizeof(line))) {
        fclose(file);
        return SERVICE_ERROR_FORMAT;
    }

    unsigned char height = 0;
    unsigned char width = 0;
    serviceStatus status = parseHeader(line, &height, &width);
    if (status != SERVICE_OK) {
        fclose(file);
        return status;
    }

    Nonogram* puzzle = createNonogram(width, height);
    if (puzzle == NULL) {
        fclose(file);
        return SERVICE_ERROR_MEMORY;
    }

    parseSection section = SECTION_NONE;
    unsigned char rowIndex = 0;
    unsigned char columnIndex = 0;
    unsigned char gridRowIndex = 0;
    int rowsSectionSeen = 0;
    int columnsSectionSeen = 0;
    int gridSectionSeen = 0;

    unsigned char values[MAX_DIMENSION];

    while (readMeaningfulLine(file, line, sizeof(line))) {
        if (compareIgnoreCase(line, SECTION_ROWS_LABEL) == 0) {
            section = SECTION_ROWS;
            rowsSectionSeen = 1;
            continue;
        }
        if (compareIgnoreCase(line, SECTION_COLS_LABEL) == 0) {
            section = SECTION_COLS;
            columnsSectionSeen = 1;
            continue;
        }
        if (compareIgnoreCase(line, SECTION_GRID_LABEL) == 0) {
            section = SECTION_GRID;
            gridSectionSeen = 1;
            continue;
        }

        switch (section) {
            case SECTION_ROWS: {
                if (rowIndex >= height) {
                    status = SERVICE_ERROR_FORMAT;
                    break;
                }
                unsigned char count = 0;
                status = parseConstraintLine(line, values, &count);
                if (status != SERVICE_OK) {
                    break;
                }
                for (unsigned char i = 0; i < count; ++i) {
                    nonogramAddRowConstraint(puzzle, rowIndex, values[i]);
                }
                ++rowIndex;
                break;
            }
            case SECTION_COLS: {
                if (columnIndex >= width) {
                    status = SERVICE_ERROR_FORMAT;
                    break;
                }
                unsigned char count = 0;
                status = parseConstraintLine(line, values, &count);
                if (status != SERVICE_OK) {
                    break;
                }
                for (unsigned char i = 0; i < count; ++i) {
                    nonogramAddColumnConstraint(puzzle, columnIndex, values[i]);
                }
                ++columnIndex;
                break;
            }
            case SECTION_GRID: {
                if (gridRowIndex >= height) {
                    status = SERVICE_ERROR_FORMAT;
                    break;
                }
                Pixel rowBuffer[MAX_DIMENSION];
                status = parseGridRow(line, rowBuffer, width);
                if (status != SERVICE_OK) {
                    break;
                }
                if (usage == GRID_USAGE_APPLY) {
                    for (unsigned char x = 0; x < width; ++x) {
                        if (rowBuffer[x] == BLACK) {
                            nonogramToggleXY(puzzle, x, gridRowIndex);
                        }
                    }
                }
                ++gridRowIndex;
                break;
            }
            case SECTION_NONE:
            default:
                status = SERVICE_ERROR_FORMAT;
                break;
        }
        if (status != SERVICE_OK) {
            break;
        }
    }

    fclose(file);

    if (status == SERVICE_OK) {
        if (!rowsSectionSeen || !columnsSectionSeen || !gridSectionSeen ||
            rowIndex != height || columnIndex != width ||
            gridRowIndex != height) {
            status = SERVICE_ERROR_FORMAT;
        }
    }

    if (status != SERVICE_OK) {
        deleteNonogram(puzzle);
        return status;
    }

    clearCurrentPuzzle();
    currentNonogram = puzzle;
    return SERVICE_OK;
}

static serviceStatus writePuzzleToFile(const char* path)
{
    FILE* file = fopen(path, "w");
    if (file == NULL) {
        return SERVICE_ERROR_IO;
    }

    const unsigned char width  = nonogramGetWidth(currentNonogram);
    const unsigned char height = nonogramGetHeight(currentNonogram);

    fprintf(file, "%u %u\n",
            (unsigned int)height, (unsigned int)width);

    fputs(SECTION_ROWS_LABEL "\n", file);
    for (unsigned char y = 0; y < height; ++y) {
        const unsigned char size =
            nonogramRowsConstraintsGetSize(currentNonogram, y);
        if (size == 0) {
            fputs("0\n", file);
            continue;
        }
        unsigned char* values =
            nonogramRowsConstraintsToArray(currentNonogram, y);
        if (values == NULL) {
            fclose(file);
            return SERVICE_ERROR_MEMORY;
        }
        for (unsigned char i = 0; i < size; ++i) {
            if (i > 0) {
                fputc(';', file);
            }
            fprintf(file, "%u", (unsigned int)values[i]);
        }
        fputc('\n', file);
        free(values);
    }

    fputs(SECTION_COLS_LABEL "\n", file);
    for (unsigned char x = 0; x < width; ++x) {
        const unsigned char size =
            nonogramColumnsConstraintsGetSize(currentNonogram, x);
        if (size == 0) {
            fputs("0\n", file);
            continue;
        }
        unsigned char* values =
            nonogramColumnsConstraintsToArray(currentNonogram, x);
        if (values == NULL) {
            fclose(file);
            return SERVICE_ERROR_MEMORY;
        }
        for (unsigned char i = 0; i < size; ++i) {
            if (i > 0) {
                fputc(';', file);
            }
            fprintf(file, "%u", (unsigned int)values[i]);
        }
        fputc('\n', file);
        free(values);
    }

    fputs(SECTION_GRID_LABEL "\n", file);
    for (unsigned char y = 0; y < height; ++y) {
        for (unsigned char x = 0; x < width; ++x) {
            const Pixel pixel = nonogramGetXY(currentNonogram, x, y);
            fputc(pixel == BLACK ? CELL_BLACK_TOKEN : CELL_WHITE_TOKEN, file);
        }
        fputc('\n', file);
    }

    fclose(file);
    return SERVICE_OK;
}

/* ---------- internal: automatic solver ---------------------------------- */

static int placementCompatibleWithLine(const solverCell* line,
                                       unsigned char position,
                                       unsigned char length)
{
    for (unsigned char i = 0; i < length; ++i) {
        if (line[position + i] == SOLVER_WHITE) {
            return 0;
        }
    }
    return 1;
}

static int gapCompatibleWithLine(const solverCell* line,
                                 unsigned char start,
                                 unsigned char end)
{
    for (unsigned char i = start; i < end; ++i) {
        if (line[i] == SOLVER_BLACK) {
            return 0;
        }
    }
    return 1;
}

static void enumeratePlacements(const solverCell* line,
                                unsigned char length,
                                const unsigned char* constraint,
                                unsigned char constraintSize,
                                unsigned char groupIndex,
                                unsigned char cursor,
                                unsigned char* starts,
                                int* mustBlack,
                                int* mustWhite,
                                int* anyPlacement)
{
    if (groupIndex == constraintSize) {
        if (!gapCompatibleWithLine(line, cursor, length)) {
            return;
        }
        int filled[MAX_DIMENSION] = {0};
        for (unsigned char g = 0; g < constraintSize; ++g) {
            for (unsigned char i = 0; i < constraint[g]; ++i) {
                filled[starts[g] + i] = 1;
            }
        }
        for (unsigned char i = 0; i < length; ++i) {
            mustBlack[i] = mustBlack[i] &&  filled[i];
            mustWhite[i] = mustWhite[i] && !filled[i];
        }
        *anyPlacement = 1;
        return;
    }

    unsigned char remainingMin = 0;
    for (unsigned char i = groupIndex; i < constraintSize; ++i) {
        remainingMin = (unsigned char)(remainingMin + constraint[i]);
        if (i > groupIndex) {
            remainingMin = (unsigned char)(remainingMin + 1);
        }
    }
    if (remainingMin > length) {
        return;
    }
    const unsigned char maxStart = (unsigned char)(length - remainingMin);

    for (unsigned char start = cursor; start <= maxStart; ++start) {
        if (!gapCompatibleWithLine(line, cursor, start)) {
            break;
        }
        if (!placementCompatibleWithLine(line, start, constraint[groupIndex])) {
            continue;
        }
        const unsigned char after =
            (unsigned char)(start + constraint[groupIndex]);
        if (after < length && line[after] == SOLVER_BLACK) {
            continue;
        }
        starts[groupIndex] = start;
        enumeratePlacements(line, length, constraint, constraintSize,
                            (unsigned char)(groupIndex + 1),
                            (unsigned char)(after + 1),
                            starts, mustBlack, mustWhite, anyPlacement);
    }
}

static int solverSolveLine(solverCell* line,
                           unsigned char length,
                           const unsigned char* constraint,
                           unsigned char constraintSize,
                           int* progress)
{
    if (constraintSize == 0) {
        for (unsigned char i = 0; i < length; ++i) {
            if (line[i] == SOLVER_BLACK) {
                return 0;
            }
            if (line[i] != SOLVER_WHITE) {
                line[i] = SOLVER_WHITE;
                *progress = 1;
            }
        }
        return 1;
    }

    int mustBlack[MAX_DIMENSION];
    int mustWhite[MAX_DIMENSION];
    unsigned char starts[MAX_DIMENSION];
    int anyPlacement = 0;

    for (unsigned char i = 0; i < length; ++i) {
        mustBlack[i] = 1;
        mustWhite[i] = 1;
    }

    enumeratePlacements(line, length, constraint, constraintSize,
                        0, 0, starts,
                        mustBlack, mustWhite, &anyPlacement);

    if (!anyPlacement) {
        return 0;
    }
    for (unsigned char i = 0; i < length; ++i) {
        if (mustBlack[i] && line[i] != SOLVER_BLACK) {
            line[i] = SOLVER_BLACK;
            *progress = 1;
        } else if (mustWhite[i] && line[i] != SOLVER_WHITE) {
            line[i] = SOLVER_WHITE;
            *progress = 1;
        }
    }
    return 1;
}

static int solverPropagate(solverCell* grid,
                           unsigned char width,
                           unsigned char height)
{
    solverCell line[MAX_DIMENSION];
    int progress = 1;
    while (progress) {
        progress = 0;
        for (unsigned char y = 0; y < height; ++y) {
            for (unsigned char x = 0; x < width; ++x) {
                line[x] = grid[(size_t)y * width + x];
            }
            const unsigned char size =
                nonogramRowsConstraintsGetSize(currentNonogram, y);
            unsigned char* expected =
                nonogramRowsConstraintsToArray(currentNonogram, y);
            const int ok = solverSolveLine(line, width, expected, size,
                                           &progress);
            free(expected);
            if (!ok) {
                return 0;
            }
            for (unsigned char x = 0; x < width; ++x) {
                grid[(size_t)y * width + x] = line[x];
            }
        }
        for (unsigned char x = 0; x < width; ++x) {
            for (unsigned char y = 0; y < height; ++y) {
                line[y] = grid[(size_t)y * width + x];
            }
            const unsigned char size =
                nonogramColumnsConstraintsGetSize(currentNonogram, x);
            unsigned char* expected =
                nonogramColumnsConstraintsToArray(currentNonogram, x);
            const int ok = solverSolveLine(line, height, expected, size,
                                           &progress);
            free(expected);
            if (!ok) {
                return 0;
            }
            for (unsigned char y = 0; y < height; ++y) {
                grid[(size_t)y * width + x] = line[y];
            }
        }
    }
    return 1;
}

static int solverFindUnknown(const solverCell* grid,
                             unsigned char width,
                             unsigned char height,
                             unsigned char* outX,
                             unsigned char* outY)
{
    for (unsigned char y = 0; y < height; ++y) {
        for (unsigned char x = 0; x < width; ++x) {
            if (grid[(size_t)y * width + x] == SOLVER_UNKNOWN) {
                *outX = x;
                *outY = y;
                return 1;
            }
        }
    }
    return 0;
}

static solverCell* solverCloneGrid(const solverCell* grid,
                                   unsigned char width,
                                   unsigned char height)
{
    const size_t total = (size_t)width * (size_t)height;
    solverCell* copy =
        (solverCell*)malloc(total * sizeof(solverCell));
    if (copy == NULL) {
        return NULL;
    }
    memcpy(copy, grid, total * sizeof(solverCell));
    return copy;
}

static int solverBacktrack(solverCell* grid,
                           unsigned char width,
                           unsigned char height)
{
    if (!solverPropagate(grid, width, height)) {
        return 0;
    }

    unsigned char x = 0;
    unsigned char y = 0;
    if (!solverFindUnknown(grid, width, height, &x, &y)) {
        return 1;
    }

    solverCell* snapshot = solverCloneGrid(grid, width, height);
    if (snapshot == NULL) {
        return 0;
    }

    grid[(size_t)y * width + x] = SOLVER_BLACK;
    if (solverBacktrack(grid, width, height)) {
        free(snapshot);
        return 1;
    }

    memcpy(grid, snapshot, (size_t)width * height * sizeof(solverCell));
    grid[(size_t)y * width + x] = SOLVER_WHITE;
    if (solverBacktrack(grid, width, height)) {
        free(snapshot);
        return 1;
    }

    memcpy(grid, snapshot, (size_t)width * height * sizeof(solverCell));
    free(snapshot);
    return 0;
}

static void solverApplyToNonogram(const solverCell* grid,
                                  unsigned char width,
                                  unsigned char height)
{
    for (unsigned char y = 0; y < height; ++y) {
        for (unsigned char x = 0; x < width; ++x) {
            const solverCell s = grid[(size_t)y * width + x];
            const Pixel target = (s == SOLVER_BLACK) ? BLACK : WHITE;
            setCellTo(x, y, target);
        }
    }
}

static serviceStatus runSolver(void)
{
    const unsigned char width  = nonogramGetWidth(currentNonogram);
    const unsigned char height = nonogramGetHeight(currentNonogram);
    const size_t total = (size_t)width * (size_t)height;

    solverCell* grid = (solverCell*)calloc(total, sizeof(solverCell));
    if (grid == NULL) {
        return SERVICE_ERROR_MEMORY;
    }

    const int solved = solverBacktrack(grid, width, height);
    if (!solved) {
        free(grid);
        return SERVICE_ERROR_UNSOLVABLE;
    }

    solverApplyToNonogram(grid, width, height);
    free(grid);
    return SERVICE_OK;
}

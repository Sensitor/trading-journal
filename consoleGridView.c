#include "consoleGridView.h"

#include "consoleDisplay.h"
#include "pixel.h"

#include <stdio.h>
#include <stdlib.h>

#define ROW_LABEL_BUFFER_SIZE    256
#define MINIMUM_LABEL_WIDTH      3
#define HORIZONTAL_BORDER_CHAR   '-'
#define VERTICAL_BORDER_CHAR     '|'
#define CORNER_BORDER_CHAR       '+'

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

static unsigned char measureRowLabel(Nonogram* nonogram, unsigned char row)
{
    const unsigned char size = nonogramRowsConstraintsGetSize(nonogram, row);
    if (size == 0) {
        return 1;
    }
    unsigned char* values = nonogramRowsConstraintsToArray(nonogram, row);
    if (values == NULL) {
        return 1;
    }
    unsigned char characters = 0;
    for (unsigned char i = 0; i < size; ++i) {
        char tmp[8];
        const int written = snprintf(tmp, sizeof(tmp), "%u",
                                     (unsigned int)values[i]);
        if (written > 0) {
            characters = (unsigned char)(characters + written);
        }
        if (i + 1 < size) {
            characters = (unsigned char)(characters + 1);
        }
    }
    free(values);
    return characters;
}

static unsigned char computeRowLabelWidth(Nonogram* nonogram)
{
    unsigned char maxCharacters = MINIMUM_LABEL_WIDTH;
    const unsigned char height = nonogramGetHeight(nonogram);
    for (unsigned char row = 0; row < height; ++row) {
        const unsigned char width = measureRowLabel(nonogram, row);
        if (width > maxCharacters) {
            maxCharacters = width;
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
    char   label[ROW_LABEL_BUFFER_SIZE];
    size_t offset = 0;
    label[0] = '\0';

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

static void renderGridCells(Nonogram* nonogram, unsigned char rowIndex)
{
    const unsigned char width = nonogramGetWidth(nonogram);
    for (unsigned char column = 0; column < width; ++column) {
        const Pixel pixel = nonogramGetXY(nonogram, column, rowIndex);
        const char  glyph = (pixel == BLACK)
                            ? CELL_BLACK_CHAR
                            : CELL_WHITE_CHAR;
        printf(" %c", glyph);
    }
    printf(" %c\n", VERTICAL_BORDER_CHAR);
}

static void renderColumnIndices(Nonogram* nonogram, unsigned char labelWidth)
{
    const unsigned char width = nonogramGetWidth(nonogram);
    printf("%*s  ", (int)labelWidth, "");
    for (unsigned char column = 0; column < width; ++column) {
        printf("%-2u", (unsigned int)((column + 1) % 100));
    }
    putchar('\n');
}

void displayGrid(Nonogram* nonogram)
{
    if (nonogram == NULL) {
        displayError("No grid to display.");
        return;
    }

    const unsigned char height = nonogramGetHeight(nonogram);
    const unsigned char headerHeight = computeColumnHeaderHeight(nonogram);
    const unsigned char labelWidth = computeRowLabelWidth(nonogram);

    renderColumnHeaders(nonogram, headerHeight, labelWidth);
    renderHorizontalBorder(nonogram, labelWidth);

    for (unsigned char row = 0; row < height; ++row) {
        renderRowLabel(nonogram, row, labelWidth);
        renderGridCells(nonogram, row);
    }

    renderHorizontalBorder(nonogram, labelWidth);
    putchar('\n');
    renderColumnIndices(nonogram, labelWidth);
}

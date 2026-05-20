#include "consoleDisplay.h"

#include "consoleGridView.h"

#include <stdio.h>

void displayBanner(void)
{
    puts("");
    puts("==============================================");
    puts("              N O N O G R A M");
    puts("==============================================");
    puts("");
}

void displayMenu(void)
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

void displayLegend(void)
{
    printf("Legend: '%c' black cell, '%c' white cell\n",
           CELL_BLACK_CHAR, CELL_WHITE_CHAR);
}

void displayInfo(const char* message)
{
    printf("[info] %s\n", message);
}

void displayError(const char* message)
{
    fprintf(stderr, "[error] %s\n", message);
}

void displayServiceError(serviceStatus status)
{
    const char* text = servicesGetStatusMessage(status);
    if (text == NULL) {
        text = "service error";
    }
    displayError(text);
}

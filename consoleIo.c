/*
 * Console main loop.
 *
 * Reads one command line at a time, lowercases the first character,
 * isolates the argument tail, and dispatches to the appropriate handler
 * in consoleCommands. Display routines live in consoleDisplay /
 * consoleGridView; input parsing helpers in consoleInput.
 */

#include "consoleIo.h"
#include "consoleCommands.h"
#include "consoleDisplay.h"
#include "consoleInput.h"

#include <ctype.h>
#include <stdio.h>

#define COMMAND_LINE_BUFFER_SIZE  256

#define COMMAND_OPEN     'o'
#define COMMAND_TOGGLE   't'
#define COMMAND_DISPLAY  'd'
#define COMMAND_SAVE     's'
#define COMMAND_LOAD     'l'
#define COMMAND_RESET    'r'
#define COMMAND_SOLVE    'a'
#define COMMAND_CHECK    'c'
#define COMMAND_HELP     'h'
#define COMMAND_QUIT     'q'

static const char* extractCommandArguments(const char* buffer)
{
    const char* cursor = buffer + 1;
    while (*cursor != '\0' && isspace((unsigned char)*cursor)) {
        ++cursor;
    }
    return cursor;
}

int runConsole(void)
{
    displayBanner();
    displayLegend();
    displayMenu();

    char buffer[COMMAND_LINE_BUFFER_SIZE];
    int  running = 1;

    while (running) {
        printf("> ");
        fflush(stdout);

        if (!readLine(buffer, sizeof(buffer))) {
            break;
        }
        if (buffer[0] == '\0') {
            continue;
        }

        const char command = (char)tolower((unsigned char)buffer[0]);
        const char* args = extractCommandArguments(buffer);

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

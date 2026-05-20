#include "consoleCommands.h"

#include "consoleDisplay.h"
#include "consoleGridView.h"
#include "consoleInput.h"
#include "services.h"

#include <string.h>

#define PATH_BUFFER_SIZE  512

static int resolvePath(const char* args,
                       const char* promptLabel,
                       char* buffer,
                       size_t size)
{
    if (args != NULL && *args != '\0') {
        const size_t length = strlen(args);
        if (length >= size) {
            displayError("Path too long.");
            return 0;
        }
        memcpy(buffer, args, length);
        buffer[length] = '\0';
        return 1;
    }
    if (!promptPath(promptLabel, buffer, size)) {
        displayInfo("Cancelled.");
        return 0;
    }
    return 1;
}

void handleOpen(const char* args)
{
    char path[PATH_BUFFER_SIZE];
    if (!resolvePath(args, "Path to puzzle file: ", path, sizeof(path))) {
        return;
    }
    const serviceStatus status = servicesOpenPuzzle(path);
    if (status != SERVICE_OK) {
        displayServiceError(status);
        return;
    }
    displayInfo("Puzzle loaded.");
    displayGrid(servicesGetCurrentPuzzle());
}

void handleToggle(const char* args)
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

void handleSave(const char* args)
{
    if (!servicesIsPuzzleLoaded()) {
        displayError("No puzzle loaded.");
        return;
    }
    char path[PATH_BUFFER_SIZE];
    if (!resolvePath(args, "Save to file: ", path, sizeof(path))) {
        return;
    }
    const serviceStatus status = servicesSaveProgress(path);
    if (status != SERVICE_OK) {
        displayServiceError(status);
        return;
    }
    displayInfo("Progress saved.");
}

void handleLoad(const char* args)
{
    char path[PATH_BUFFER_SIZE];
    if (!resolvePath(args, "Load from file: ", path, sizeof(path))) {
        return;
    }
    const serviceStatus status = servicesLoadProgress(path);
    if (status != SERVICE_OK) {
        displayServiceError(status);
        return;
    }
    displayInfo("Progress loaded.");
    displayGrid(servicesGetCurrentPuzzle());
}

void handleReset(void)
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

void handleSolve(void)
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

void handleCheck(void)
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

void handleDisplay(void)
{
    if (!servicesIsPuzzleLoaded()) {
        displayError("No puzzle loaded.");
        return;
    }
    displayGrid(servicesGetCurrentPuzzle());
}

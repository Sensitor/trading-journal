#ifndef CONSOLE_DISPLAY_H
#define CONSOLE_DISPLAY_H

#include "services.h"

/*
 * Text output for the console layer (no grid rendering — see
 * consoleGridView.h for that).
 */

void displayBanner(void);
void displayMenu(void);
void displayLegend(void);

void displayInfo(const char* message);
void displayError(const char* message);
void displayServiceError(serviceStatus status);

#endif

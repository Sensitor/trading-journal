#ifndef CONSOLE_COMMANDS_H
#define CONSOLE_COMMANDS_H

/*
 * Command handlers invoked by the main loop (consoleIo).
 *
 * Each handler is the bridge between the parsed user input and the
 * services layer. Arguments come from the command line as a raw string
 * (already trimmed); handlers may prompt for additional input when
 * needed.
 */

void handleOpen(const char* args);
void handleToggle(const char* args);
void handleSave(const char* args);
void handleLoad(const char* args);
void handleReset(void);
void handleSolve(void);
void handleCheck(void);
void handleDisplay(void);

#endif

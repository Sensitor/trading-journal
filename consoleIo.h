#ifndef CONSOLE_IO_H
#define CONSOLE_IO_H

/*
 * Public entry point of the console layer.
 *
 * runConsole drives the read-evaluate-display loop. All actions are
 * delegated to the services layer; this module contains no business
 * logic.
 */

int runConsole(void);

#endif

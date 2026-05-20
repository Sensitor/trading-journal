#ifndef CONSOLE_IO_H
#define CONSOLE_IO_H

/*
 * Console I/O module.
 *
 * Responsibility:
 *   - read user commands from stdin
 *   - forward them to the services layer
 *   - render whatever the services layer returns
 *
 * This module contains NO business logic. Every action is delegated
 * to services.h.
 */

/*
 * Run the interactive console loop until the user quits.
 * Returns 0 on a normal exit.
 */
int runConsole(void);

#endif

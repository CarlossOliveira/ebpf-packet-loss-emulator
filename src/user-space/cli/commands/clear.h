#ifndef CLEAR_H
#define CLEAR_H

#include "app_context.h"

#define CLEAR_SCREEN_COMMAND "clear"

#define CLEAR_HELP_MESSAGE                                                                                             \
	"NAME\n"                                                                                                       \
	"    clear - Clear the terminal screen\n"                                                                      \
	"\n"                                                                                                           \
	"SYNOPSIS\n"                                                                                                   \
	"    clear [OPTIONS]\n"                                                                                        \
	"\n"                                                                                                           \
	"DESCRIPTION\n"                                                                                                \
	"    Clears all visible terminal output and redraws the prompt.\n"                                             \
	"\n"                                                                                                           \
	"OPTIONS\n"                                                                                                    \
	"    -h, --help\n"                                                                                             \
	"        Display this help message and exit.\n"                                                                \
	"\n"                                                                                                           \
	"EXAMPLES\n"                                                                                                   \
	"    clear\n"                                                                                                  \
	"    clear --help\n"

/**
 * @brief Handles the 'clear' command, clearing the terminal screen and redrawing the prompt.
 *
 * @param ctx A pointer to the application context containing the BPF and interface information.
 * @param args The NULL-terminated array of command arguments, starting with the command name.
 */
void clear_screen_command(app_context_t *ctx, char **args);

#endif // !CLEAR_H

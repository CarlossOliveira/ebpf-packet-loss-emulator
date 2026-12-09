#ifndef EXIT_H
#define EXIT_H

#include "app_context.h"

#define EXIT_COMMAND "exit"

#define EXIT_HELP_MESSAGE                                                                                              \
	"NAME\n"                                                                                                       \
	"    exit - Terminate the application\n"                                                                       \
	"\n"                                                                                                           \
	"SYNOPSIS\n"                                                                                                   \
	"    exit [OPTIONS]\n"                                                                                         \
	"\n"                                                                                                           \
	"DESCRIPTION\n"                                                                                                \
	"    Terminate the CLI session and exit the application.\n"                                                    \
	"    Any loaded eBPF modules are detached and all allocated\n"                                                 \
	"    resources are released before shutdown.\n"                                                                \
	"\n"                                                                                                           \
	"OPTIONS\n"                                                                                                    \
	"    -h, --help\n"                                                                                             \
	"        Display this help message and exit.\n"                                                                \
	"\n"                                                                                                           \
	"EXAMPLES\n"                                                                                                   \
	"    exit\n"                                                                                                   \
	"    exit --help\n"

/**
 * @brief Handles the 'exit' command, terminating the CLI session and exiting the application.
 *
 * @param ctx A pointer to the application context containing the BPF and interface information.
 * @param args The NULL-terminated array of command arguments, starting with the command name.
 */
void exit_command(app_context_t *ctx, char **args);

#endif // !EXIT_H

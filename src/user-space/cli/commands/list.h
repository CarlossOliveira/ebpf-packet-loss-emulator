#ifndef LIST_H
#define LIST_H

#include "app_context.h"

#define LIST_MODULES_COMMAND "list"

#define LIST_HELP_MESSAGE                                                                                              \
	"NAME\n"                                                                                                       \
	"    list - List available eBPF modules\n"                                                                     \
	"\n"                                                                                                           \
	"SYNOPSIS\n"                                                                                                   \
	"    list [OPTIONS]\n"                                                                                         \
	"\n"                                                                                                           \
	"DESCRIPTION\n"                                                                                                \
	"    Display the names of eBPF modules available in the module\n"                                              \
	"    search directory.\n"                                                                                      \
	"\n"                                                                                                           \
	"OPTIONS\n"                                                                                                    \
	"    -h, --help\n"                                                                                             \
	"        Display this help message and exit.\n"                                                                \
	"\n"                                                                                                           \
	"EXAMPLES\n"                                                                                                   \
	"    list\n"                                                                                                   \
	"    list --help\n"

/**
 * @brief Handles the 'list' command, displaying the names of available eBPF modules in the module search directory.
 *
 * @param ctx A pointer to the application context containing the BPF and interface information.
 * @param args The NULL-terminated array of command arguments, starting with the command name.
 */
void list_modules_command(app_context_t *ctx, char **args);

#endif // !LIST_H

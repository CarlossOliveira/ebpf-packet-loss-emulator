#ifndef STATS_H
#define STATS_H

#include "app_context.h"

#define STATS_COMMAND "stats"

#define STATS_HELP_MESSAGE                                                                                             \
	"NAME\n"                                                                                                       \
	"    stats - Display module statistics\n"                                                                      \
	"\n"                                                                                                           \
	"SYNOPSIS\n"                                                                                                   \
	"    stats [OPTIONS]\n"                                                                                        \
	"\n"                                                                                                           \
	"DESCRIPTION\n"                                                                                                \
	"    Display statistics collected by the currently loaded\n"                                                   \
	"    eBPF module.\n"                                                                                           \
	"\n"                                                                                                           \
	"    A module must be loaded before this command can be\n"                                                     \
	"    used.\n"                                                                                                  \
	"\n"                                                                                                           \
	"OPTIONS\n"                                                                                                    \
	"    -h, --help\n"                                                                                             \
	"        Display this help message and exit.\n"                                                                \
	"\n"                                                                                                           \
	"EXAMPLES\n"                                                                                                   \
	"    stats\n"                                                                                                  \
	"    stats --help\n"

/**
 * @brief Handles the 'stats' command, displaying statistics for the currently loaded eBPF module.
 *
 * @param ctx A pointer to the application context containing the BPF and interface information.
 * @param args The NULL-terminated array of command arguments, starting with the command name.
 */
void stats_command(app_context_t *ctx, char **args);

#endif //! STATS_H

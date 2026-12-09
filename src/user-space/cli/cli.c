#include "cli.h"

#include "io_utils.h"
#include "string_utils.h"

#include "bpf_manager.h"

#include "clear.h"
#include "config.h"
#include "exec.h"
#include "exit.h"
#include "help.h"
#include "list.h"
#include "load.h"
#include "set_default.h"
#include "stats.h"
#include "unload.h"

#include <readline/history.h>
#include <readline/readline.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef void (*command_handler_t)(app_context_t *ctx, char **args);

typedef struct {
	const char *name;
	command_handler_t run;
	const char *help;
} command_t;

static const command_t COMMANDS[] = {
    {"help", help_command, HELP_MESSAGE},
    {"list", list_modules_command, LIST_HELP_MESSAGE},
    {"load", load_module_command, LOAD_HELP_MESSAGE},
    {"unload", unload_module_command, UNLOAD_HELP_MESSAGE},
    {"config", config_module_command, CHANGE_CONFIG_HELP_MESSAGE},
    {"stats", stats_command, STATS_HELP_MESSAGE},
    {"set-default", set_default_command, SET_DEFAULT_HELP_MESSAGE},
    {"exec", exec_command, EXEC_HELP_MESSAGE},
    {"clear", clear_screen_command, CLEAR_HELP_MESSAGE},
    {"exit", exit_command, EXIT_HELP_MESSAGE},
};

/**
 * @brief Checks whether the first argument after the command name asks for help.
 */
static bool is_help_flag(char **args);

/**
 * @brief Unloads the current module and asks the user for a new module and interface.
 */
static void switch_module(app_context_t *ctx);

void cli(app_context_t *ctx)
{
	while (!atomic_load(&runtime_events->shutdown_requested)) {
		char cmd[256] = {0};
		if (read_line("ebpf-packet-loss-emulator> ", cmd, sizeof(cmd)))
			return;

		if (atomic_load(&runtime_events->module_switch_requested)) {
			atomic_store(&runtime_events->module_switch_requested, false);
			switch_module(ctx);
			continue;
		}

		if (cmd[0] != '\0')
			handle_input(ctx, cmd);
	}
}

void handle_input(app_context_t *ctx, const char *line)
{
	char **args = strsplit(line, ' ', 0);
	if (!args || !args[0]) {
		strsplit_free(args);
		return;
	}

	const command_t *command = NULL;
	for (size_t i = 0; i < sizeof(COMMANDS) / sizeof(COMMANDS[0]); i++) {
		if (strcmp(args[0], COMMANDS[i].name) == 0)
			command = &COMMANDS[i];
	}

	if (!command)
		print(ERROR, "Unknown command: %s", args[0]);
	else if (is_help_flag(args))
		print(NULL, "%s", command->help);
	else
		command->run(ctx, args);

	strsplit_free(args);
}

int read_line(const char *prompt, char *buffer, size_t size)
{
	if (!buffer || size == 0)
		return 1;

	buffer[0] = '\0';

	fflush(stdout);
	char *line = readline(prompt ? prompt : "");

	if (!line) {
		atomic_store(&runtime_events->shutdown_requested, true);
		return 1;
	}

	if (line[0] != '\0') {
		const HIST_ENTRY *last = history_get(history_length);

		if (!last || strcmp(last->line, line) != 0)
			add_history(line);
	}

	snprintf(buffer, size, "%s", line);
	free(line);
	return 0;
}

static bool is_help_flag(char **args)
{
	return args[1] && (strcmp(args[1], "--help") == 0 || strcmp(args[1], "-h") == 0);
}

static void switch_module(app_context_t *ctx)
{
	if (ctx->bpf.module_name[0] != '\0')
		unload_module_command(ctx, NULL);

	clear_screen_command(ctx, NULL);
	list_modules_command(ctx, NULL);

	char module_name[256];
	read_line("Select one of the available modules: ", module_name, sizeof(module_name));
	if (module_name[0] == '\0') {
		print(WARNING, "No module name entered. Please try again.");
		return;
	}

	char interface_name[256];
	read_line("Enter the interface name to attach to (e.g., eth0): ", interface_name, sizeof(interface_name));
	if (interface_name[0] == '\0') {
		print(WARNING, "No interface name entered. Please try again.");
		return;
	}

	char *args[] = {"load", "--module", module_name, "--interface", interface_name, NULL};
	load_module_command(ctx, args);
}

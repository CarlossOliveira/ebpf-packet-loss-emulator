#include "app_context.h"

#include "cleanup.h"
#include "setup.h"

#include "cli.h"
#include "clear.h"
#include "help.h"

#include "parsing.h"
#include "reporting.h"

#include "io_utils.h"
#include "privilege_utils.h"
#include "string_utils.h"

#include <libgen.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

runtime_events_t *runtime_events;

/**
 * @brief Redirects stdout to a file, creating its directory if needed.
 *
 * @return 0 on success, -1 on failure.
 */
static int redirect_stdout(const char *path);

/**
 * @brief Runs a ';'-separated list of commands and returns.
 *
 * @return 0 on success, -1 if the list cannot be parsed.
 */
static int run_batch(app_context_t *ctx, const char *commands);

int main(const int argc, const char *argv[])
{
	main_options_t options;
	if (parse_main_args(argc, argv, &options) != 0)
		return 1;

	if (options.help) {
		help_command(NULL, NULL);
		return 0;
	}

	if (require_root() != 0) {
		print(ERROR, "This program must be run as root");
		return 1;
	}

	if (options.dump_path && redirect_stdout(options.dump_path) != 0)
		return 1;

	app_context_t *ctx = setup();
	if (ctx == NULL) {
		print(ERROR, "Setup failed");
		return 1;
	}

	if (options.run_commands) {
		if (run_batch(ctx, options.run_commands) != 0) {
			cleanup(ctx);
			return 1;
		}
	} else {
		clear_screen_command(ctx, NULL);
		cli(ctx);
	}

	if (ctx->bpf.maps.stats_map_fd >= 0)
		dump_stats(ctx);

	if (cleanup(ctx) != 0 || (options.dump_path && fclose(stdout) != 0)) {
		print(ERROR, "Cleanup failed");
		return 1;
	}

	print(SUCCESS, "Exited successfully");
	return 0;
}

static int redirect_stdout(const char *path)
{
	char directory[PATH_MAX];
	snprintf(directory, sizeof(directory), "%s", path);

	const char *parent = dirname(directory);
	if (strcmp(parent, ".") != 0 && make_path(parent) == -1) {
		print(ERROR, "Failed to create directories for dump file");
		return -1;
	}

	FILE *dump_file = fopen(path, "w");
	if (!dump_file) {
		print(ERROR, "Failed to open dump file");
		return -1;
	}

	int status = dup2(fileno(dump_file), STDOUT_FILENO) < 0 ? -1 : 0;
	fclose(dump_file);

	if (status != 0)
		print(ERROR, "Failed to redirect output to dump file");

	return status;
}

static int run_batch(app_context_t *ctx, const char *commands)
{
	char **list = strsplit(commands, ';', 0);
	if (!list) {
		print(ERROR, "Failed to parse command");
		return -1;
	}

	for (int i = 0; list[i] != NULL; i++)
		handle_input(ctx, list[i]);

	strsplit_free(list);
	return 0;
}

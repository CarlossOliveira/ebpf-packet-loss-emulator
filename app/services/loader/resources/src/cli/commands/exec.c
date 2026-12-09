#include "exec.h"

#include "io_utils.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>

/**
 * @brief Joins the arguments after the command name with spaces.
 *
 * @return 0 on success, -1 if the result does not fit in the buffer.
 */
static int join_arguments(char **args, char *buffer, size_t size);

void exec_command(app_context_t *ctx, char **args)
{
	(void)ctx;

	char buffer[1024];
	if (join_arguments(args, buffer, sizeof(buffer)) != 0) {
		print(ERROR, "Command is too long");
		return;
	}

	// ponytail: runs through the shell by design; the user is already root in this CLI.
	int ret = system(buffer); // NOLINT(bugprone-command-processor,cert-env33-c)
	if (ret == -1)
		print(ERROR, "Failed to execute command: %s", strerror(errno));
	else if (WIFEXITED(ret) && WEXITSTATUS(ret) != 0)
		print(ERROR, "Command exited with status %d", WEXITSTATUS(ret));
	else if (WIFSIGNALED(ret))
		print(ERROR, "Command terminated by signal %d", WTERMSIG(ret));
}

static int join_arguments(char **args, char *buffer, size_t size)
{
	size_t offset = 0;
	buffer[0] = '\0';

	for (int i = 1; args[i]; i++) {
		int written = snprintf(buffer + offset, size - offset, "%s%s", args[i], args[i + 1] ? " " : "");

		if (written < 0 || (size_t)written >= size - offset)
			return -1;

		offset += (size_t)written;
	}

	return 0;
}

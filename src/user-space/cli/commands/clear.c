#include "clear.h"

#include "io_utils.h"

#include <stdlib.h>

void clear_screen_command(app_context_t *ctx, char **args)
{
	(void)ctx;
	(void)args;

	if (system("clear") == -1)
		print(ERROR, "Failed to clear terminal screen.");

	print(NULL, "Press Ctrl+C to exit, Ctrl+\\ to change/load module or help for more information.");
}

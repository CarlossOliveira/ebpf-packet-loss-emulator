#include "clear.h"

#include "io_utils.h"

#include <stdio.h>

void clear_screen_command(app_context_t *ctx, char **args)
{
	(void)ctx;
	(void)args;

	// ANSI "cursor home" and "erase display"; no shell is needed for that.
	fputs("\033[H\033[2J", stdout);
	fflush(stdout);

	print(NULL, "Press Ctrl+C to exit, Ctrl+\\ to change/load module or help for more information.");
}

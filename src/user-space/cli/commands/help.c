#include "help.h"

void help_command(app_context_t *ctx, char **args)
{
	(void)ctx;
	(void)args;

	print(NULL, HELP_MESSAGE);
}

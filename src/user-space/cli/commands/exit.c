#include "exit.h"

void exit_command(app_context_t *ctx, char **args)
{
	(void)ctx;
	(void)args;

	atomic_store(&runtime_events->shutdown_requested, true);
}

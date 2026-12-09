#include "stats.h"

#include "reporting.h"

#include "io_utils.h"

// The signature is shared by every command handler, so ctx cannot be const here.
// cppcheck-suppress constParameterPointer
void stats_command(app_context_t *ctx, char **args)
{
	(void)args;

	if (ctx->bpf.module_name[0] == '\0') {
		print(WARNING, "No module loaded");
		return;
	}

	dump_stats(ctx);
}

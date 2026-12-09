#include "unload.h"

#include "bpf_manager.h"
#include "reporting.h"

#include "io_utils.h"

void unload_module_command(app_context_t *ctx, char **args)
{
	(void)args;

	if (ctx->bpf.module_name[0] == '\0') {
		print(WARNING, "No module loaded");
		return;
	}

	dump_stats(ctx);

	if (unload_bpf_module(ctx) != 0)
		print(ERROR, "Failed to unload module: %s", ctx->bpf.module_name);
	else
		print(SUCCESS, "Module '%s' unloaded successfully", ctx->bpf.module_name);

	ctx->bpf.module_name[0] = '\0';
}

#include "cleanup.h"

#include "app_context.h"

#include "bpf_manager.h"

#include <stdlib.h>

int cleanup(app_context_t *ctx)
{
	int status = 0;

	if (ctx->bpf.object)
		status = unload_bpf_module(ctx);

	free(ctx);

	return status;
}

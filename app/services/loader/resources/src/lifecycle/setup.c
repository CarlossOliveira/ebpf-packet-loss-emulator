#include "setup.h"

#include "app_context.h"

#include "io_utils.h"

#include <bpf/libbpf.h>
#include <stdlib.h>
#include <readline/readline.h>
#include <signal.h>
#include <linux/if_link.h>

/**
 * @brief Sets up signal handling for the application.
 */
static void signal_setup(void);

/**
 * @brief Signal handler function.
 *
 * @param signum The signal number.
 */
static void signal_handler(int signum);

app_context_t *setup(void)
{
	signal_setup();
	rl_catch_signals = 0; // Disable readline's default signal handling

#ifndef DEBUG
	libbpf_set_print(NULL);
#endif

	app_context_t *ctx = calloc(1, sizeof(app_context_t));
	if (!ctx) {
		print(ERROR, "Failed to allocate app context");
		return NULL;
	}

	ctx->bpf.maps.stats_map_fd = -1;
	ctx->bpf.maps.config_map_fd = -1;

	ctx->interface.default_tc_attach_points = BPF_TC_INGRESS;
	ctx->interface.default_xdp_attach_point = XDP_FLAGS_SKB_MODE;

	runtime_events = calloc(1, sizeof(runtime_events_t));
	if (!runtime_events) {
		print(ERROR, "Failed to allocate runtime_events");
		free(ctx);
		return NULL;
	}
	atomic_store(&runtime_events->shutdown_requested, false);
	atomic_store(&runtime_events->module_switch_requested, false);

	return ctx;
}

static void signal_setup(void)
{
	struct sigaction sa = {0};

	sa.sa_handler = signal_handler;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;

	if (sigaction(SIGINT, &sa, NULL) == -1 || sigaction(SIGQUIT, &sa, NULL) == -1 ||
	    sigaction(SIGTERM, &sa, NULL) == -1) {
		print(ERROR, "Failed to set signal handler");
	}
}

static void signal_handler(int signum)
{
	if (signum == SIGINT || signum == SIGTERM) {
		atomic_store(&runtime_events->shutdown_requested, true);
	} else if (signum == SIGQUIT && !atomic_load(&runtime_events->module_switch_requested)) {
		atomic_store(&runtime_events->module_switch_requested, true);
	}

	// Makes a blocked readline() return; the loops then check the flags above.
	rl_done = 1;
}

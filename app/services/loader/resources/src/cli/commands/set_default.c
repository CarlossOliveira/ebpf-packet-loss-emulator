#include "set_default.h"

#include "parsing.h"

#include "io_utils.h"

#include <bpf/libbpf.h>
#include <linux/if_link.h>
#include <string.h>

/**
 * @brief Restores the default attachment points to TC ingress and XDP generic mode.
 */
static void reset_default_attach_points(app_context_t *ctx);

void set_default_command(app_context_t *ctx, char **args)
{
	interface_context_t *interface = &ctx->interface;

	if (!args[1]) {
		print(ERROR, "Missing default type. Valid types are 'interface', 'attachment-point', and 'clear'.");
		return;
	}

	if (strcmp(args[1], "interface") == 0) {
		if (!args[2]) {
			interface->default_interface_name[0] = '\0';
			print(NULL, "Default interface cleared.");
		} else if (strlen(args[2]) >= sizeof(interface->default_interface_name)) {
			print(ERROR, "Interface name is too long");
		} else {
			snprintf(interface->default_interface_name, sizeof(interface->default_interface_name), "%s",
				 args[2]);
		}
	} else if (strcmp(args[1], "attachment-point") == 0) {
		if (!args[2]) {
			reset_default_attach_points(ctx);
			print(NULL, "Default attachment points cleared.");
		} else {
			int tc_points;
			int xdp_mode;

			if (parse_attach_points(args[2], &tc_points, &xdp_mode) == 0) {
				interface->default_tc_attach_points = tc_points;
				interface->default_xdp_attach_point = xdp_mode;
			}
		}
	} else if (strcmp(args[1], "clear") == 0) {
		interface->default_interface_name[0] = '\0';
		reset_default_attach_points(ctx);
		print(NULL, "All default values cleared.");
	} else {
		print(ERROR, "Unknown default type: %s. Valid types are 'interface', 'attachment-point', and 'clear'.",
		      args[1]);
	}
}

static void reset_default_attach_points(app_context_t *ctx)
{
	ctx->interface.default_tc_attach_points = BPF_TC_INGRESS;
	ctx->interface.default_xdp_attach_point = XDP_FLAGS_SKB_MODE;
}

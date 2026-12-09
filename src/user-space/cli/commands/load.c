#include "load.h"

#include "bpf_manager.h"
#include "configuration.h"
#include "parsing.h"

#include "io_utils.h"

#include <stdio.h>
#include <string.h>

/**
 * @brief Resolves the attachment points and interface from the options or the defaults.
 *
 * @return 0 on success, -1 on invalid options.
 */
static int apply_interface_options(app_context_t *ctx, const load_options_t *options);

/**
 * @brief Loads the module, attaches it and reads its configuration keys.
 */
static void activate_module(app_context_t *ctx, const char *module_name);

void load_module_command(app_context_t *ctx, char **args)
{
	if (ctx->bpf.module_name[0] != '\0') {
		print(WARNING, "A module is already loaded: %s. Unload it first before loading a new one.",
		      ctx->bpf.module_name);
		return;
	}

	load_options_t options;
	if (parse_load_args(args, &options) != 0)
		return;

	if (!is_valid_module_name(options.module)) {
		print(ERROR, "A valid module name is required (letters, digits, '_' and '-'). Usage: load --module "
			     "\"<module_name>\" --interface \"<interface_name>\"");
		return;
	}

	if (apply_interface_options(ctx, &options) != 0)
		return;

	activate_module(ctx, options.module);
}

static int apply_interface_options(app_context_t *ctx, const load_options_t *options)
{
	interface_context_t *interface = &ctx->interface;
	const char *name = options->interface[0] != '\0' ? options->interface : interface->default_interface_name;

	if (name[0] == '\0') {
		print(ERROR, "An interface is required. Usage: load --module \"<module_name>\" --interface "
			     "\"<interface_name>\"");
		return -1;
	}

	if (options->attach_points[0] != '\0') {
		if (parse_attach_points(options->attach_points, &interface->tc_attach_points,
					&interface->xdp_attach_point) != 0)
			return -1;
	} else {
		interface->tc_attach_points = interface->default_tc_attach_points;
		interface->xdp_attach_point = interface->default_xdp_attach_point;
	}

	snprintf(interface->name, sizeof(interface->name), "%s", name);
	return 0;
}

static void activate_module(app_context_t *ctx, const char *module_name)
{
	snprintf(ctx->bpf.module_name, sizeof(ctx->bpf.module_name), "%s", module_name);

	if (load_bpf_module(ctx) == NULL) {
		print(ERROR, "Failed to attach module: %s", module_name);
		ctx->bpf.module_name[0] = '\0';
		return;
	}

	print(SUCCESS, "Module '%s' loaded successfully", ctx->bpf.module_name);

	char path[512];
	if (build_path(path, sizeof(path), BPF_OBJECT_DIR, module_name, ".bpf.o") != 0 ||
	    read_config_keys(path, ctx->bpf.config_keys, MAX_CONFIG_ENTRIES) < 0) {
		print(WARNING, "No config keys found in the eBPF object. Make sure to define a .config_keys "
			       "section in your eBPF C code if you want to use dynamic configuration.");
	}
}

#include "parsing.h"

#include "io_utils.h"
#include "string_utils.h"

#include <bpf/libbpf.h>
#include <ctype.h>
#include <errno.h>
#include <linux/if_link.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Copies a value into a fixed buffer and fails if it does not fit.
 *
 * @return 0 on success, -1 if the value is too long.
 */
static int copy_option(char *destination, size_t size, const char *value);

/**
 * @brief Applies one attachment point name to the TC and XDP results.
 *
 * @return 1 if the name selected an XDP mode, 0 for a TC point, -1 if the name is unknown.
 */
static int apply_attach_point(const char *name, int *tc_points, int *xdp_mode);

int parse_attach_points(const char *raw, int *tc_points, int *xdp_mode)
{
	if (!raw || !tc_points || !xdp_mode)
		return -1;

	char **names = strsplit(raw, '|', 0);
	if (!names) {
		print(ERROR, "Failed to split attachment point");
		return -1;
	}

	int tc = 0;
	int xdp = 0;
	int xdp_modes = 0;
	for (int i = 0; names[i]; i++) {
		remove_char(names[i], ' ');

		int kind = apply_attach_point(names[i], &tc, &xdp);
		if (kind < 0) {
			print(WARNING, "Invalid attachment point: %s. Skipping...", names[i]);
			continue;
		}

		xdp_modes += kind;
		if (xdp_modes > 1) {
			print(ERROR, "Multiple XDP attachment modes specified. Please "
				     "specify only one of: generic, driver, offload.");
			strsplit_free(names);
			return -1;
		}
	}

	strsplit_free(names);
	*tc_points = tc;
	*xdp_mode = xdp;
	return 0;
}

bool is_valid_module_name(const char *name)
{
	if (!name || name[0] == '\0')
		return false;

	for (size_t i = 0; name[i] != '\0'; i++) {
		unsigned char c = (unsigned char)name[i];

		if (!isalnum(c) && c != '_' && c != '-')
			return false;
	}

	return true;
}

int parse_u64(const char *text, uint64_t *value)
{
	if (!text || !value || text[0] == '\0' || !isdigit((unsigned char)text[0]))
		return -1;

	char *end = NULL;
	errno = 0;
	unsigned long long parsed = strtoull(text, &end, 10);

	if (errno == ERANGE || *end != '\0') {
		errno = 0;
		return -1;
	}

	*value = parsed;
	return 0;
}

int parse_load_args(char **args, load_options_t *options)
{
	if (!args || !options)
		return -1;

	memset(options, 0, sizeof(*options));

	bool has_module = false;
	bool has_interface = false;
	bool has_attach_points = false;

	for (int i = 1; args[i]; i += 2) {
		const char *option = args[i];
		const char *value = args[i + 1];

		if (strcmp(option, "--attachment-point") == 0 || strcmp(option, "-a") == 0) {
			if (!value || has_attach_points ||
			    copy_option(options->attach_points, sizeof(options->attach_points), value) != 0) {
				print(ERROR, "Missing, repeated or too long attachment point value");
				return -1;
			}
			has_attach_points = true;
		} else if (strcmp(option, "--module") == 0 || strcmp(option, "-m") == 0) {
			if (!value || has_module || copy_option(options->module, sizeof(options->module), value) != 0) {
				print(ERROR, "Missing, repeated or too long module name");
				return -1;
			}
			has_module = true;
		} else if (strcmp(option, "--interface") == 0 || strcmp(option, "-i") == 0) {
			if (!value || has_interface ||
			    copy_option(options->interface, sizeof(options->interface), value) != 0) {
				print(ERROR, "Missing, repeated or invalid interface name");
				return -1;
			}
			has_interface = true;
		} else {
			print(ERROR, "Unknown argument: %s.", option);
			return -1;
		}
	}

	return 0;
}

int parse_main_args(int argc, const char *argv[], main_options_t *options)
{
	if (!argv || !options)
		return -1;

	memset(options, 0, sizeof(*options));

	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
			options->help = true;
		} else if (strcmp(argv[i], "--run") == 0 || strcmp(argv[i], "-r") == 0) {
			if (i + 1 >= argc) {
				print(ERROR, "Missing value for %s", argv[i]);
				return -1;
			}
			options->run_commands = argv[++i];
		} else if (strcmp(argv[i], "--dump") == 0 || strcmp(argv[i], "-d") == 0) {
			if (i + 1 >= argc) {
				print(ERROR, "Missing value for %s", argv[i]);
				return -1;
			}
			options->dump_path = argv[++i];
		} else {
			print(ERROR, "Unknown argument: %s", argv[i]);
			return -1;
		}
	}

	return 0;
}

static int copy_option(char *destination, size_t size, const char *value)
{
	if (snprintf(destination, size, "%s", value) >= (int)size)
		return -1;

	return 0;
}

static int apply_attach_point(const char *name, int *tc_points, int *xdp_mode)
{
	if (strcmp(name, "ingress") == 0 || strcmp(name, "BPF_TC_INGRESS") == 0) {
		*tc_points |= BPF_TC_INGRESS;
		return 0;
	}
	if (strcmp(name, "egress") == 0 || strcmp(name, "BPF_TC_EGRESS") == 0) {
		*tc_points |= BPF_TC_EGRESS;
		return 0;
	}
	if (strcmp(name, "offload") == 0 || strcmp(name, "XDP_FLAGS_HW_MODE") == 0) {
		*xdp_mode |= XDP_FLAGS_HW_MODE;
		return 1;
	}
	if (strcmp(name, "driver") == 0 || strcmp(name, "XDP_FLAGS_DRV_MODE") == 0) {
		*xdp_mode |= XDP_FLAGS_DRV_MODE;
		return 1;
	}
	if (strcmp(name, "generic") == 0 || strcmp(name, "XDP_FLAGS_SKB_MODE") == 0) {
		*xdp_mode |= XDP_FLAGS_SKB_MODE;
		return 1;
	}

	return -1;
}

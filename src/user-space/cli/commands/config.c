#include "config.h"

#include "parsing.h"

#include "io_utils.h"
#include "string_utils.h"

#include <bpf/bpf.h>
#include <string.h>

/**
 * @brief Checks whether the loaded module declares a configuration key.
 */
static bool is_known_key(const app_context_t *ctx, const char *key);

/**
 * @brief Prints the configuration keys declared by the loaded module.
 */
static void print_valid_keys(const app_context_t *ctx);

void config_module_command(app_context_t *ctx, char **args)
{
	if (ctx->bpf.module_name[0] == '\0') {
		print(WARNING, "No module loaded");
		return;
	}

	if (!args[1]) {
		print(ERROR, "Missing parameter. Usage: config <key>=<value>");
		return;
	}

	for (int arg = 1; args[arg]; arg++) {
		char **kv = strsplit(args[arg], '=', 2);

		if (!kv || !kv[0] || !kv[1]) {
			print(ERROR, "Invalid parameter format: Expected key=value, got %s", args[arg]);
			strsplit_free(kv);
			continue;
		}

		uint64_t value;
		if (!is_known_key(ctx, kv[0])) {
			print(ERROR, "Unknown config key: %s", kv[0]);
			print_valid_keys(ctx);
		} else if (parse_u64(kv[1], &value) != 0) {
			print(ERROR, "Invalid value for '%s': expected a non-negative integer, got '%s'", kv[0], kv[1]);
		} else {
			// The map compares all CONFIG_KEY_SIZE bytes, so the key must be zero-padded.
			char key[CONFIG_KEY_SIZE] = {0};
			snprintf(key, sizeof(key), "%s", kv[0]);

			if (bpf_map_update_elem(ctx->bpf.maps.config_map_fd, key, &value, BPF_ANY) != 0)
				print(ERROR, "Failed to update config param '%s'", kv[0]);
			else
				print(SUCCESS, "Parameter '%s' updated to %lu", kv[0], (unsigned long)value);
		}

		strsplit_free(kv);
	}
}

static bool is_known_key(const app_context_t *ctx, const char *key)
{
	for (int i = 0; i < MAX_CONFIG_ENTRIES && ctx->bpf.config_keys[i][0] != '\0'; i++) {
		if (strcmp(ctx->bpf.config_keys[i], key) == 0)
			return true;
	}

	return false;
}

static void print_valid_keys(const app_context_t *ctx)
{
	print(NULL, "        Valid config options:");
	for (int i = 0; i < MAX_CONFIG_ENTRIES && ctx->bpf.config_keys[i][0] != '\0'; i++)
		print(NULL, "          - %s", ctx->bpf.config_keys[i]);
}

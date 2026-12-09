#include "list.h"

#include "io_utils.h"

#include <dirent.h>
#include <string.h>

/**
 * @brief Prints the name of every eBPF object file in a directory, without the suffix.
 *
 * @return 0 on success, 1 if the directory cannot be opened.
 */
static int list_modules_in(const char *directory);

void list_modules_command(app_context_t *ctx, char **args)
{
	(void)ctx;
	(void)args;

	print(NULL, "Available eBPF modules:");
	if (list_modules_in(BPF_OBJECT_DIR) != 0)
		print(ERROR, "Failed to list BPF modules");
}

static int list_modules_in(const char *directory)
{
	DIR *dir = opendir(directory);
	if (!dir) {
		print(ERROR, "Failed to open directory %s", directory);
		return 1;
	}

	const struct dirent *entry;
	while ((entry = readdir(dir)) != NULL) {
		if (entry->d_type != DT_REG)
			continue;

		char name[256];
		snprintf(name, sizeof(name), "%s", entry->d_name);

		char *suffix = strstr(name, ".bpf.o");
		if (!suffix)
			continue;

		*suffix = '\0';
		print(NULL, "-> %s", name);
	}

	closedir(dir);
	return 0;
}

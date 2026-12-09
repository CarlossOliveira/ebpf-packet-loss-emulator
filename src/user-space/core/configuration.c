#include "configuration.h"

#include "elf_utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int read_config_keys(const char *object_path, char (*keys)[CONFIG_KEY_SIZE], size_t max_keys)
{
	memset(keys, 0, max_keys * CONFIG_KEY_SIZE);

	size_t size = 0;
	char *section = read_elf_section(object_path, ".config_keys", &size);
	if (!section)
		return -1;

	size_t available = size / CONFIG_KEY_SIZE;
	size_t count = 0;
	while (count < available && count < max_keys && section[count * CONFIG_KEY_SIZE] != '\0') {
		snprintf(keys[count], CONFIG_KEY_SIZE, "%.*s", CONFIG_KEY_SIZE - 1,
			 section + (count * CONFIG_KEY_SIZE));
		count++;
	}

	free(section);
	return (int)count;
}

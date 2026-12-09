#ifndef CONFIGURATION_H
#define CONFIGURATION_H

#include "common.h"

#include <stddef.h>

/**
 * @brief Reads the configuration key names declared in the '.config_keys' section of a module.
 *
 * At most max_keys names are read; the rest of the section is ignored.
 *
 * @param object_path The path to the module's eBPF object file.
 * @param keys Receives the key names, each zero-terminated. Unused entries are emptied.
 * @param max_keys The number of entries in keys.
 * @return The number of keys read, or -1 if the object has no '.config_keys' section.
 */
int read_config_keys(const char *object_path, char (*keys)[CONFIG_KEY_SIZE], size_t max_keys);

#endif // !CONFIGURATION_H

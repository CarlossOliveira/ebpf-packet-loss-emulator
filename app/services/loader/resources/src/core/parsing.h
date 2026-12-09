#ifndef PARSING_H
#define PARSING_H

#include <net/if.h>
#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Options accepted by the 'load' command.
 */
typedef struct {
	char module[256];	  /**< Module name; empty if not given. */
	char interface[IFNAMSIZ]; /**< Interface name; empty if not given. */
	char attach_points[40];	  /**< Raw attachment points; empty if not given. */
} load_options_t;

/**
 * @brief Options accepted on the program command line.
 */
typedef struct {
	const char *run_commands; /**< Commands for --run, or NULL. */
	const char *dump_path;	  /**< File for --dump, or NULL. */
	bool help;		  /**< True if --help was given. */
} main_options_t;

/**
 * @brief Parses a raw attachment point string such as "ingress|egress" or "generic".
 *
 * Unknown names are skipped with a warning.
 *
 * @param raw The raw string, with points separated by '|'.
 * @param tc_points Receives the TC attachment points (BPF_TC_INGRESS and BPF_TC_EGRESS flags).
 * @param xdp_mode Receives the XDP flags, or 0 if no XDP mode was given.
 * @return 0 on success, -1 if the string is invalid or names more than one XDP mode.
 */
int parse_attach_points(const char *raw, int *tc_points, int *xdp_mode);

/**
 * @brief Checks that a module name only has letters, digits, '_' and '-'.
 *
 * @param name The module name to check.
 * @return true if the name is safe to use as a file name inside the module directory.
 */
bool is_valid_module_name(const char *name);

/**
 * @brief Parses an unsigned decimal number and rejects empty, negative or malformed text.
 *
 * @param text The text to parse.
 * @param value Receives the parsed value.
 * @return 0 on success, -1 on invalid text or overflow.
 */
int parse_u64(const char *text, uint64_t *value);

/**
 * @brief Parses the arguments of the 'load' command.
 *
 * @param args The NULL-terminated argument array, starting with the command name.
 * @param options Receives the parsed options.
 * @return 0 on success, -1 on a missing value, an unknown or repeated option.
 */
int parse_load_args(char **args, load_options_t *options);

/**
 * @brief Parses the program command line.
 *
 * @param argc The argument count.
 * @param argv The arguments, starting with the program name.
 * @param options Receives the parsed options.
 * @return 0 on success, -1 on a missing value or an unknown argument.
 */
int parse_main_args(int argc, const char *argv[], main_options_t *options);

#endif // !PARSING_H

#ifndef ELF_UTILS_H
#define ELF_UTILS_H

#include <stddef.h>

/**
 * @brief Reads the data of a specific section from an ELF file.
 *
 * @param filename The path to the ELF file.
 * @param section_name The name of the section to read.
 * @param section_size A pointer to store the size of the read section.
 * @return A pointer to the allocated memory containing the section data, or NULL on failure.
 */
void *read_elf_section(const char *filename, const char *section_name, size_t *section_size);

#endif // !ELF_UTILS_H

#ifndef BPF_MANAGER_H
#define BPF_MANAGER_H

#include "app_context.h"

/**
 * @brief Loads the eBPF module named in the application context, attaches it to the selected interface and opens
 * its maps.
 *
 * The module name must already be validated.
 *
 * @param ctx A pointer to the application context containing the BPF and interface information.
 * @return A pointer to the loaded eBPF object on success, or NULL on failure.
 */
struct bpf_object *load_bpf_module(app_context_t *ctx);

/**
 * @brief Unloads the current eBPF module, detaches it from the interface and forgets its map file descriptors.
 *
 * Only the filters attached by this program are removed; other tc filters on the interface stay untouched.
 *
 * @param ctx A pointer to the application context containing the BPF and interface information.
 * @return 0 on success, -1 on failure.
 */
int unload_bpf_module(app_context_t *ctx);

#endif // !BPF_MANAGER_H

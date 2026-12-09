/**
 * @brief Maps and constants shared by every kernel-space eBPF module.
 */
#ifndef BPF_MAPS_H
#define BPF_MAPS_H

#include "common.h"

#include "vmlinux.h"
#include <bpf/bpf_helpers.h>

#define TC_ACT_OK 0
#define TC_ACT_SHOT 2

/**
 * @brief Per-CPU counters, so concurrent packets never overwrite each other's updates.
 */
struct {
	__uint(type, BPF_MAP_TYPE_PERCPU_ARRAY);
	__uint(max_entries, STATS_ENTRIES);
	__type(key, __u32);
	__type(value, __u64);
} stats_map SEC(".maps");

/**
 * @brief Map for storing configuration values, keyed by a zero-padded name.
 */
struct {
	__uint(type, BPF_MAP_TYPE_HASH);
	__uint(max_entries, MAX_CONFIG_ENTRIES + 1);
	__type(key, char[CONFIG_KEY_SIZE]);
	__type(value, __u64);
} config_map SEC(".maps");

#endif // !BPF_MAPS_H

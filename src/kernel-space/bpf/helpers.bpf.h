#ifndef HELPERS_BPF_H
#define HELPERS_BPF_H

#include "bpf_maps.h"

#include <bpf/bpf_helpers.h>

/**
 * @brief Adds a value to a statistics counter of the current CPU.
 *
 * @param key The counter to update (PACKETS_PROCESSED, PACKETS_DROPPED or TOTAL_EXECUTION_TIME).
 * @param delta The amount to add.
 */
static __always_inline void add_stat(__u32 key, __u64 delta)
{
	__u64 *value = bpf_map_lookup_elem(&stats_map, &key);

	if (value)
		*value += delta;
}

/**
 * @brief Retrieves a value from the config map for a given key.
 *
 * @param key The zero-padded key of the config entry.
 * @return The value associated with the key, or 0 if not found.
 */
static __always_inline __u64 get_config_value(const char key[CONFIG_KEY_SIZE])
{
	__u64 *config_value = bpf_map_lookup_elem(&config_map, key);

	if (!config_value)
		return 0;

	return *config_value;
}

/**
 * @brief Decides whether the current packet is dropped, using the configured loss percentage.
 *
 * @return 1 to drop the packet, 0 to let it pass.
 */
static __always_inline int bernoulli_should_drop(void)
{
	char key[CONFIG_KEY_SIZE] = PACKET_LOSS_KEY;
	__u64 percentage = get_config_value(key);

	if (percentage > 100)
		percentage = 100;

	return (bpf_get_prandom_u32() % 100) < percentage;
}

/**
 * @brief Records one handled packet and the time spent deciding its fate.
 *
 * @param dropped Whether the packet was dropped.
 * @param start_ns Timestamp taken when the handler started.
 */
static __always_inline void record_packet(int dropped, __u64 start_ns)
{
	if (dropped)
		add_stat(PACKETS_DROPPED, 1);

	add_stat(PACKETS_PROCESSED, 1);
	add_stat(TOTAL_EXECUTION_TIME, bpf_ktime_get_ns() - start_ns);
}

#endif // !HELPERS_BPF_H

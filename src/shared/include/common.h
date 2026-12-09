/**
 * @brief Definitions shared by the user-space loader and the eBPF modules.
 */
#ifndef COMMON_H
#define COMMON_H

#define PACKETS_PROCESSED 0
#define PACKETS_DROPPED 1
#define TOTAL_EXECUTION_TIME 2
#define STATS_ENTRIES 3

#define MAX_CONFIG_ENTRIES 10
#define CONFIG_KEY_SIZE 64

#define PACKET_LOSS_KEY "packet_loss_percentage"

#endif // !COMMON_H

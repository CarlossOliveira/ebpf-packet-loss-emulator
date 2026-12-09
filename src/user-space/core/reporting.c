#include "reporting.h"

#include "app_context.h"

#include "io_utils.h"
#include "time_utils.h"

#include <bpf/bpf.h>
#include <bpf/libbpf.h>
#include <inttypes.h>
#include <libgen.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Counters read from the stats map, already summed across CPUs.
 */
typedef struct {
	uint64_t packets_processed;
	uint64_t packets_dropped;
	uint64_t total_execution_time;
} stats_t;

/**
 * @brief Reads every counter of the stats map.
 *
 * @param map_fd The file descriptor of the per-CPU stats map.
 * @param stats Receives the counters; they stay 0 if a read fails.
 * @return 0 on success, -1 on failure.
 */
static int read_stats(int map_fd, stats_t *stats);

/**
 * @brief Writes the human-readable report into a buffer.
 */
static void format_stats_text(const stats_t *stats, const char *module, const char *time, char *buffer, size_t size);

/**
 * @brief Writes the JSON log line into a buffer.
 */
static void format_stats_json(const stats_t *stats, const char *module, const char *time, char *buffer, size_t size);

/**
 * @brief Appends one line to a log file and creates its directory if needed.
 *
 * @return 0 on success, -1 on failure.
 */
static int append_log_line(const char *path, const char *line);

int dump_stats(const app_context_t *ctx)
{
	if (ctx->bpf.maps.stats_map_fd < 0) {
		print(WARNING, "Stats map not available");
		return 1;
	}
	if (ctx->bpf.module_name[0] == '\0')
		return 1;

	stats_t stats = {0};
	if (read_stats(ctx->bpf.maps.stats_map_fd, &stats) != 0)
		print(WARNING, "Failed to read some statistics");

	char time_buffer[20];
	get_current_time(time_buffer, sizeof(time_buffer));

	char text[1024];
	format_stats_text(&stats, ctx->bpf.module_name, time_buffer, text, sizeof(text));
	printf("%s", BLUE);
	print(NULL, "%s", text);
	printf("%s", RESET);

	char json[1024];
	format_stats_json(&stats, ctx->bpf.module_name, time_buffer, json, sizeof(json));

	return append_log_line(LOG_FILE, json) == 0 ? 0 : 1;
}

static int read_stats(int map_fd, stats_t *stats)
{
	int cpus = libbpf_num_possible_cpus();
	if (cpus <= 0)
		return -1;

	uint64_t *per_cpu = calloc((size_t)cpus, sizeof(*per_cpu));
	if (!per_cpu)
		return -1;

	uint64_t *targets[] = {&stats->packets_processed, &stats->packets_dropped, &stats->total_execution_time};
	int keys[] = {PACKETS_PROCESSED, PACKETS_DROPPED, TOTAL_EXECUTION_TIME};
	int ret = 0;

	for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
		uint32_t key = (uint32_t)keys[i];

		if (bpf_map_lookup_elem(map_fd, &key, per_cpu) != 0) {
			ret = -1;
			continue;
		}

		for (int cpu = 0; cpu < cpus; cpu++)
			*targets[i] += per_cpu[cpu];
	}

	free(per_cpu);
	return ret;
}

static void format_stats_text(const stats_t *stats, const char *module, const char *time, char *buffer, size_t size)
{
	snprintf(buffer, size,
		 "---------- STATS ----------\n[%s]\nBPF Module: %s\nPackets processed: %" PRIu64
		 "\nPackets dropped: %" PRIu64 "\nTotal execution time: %" PRIu64 " ns\n---------------------------",
		 time, module, stats->packets_processed, stats->packets_dropped, stats->total_execution_time);
}

static void format_stats_json(const stats_t *stats, const char *module, const char *time, char *buffer, size_t size)
{
	snprintf(buffer, size,
		 "{\"module\":\"%s\",\"timestamp\":\"%s\",\"packets_processed\":%" PRIu64
		 ",\"packets_dropped\":%" PRIu64 ",\"total_execution_time\":%" PRIu64 "}",
		 module, time, stats->packets_processed, stats->packets_dropped, stats->total_execution_time);
}

static int append_log_line(const char *path, const char *line)
{
	char directory[PATH_MAX];
	snprintf(directory, sizeof(directory), "%s", path);

	if (make_path(dirname(directory)) != 0) {
		print(ERROR, "Failed to create log directory");
		return -1;
	}

	FILE *file = fopen(path, "a");
	if (!file) {
		print(ERROR, "Failed to open log file");
		return -1;
	}

	int ret = fprintf(file, "%s\n", line) < 0 ? -1 : 0;
	if (fclose(file) != 0)
		ret = -1;

	return ret;
}

/*
 * Runs each module through BPF_PROG_TEST_RUN and checks the drop rate and the counters.
 * Needs root (CAP_BPF and CAP_SYS_ADMIN).
 */
#include "test_helpers.h"

#include <bpf/bpf.h>
#include <bpf/libbpf.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "common.h"
#include <string.h>

#define RUNS 1000
#define TC_SHOT 2
#define XDP_DROP_CODE 1

static uint64_t read_counter(int stats_fd, uint32_t key)
{
	int cpus = libbpf_num_possible_cpus();
	uint64_t *values = calloc((size_t)cpus, sizeof(*values));
	uint64_t total = 0;

	CHECK(values != NULL);
	CHECK(bpf_map_lookup_elem(stats_fd, &key, values) == 0);
	for (int cpu = 0; cpu < cpus; cpu++)
		total += values[cpu];

	free(values);
	return total;
}

static void run_module(const char *file, uint64_t percentage, uint32_t drop_code)
{
	char path[256];
	snprintf(path, sizeof(path), "%s/%s", BPF_OBJECT_DIR, file);

	struct bpf_object *object = bpf_object__open_file(path, NULL);
	CHECK(object != NULL);
	CHECK(bpf_object__load(object) == 0);

	int prog_fd = bpf_program__fd(bpf_object__find_program_by_name(object, "packet_handler"));
	int config_fd = bpf_map__fd(bpf_object__find_map_by_name(object, "config_map"));
	int stats_fd = bpf_map__fd(bpf_object__find_map_by_name(object, "stats_map"));

	char key[CONFIG_KEY_SIZE] = {0};
	snprintf(key, sizeof(key), "%s", PACKET_LOSS_KEY);
	CHECK(bpf_map_update_elem(config_fd, key, &percentage, BPF_ANY) == 0);

	unsigned char packet[64] = {0};
	LIBBPF_OPTS(bpf_test_run_opts, opts, .data_in = packet, .data_size_in = sizeof(packet), .repeat = RUNS);
	CHECK(bpf_prog_test_run_opts(prog_fd, &opts) == 0);

	uint64_t processed = read_counter(stats_fd, PACKETS_PROCESSED);
	uint64_t dropped = read_counter(stats_fd, PACKETS_DROPPED);

	CHECK(processed == RUNS);
	if (percentage == 0) {
		CHECK(dropped == 0);
	} else if (percentage >= 100) {
		CHECK(dropped == RUNS);
		CHECK(opts.retval == drop_code);
	} else {
		// 1000 draws at 50 %: a deviation beyond 150 is about 9.5 standard deviations.
		CHECK(dropped > RUNS * percentage / 100 - 150 && dropped < RUNS * percentage / 100 + 150);
	}

	bpf_object__close(object);
}

int main(void)
{
	const char *files[] = {"tc_bernoulli.bpf.o", "xdp_bernoulli.bpf.o"};
	const uint32_t drop_codes[] = {TC_SHOT, XDP_DROP_CODE};

	libbpf_set_print(NULL);
	for (int i = 0; i < 2; i++) {
		run_module(files[i], 0, drop_codes[i]);
		run_module(files[i], 50, drop_codes[i]);
		run_module(files[i], 100, drop_codes[i]);
		run_module(files[i], 250, drop_codes[i]);
	}

	return 0;
}

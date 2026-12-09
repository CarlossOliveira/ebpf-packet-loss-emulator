#include "test_helpers.h"

#include "configuration.h"

#include <string.h>

#define MODULE_PATH BPF_OBJECT_DIR "/tc_bernoulli.bpf.o"

static void test_reads_declared_keys(void)
{
	char keys[MAX_CONFIG_ENTRIES][CONFIG_KEY_SIZE];

	CHECK(read_config_keys(MODULE_PATH, keys, MAX_CONFIG_ENTRIES) == 1);
	CHECK(strcmp(keys[0], PACKET_LOSS_KEY) == 0);
	CHECK(keys[1][0] == '\0');
}

static void test_never_exceeds_the_destination(void)
{
	char keys[1][CONFIG_KEY_SIZE];

	CHECK(read_config_keys(MODULE_PATH, keys, 0) == 0);
	CHECK(read_config_keys(MODULE_PATH, keys, 1) == 1);
}

static void test_missing_file(void)
{
	char keys[MAX_CONFIG_ENTRIES][CONFIG_KEY_SIZE];

	CHECK(read_config_keys("/nonexistent.bpf.o", keys, MAX_CONFIG_ENTRIES) == -1);
}

int main(void)
{
	test_reads_declared_keys();
	test_never_exceeds_the_destination();
	test_missing_file();
	return 0;
}

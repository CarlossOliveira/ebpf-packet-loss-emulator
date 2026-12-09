#include "test_helpers.h"

#include "parsing.h"

#include <bpf/libbpf.h>
#include <linux/if_link.h>
#include <string.h>

static void test_attach_points(void)
{
	int tc;
	int xdp;

	CHECK(parse_attach_points("ingress|egress", &tc, &xdp) == 0);
	CHECK(tc == (BPF_TC_INGRESS | BPF_TC_EGRESS) && xdp == 0);

	CHECK(parse_attach_points("generic", &tc, &xdp) == 0);
	CHECK(tc == 0 && xdp == XDP_FLAGS_SKB_MODE);

	CHECK(parse_attach_points("ingress | driver", &tc, &xdp) == 0);
	CHECK(tc == BPF_TC_INGRESS && xdp == XDP_FLAGS_DRV_MODE);

	CHECK(parse_attach_points("generic|driver", &tc, &xdp) == -1);
	CHECK(parse_attach_points("bogus", &tc, &xdp) == 0 && tc == 0 && xdp == 0);
}

static void test_module_names(void)
{
	CHECK(is_valid_module_name("tc_bernoulli"));
	CHECK(is_valid_module_name("xdp-bernoulli2"));
	CHECK(!is_valid_module_name(""));
	CHECK(!is_valid_module_name(NULL));
	CHECK(!is_valid_module_name("../../tmp/x"));
	CHECK(!is_valid_module_name("tc_bernoulli.bpf.o"));
}

static void test_parse_u64(void)
{
	uint64_t value = 0;

	CHECK(parse_u64("42", &value) == 0 && value == 42);
	CHECK(parse_u64("0", &value) == 0 && value == 0);
	CHECK(parse_u64("", &value) == -1);
	CHECK(parse_u64("abc", &value) == -1);
	CHECK(parse_u64("-1", &value) == -1);
	CHECK(parse_u64("12x", &value) == -1);
	CHECK(parse_u64("99999999999999999999999", &value) == -1);
}

static void test_load_args(void)
{
	load_options_t options;
	char *good[] = {"load", "-m", "tc_bernoulli", "--interface", "br0", "-a", "ingress", NULL};
	char *missing[] = {"load", "-m", NULL};
	char *repeated[] = {"load", "-m", "a", "-m", "b", NULL};
	char *unknown[] = {"load", "--bogus", "x", NULL};

	CHECK(parse_load_args(good, &options) == 0);
	CHECK(strcmp(options.module, "tc_bernoulli") == 0);
	CHECK(strcmp(options.interface, "br0") == 0);
	CHECK(strcmp(options.attach_points, "ingress") == 0);
	CHECK(parse_load_args(missing, &options) == -1);
	CHECK(parse_load_args(repeated, &options) == -1);
	CHECK(parse_load_args(unknown, &options) == -1);
}

static void test_main_args(void)
{
	main_options_t options;
	const char *run[] = {"emu", "--run", "list; exit", "-d", "out.txt"};
	const char *help[] = {"emu", "-h"};
	const char *dangling[] = {"emu", "-r"};
	const char *unknown[] = {"emu", "--nope"};

	CHECK(parse_main_args(5, run, &options) == 0);
	CHECK(strcmp(options.run_commands, "list; exit") == 0 && strcmp(options.dump_path, "out.txt") == 0);
	CHECK(!options.help);
	CHECK(parse_main_args(2, help, &options) == 0 && options.help);
	CHECK(parse_main_args(2, dangling, &options) == -1);
	CHECK(parse_main_args(2, unknown, &options) == -1);
}

int main(void)
{
	test_attach_points();
	test_module_names();
	test_parse_u64();
	test_load_args();
	test_main_args();
	return 0;
}

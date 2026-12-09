#include "bpf_manager.h"

#include "app_context.h"

#include "io_utils.h"

#include <errno.h>

#define HANDLER_NAME "packet_handler"
#define TC_HANDLE 1
#define TC_PRIORITY 1

/**
 * @brief Attaches the loaded eBPF program to the selected interface.
 *
 * @return 0 on success, -1 on failure.
 */
static int attach_bpf_program(app_context_t *ctx);

/**
 * @brief Detaches the loaded eBPF program from the selected interface.
 *
 * @return 0 on success, -1 on failure.
 */
static int detach_bpf_program(app_context_t *ctx);

/**
 * @brief Finds the packet handler program of the loaded object.
 *
 * @param ctx The application context holding the loaded object.
 * @param prog_fd Receives the program file descriptor.
 * @param type Receives the program type.
 * @return 0 on success, -1 on failure.
 */
static int find_handler(const app_context_t *ctx, int *prog_fd, enum bpf_prog_type *type);

/**
 * @brief Lists the TC hooks selected in the interface context.
 *
 * @param attach_points The BPF_TC_INGRESS and BPF_TC_EGRESS flags.
 * @param points Receives the selected hooks; it must have room for two.
 * @return The number of selected hooks.
 */
static int list_tc_points(int attach_points, int points[2]);

/**
 * @brief Attaches the program to every selected TC hook, or to none if one of them fails.
 *
 * @return 0 on success, -1 on failure.
 */
static int attach_tc(const app_context_t *ctx, int prog_fd);

/**
 * @brief Detaches the filters this program added to the selected TC hooks.
 *
 * @return 0 on success, -1 if at least one hook failed to detach.
 */
static int detach_tc(const app_context_t *ctx);

/**
 * @brief Opens a map of the object and returns its file descriptor.
 */
static int open_map(const struct bpf_object *obj, const char *map_name);

/**
 * @brief Closes the object held by the context and clears the pointer.
 */
static void discard_object(app_context_t *ctx);

struct bpf_object *load_bpf_module(app_context_t *ctx)
{
	char path[512];
	if (build_path(path, sizeof(path), BPF_OBJECT_DIR, ctx->bpf.module_name, ".bpf.o") != 0) {
		print(ERROR, "Module path is too long");
		return NULL;
	}

	ctx->bpf.object = bpf_object__open_file(path, NULL);
	if (!ctx->bpf.object) {
		print(ERROR, "Failed to open eBPF object file: %s", path);
		return NULL;
	}

	int err = bpf_object__load(ctx->bpf.object);
	if (err) {
		errno = err < 0 ? -err : err;
		print(ERROR, "Failed to load eBPF object file: %s", path);
		discard_object(ctx);
		return NULL;
	}

	int stats_map_fd = open_map(ctx->bpf.object, "stats_map");
	int config_map_fd = open_map(ctx->bpf.object, "config_map");
	if (stats_map_fd < 0 || config_map_fd < 0) {
		discard_object(ctx);
		return NULL;
	}

	if (attach_bpf_program(ctx) < 0) {
		print(ERROR, "Failed to attach eBPF program");
		discard_object(ctx);
		return NULL;
	}

	ctx->bpf.maps.stats_map_fd = stats_map_fd;
	ctx->bpf.maps.config_map_fd = config_map_fd;

	return ctx->bpf.object;
}

int unload_bpf_module(app_context_t *ctx)
{
	int ret = 0;
	if (detach_bpf_program(ctx) < 0) {
		print(ERROR, "Failed to detach eBPF program");
		ret = -1;
	}

	ctx->bpf.maps.stats_map_fd = -1;
	ctx->bpf.maps.config_map_fd = -1;
	discard_object(ctx);

	return ret;
}

static int attach_bpf_program(app_context_t *ctx)
{
	ctx->interface.ifindex = if_nametoindex(ctx->interface.name);
	if (ctx->interface.ifindex == 0) {
		print(ERROR, "Invalid interface: %s", ctx->interface.name);
		return -1;
	}

	int prog_fd;
	enum bpf_prog_type type;
	if (find_handler(ctx, &prog_fd, &type) != 0)
		return -1;

	if (type == BPF_PROG_TYPE_SCHED_CLS)
		return attach_tc(ctx, prog_fd);

	if (type == BPF_PROG_TYPE_XDP) {
		if (bpf_xdp_attach((int)ctx->interface.ifindex, prog_fd, ctx->interface.xdp_attach_point, NULL) < 0) {
			print(ERROR, "Failed to attach XDP program");
			return -1;
		}
		return 0;
	}

	print(ERROR, "Unknown eBPF program type");
	return -1;
}

static int detach_bpf_program(app_context_t *ctx)
{
	if (ctx->interface.ifindex == 0) {
		print(ERROR, "Invalid interface: %s", ctx->interface.name);
		return -1;
	}

	int prog_fd;
	enum bpf_prog_type type;
	if (find_handler(ctx, &prog_fd, &type) != 0)
		return -1;

	if (type == BPF_PROG_TYPE_SCHED_CLS)
		return detach_tc(ctx);

	if (type == BPF_PROG_TYPE_XDP) {
		if (bpf_xdp_detach((int)ctx->interface.ifindex, ctx->interface.xdp_attach_point, NULL) < 0) {
			print(ERROR, "Failed to detach XDP program");
			return -1;
		}
		return 0;
	}

	print(ERROR, "Unknown eBPF program type");
	return -1;
}

static int find_handler(const app_context_t *ctx, int *prog_fd, enum bpf_prog_type *type)
{
	if (!ctx->bpf.object) {
		print(ERROR, "No eBPF object loaded");
		return -1;
	}

	const struct bpf_program *prog = bpf_object__find_program_by_name(ctx->bpf.object, HANDLER_NAME);
	if (!prog) {
		print(ERROR, "Failed to find eBPF program '%s'", HANDLER_NAME);
		return -1;
	}

	*prog_fd = bpf_program__fd(prog);
	if (*prog_fd < 0) {
		print(ERROR, "Invalid eBPF program fd");
		return -1;
	}

	*type = bpf_program__type(prog);
	return 0;
}

static int list_tc_points(int attach_points, int points[2])
{
	int count = 0;

	if (attach_points & BPF_TC_INGRESS)
		points[count++] = BPF_TC_INGRESS;

	if (attach_points & BPF_TC_EGRESS)
		points[count++] = BPF_TC_EGRESS;

	return count;
}

static int attach_tc(const app_context_t *ctx, int prog_fd)
{
	int points[2];
	int count = list_tc_points(ctx->interface.tc_attach_points, points);
	if (count == 0) {
		print(ERROR, "No valid attachment point specified for TC module");
		return -1;
	}

	for (int i = 0; i < count; i++) {
		struct bpf_tc_hook hook = {
		    .sz = sizeof(hook),
		    .ifindex = (int)ctx->interface.ifindex,
		    .attach_point = points[i],
		};

		int err = bpf_tc_hook_create(&hook);
		if (err && err != -EEXIST) {
			print(ERROR, "Failed to create hook");
			detach_tc(ctx);
			return -1;
		}

		struct bpf_tc_opts opts = {
		    .sz = sizeof(opts),
		    .prog_fd = prog_fd,
		    .handle = TC_HANDLE,
		    .priority = TC_PRIORITY,
		};

		err = bpf_tc_attach(&hook, &opts);
		if (err) {
			print(ERROR, "Failed to attach eBPF program");
			detach_tc(ctx);
			return -1;
		}
	}

	return 0;
}

static int detach_tc(const app_context_t *ctx)
{
	int points[2];
	int count = list_tc_points(ctx->interface.tc_attach_points, points);
	int ret = 0;

	// ponytail: the clsact qdisc stays after unload because other tools may share it.
	for (int i = 0; i < count; i++) {
		struct bpf_tc_hook hook = {
		    .sz = sizeof(hook),
		    .ifindex = (int)ctx->interface.ifindex,
		    .attach_point = points[i],
		};
		struct bpf_tc_opts opts = {
		    .sz = sizeof(opts),
		    .handle = TC_HANDLE,
		    .priority = TC_PRIORITY,
		};

		int err = bpf_tc_detach(&hook, &opts);
		if (err && err != -ENOENT) {
			print(ERROR, "Failed to detach eBPF program");
			ret = -1;
		}
	}

	return ret;
}

static int open_map(const struct bpf_object *obj, const char *map_name)
{
	const struct bpf_map *map = bpf_object__find_map_by_name(obj, map_name);
	if (!map) {
		print(ERROR, "Failed to find map '%s' in eBPF object", map_name);
		return -1;
	}

	return bpf_map__fd(map);
}

static void discard_object(app_context_t *ctx)
{
	if (ctx->bpf.object)
		bpf_object__close(ctx->bpf.object);

	ctx->bpf.object = NULL;
}

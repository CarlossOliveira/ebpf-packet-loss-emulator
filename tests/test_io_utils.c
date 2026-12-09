#include "test_helpers.h"

#include "io_utils.h"

#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void test_build_path(void)
{
	char path[16];

	CHECK(build_path(path, sizeof(path), "/dir", "mod", ".bpf.o") == 0);
	CHECK(strcmp(path, "/dir/mod.bpf.o") == 0);
	CHECK(build_path(path, sizeof(path), "/a/long/directory", "name", ".bpf.o") == -1);
	CHECK(build_path(path, sizeof(path), NULL, "mod", "") == -1);
}

static void test_make_path(void)
{
	char root[] = "/tmp/ebpf-emulator-test-XXXXXX";
	char nested[128];
	struct stat info;

	CHECK(mkdtemp(root) != NULL);
	snprintf(nested, sizeof(nested), "%s/a/b/c", root);

	CHECK(make_path(nested) == 0);
	CHECK(stat(nested, &info) == 0 && S_ISDIR(info.st_mode));
	CHECK(make_path(nested) == 0);
	CHECK(make_path("") == -1);

	snprintf(nested, sizeof(nested), "%s/a/b/c", root);
	rmdir(nested);
	snprintf(nested, sizeof(nested), "%s/a/b", root);
	rmdir(nested);
	snprintf(nested, sizeof(nested), "%s/a", root);
	rmdir(nested);
	rmdir(root);
}

int main(void)
{
	test_build_path();
	test_make_path();
	return 0;
}

#include "test_helpers.h"

#include "string_utils.h"

#include <string.h>

static void test_strsplit_basic(void)
{
	char **parts = strsplit("a b  c", ' ', 0);

	CHECK(parts != NULL);
	CHECK(strcmp(parts[0], "a") == 0);
	CHECK(strcmp(parts[1], "b") == 0);
	CHECK(strcmp(parts[2], "c") == 0);
	CHECK(parts[3] == NULL);
	strsplit_free(parts);
}

static void test_strsplit_max_parts_keeps_rest(void)
{
	char **parts = strsplit("key=a=b", '=', 2);

	CHECK(parts != NULL);
	CHECK(strcmp(parts[0], "key") == 0);
	CHECK(strcmp(parts[1], "a=b") == 0);
	CHECK(parts[2] == NULL);
	strsplit_free(parts);
}

static void test_strsplit_empty_and_invalid(void)
{
	char **parts = strsplit("", ' ', 0);

	CHECK(parts != NULL && parts[0] == NULL);
	strsplit_free(parts);
	CHECK(strsplit(NULL, ' ', 0) == NULL);
	CHECK(strsplit("a", ' ', -1) == NULL);
}

static void test_remove_char(void)
{
	char text[] = "in gr ess";

	remove_char(text, ' ');
	CHECK(strcmp(text, "ingress") == 0);
}

int main(void)
{
	test_strsplit_basic();
	test_strsplit_max_parts_keeps_rest();
	test_strsplit_empty_and_invalid();
	test_remove_char();
	return 0;
}

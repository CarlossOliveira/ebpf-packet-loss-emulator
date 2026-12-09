BPF_CC := clang
CC := gcc

APP := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
REPO := $(abspath $(APP)/..)

LOADER := $(APP)/services/loader
LOADER_SRC := $(LOADER)/resources/src
LOADER_TESTS := $(LOADER)/tests
MODULES_SRC := $(APP)/services/bpf-modules/resources/src
SHARED := $(APP)/shared
TOOLING := $(APP)/tooling/scripts

BUILD := $(APP)/build
BIN_DIR := $(BUILD)/bin
OBJ_DIR := $(BUILD)/loader
TEST_OBJ_DIR := $(BUILD)/loader-sanitized
BPF_OBJ_DIR := $(BUILD)/bpf-modules
BUILD_TESTS := $(BUILD)/tests

BIN := $(BIN_DIR)/ebpf-packet-loss-emulator

PKG_CONFIG_PATH := /usr/local/lib/pkgconfig:/usr/local/lib64/pkgconfig$(if $(PKG_CONFIG_PATH),:$(PKG_CONFIG_PATH))
export PKG_CONFIG_PATH

UNIT_TESTS := test_string_utils test_parsing test_io_utils test_configuration
UNIT_LIB_OBJS := $(addprefix $(TEST_OBJ_DIR)/, core/parsing.o core/configuration.o utils/string_utils.o utils/io_utils.o utils/elf_utils.o)

LIBBPF_CFLAGS := $(shell pkg-config --cflags libbpf 2>/dev/null)
LIBBPF_LIBS := $(shell pkg-config --libs libbpf 2>/dev/null)

APP_SRCS := $(shell find $(LOADER_SRC) -type f -name "*.c")
BPF_SRCS := $(shell find $(MODULES_SRC)/bpf/modules -type f -name "*.bpf.c")

APP_OBJS := $(patsubst $(LOADER_SRC)/%.c,$(OBJ_DIR)/%.o,$(APP_SRCS))
BPF_OBJS := $(patsubst $(MODULES_SRC)/bpf/modules/%.bpf.c,$(BPF_OBJ_DIR)/%.bpf.o,$(BPF_SRCS))

USER_INCLUDES := \
	-I$(SHARED)/include \
	-I$(LOADER_SRC)/include \
	-I$(LOADER_SRC)/utils \
	-I$(LOADER_SRC)/core \
	-I$(LOADER_SRC)/lifecycle \
	-I$(LOADER_SRC)/cli \
	-I$(LOADER_SRC)/cli/commands

BPF_INCLUDES := \
	-I$(SHARED)/include \
	-I$(MODULES_SRC)/bpf \
	-I$(MODULES_SRC)/include

# The shipped binary runs as root, so the sanitizers stay in the test builds only.
SANITIZERS := -fsanitize=address -fsanitize=undefined

CFLAGS := \
	-O2 \
	-g \
	-std=gnu17 \
	-MMD \
	-MP \
	-Wall \
	-Wextra \
	-Wpedantic \
	-Werror \
	$(USER_INCLUDES) \
	$(LIBBPF_CFLAGS)

BPF_CFLAGS := \
	-O2 \
	-g \
	-target bpf \
	-Wall \
	-Wextra \
	$(BPF_INCLUDES)

DEFS := -DBPF_OBJECT_DIR=\"$(BPF_OBJ_DIR)\"

LDFLAGS := \
	-L/usr/local/lib \
	-L/usr/local/lib64 \
	-Wl,-rpath,/usr/local/lib \
	-Wl,-rpath,/usr/local/lib64

LDLIBS := $(LIBBPF_LIBS) -lelf -lz -lreadline

all: build

build: app bpf

app: $(BIN)

bpf: $(BPF_OBJS)

$(BIN): $(APP_OBJS)
	@mkdir -p $(@D)
	$(CC) $^ -o $@ $(LDFLAGS) $(LDLIBS)

$(OBJ_DIR)/%.o: $(LOADER_SRC)/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(DEFS) -DAPP -c $< -o $@

$(TEST_OBJ_DIR)/%.o: $(LOADER_SRC)/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(SANITIZERS) $(DEFS) -DAPP -c $< -o $@

$(BPF_OBJ_DIR)/%.bpf.o: $(MODULES_SRC)/bpf/modules/%.bpf.c
	@mkdir -p $(@D)
	$(BPF_CC) $(BPF_CFLAGS) $(DEFS) -DBPF -c $< -o $@

$(BUILD_TESTS)/%: $(LOADER_TESTS)/%.c $(UNIT_LIB_OBJS)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(SANITIZERS) $(DEFS) -I$(LOADER_TESTS) $^ -o $@ $(LDFLAGS) $(SANITIZERS) $(LDLIBS)

test: bpf $(addprefix $(BUILD_TESTS)/, $(UNIT_TESTS))
	@for t in $(UNIT_TESTS); do echo "Running $$t"; $(BUILD_TESTS)/$$t || exit 1; done

test-bpf: bpf $(BUILD_TESTS)/test_bpf_drop
	$(if $(filter 0,$(shell id -u)),,sudo )$(BUILD_TESTS)/test_bpf_drop

check-layers:
	@sh $(TOOLING)/check_layers.sh

docs:
	sh $(TOOLING)/dependency_manager.sh $@

install uninstall:
	sh $(TOOLING)/dependency_manager.sh $@

clean:
	rm -rf $(BUILD) $(REPO)/deployment/github-pages/source/api

format:
	find $(LOADER) $(MODULES_SRC) $(SHARED) -type f \( -name "*.c" -o -name "*.h" \) ! -name "vmlinux.h" -exec clang-format -i {} +

format-check:
	find $(LOADER) $(MODULES_SRC) $(SHARED) -type f \( -name "*.c" -o -name "*.h" \) ! -name "vmlinux.h" -exec clang-format --dry-run --Werror {} +

compile-commands: clean
	@mkdir -p $(BUILD)
	bear --output $(BUILD)/compile_commands.json -- $(MAKE) -C $(APP) all

-include $(APP_OBJS:.o=.d) $(UNIT_LIB_OBJS:.o=.d)

.PHONY: all build app bpf test test-bpf check-layers docs install uninstall clean format format-check compile-commands

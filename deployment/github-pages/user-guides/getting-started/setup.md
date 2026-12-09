# Setup

## Prerequisites

Before installing the framework, ensure that your system satisfies the following requirements:

- Linux operating system with eBPF support.
- A kernel with BTF enabled (`/sys/kernel/btf/vmlinux` must exist). TC and XDP attachment through libbpf 1.0 or later is required; the dependency script installs libbpf and bpftool.
- Sufficient privileges to install development packages and load eBPF programs.

> [!WARNING]
> eBPF relies on kernel-specific functionality and may not be fully supported on all Linux distributions or kernel versions. Verify that your environment provides the required eBPF capabilities before proceeding.

---

## Clone the Repository

```bash
git clone https://github.com/CarlossOliveira/ebpf-packet-loss-emulator.git
cd ebpf-packet-loss-emulator
```

---

## Install Dependencies

The project provides an automated dependency installation script that installs the toolchain and libraries required for eBPF development, compilation, loading, and execution.

Using the installation script:

```bash
sudo ./app/tooling/scripts/dependency_manager.sh install
```

Alternatively, dependencies can be installed through the project's Makefile:

```bash
sudo make -C app install
```

---

## Build the Project

Compile the framework and all eBPF modules:

```bash
make -C app all
```

Compiled binaries and object files will be generated in the `app/build/` directory. The loader does not compile modules at startup, so run `make` again after changing a `*.bpf.c` file.

Run the unit tests with `make -C app test`. The drop-rate tests load the modules into the kernel, so they need root: `make -C app test-bpf`.

<p>
  <a href="../../../../README.md">
    <img src="../../assets/images/buttons/prev_home.svg" align="left">
  </a>
  <a href="usage.md">
    <img src="../../assets/images/buttons/next_usage.svg" align="right">
  </a>
</p>

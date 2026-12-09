<img src="docs/assets/images/ebpf-packet-loss-emulator.jpg" alt="Packet Loss Emulator" />

# eBPF Packet Loss Emulator

An extensible network impairment framework that emulates packet loss inside the Linux kernel with eBPF, using a user-space loader and dynamically loadable TC and XDP modules.

---

## Architecture

The loader discovers, loads, configures and attaches eBPF modules. Each module runs in the kernel and applies packet loss according to its model and runtime parameters. Dependencies only point down.

```mermaid
flowchart TD
    main["main"] --> cli["cli (command table)"]
    main --> lifecycle["lifecycle (setup, cleanup)"]
    cli --> commands["cli/commands"]
    commands --> core["core (bpf_manager, parsing, configuration, reporting)"]
    lifecycle --> core
    core --> utils["utils (io, string, elf, time)"]
    core -. "BPF maps" .-> kernel["kernel-space modules (tc_bernoulli, xdp_bernoulli)"]
```

`make check-layers` enforces this order. More detail: [architecture overview](docs/source/architecture/architecture_overview.md) and [module development](docs/source/development/developing_new_modules.md).

---

## Requirements

- Linux with BTF (`/sys/kernel/btf/vmlinux`), run as root.
- clang, gcc, make, libbpf 1.0 or later, libelf, zlib and readline.
- `scripts/dependency_manager.sh install` installs everything on apt, dnf, yum and apk systems.

---

## Configuration

The program has no configuration file. Choose the module, interface and attachment point with the `load` command or with `set-default`; set module parameters with `config`. See the [usage guide](docs/user-guides/getting-started/usage.md).

---

## Deploy

```bash
sudo make install
make
sudo ./build/src/bin/ebpf-packet-loss-emulator
```

Run the commands from a script with `--run "load -m tc_bernoulli -i eth0; exec sleep 30; exit;"` and save the output with `--dump <file>`.

---

## Operation

- `stats` prints the counters and appends them to `logs/packet_loss_emulator.log` as JSON.
- `make test` runs the unit tests; `make test-bpf` (needs root) checks the drop rate of each module.
- `make format` formats the code; the CI also runs clang-tidy, cppcheck and `make check-layers`.
- Cleanup of the installed tools: see the [cleanup guide](docs/user-guides/getting-started/cleanup.md).

---

## Troubleshooting

- `Failed to load eBPF object file`: run `make` first; the loader only loads modules that are already built.
- `Failed to attach`: check the interface name and, for XDP, the attachment mode (`generic` works on any interface).

---

## Known limits

- Only the Bernoulli loss model exists; other models need a new module.
- The `clsact` qdisc stays on the interface after `unload`, because other tools may share it.
- The API reference is [here](https://carlossoliveira.github.io/ebpf-packet-loss-emulator/source/api/).

<p>
  <a href="docs/user-guides/getting-started/setup.md">
    <img src="docs/assets/images/buttons/next_setup.svg" align="right">
  </a>
</p>

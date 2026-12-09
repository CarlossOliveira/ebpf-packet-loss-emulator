# Security policy

## Report a vulnerability

Do not open a public issue. Report it in private through **Security** → **Report a vulnerability** on GitHub.

Say what you found, which command or module it affects, and the steps to reproduce it. Include the kernel version. I normally answer within one week.

## Scope

Only the latest commit on `main` is supported.

The loader runs as root and loads code into the kernel, so these areas matter most:

- the `exec` command and anything else that reaches a shell
- parsing of CLI input, module names, attach points and `config` keys (buffer bounds, path traversal)
- loading of `.bpf.o` files and the BPF maps shared with the kernel modules
- the install script, which builds libbpf and bpftool from source and runs commands with `sudo`

Out of scope: reports that need a user who is already root to do something root can do (the CLI is a root tool by design), denial of service by packet volume, and scanner output with no demonstrated impact.

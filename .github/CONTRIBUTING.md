# Contributing

This file covers the commands, the conventions, the commit, pull request and issue format, and the automation switches. The [README](../README.md) gives the overview and [SECURITY.md](SECURITY.md) the security policy.

## Commands

Run them from the repository root with `make -C app <target>`. Node tooling needs `pnpm -C app install` once, which also points git at `.githooks`.

| Command | What it does |
|---|---|
| `make -C app install` | Installs build dependencies and generates `vmlinux.h` (needs sudo) |
| `make -C app` | Builds the loader and the BPF modules into `app/build/` |
| `make -C app test` | Unit tests with ASan and UBSan |
| `make -C app test-bpf` | Drop-rate test of each module with `bpf_prog_test_run` (needs root) |
| `make -C app check-layers` | Fails on an include that points up, or on a folder with no declared layer |
| `make -C app format` / `format-check` | clang-format, writing or only checking |
| `make -C app compile-commands` | Builds the compilation database used by clang-tidy and cppcheck |
| `make -C app docs` | Builds Doxygen and MkDocs into `app/build/docs` |
| `pnpm -C app test` | Tests of the automation tooling |

## Layout

- `app/services/loader`: the user-space loader (`resources/src`) and its tests.
- `app/services/bpf-modules`: the TC and XDP modules.
- `app/shared`: headers both services include. A service never includes the other.
- `app/tooling`: scripts that do not run in production.
- `deployment/github-pages`: the documentation site.

Dependencies only point down. The order of each folder is declared in `app/tooling/scripts/check_layers.sh`, and a new folder needs an entry there first.

## Conventions

- **Style:** `app/.clang-format` (tabs, 120 columns). Run `make -C app format`.
- **Language:** code, comments and documentation are in English, because the repository is public.
- **Comments:** only what the code does not say (why, limit, trap). A deliberate shortcut carries `// ponytail:` and its known limit.
- **Sanitizers:** only in the test builds. The shipped binary runs as root and is built without them.
- **New module:** follow [developing new modules](../deployment/github-pages/source/development/developing_new_modules.md).

## Contribution flow

1. **Open an issue first**, with the bug or feature form. Wait for a maintainer to confirm the approach on larger changes.
2. **Fork, branch and open a pull request** from anyone: no write access is needed. The description must contain `Closes #<issue>`, which links the issue to the pull request and closes it on merge. The `conventions` check fails without it.
3. **Get three approvals** from collaborators, one of them the code owner (the repository owner, who reviews everything). A new push dismisses earlier approvals, and the last pusher cannot approve their own push.
4. **Squash merge** when every CI job is green and every conversation is resolved. The pull request title becomes the commit.

## Commits, pull requests and issues: Conventional Commits

[Conventional Commits 1.0.0](https://www.conventionalcommits.org), checked by commitlint with the rules in `hooks.commitMsg.config` of `automation.config.yml`.

```text
<type>(<scope>)!: <subject>

<body: the why, lines up to 100 columns>

<footer: Closes #123 / BREAKING CHANGE: ...>
```

- **Types:** `feat`, `fix`, `refactor`, `perf`, `docs`, `test`, `build`, `ci`, `chore`, `style`, `revert`.
- **Subject:** imperative, lowercase, no final period. The header has up to 72 characters; only its last word may cross that, up to 80.
- **Scope:** optional, words of letters and digits joined by `-` or `.` (`bpf-modules`, `loader`, `cli.commands`).
- **Pull request:** the description links an issue (`Closes #123`); the title follows the same format, because it becomes the merge commit. The description fills `Summary`, `Why` and `Test plan` and ticks every `Checklist` box (an item that does not apply is ticked with "n/a" and the reason).
- **Issue:** use the forms (`bug` or `feature`). The title starts with `fix:` or `feat:`.
- **Where it is enforced:** the `commit-msg` hook (no override) and the `conventions` workflow (PR commits, pushes to `main`, PR title and description, issue title). Older commits are not reviewed.

## Automation

`automation.config.yml` is the only place that switches hooks, checks, workflows and jobs on or off, and holds their parameters. Each item is `{ enabled, config }`; a workflow also has `jobs`. Only `app/tooling/scripts/automationConfig.mjs` reads it. Every key is required, and an unknown key or a non-boolean switch is an error: the hook aborts and the CI fails in the `config` job.

A new job in a workflow needs `needs: config`, an `if:` with its switch, a `timeout-minutes` from the config, and a key in the YAML and in `SHAPE`. `pnpm -C app test` fails if a job escapes.

## Repository rulesets

`.github/rulesets/` holds the branch and tag rules as JSON, so the settings are reviewable. `main` takes only squash-merged pull requests with three approvals including the code owner's, every CI job and the `pr` conventions check green, and no force-push. Only a repository admin can bypass it, always, including a direct push. Only an admin can edit the rulesets in the GitHub settings. A push ruleset that blocks `.github/CODEOWNERS` and `.github/rulesets/` is not available on a personal-account repository, so a pull request may still touch them, but it cannot merge without the code owner. GitHub does not read these files by itself. Import them in **Settings** → **Rules** → **Rulesets** → **New ruleset** → **Import a ruleset**, or run `gh api -X POST repos/<owner>/<repo>/rulesets --input .github/rulesets/<file>.json` for each file. Update a changed job name in `main.json` too.

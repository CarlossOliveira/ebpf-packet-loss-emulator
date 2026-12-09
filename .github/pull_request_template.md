<!--
The PR title becomes the merge commit, so it follows Conventional Commits: <type>(<scope>): <subject>
Lowercase, imperative, no final period, up to 72 characters. Types: feat, fix, refactor, perf, docs, test, build, ci, chore, style, revert.
For a breaking change add "!" before the colon or a "BREAKING CHANGE:" footer. Fill in every section.
The section titles stay as they are: the CI checks them (checks.prDescription in automation.config.yml).
-->

## Summary

<!-- What changes, in one or two sentences. -->

## Why

<!-- The problem or motivation. Open an issue first and link it with "Closes #123": a pull request without a linked issue fails the check. -->

## Test plan

<!-- How you checked it: commands run, interfaces and kernel used for BPF changes. -->

## Checklist

<!-- Tick every box. If one does not apply, tick it and add "n/a" and the reason. -->

- [ ] `make -C app test` and `make -C app check-layers` pass
- [ ] `make -C app test-bpf` passes (needs root), if a BPF module or a map changed
- [ ] `make -C app format` leaves no diff
- [ ] README and `deployment/github-pages` are updated if commands, paths or modules changed

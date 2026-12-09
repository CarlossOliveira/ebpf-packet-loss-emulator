import assert from "node:assert/strict";
import { spawnSync } from "node:child_process";
import { existsSync } from "node:fs";
import test from "node:test";
import { fileURLToPath } from "node:url";
import { loadConfig } from "../scripts/automationConfig.mjs";
import { buildCommitlintConfig } from "../scripts/commitlint.mjs";

const SCRIPT = fileURLToPath(new URL("../scripts/commitlint.mjs", import.meta.url));
const COMMITLINT_OBJECTS = ["hooks.commitMsg", "checks.commits", "checks.prTitle", "checks.issueTitle"];

function lintMessage(message, objectPath = "hooks.commitMsg") {
    return spawnSync("node", [SCRIPT, objectPath], { input: message, encoding: "utf8" });
}

test("the generated config points at an existing preset and carries the YAML rules", () => {
    const { config } = loadConfig().hooks.commitMsg;
    const generated = buildCommitlintConfig(config);

    assert.equal(generated.extends.length, 1);
    assert.ok(existsSync(generated.extends[0]), "the preset path does not exist");
    assert.deepEqual(generated.rules, config.rules);
});

// End to end through the real CLI: proves the temporary config is accepted and its rules apply.
for (const objectPath of COMMITLINT_OBJECTS) {
    test(`${objectPath}: a Conventional Commit passes, a message without a type fails`, () => {
        assert.equal(lintMessage("feat(bpf): add gilbert-elliott module\n", objectPath).status, 0);
        assert.equal(lintMessage("Update CD.yml\n", objectPath).status, 1);
    });
}

test("the rules of the YAML are applied on top of the preset", () => {
    assert.equal(lintMessage(`feat: ${"a".repeat(80)}\n`).status, 1, "header limit not applied");
    assert.equal(lintMessage("fix(Bad_Scope): x\n").status, 1, "scope-format not applied");
    assert.equal(lintMessage(`fix: x\n\n${"b".repeat(101)}\n`).status, 1, "body line limit not applied");
});

test("the scope accepts any casing and - or . between words", () => {
    for (const scope of ["bpfModules", "bpf-modules", "cli.commands", "CI"]) {
        assert.equal(lintMessage(`fix(${scope}): x\n`).status, 0, scope);
    }
    for (const scope of ["bad_scope", "bad scope", ".lead", "trail-", "a..b", "1abc"]) {
        assert.equal(lintMessage(`fix(${scope}): x\n`).status, 1, scope);
    }
});

test("an object without a commitlint config, or a missing one, is an error", () => {
    const noRules = lintMessage("feat: x\n", "checks.prDescription");
    assert.equal(noRules.status, 1);
    assert.match(noRules.stderr, /has no commitlint config/);

    assert.equal(lintMessage("feat: x\n", "hooks.nope").status, 1);
    assert.equal(spawnSync("node", [SCRIPT], { encoding: "utf8" }).status, 1);
});

test("the header may cross 72 only inside its last word, and never pass 80", () => {
    const head = "refactor(loader): split attach and detach into one piece per program";
    assert.equal(head.length, 68);
    assert.equal(lintMessage(`${head} type\n`).status, 0, "73 chars, 72nd inside the last word");
    assert.equal(lintMessage(`${head} ab c\n`).status, 1, "last word starts past 72");
    assert.equal(lintMessage(`${head} ${"x".repeat(14)}\n`).status, 1, "past the hard cap of 80");
});

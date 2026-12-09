import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";
import { parse, stringify } from "yaml";
import { CONFIG_URL, SHAPE, getValue, githubOutputs, loadConfig, parseConfig } from "../scripts/automationConfig.mjs";

function readRepoFile(relativePath) {
    return readFileSync(new URL(`../../../${relativePath}`, import.meta.url), "utf8");
}

// The real file, changed by `edit` and serialised back, so it goes through the same parser as in production.
function configWith(edit) {
    const config = parse(readFileSync(CONFIG_URL, "utf8"));
    edit(config);
    return stringify(config);
}

test("the real config file is valid", () => {
    assert.doesNotThrow(loadConfig);
});

test("an unknown key is rejected", () => {
    const text = configWith((config) => {
        config.hooks.commitMsg.enabeld = false;
    });
    assert.throws(() => parseConfig(text), /hooks\.commitMsg\.enabeld: unknown key/);
});

test("a missing key is rejected", () => {
    const text = configWith((config) => {
        delete config.workflows.ci.jobs.smoke;
    });
    assert.throws(() => parseConfig(text), /workflows\.ci\.jobs\.smoke: missing/);
});

test("a switch that is not a boolean is rejected, including YAML's yes/no", () => {
    const text = configWith((config) => {
        config.checks.prTitle.enabled = "no";
    });
    assert.throws(() => parseConfig(text), /checks\.prTitle\.enabled: must be true or false/);
});

test("an empty list and a non-positive timeout are rejected", () => {
    const emptyList = configWith((config) => {
        config.workflows.ci.jobs.cppcheck.config.suppress = [];
    });
    assert.throws(() => parseConfig(emptyList), /suppress: must be a non-empty list/);
    const zeroTimeout = configWith((config) => {
        config.workflows.ci.jobs.build.config.timeoutMinutes = 0;
    });
    assert.throws(() => parseConfig(zeroTimeout), /timeoutMinutes: must be a positive number/);
});

test("a malformed commitlint rule is rejected", () => {
    const text = configWith((config) => {
        config.hooks.commitMsg.config.rules["body-max-line-length"] = [3, "always", 100];
    });
    assert.throws(() => parseConfig(text), /body-max-line-length: must be \[level 0-2/);
});

test("getValue returns booleans and lists as text, and refuses a section", () => {
    const config = loadConfig();
    assert.equal(getValue(config, "hooks.commitMsg.enabled"), "true");
    assert.equal(getValue(config, "checks.prDescription.config.sections"), "Summary Why Test plan Checklist");
    assert.throws(() => getValue(config, "hooks.commitMsg"), /is a section/);
    assert.throws(() => getValue(config, "hooks.nope.enabled"), /not in automation.config.yml/);
});

test("githubOutputs gives switches, timeouts and settings as one-line JSON", () => {
    const outputs = new Map(githubOutputs(loadConfig(), "ci").map((line) => line.split(/=(.*)/s).slice(0, 2)));
    assert.equal(outputs.get("enabled"), "true");
    assert.equal(JSON.parse(outputs.get("jobs")).cd, true);
    assert.equal(JSON.parse(outputs.get("timeouts")).build, 30);
    assert.ok(JSON.parse(outputs.get("settings")).cppcheck.suppress.length > 0);
    assert.throws(() => githubOutputs(loadConfig(), "nope"), /no such workflow/);
});

test("a switched-off job and workflow reach the GitHub outputs", () => {
    const config = parseConfig(
        configWith((raw) => {
            raw.workflows.ci.jobs.smoke.enabled = false;
            raw.workflows.conventions.enabled = false;
        }),
    );
    assert.equal(JSON.parse(githubOutputs(config, "ci")[1].slice("jobs=".length)).smoke, false);
    assert.equal(githubOutputs(config, "conventions")[0], "enabled=false");
});

// A job added to a workflow without a switch, or a switch left over from a removed job, would escape the config in
// silence. So the workflow files and SHAPE must list the same jobs, all behind the `config` job.
for (const workflowName of Object.keys(SHAPE.workflows)) {
    test(`${workflowName}.yml has exactly the jobs the config switches, all behind the config job`, () => {
        const workflow = parse(readRepoFile(`.github/workflows/${workflowName}.yml`));
        const otherJobs = Object.keys(workflow.jobs).filter((id) => id !== "config");

        assert.ok(workflow.jobs.config, "missing the `config` job");
        assert.deepEqual(otherJobs.sort(), Object.keys(SHAPE.workflows[workflowName].jobs).sort());
        for (const id of otherJobs) {
            const job = workflow.jobs[id];
            assert.ok([job.needs].flat().includes("config"), `job "${id}" does not need the config job`);
            assert.match(job.if, new RegExp(`fromJSON\\(needs\\.config\\.outputs\\.jobs\\)\\.${id}\\b`), `job "${id}" ignores its switch`);
            if (job.uses === undefined) {
                assert.equal(
                    job["timeout-minutes"],
                    `\${{ fromJSON(needs.config.outputs.timeouts).${id} }}`,
                    `job "${id}" must take its timeout from automation.config.yml`,
                );
            }
        }
    });
}

test("the PR template has a heading for every required section", () => {
    const template = readRepoFile(".github/pull_request_template.md");
    for (const section of loadConfig().checks.prDescription.config.sections) {
        assert.match(template, new RegExp(`^## ${section}\\s*$`, "m"));
    }
});

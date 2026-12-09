// The only reader of automation.config.yml (switches and settings of the git hooks and the GitHub workflows).
//
//   node app/tooling/scripts/automationConfig.mjs get <dotted.path>   one value: true|false, a string or a list joined by spaces
//   node app/tooling/scripts/automationConfig.mjs github <workflow>   `name=value` lines for $GITHUB_OUTPUT (the `config` job)
//
// An invalid file exits non-zero, so a hook with `set -e` aborts instead of going on with a guess.
import { readFileSync } from "node:fs";
import { pathToFileURL } from "node:url";
import { parse } from "yaml";

export const CONFIG_URL = new URL("../../../automation.config.yml", import.meta.url);

const TOGGLE = { enabled: "boolean" };

// A GitHub job: the switch plus its time limit in minutes, read by the workflow through the `timeouts` output.
// A job that calls a reusable workflow is only a TOGGLE, because GitHub does not allow `timeout-minutes` on it.
const JOB = { ...TOGGLE, config: { timeoutMinutes: "number" } };

// What commitlint.mjs turns into a commitlint config.
const COMMITLINT_CONFIG = { extends: "strings", rules: "rules" };

// Leaves are "boolean", "number" (positive), "strings" (a non-empty list of non-empty strings) or "rules" (commitlint
// rules, whose names commitlint itself checks); objects nest. Every listed key is required and any other is rejected.
export const SHAPE = {
    hooks: {
        commitMsg: { ...TOGGLE, config: COMMITLINT_CONFIG },
    },
    checks: {
        commits: { ...TOGGLE, config: COMMITLINT_CONFIG },
        prTitle: { ...TOGGLE, config: COMMITLINT_CONFIG },
        prDescription: { ...TOGGLE, config: { sections: "strings", requireIssueLink: "boolean" } },
        issueTitle: { ...TOGGLE, config: COMMITLINT_CONFIG },
    },
    workflows: {
        ci: {
            ...TOGGLE,
            jobs: {
                build: JOB,
                clangTidy: { ...TOGGLE, config: { timeoutMinutes: "number", checks: "strings" } },
                cppcheck: { ...TOGGLE, config: { timeoutMinutes: "number", suppress: "strings" } },
                format: JOB,
                unitTests: JOB,
                smoke: JOB,
                tooling: JOB,
                workflows: JOB,
                secrets: JOB,
                cd: TOGGLE,
            },
        },
        conventions: { ...TOGGLE, jobs: { pr: JOB, push: JOB, issue: JOB } },
    },
};

function isNonEmptyString(value) {
    return typeof value === "string" && value.trim() !== "";
}

function checkLeaf(value, kind, path) {
    if (kind === "boolean") {
        if (typeof value !== "boolean") {
            throw new Error(`${path}: must be true or false`);
        }
    } else if (kind === "number") {
        if (typeof value !== "number" || !Number.isFinite(value) || value <= 0) {
            throw new Error(`${path}: must be a positive number`);
        }
    } else if (kind === "strings") {
        if (!Array.isArray(value) || value.length === 0 || !value.every(isNonEmptyString)) {
            throw new Error(`${path}: must be a non-empty list of non-empty strings`);
        }
    } else if (kind === "rules") {
        if (value === null || typeof value !== "object" || Array.isArray(value)) {
            throw new Error(`${path}: must be a mapping of commitlint rules`);
        }
        for (const [name, rule] of Object.entries(value)) {
            const isRule =
                Array.isArray(rule) &&
                rule.length >= 2 &&
                rule.length <= 3 &&
                [0, 1, 2].includes(rule[0]) &&
                ["always", "never"].includes(rule[1]);
            if (!isRule) {
                throw new Error(`${path}.${name}: must be [level 0-2, always|never, value]`);
            }
        }
    } else {
        throw new Error(`${path}: unknown kind "${kind}" in SHAPE`);
    }
}

function checkValue(value, shape, path) {
    if (typeof shape === "string") {
        checkLeaf(value, shape, path);
        return;
    }
    if (value === null || typeof value !== "object" || Array.isArray(value)) {
        throw new Error(`${path}: must be a mapping`);
    }
    // A typo such as "prTitel: false" must fail loudly instead of leaving the real switch on.
    for (const key of Object.keys(value)) {
        if (!Object.hasOwn(shape, key)) {
            throw new Error(`${path}.${key}: unknown key (known: ${Object.keys(shape).join(", ")})`);
        }
    }
    for (const key of Object.keys(shape)) {
        if (!Object.hasOwn(value, key)) {
            throw new Error(`${path}.${key}: missing`);
        }
        checkValue(value[key], shape[key], `${path}.${key}`);
    }
}

export function parseConfig(text) {
    const config = parse(text);
    checkValue(config, SHAPE, "automation.config.yml");
    return config;
}

export function loadConfig() {
    return parseConfig(readFileSync(CONFIG_URL, "utf8"));
}

export function getNode(config, dottedPath) {
    let node = config;
    for (const key of dottedPath.split(".")) {
        if (node === null || typeof node !== "object" || !Object.hasOwn(node, key)) {
            throw new Error(`${dottedPath}: not in automation.config.yml`);
        }
        node = node[key];
    }
    return node;
}

export function getValue(config, dottedPath) {
    const node = getNode(config, dottedPath);
    if (Array.isArray(node)) {
        return node.join(" ");
    }
    if (typeof node === "object") {
        throw new Error(`${dottedPath}: is a section, ask for one of its keys`);
    }
    return String(node);
}

// { id: { enabled, ... } } -> { id: enabled }, the flat map the workflows read.
function enabledById(switchables) {
    const flags = {};
    for (const [id, switchable] of Object.entries(switchables)) {
        flags[id] = switchable.enabled;
    }
    return flags;
}

// One-line JSON each, read with fromJSON() in the workflows. `settings` carries each job's `config`, so a job reads its
// parameters from the `config` job's outputs without installing Node.
export function githubOutputs(config, workflowName) {
    if (!Object.hasOwn(config.workflows, workflowName)) {
        throw new Error(`${workflowName}: no such workflow in automation.config.yml`);
    }
    const workflow = config.workflows[workflowName];
    const timeouts = {};
    const settings = {};
    for (const [id, job] of Object.entries(workflow.jobs)) {
        if (job.config) {
            timeouts[id] = job.config.timeoutMinutes;
            settings[id] = job.config;
        }
    }
    return [
        `enabled=${workflow.enabled}`,
        `jobs=${JSON.stringify(enabledById(workflow.jobs))}`,
        `checks=${JSON.stringify(enabledById(config.checks))}`,
        `timeouts=${JSON.stringify(timeouts)}`,
        `settings=${JSON.stringify(settings)}`,
    ];
}

function main(args) {
    const [command, argument] = args;
    const config = loadConfig();

    if (command === "get" && argument && args.length === 2) {
        console.log(getValue(config, argument));
    } else if (command === "github" && argument && args.length === 2) {
        for (const line of githubOutputs(config, argument)) {
            console.log(line);
        }
    } else {
        throw new Error("usage: automationConfig.mjs get <dotted.path> | github <workflow>");
    }
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
    try {
        main(process.argv.slice(2));
    } catch (error) {
        console.error(error.message);
        process.exit(1);
    }
}

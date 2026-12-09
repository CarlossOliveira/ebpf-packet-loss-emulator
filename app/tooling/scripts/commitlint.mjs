// Runs the commitlint CLI with the rules in the `config` of one automation.config.yml object, so no
// commitlint.config.* file exists.
//
//   node app/tooling/scripts/commitlint.mjs <object> [commitlint arguments]
//
// <object> is the dotted path whose rules apply (hooks.commitMsg, checks.commits, checks.prTitle or checks.issueTitle).
// The other arguments go to commitlint (--edit, --from/--to, --verbose, or the message on stdin) and the exit code is
// commitlint's. The caller decides whether the object is enabled.
import { spawnSync } from "node:child_process";
import { mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import path from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";
import { getNode, loadConfig } from "./automationConfig.mjs";

// The temporary config lives outside the repository, where a bare package name would not resolve.
function resolvePreset(packageName) {
    return fileURLToPath(import.meta.resolve(packageName));
}

export function buildCommitlintConfig(commitlintConfig) {
    const { extends: presets, rules } = commitlintConfig;
    return { extends: presets.map(resolvePreset), rules };
}

function readCommitlintConfig(objectPath) {
    const owner = getNode(loadConfig(), objectPath);
    if (!owner?.config?.extends || !owner.config.rules) {
        throw new Error(`${objectPath}: has no commitlint config (extends and rules)`);
    }
    return owner.config;
}

function runCommitlint(objectPath, args) {
    const commitlintConfig = readCommitlintConfig(objectPath);
    const directory = mkdtempSync(path.join(tmpdir(), "commitlint-"));
    try {
        // An .mjs file and not JSON, because the plugin with the custom rules is a module.
        const configPath = path.join(directory, "commitlint.config.mjs");
        const pluginUrl = new URL("./commitlintHeaderRule.mjs", import.meta.url).href;
        writeFileSync(
            configPath,
            `import plugin from ${JSON.stringify(pluginUrl)};\nexport default { ...${JSON.stringify(buildCommitlintConfig(commitlintConfig))}, plugins: [plugin] };\n`,
        );
        // The binary comes from app/node_modules/.bin so the hook can run this script from the repository root,
        // where relative arguments such as --edit must resolve. stdio is inherited so a piped message reaches commitlint.
        const binDirectory = path.resolve(import.meta.dirname, "../../node_modules/.bin");
        const env = { ...process.env, PATH: `${binDirectory}${path.delimiter}${process.env.PATH}` };
        const result = spawnSync("commitlint", ["--config", configPath, ...args], { stdio: "inherit", env });
        return result.status ?? 1;
    } finally {
        rmSync(directory, { recursive: true, force: true });
    }
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
    try {
        const [objectPath, ...args] = process.argv.slice(2);
        if (!objectPath) {
            throw new Error("usage: commitlint.mjs <object> [commitlint arguments], e.g. checks.prTitle --verbose");
        }
        process.exitCode = runCommitlint(objectPath, args);
    } catch (error) {
        console.error(error.message);
        process.exitCode = 1;
    }
}

// Fails a pull request whose description lacks a section of .github/pull_request_template.md or leaves it empty.
// The required sections come from checks.prDescription.config.sections in automation.config.yml.
// Usage (CI): PR_BODY="$body" node app/tooling/scripts/lintPrBody.mjs
import { pathToFileURL } from "node:url";
import { loadConfig } from "./automationConfig.mjs";

// The template's HTML comments are instructions; a section with only those counts as empty.
function stripComments(text) {
    return text.replace(/<!--[\s\S]*?-->/g, "");
}

function readSections(body) {
    const sections = new Map();
    let current = null;

    for (const line of stripComments(body).split(/\r?\n/)) {
        const heading = line.match(/^##\s+(.+?)\s*$/);
        if (heading) {
            current = heading[1].toLowerCase();
            sections.set(current, "");
        } else if (current !== null) {
            sections.set(current, sections.get(current) + line + "\n");
        }
    }
    return sections;
}

export function findProblems(body, requiredSections) {
    const sections = readSections(body);
    const problems = [];

    for (const name of requiredSections) {
        const content = sections.get(name.toLowerCase());
        if (content === undefined) {
            problems.push(`missing section "## ${name}"`);
        } else if (content.trim() === "") {
            problems.push(`section "## ${name}" is empty`);
        }
    }

    // This only proves nobody skipped a question: an item ticked with "n/a" and a reason is the way out.
    const checklist = sections.get("checklist") ?? "";
    for (const line of checklist.split("\n")) {
        const unchecked = line.match(/^\s*[-*]\s+\[ \]\s*(.*)$/);
        if (unchecked) {
            problems.push(`unticked checklist item: "${unchecked[1]}"`);
        }
    }
    return problems;
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
    const problems = findProblems(process.env.PR_BODY ?? "", loadConfig().checks.prDescription.config.sections);
    if (problems.length > 0) {
        console.error("PR description does not follow .github/pull_request_template.md:");
        for (const problem of problems) {
            console.error(`  - ${problem}`);
        }
        process.exit(1);
    }
    console.log("PR description OK");
}

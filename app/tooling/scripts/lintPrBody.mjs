// Fails a pull request whose description lacks a section of .github/pull_request_template.md or leaves it empty.
// The required sections come from checks.prDescription.config.sections in automation.config.yml.
// Usage (CI): PR_BODY="$body" node app/tooling/scripts/lintPrBody.mjs
import { pathToFileURL } from "node:url";
import { loadConfig } from "./automationConfig.mjs";

// The template's HTML comments are instructions; a section with only those counts as empty.
// It repeats until stable: removing one comment can join the pieces around it into a new one ("<!<!---->--").
function stripComments(text) {
    let previous;
    let current = text;
    do {
        previous = current;
        current = previous.replace(/<!--[\s\S]*?-->/g, "");
    } while (current !== previous);
    return current;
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

// "Closes #12", "fixes #12" or "resolves owner/repo#12": the keywords GitHub uses to link and close an issue.
const ISSUE_LINK = /\b(close[sd]?|fix(e[sd])?|resolve[sd]?)\s+([\w.-]+\/[\w.-]+)?#\d+/i;

export function findProblems(body, requiredSections, requireIssueLink = false) {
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

    if (requireIssueLink && !ISSUE_LINK.test(stripComments(body))) {
        problems.push('no linked issue: add "Closes #<number>" (open an issue first)');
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
    const { sections, requireIssueLink } = loadConfig().checks.prDescription.config;
    const problems = findProblems(process.env.PR_BODY ?? "", sections, requireIssueLink);
    if (problems.length > 0) {
        console.error("PR description does not follow .github/pull_request_template.md:");
        for (const problem of problems) {
            console.error(`  - ${problem}`);
        }
        process.exit(1);
    }
    console.log("PR description OK");
}

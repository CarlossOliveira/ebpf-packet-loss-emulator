import assert from "node:assert/strict";
import test from "node:test";
import { findProblems as findProblemsIn } from "../scripts/lintPrBody.mjs";

const REQUIRED_SECTIONS = ["Summary", "Why", "Test plan", "Checklist"];

function findProblems(body) {
    return findProblemsIn(body, REQUIRED_SECTIONS);
}

const filled = "## Summary\nDoes a thing.\n\n## Why\nBecause.\n\n## Test plan\nRan make test.\n\n## Checklist\n- [x] Done\n- [X] n/a, no BPF change\n";

test("a filled-in description passes", () => {
    assert.deepEqual(findProblems(filled), []);
});

test("the untouched template fails on every section", () => {
    const template = "## Summary\n<!-- what -->\n\n## Why\n<!-- why -->\n\n## Test plan\n<!-- how -->\n\n## Checklist\n<!-- tick -->\n";
    assert.equal(findProblems(template).length, 4);
});

test("a missing section is reported", () => {
    const body = "## Summary\nx\n\n## Why\ny\n\n## Checklist\n- [x] ok\n";
    assert.deepEqual(findProblems(body), ['missing section "## Test plan"']);
});

test("an unticked checklist item is reported", () => {
    const body = filled + "- [ ] make test-bpf passes\n";
    assert.deepEqual(findProblems(body), ['unticked checklist item: "make test-bpf passes"']);
});

test("headings match regardless of case and CRLF line endings", () => {
    assert.deepEqual(findProblems(filled.toLowerCase().replaceAll("\n", "\r\n")), []);
});

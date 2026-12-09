// commitlint plugin with this repository's own rules.
// The header may cross the soft limit only inside its last word, up to the hard cap: the limit exists so that
// `git log --oneline` does not cut the subject, and finishing a word costs nothing.
export function checkHeaderLength(header, { soft, hard }) {
    if (header.length <= soft) {
        return true;
    }
    // Character `soft` must fall inside the last word: no space from position soft - 1 onwards.
    return header.length <= hard && header.lastIndexOf(" ") < soft - 1;
}

// Words of letters and digits joined by `-` or `.`, starting with a letter, in any casing.
const SCOPE_PATTERN = /^[A-Za-z][A-Za-z0-9]*(?:[-.][A-Za-z0-9]+)*$/;

export function checkScope(scope) {
    return SCOPE_PATTERN.test(scope);
}

export default {
    rules: {
        "scope-format": ({ scope }, when = "always") => {
            // commitlint joins several scopes with `/`, `\` or `,`; each one must match.
            const ok = !scope || scope.split(/[/\\,]/).every(checkScope);
            return [when === "never" ? !ok : ok, "scope must be words of letters and digits joined by - or ., starting with a letter"];
        },
        "header-max-length-last-word": ({ header }, when = "always", options) => {
            const ok = checkHeaderLength(header ?? "", options);
            const passes = when === "never" ? !ok : ok;
            return [
                passes,
                `header must be at most ${options.soft} characters, or ${options.hard} if only the last word crosses ${options.soft}`,
            ];
        },
    },
};

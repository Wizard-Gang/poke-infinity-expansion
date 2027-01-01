# Before a public push

Start from a trusted checkout. Review the source, licenses, intended destinations and authorship offline before staging. Never run proposed code with credentials. Use synthetic data for tests. The index contains the exact bytes for the next commit, even if the file visible in the editor has since changed.

Run from the repository root after staging each change.

```sh
git diff --cached --stat
git diff --cached --check
node tools/governance/check-staged.mjs
npm run check
```

Review the full staged diff privately. Repeat after every index change. Run the check for each commit before pushing a branch. A clean final tree cannot clear material from earlier commits. Do not post local output containing private file names or content.

The strict preflight reads raw Git objects without checkout filters or local replacements. It rejects unresolved entries, links, submodules, sensitive configuration paths, known credential patterns, binary data and files over 1 MiB. The only exception is a file whose exact path and SHA-256 are in the staged `reviewed-files.txt` of its import. That never excuses a credential pattern. A failed check stops the push. Fix the source, stage the correction and rerun the checks. Resolve any required asset exception through the source review process.

The required verification job runs the integration tests and an additional privacy scan of the actual index. That scan checks credential patterns even in binary data. The existing tree check remains responsible for allowed file types, content and provenance in CI. The privacy scan alone cannot authorize a push.

Neither check establishes ownership or detects all confidential information. Follow [the security policy](../SECURITY.md) if material may have been disclosed. Pause imports until the controls are working again.

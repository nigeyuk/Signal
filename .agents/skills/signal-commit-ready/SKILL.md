---
name: signal-commit-ready
description: Maintain Signal's PROJECT_STATE.md for each reviewable change. Use before any commit-ready handoff, staging review or commit, including fixes, tests, docs, skills and changes outside terrain.
---

# Commit-ready handoff

1. Read `AGENTS.md` and the current `PROJECT_STATE.md`. Inspect the working tree and index. Identify the exact work item, unrelated changes and the evidence needed to support readiness. A read-only review without edits needs no new entry.
2. Run appropriate checks for that item. Report actual commands, results and limits. Never call work ready if a required check failed or could not run. Do not infer successful engine tests from a source review.
3. Refresh the date, snapshot, workstream status and next action. Append one new Ready record per independent change using the five-line template in `PROJECT_STATE.md`. Use a unique ID, preserve history and include the paths, result, test evidence, limitations and follow-up. If another piece is ready later in the same session, repeat the process then.
4. If state is unwritable, present the proposed entry and mark the work **not ready for commit**. Otherwise review the whole change, including untracked files. When staging is authorised, ensure the state update and the work are staged together. Run `git diff --cached --check` and `pwsh -NoProfile -File .githooks/Check-ProjectState.ps1` at the root. If not staged, report the staged check as pending. Never stage or commit merely to test the process.
5. Reconcile any later edits with the evidence before handoff. Report record IDs, files, tests, unverified items and Git status. Do not commit or push unless explicitly asked.

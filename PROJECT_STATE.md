# Signal | Project state

**Last updated:** 2026-12-29 · **Phase:** project definition · **First priority:** ASC

## Current snapshot

Signal is an Unreal game project. Large-world terrain and satellite imagery are now Signal work. Custard Engine development has stopped. The existing camera brief is separate; its implementation is not authorised here.

| Workstream | State | Next proof |
| --- | --- | --- |
| ASC | Planned, first | ASC-01: validate a small grid and report its geometry, valid range and missing samples. |
| GDAL | Planned separately | GDAL-01: compare standalone conversion and editor-only integration on a clean machine. |
| GeoTIFF | Planned | Match a known elevation band to the reference terrain in physical coordinates. |
| Satellite base material | Planned | Align synthetic control points, then a permitted image. |
| Large worlds | Planned | Measure two adjoining tiles, then scale up against agreed budgets. |
| Other work | Open | Add a row when Nigel defines another workstream; keep this list extensible. |

**Baseline inspected:** `H:\Signal`, branch `master`, revision `cbc1d6d` before this proposal. `Signal.uproject` declares a runtime module. `Source/SignalEditor.Target.cs` targets 5.9. The local engine is `G:\UE59` (5.9.0). Recheck these on each machine. No terrain plugin, GDAL integration, satellite material or working import has been demonstrated.

**Next authorised action:** review and, if accepted, apply the planning patch. **Next proposed implementation:** ASC-01, only on instruction. See [the brief](Docs/Signal_World_Project_Brief.md). Do not start GDAL or camera development by inference.

**Open choices:** representative source and rights, horizontal and vertical references, gap treatment, target world extent and resolution, hardware budgets, plugin boundary, GDAL deployment and imagery provider. A synthetic local grid can establish reader correctness while those decisions are open.

## How to maintain this file

Read this file at the start of each task. Refresh the snapshot and date when the work is ready for commit. Append a fresh record below the history marker for **each** independent change, before declaring readiness. Keep it in the same commit as the work. Preserve historical entries. If the same item changes again before a commit, add a superseding record; do not erase the original. Do not use a future commit hash.

Keep the following five lines together, with a blank line between records. Replace every example value. Use a new ID, a real date, single-line fields and evidence another person can reproduce. The PowerShell checker tests the staged record shape, not the substance.

```text
### Ready: ASC-01a | 2026-12-29 | Short description of the work
- Scope: Paths changed and observable result.
- Evidence: Checks actually run and their results.
- Limits: Known issues, omitted checks and why, or none.
- Next: Next action or decision, including any dependency.
```

## Ready history

### Ready: PLAN-01 | 2026-12-29 | Define Signal world work and Grumpy's handoff process
- Scope: Project brief, root agent guidance, project skills, this state file and an optional staged-state guard. Planning only.
- Evidence: Compared the actual Signal baseline with local UE 5.9 headers; checked patch application, skill frontmatter and staged-state guard in an isolated Git test checkout.
- Limits: No Unreal code, build, data import or live editor test. The optional Git hook launcher is unverified; the PowerShell checker was run directly. This entry is part of a proposed patch, not proof of a commit.
- Next: Review the patch and agree the first ASC-01 task; select a permitted sample grid.

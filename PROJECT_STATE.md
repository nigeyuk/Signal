# Signal | Project state

**Last updated:** 2026-12-29 · **Phase:** ASC reader verification · **First priority:** ASC

## Current snapshot

Signal is an Unreal game project. Large-world terrain and satellite imagery are now Signal work. Custard Engine development has stopped. The existing camera brief is separate; its implementation is not authorised here.

| Workstream | State | Next proof |
| --- | --- | --- |
| ASC | ASC-01 native reader passes synthetic tests | Read a permitted real ASC and independently verify geometry, valid range and missing count. |
| GDAL | Planned separately | GDAL-01: compare standalone conversion and editor-only integration on a clean machine. |
| GeoTIFF | Planned | Match a known elevation band to the reference terrain in physical coordinates. |
| Satellite base material | Planned | Align synthetic control points, then a permitted image. |
| Large worlds | Planned | Measure two adjoining tiles, then scale up against agreed budgets. |
| Other work | Open | Add a row when Nigel defines another workstream; keep this list extensible. |

**Baseline inspected:** Signal checkout at `H:\Signal`, branch `master`, revision `d1f2571` before the reader change. The planning files and terrain design brief are present. The new standard-library reader lives under `Tools/Terrain`, outside the Unreal targets.

**Next action:** Review the synthetic reader change and select a permitted ASC with independent reference values. Real-sample verification remains open.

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

### Ready: ASC-01a | 2026-12-29 | Verify the native ASC reader on synthetic grids
- Scope: Tools/Terrain/AscGridReader.h, Tools/Terrain/AscGridReader.cpp, Tools/Terrain/Tests/AscGridReaderTests.cpp and PROJECT_STATE.md. The stream and file readers retain source elevations, north-first order, origin convention, pitch and a separate missing mask.
- Evidence: From a fresh temporary directory in an x64 VS Developer Command Prompt, ran `cl /nologo /std:c++17 /EHsc /W4 /WX "H:\Signal\Tools\Terrain\AscGridReader.cpp" "H:\Signal\Tools\Terrain\Tests\AscGridReaderTests.cpp" /Fe:AscGridReaderTests.exe && .\AscGridReaderTests.exe`. Exit 0. Both 3 x 2 headers gave footprint (100,200) to (130,220), the same six centres at pitch 10, valid range -2 to 13 and one missing south-centre cell. Flat, all-missing, wrapped data, sentinel, file/sidecar, malformed header/sample, count/byte overflow, budget, truncated and extra-value cases passed.
- Limits: Synthetic inputs only. A permitted real ASC and independent reference measurements are still needed to finish ASC-01. The reader was built standalone. Unreal integration and terrain conversion were outside this check.
- Next: Review the reader and verify a permitted sample against its documented dimensions, origin convention, pitch, bounds, valid range and missing count.

# Signal | Project state

**Last updated:** 2026-12-29 · **Phase:** ASC-01 verified · **First priority:** ASC

## Current snapshot

Signal is an Unreal game project. Large-world terrain and satellite imagery are now Signal work. Custard Engine development has stopped. The existing camera brief is separate; its implementation is not authorised here.

| Workstream | State | Next proof |
| --- | --- | --- |
| ASC | ASC-01 verified on synthetic grids and a real terrain tile converted to ASC | ASC-02: prove the conversion to a Landscape-compatible grid, subject to approval. |
| GDAL | Planned separately | GDAL-01: compare standalone conversion and editor-only integration on a clean machine. |
| GeoTIFF | Planned | Match a known elevation band to the reference terrain in physical coordinates. |
| Satellite base material | Planned | Align synthetic control points, then a permitted image. |
| Large worlds | Planned | Measure two adjoining tiles, then scale up against agreed budgets. |
| Other work | Open | Add a row when Nigel defines another workstream; keep this list extensible. |

**Baseline inspected:** Signal checkout at `H:\Signal`, branch `master`, revision `55496e6` before the tools relocation. The planning files and terrain design brief are present. The standalone reader and tests live under `Source/Signal/Tools/Terrain`. The `.ubtignore` in `Source/Signal/Tools` keeps these sources outside the Unreal module build. See TOOLS-02 for the current test command. The original paths below are historical.

**Next action:** Review the relocation and real-sample evidence. Begin ASC-02 only when authorised.

**Open choices:** production source and rights, world reference, gap treatment, target world extent and resolution, hardware budgets, plugin boundary, GDAL deployment and imagery provider. A synthetic local grid can establish reader correctness while those decisions are open.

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

### Ready: TOOLS-01 | 2026-12-29 | Move standalone tools under Source
- Scope: Move Tools/Terrain and its Tests directory to Source/Tools/Terrain. Update this snapshot. No C++ edits, build rule changes or new Unreal modules.
- Evidence: On an isolated copy of 55496e6, Git identified all three files as 100% renames. In a temporary x64 MSVC build directory, ran `cl /nologo /std:c++17 /EHsc /W4 /WX "<root>\Source\Tools\Terrain\AscGridReader.cpp" "<root>\Source\Tools\Terrain\Tests\AscGridReaderTests.cpp" /Fe:AscGridReaderTests.exe && .\AscGridReaderTests.exe` with the checkout path substituted for <root>. Build and tests passed. The staged state guard and diff check passed in the test checkout.
- Limits: No Unreal build or editor launch. Source/Tools is a sibling of Source/Signal, not part of the Signal module. The previous record retains its original paths.
- Next: Use the new paths for future standalone builds. Keep generated binaries and source data outside the repository.

### Ready: ASC-01b | 2026-12-29 | Verify the reader against the TF17se terrain tile
- Scope: Real-data verification only. The Environment Agency 2022 1 m DTM tile TF17se_DTM_1m.tif was converted to temporary ASC outside the repository with Pillow and NumPy, preserving the source values with 17 significant digits. Environment Agency copyright and/or database right 2022. All rights reserved.
- Evidence: Repeated the comparison with the relocated reader, compiled using MSVC C++17 /O2 /W4 /WX. All 25,000,000 elevations matched the original float32 TIFF exactly and every sample centre matched the .tfw transform. British National Grid (EPSG:27700), 5000 x 5000 at 1 m, bounds (515000,370000) to (520000,375000), range 5.8449997901916504 to 35.917999267578125 m, zero missing cells. TIFF SHA-256 ae269bb059052bc70de60c1d19373918f4383a3b1bb35b19977e79eea2498580.
- Limits: Derived ASC, not an original producer-supplied ASC. The real tile has no missing cells; synthetic tests cover missing data. No GDAL integration, Unreal import, resampling or survey accuracy claim.
- Next: ASC-01 reader checks are complete. Propose ASC-02 conversion tests for separate approval.

### Ready: TOOLS-02 | 2026-12-29 | Relocate standalone tools into the Signal module directory
- Scope: Move the three reader and test files into Source/Signal/Tools/Terrain, add Source/Signal/Tools/.ubtignore, and update the current snapshot in PROJECT_STATE.md. Supersedes the location in TOOLS-01.
- Evidence: From a fresh temporary directory in an x64 VS Developer Command Prompt, ran `cl /nologo /std:c++17 /EHsc /W4 /WX "H:\Signal\Source\Signal\Tools\Terrain\AscGridReader.cpp" "H:\Signal\Source\Signal\Tools\Terrain\Tests\AscGridReaderTests.cpp" /Fe:AscGridReaderTests.exe && .\AscGridReaderTests.exe`. Exit 0 for both fixture conventions, sample cases, diagnostics and file reads. Inspected UE 5.9 UEBuildModuleCPP.cs and confirmed the marker stops recursive source discovery.
- Limits: Standalone synthetic suite only. Unreal build and real-tile comparison were not rerun for this directory move.
- Next: Review the staged relocation and use the paths above for future standalone tests.

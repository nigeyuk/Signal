# Signal | Project state

**Last updated:** 2026-12-30 · **Phase:** ASC-01 verified · **First priority for terrain:** ASC

## Current snapshot

Signal is an Unreal game project. Large-world terrain and satellite imagery are now Signal work. Custard Engine development has stopped. The third-person camera is a separate workstream.

| Workstream | State | Next proof |
| --- | --- | --- |
| ASC | ASC-01 verified on synthetic grids and a real terrain tile converted to ASC | ASC-02: prove the conversion to a Landscape-compatible grid, subject to approval. |
| GDAL | Planned separately | GDAL-01: compare standalone conversion and editor-only integration on a clean machine. |
| GeoTIFF | Planned | Match a known elevation band to the reference terrain in physical coordinates. |
| Satellite base material | Planned | Align synthetic control points, then a permitted image. |
| Large worlds | Planned | Measure two adjoining tiles, then scale up against agreed budgets. |
| Third-person camera | Source checkpoint `ecc322c`. UE 5.9 built and loaded SignalCamera, and 81 standalone checks passed. Two curve assets are staged under Content/ExternalSources. Green debug lines and the Enhanced Input shoulder swap are pending an Editor build. Q is saved in IMC_Default. Nigel reported a 0.0 cm applied gap with 5 cm configured. | Verify both Float Curve assignments, debug drawing and shoulder switching, run all four Orbit tests and check clear and blocked sweeps, movement and fade restoration in PIE. |
| Other work | Open | Add a row when Nigel defines another workstream; keep this list extensible. |

**Camera reference:** The [PloxTools Third Person Camera documentation](https://ploxtoolsdeveloper.github.io/PloxTools.github.io/plugins_pc/camera/overview/), including its linked systems and API reference, is the sole design reference for SignalCamera. `Docs/Signal_Third_Person_Camera_Design_Brief.pdf` is superseded and retained for history only. Match documented behaviour and runtime controls in Blueprint and C++ with Signal's own implementation. Flag undocumented details for testing rather than treating assumptions as requirements.

**Camera scope (target, not implementation status):** Cover the full documented system: pivot and shoulder framing, timed overrides and resets, rotation and position lag, follow and limits, target tracking, spline paths, movement anticipation, pitch and speed effects, animation and shake, predictive collision, occluder and character dithering, view control, settings, events and debug tools.

**Baseline inspected:** Signal checkout at `H:\Signal`, branch `master`, revision `7bf1a0c`. The standalone reader and tests live under `Source/Signal/Tools/Terrain`. The `.ubtignore` in `Source/Signal/Tools` keeps these sources outside the Unreal module build. See TOOLS-02 for the current test command. The original paths below are historical.

**Camera in progress (not a Ready record):** `Plugins/SignalCamera` adds a local character camera, shoulder swaps and swept collision recovery. `Signal.uproject` enables it and `.gitignore` excludes its generated binaries. Nigel built SignalEditor Win64 Development on UE 5.9; the UBT log confirmed success and the plugin, project and engine build IDs matched. The headless editor loaded SignalCamera and reported Success for `Signal.Camera.Orbit.Collision` and `Signal.Camera.Orbit.Shoulder` (2 tests, exit 0; `Saved/Logs/SignalCameraOrbitLocal.log`). The run used `-Multiprocess -nullrhi -unattended -DDC-NoDefaultGraph -DDC=(Local(Path=H:/Signal/Saved/SignalCameraDDC)) -LocalDataCachePath=H:/Signal/Saved/SignalCameraDDC -ExecCmds="Automation RunTests Signal.Camera.Orbit" -TestExit="Automation Test Queue Empty"` after SDK and Zen startup stalled in the sandbox. These tests cover the same math as the standalone MSVC harness: 180 cm contact with 2 cm clearance gave 178 cm; recovery towards 300 cm reached 255.118708177 cm in 100 ms at 30, 60 and 120 fps. Reblocking, zero length, initial penetration and interrupted shoulder swaps passed. No live sweep, PIE or stock trace yet. The guard rejected the existing staged content without a staged state update. No camera work was staged.

**Probe visualisers in progress (not a Ready record):** `SignalCameraComponent.h/.cpp` add two default-off switches under Signal > Debug. A green line shows the sweep and the radius is shown in cm; amber shows the applied gap from first contact to the safe limit, independent of recovery. Drawing is excluded from Shipping. MSVC 14.50 /Zs passed using the existing UE 5.9 component compiler settings, without regenerating reflection code. A temporary MSVC C++20 /W4 /WX harness checked the difference between zero-clearance and configured-clearance calls to `SafeDistance`: 180 to 178 cm, 1.5 to 0 cm near the pivot, and no applied gap for a clear path, initial overlap, zero length or zero clearance. Shoulder and recovery cases also passed. No new editor build, automation run or visual verification yet.

**Clearance diagnostics in progress (not a Ready record):** `SignalCameraComponent.h/.cpp` now show the configured gap, sweep state and applied gap separately. A clear sweep uses no clearance; an ordinary hit with sufficient room should use the full 5 cm, while an initial overlap has no available gap. Collision clearance math is unchanged. `Private/Tests/SignalOrbitTests.cpp` covers all three cases and a hit closer than the requested gap. The live cause of the reported zero is unconfirmed.

**Movement framing in progress (not a Ready record):** `SignalCameraComponent.h/.cpp`, `Public/SignalOrbit.h` and `Private/Tests/SignalOrbitTests.cpp` add speed effects. Horizontal speed blends from idle above 10 cm/s to full effect at 200 cm/s. Trial defaults are 60 cm extra orbit distance and a 100 degree Moving FOV, with separate switches, rates and optional curves. Full-speed FOV is an absolute target rather than a maximum offset. Distance changes before the sweep and is not smoothed again unless the lens was compressed. These are speed effects, not directional anticipation.

**Checks for both changes:** MSVC 14.50 /Zs passed on the component and automation test translation units using existing UE 5.9 compiler settings. A temporary standalone C++20 /W4 /WX harness ran the three orbit test bodies with a substitute assertion adapter: 69 checks, zero failures, including 30/60/120 fps, stop, cut and collision recovery. No refreshed Unreal reflection, editor build, Unreal automation, curve asset or PIE check for the new changes. No staging or commit.

**Dithering in progress (not a Ready record):** New `Plugins/SignalCamera/Source/SignalCamera/Private/SignalCameraDithering.cpp`, changes to `SignalCameraComponent.h/.cpp`, `Public/SignalOrbit.h` and `Private/Tests/SignalOrbitTests.cpp`. The local camera separately queries Visibility from pivot to final lens for tagged actors and around the lens. Default tag `Dither`, opt-in, minimum opacity 0.15, speed 4 opacity units/s, sweep 12 cm and overlap 30 cm. Actor groups fade via per-slot dynamic instances and restore original overrides. Optional owner and attached mesh proximity checks, class exclusions, Reset Dithering and green target/slot counts are included. Collision response is not changed. This uses component materials, not per-viewport rendering. Existing dynamic material overrides are copied at fade start, not synchronised per frame.

**Dithering checks:** MSVC 14.50 /Zs passed for the component, new implementation and test source using existing UE 5.9 compiler settings. The temporary standalone C++20 /W4 /WX assertion harness ran the four orbit test bodies: 81 checks, zero failures, including fade, reversal, pause and restoration at 30/60/120 fps. The harness tests math only. No new reflection, Unreal build, automation, live traces or material rendering verified. Nigel reported a visible result at scalar 0.5; the updated working copy of `Content/Materials/M_DitherCamera.uasset` contains SignalDitherOpacity, DitherTemporalAA, MaterialExpressionScalarParameter and BLEND_Masked in its readable strings. This is not a graph wiring or rendering check. The material was independently staged and then modified again during this work. The agent did not edit or stage the asset.

**Checkpoint evidence (2026-12-30):** The UE 5.9 editor build at 10:41 produced fresh component, dithering and test objects and a SignalCamera DLL with the same build ID as Signal. Generated reflection includes MovingFOV and DitherMinOpacity. `Saved/Logs/Signal.log` confirms the module loaded at 10:43. Re-ran the four test bodies using the standalone MSVC 14.50 C++20 /W4 /WX assertion adapter: 81 checks, zero failures. The records below cover source and math only, not a gameplay sign-off. Assets, including the latest material and character Blueprint, and project configuration changes under Config are outside this checkpoint.

**Speed curves:** The two CSVs in `SourceArt/Camera/Curves` have corresponding staged assets under `/Game/ExternalSources`. In `BP_ThirdPersonCharacter` verify the assignment of `CF_SpeedDistance` and `CF_SpeedFOV` to the matching Signal > Speed Effects fields. Both axes are normalised; neither axis uses seconds. With default settings, 105 cm/s targets 339 cm orbit distance and 93.4 degrees before smoothing and collision. Both effects reach their maximum at 200 cm/s; raise Full Effect Speed to separate walking from running if both already exceed this threshold.

**Camera debug lines (in progress):** `SignalCameraComponent.h/.cpp` and `SignalCameraDithering.cpp` replace the probe and dither wireframes with one thin green line. With both enabled, the probe path takes priority. Radius text and amber clearance remain. MSVC 14.50 /Zs passed for the component, dithering and orbit test source against existing UE 5.9 settings. Source checks confirmed the line guards, labels and absence of debug spheres. No visual test yet.
**Shoulder shortcut (in progress):** `Content/Input/Actions/IA_SwapShoulder.uasset` is a Boolean action; `Content/Input/IMC_Default.uasset` maps Q. The existing player controller references IMC_Default. `SignalCamera.uplugin` and `SignalCamera.Build.cs` declare EnhancedInput. `SignalCameraComponent.h/.cpp` replace the raw key check with the editable Swap Shoulder Action defaulting to IA_SwapShoulder. The active local camera binds Started to SwapShoulder on the pawn's Enhanced Input component and removes its own binding on replacement, deactivation or unregister. No Blueprint edits.
**Shoulder checks:** UE 5.9 Python commandlet saved both inputs. Its Git provider tried to add the action and was denied access to the index; only the two previously staged curves remain staged. A separate headless reload with GitSourceControl disabled exited 0 and verified the Boolean action, 12 original action/key/trigger/modifier entries and one Q mapping. MSVC 14.50 /Zs passed for the component, dithering and orbit tests using existing build settings plus EnhancedInput headers, generated includes and import defines. Source checks confirmed one Started binding, cleanup and no raw key polling. New reflection, full build and live input still need verification.
**Next action:** Rebuild SignalEditor, confirm Signal > Input > Swap Shoulder Action is IA_SwapShoulder, then in PIE test each debug switch alone and together. Tap, hold and tap Q again to check one smooth swap per press; rebind Q in IMC_Default and verify only the new key works. Run `Signal.Camera.Orbit` in Unreal. Confirm the Masked material scalar `SignalDitherOpacity` defaults to 1.0. In PIE enable dithering and its debug display on `BP_ThirdPersonCharacter`. Test a wall tagged Dither with Query collision, Visibility Block and Camera Ignore; check fade, restoration and target/slot counts. Change Camera to Block and recheck the 5 cm clearance. Test owner and attached meshes, movement and recovery. Retain `BP_ThirdPersonCharacter1` as the stock control. Begin ASC-02 only when authorised.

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

### Ready: CAM-REF-01 | 2026-12-30 | Adopt PloxTools as the camera design reference
- Scope: Record Nigel's reference change and the feature parity target in PROJECT_STATE.md only. Keep the PDF, source and assets intact.
- Evidence: Checked the supplied overview and linked framing, anticipation, dithering and debug pages against the current SignalCamera component. Reviewed the state diff and verified the previous history is intact.
- Limits: Documentation decision only. No new implementation, build, PIE run or parity claim. The staged guard still requires a staged state update for the existing index.
- Next: Verify the probe visualisers in PIE, then propose runtime framing as the first parity check: interrupt a blend, reset it and confirm collision still limits the visible camera distance.

### Ready: CAM-ORBIT-01 | 2026-12-30 | Checkpoint the local orbit camera source
- Scope: Add Plugins/SignalCamera runtime module, character camera, shoulder blend and collision recovery, enable it in Signal.uproject and ignore its generated binaries in .gitignore. Include orbit tests and this state update.
- Evidence: The earlier UE 5.9 run passed Collision and Shoulder in Saved/Logs/SignalCameraOrbitLocal.log. The current DLL and project have matching build IDs, and Saved/Logs/Signal.log shows SignalCamera loaded. Both test bodies passed again in the standalone suite.
- Limits: Source checkpoint only. The earlier automation predates the later changes. No fresh Unreal automation, stock comparison or verified live sweep. No Content assets included.
- Next: Run Signal.Camera.Orbit and compare the two character Blueprints in an isolated scene.

### Ready: CAM-PROBE-01 | 2026-12-30 | Checkpoint probe visualisers and clearance diagnostics
- Scope: SignalCameraComponent.h/.cpp add independent development overlays for radius and clearance. SignalOrbitTests.cpp covers the applied gap; the display separates configured value, sweep state and applied amount.
- Evidence: Nigel confirmed the probes draw. The current component compiled and loaded. The standalone Collision test passed for clear, blocked, initial overlap and near-pivot cases, including a 5 cm configured gap.
- Limits: The cause of the reported 0.0 cm reading is unknown. The new readout has not been verified against a live blocking wall.
- Next: Compare Camera Ignore and Camera Block on the same wall with 5 cm set.

### Ready: CAM-SPEED-01 | 2026-12-30 | Checkpoint speed-based distance and FOV
- Scope: SignalCameraComponent.h/.cpp, SignalOrbit.h and SignalOrbitTests.cpp add horizontal-speed framing, independent rates and curves, and collision-aware pullback.
- Evidence: The rebuilt reflection includes MovingFOV. The standalone Movement test passed the speed thresholds, cut, stop, wall recovery and 30/60/120 fps checks.
- Limits: No live tuning or curve asset test. This is not directional anticipation or general runtime framing.
- Next: Check start, stop, strafe and backpedal in PIE with and without a nearby wall.

### Ready: CAM-DITHER-01 | 2026-12-30 | Checkpoint opt-in camera dithering source
- Scope: SignalCameraDithering.cpp, SignalCameraComponent.h/.cpp, SignalOrbit.h and SignalOrbitTests.cpp add tagged occluder and owner fades, material restoration, reset and debug counts.
- Evidence: The 10:41 editor build produced SignalCameraDithering.cpp.obj and DitherMinOpacity reflection. The standalone Dithering test passed pause, reversal and restoration at 30/60/120 fps. The full standalone suite passed 81 checks.
- Limits: Only the fade math was exercised. The live visibility query, slot restoration, attached equipment and rendered material remain untested. The material is outside this source checkpoint.
- Next: Verify target and slot counts and the rendered fade in PIE, then check restoration on a camera cut.

### Ready: CAM-CURVES-01 | 2026-12-30 | Prepare speed distance and FOV curve source data
- Scope: Add `SourceArt/Camera/Curves/CF_SpeedDistance.csv` and `CF_SpeedFOV.csv` as a paired tuning preset. Pullback leads the FOV change. No runtime code, Blueprint or binary asset changes.
- Evidence: Checked the UE 5.9 CSVImportFactory and CurveBase Float Curve import path for headerless time/value rows and linear interpolation. PowerShell validated nine ordered keys per file, 0 and 1 endpoints and 1,001 interpolated samples in range. At 0, 105, 200 and 600 cm/s the default targets were 300/90, 339/93.4, 360/100 and 360/100 (cm/degrees).
- Limits: CSV data only. No editor launch, asset import, assignment or PIE check. The shape is a first tuning choice, not a documented PloxTools preset.
- Next: Import as Float Curves, assign both in Signal > Speed Effects and test the transition in both directions at walking and running speeds.

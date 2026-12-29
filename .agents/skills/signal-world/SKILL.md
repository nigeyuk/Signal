---
name: signal-world
description: Design, implement or review Signal's Unreal Landscape conversion, editor import, terrain georeferencing, World Partition tiles, height encoding, satellite base material and seam tests.
---

# Terrain and imagery in Unreal

Read `Docs/Signal_World_Project_Brief.md` and `PROJECT_STATE.md`. Confirm the active engine version, target, source metadata and scope. Use `$signal-asc` or `$signal-gdal` for format-specific work.

1. Write down the source footprint, sample positions, target lattice, world anchor, axis mapping, units and vertical reference. Verify at least three non-collinear points and a non-symmetric height pattern. Distinguish raster cell coverage from the span of Landscape vertices. Refuse unknown units or an ambiguous geographic placement. Do not flip automatically.
2. Check section, component and vertex counts against the installed engine. Show the consequences of crop, pad or resample before changing any data. Handle a constant surface without dividing by its range. Keep gaps separate until an explicit policy is approved. Calculate a common vertical reference and scale, check representable limits and verify decoded heights in centimetres.
3. Inspect `LandscapeFileFormatInterface.h`, `LandscapeEditorModule.h`, `LandscapeDataAccess.h` and the actual import call sites. Distinguish per-sample `DataScale.Z` from the actor Z scale. Verify the factor of 128 at the boundary. Keep format registration and teardown paired in an editor module. If the dialog cannot express the recipe, propose a separate import action. Do not patch engine code.
4. Test a disposable level with independently measured height, corner and distance markers. Handle errors and cancellation without partial assets. Verify save/reopen, repeat import and a game build without editor dependencies when authorised.
5. For tiles, use one lattice and ensure shared edge heights agree exactly. Measure memory including output buffers. Test streaming and reloading. For imagery, check rights before acquisition, verify mapped footprint and UVs with synthetic markers first, and measure registration and seams at different mip levels. Do not substitute an image for elevation.
6. Record what was actually measured, not just what compiled. Use `$signal-commit-ready`.

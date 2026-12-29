---
name: signal-gdal
description: Plan, validate and review Signal's separate GDAL subproject, GeoTIFF elevation and image reads, GDAL/PROJ deployment, spatial references, raster windows and AAIGrid parity tests.
---

# GDAL and GeoTIFF

Read the GDAL section of `Docs/Signal_World_Project_Brief.md` and current decisions in `PROJECT_STATE.md`. Do not make GDAL a prerequisite for the native ASC path.

1. Establish the scope. For an evaluation, inspect available tools and version information first. Compare a reproducible offline CLI step and an editor-only library boundary. Record data and DLL discovery, architecture, licences, provenance, version pins, maintenance burden and clean-machine behaviour. Do not install, vendor or change global PATH without approval.
2. Test local, permitted fixtures read-only. Disable unnecessary network access. Verify the actual driver, band count and selected band, dimensions, type, block size, scale, offset, unit, NoData and mask. Distinguish an elevation band from an RGB image. Apply the validity mask in the raw value domain before converting valid values to physical units.
3. Inspect the six affine coefficients, sample convention, CRS, axis order and vertical reference. Report missing metadata. Do not treat angular spacing as linear or assume a vertical datum conversion. Refuse unsupported transforms until a tested reprojection exists. Keep original metadata and the derived target transform.
4. Read bounded windows. Account for edge blocks and resampling overlap. Keep dataset ownership explicit and avoid sharing a mutable handle across workers. Release handles on error and cancellation. Check peak memory, missing dependencies, corrupt input and offline operation.
5. Compare the brief's ASC fixture with GDAL AAIGrid at sufficient precision. Check an equivalent GeoTIFF against independently known control points, masks, elevations and footprint. Explain discrepancies before changing either reader. Use `$signal-world` for placement and `$signal-commit-ready` for handoff.

# Signal | Building large worlds from real terrain

**Project brief · 29 December 2026 · Unreal Engine 5.9 · Planning only**

## What a successful import looks like

Choose an elevation grid in the Signal editor, inspect its position, scale and gaps, then create a Landscape in a test level. A measured hill should have the right height, distance and direction. Add a satellite image as a base material later: a road intersection in the image should land on the corresponding point in the landscape, even across a tile edge. Reopen the level and get the same result.

Signal is the game project. Unreal is the engine. The goal is to carry forward the world-building capability, not to continue Custard Engine or port its architecture wholesale. The camera work remains separate. This brief does not authorise implementation.

## Workstreams, not a closed roadmap

| Workstream | First result to demonstrate | Relationship |
| --- | --- | --- |
| **ASC — first priority** | Import an Arc/Info ASCII Grid into a disposable Landscape with independently checked scale, orientation and elevations. | Proposed native reader; no GDAL dependency for the first test. |
| **GDAL — separate subproject** | Prove a reproducible, offline raster read on the target Windows editor machine. | Compare an external preprocessing tool with an editor-only integration before choosing. |
| **GeoTIFF elevation** | Read a selected height band and match the ASC result for the same surveyed area. | Reuse the terrain conversion and placement rules. GDAL is a candidate backend. |
| **Satellite base layer** | Align a permitted, georeferenced image to known landmarks using the terrain's world transform. | Imagery changes the material, not height. No provider selected. |
| **Large-world delivery** | Load, unload and revisit adjacent terrain and imagery tiles with no visible join or positional drift. | Test World Partition and bounded imports before promising any world size. |

Add new workstreams in [PROJECT_STATE.md](../PROJECT_STATE.md) as Nigel defines them. A new idea is not an implementation instruction. Record its intended result, dependencies and first proof; do not force unrelated systems into the terrain pipeline.

## First deliverable: ASC

**ASC-01 — Validate the source before touching Unreal assets.** Read the [Esri ASCII raster specification](https://desktop.arcgis.com/en/arcmap/latest/manage-data/raster-and-images/esri-ascii-raster-format.htm). The extension alone is not proof of format. Validate a small synthetic grid and a real, permitted sample. Inspect dimensions, origin convention, spacing, valid elevation range and missing count. A reader that reports these correctly is a useful first commit, not a finished importer.

**ASC-02 — Prove the conversion.** Make the source-to-world mapping explicit and testable without the editor. Show the requested vertex dimensions, horizontal spacing, vertical reference, estimated quantisation error, gaps and any crop, padding or resampling before applying them. Keep the source unchanged. Reject unresolved units, missing data and out-of-range heights rather than quietly changing them.

**ASC-03 — Prove the editor workflow.** Register the format in a project-owned editor extension or use a dedicated import action if the stock dialog cannot express the required inputs. Use a new test level. Verify measured heights and corners, cancellation, failure without partial assets, save/reopen and a repeat import with the same settings. Verify a game target does not require editor libraries. A successful compile alone does not pass this test.

### A small test with a known answer

Use this 3 × 2 grid to test the reader, **not** as a Landscape size. For this test only, declare metres on all axes and use a local coordinate frame.

```text
ncols 3
nrows 2
xllcorner 100
yllcorner 200
cellsize 10
NODATA_value -9999
11 12 13
-2 -9999 4.5
```

- The north-west sample is 11 at (105, 215); the south-east is 4.5 at (125, 205). The south-west height is −2. Exactly one sample is missing. The valid range is −2 to 13.
- Replacing the origin with `xllcenter 105` and `yllcenter 205` must yield identical sample positions. The outer footprint is 30 × 20 m; the distance between extreme sample centres is 20 × 10 m. Confusing these shifts the imagery or stretches the terrain.
- For an editor test, generate a separate 1009 × 1009 grid with unequal corner markers and a known ramp. With a 1 m sample pitch and one vertex per centre, the vertex span is 1008 m per axis. Check that span in the level, not just in the import dialog.

## One spatial contract for all sources

Keep the original grid and the proposed Landscape layout distinct. Record source identity and rights, dimensions, sample meaning, transform, CRS (coordinate reference system), horizontal and vertical units, vertical datum if known, missing mask and valid range. Keep the import recipe with the result: local origin, axis directions, vertical reference, target spacing, resampling and gap policy, scale and tile layout. Treat unknown as unknown. A local-only test can use explicit units without a CRS; geographic alignment cannot.

Use double precision for geospatial positions. Convert to local coordinates relative to a recorded anchor before handing data to Unreal. Do not treat degrees as metres, infer a vertical datum from a horizontal CRS or flip a raster twice. For a north-up ASC with lower-left **corner** (x, y), cell size s, zero-based column c and row r, sample centres are:

`east = x + (c + 0.5) × s; north = y + (nrows − r − 0.5) × s`

For a **centre** header subtract half a cell on each axis once to recover the lower-left corner. For GeoTIFF use the actual [affine transform](https://gdal.org/en/stable/tutorials/geotransforms_tut.html), including any rotation, and establish sample semantics before applying offsets.

### Unreal integration proposal

Prefer an editor-only project plugin. Keep raster decoding independent of Landscape, and keep GDAL and LandscapeEditor out of the game module. Verify the route against the installed 5.9 source: `LandscapeFileFormatInterface.h` exposes validation/import; `LandscapeEditorModule.h` exposes heightmap format registration. A format reader alone does not establish a georeferenced world origin or an imagery workflow.

Use the [Landscape technical guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/landscape-technical-guide-in-unreal-engine) to choose compatible vertex and component counts. For the 5.9 height encoding, with actor Z scale S > 0 and height difference d in centimetres from a chosen reference, the proposed code is `round(32768 + 128 × d / S)`. Reject values outside the representable range before clamping. One code step is S/128 cm. Keep the reference elevation in placement, and check the decoded height against half a step plus numerical tolerance. Use one vertical mapping across neighbouring tiles.

## GDAL and GeoTIFF

**GDAL-01 — Compare deployment options.** Benchmark an offline command-line conversion against a small editor-only adapter. Record version, build provenance, transitive licences, DLL and data-file discovery, supported drivers, error reporting, peak memory and repeatability on a clean machine. Prefer the smallest maintainable option that meets the workflow. Do not require a system-wide install or a modified engine. Keep a missing GDAL installation from breaking native ASC.

**GDAL-02 — Check a known raster.** Use [AAIGrid](https://gdal.org/en/stable/drivers/raster/aaigrid.html) as an independent comparison, not the only source of expected results. Check [GTiff](https://gdal.org/en/stable/drivers/raster/gtiff.html) with a known elevation band, signed or floating samples, scale/offset, units, mask, CRS and transform. A TIFF is not necessarily a heightmap. Inspect the band explicitly. Reject ambiguous, rotated or geographic grids until a tested conversion to the chosen local frame exists. Compare control points and physical elevations, not just pixel arrays.

## Imagery and scale

**Image test.** Start with a synthetic checkerboard and three non-collinear markers. Use the same world anchor as the terrain. Reproject a permitted orthorectified image into the target frame and compute material coordinates from its mapped footprint, not a stretched fit to the mesh. Measure marker error in metres and pixels, including at a tile boundary. Check missing coverage, mip levels and alignment after reload. Set a tolerance from source accuracy and target resolution before testing a real image. Record provider, permitted uses, attribution and redistribution terms before storing or shipping imagery.

**Scale test.** Begin with two adjacent tiles, then a 2 × 2 test and a representative larger area. Use a common sample lattice and identical shared edge vertices. Read bounded windows with the overlap needed by the resampler. A row-streaming parser does not guarantee bounded memory if the editor allocates a whole output array. Measure peak memory, import duration, disk use, cancellation behaviour and streaming cost separately. Compare seam heights, normals and imagery before and after a [World Partition tiled import](https://dev.epicgames.com/documentation/en-us/unreal-engine/importing-and-exporting-landscape-heightmaps-in-unreal-engine). Set budgets from measured results and target hardware, not a guessed maximum map size.

## Decisions still needed

- **Before a real import:** select a representative ASC and confirm its origin, units, CRS or local-only status, vertical reference, and missing-data treatment.
- **Before large-world claims:** agree target area, ground resolution, supported hardware, memory and time limits, and an acceptable vertical error.
- **Before GDAL distribution or imagery use:** approve the dependency route and dataset rights. No live imagery service, runtime importer or engine fork is assumed.

The next proposed task is **ASC-01**, subject to Nigel's instruction. No terrain reader, GDAL dependency, material or test map has been implemented by this brief.

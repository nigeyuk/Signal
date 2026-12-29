---
name: signal-asc
description: Validate or implement Signal's Arc/Info ASCII Grid (.asc, AAIGrid) reader and test elevation samples, NoData, bounds, row orientation and cell-centre placement. Use for ASC fixtures, diagnostics and importer reviews.
---

# ASC reader

Read the ASC section of `Docs/Signal_World_Project_Brief.md`. Check the assigned step in `PROJECT_STATE.md`. Keep the native reader testable without GDAL, a running editor or a level.

1. Identify the format from its header, not its suffix. Read the input without rewriting it. Parse case-insensitive keywords and whitespace-delimited numbers using an invariant decimal convention. Support LF and CRLF. Do not assume one physical line per raster row.
2. Require positive integer `ncols` and `nrows`, a finite positive `cellsize` and exactly one matched pair of `xllcorner/yllcorner` or `xllcenter/yllcenter`. Reject duplicates, mixed pairs, missing fields, unsupported variants such as DX/DY, and malformed or non-finite values. Report the offending key or sample position. Check count and byte-size overflow and the agreed allocation budget before allocating.
3. Stream samples in row-major order. Require exactly rows × columns finite values. The first row is north; preserve the source order until a deliberate world transform. Track `NODATA_value` separately from elevations. Apply the Esri default −9999 when absent and report it. Preserve the mask and exclude missing values from statistics. An all-missing grid has no usable height range.
4. Keep raw units, origin convention, spacing and precision. Identify any projection sidecar without assuming the CRS, units or vertical datum. Do not interpret a missing sample as zero, fill gaps, normalise to 16 bits or silently modify dimensions during decoding.
5. Test the brief's asymmetric fixture and its equivalent centre header. Verify exact corner positions, counts, range, and mask. Add a flat grid, negative and fractional values, wrapped rows, missing and custom sentinel, all-missing data, oversized dimensions, truncation, extra tokens and invalid headers. Test the diagnostics as well as successful reads.
6. Report which stage is proven. For conversion or editor work use `$signal-world`; for differential tests use `$signal-gdal`. Finish each change with `$signal-commit-ready`.

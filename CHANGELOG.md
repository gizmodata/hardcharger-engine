# Changelog

All notable changes to Hardcharger Engine are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and releases use
[semantic version](https://semver.org/) tags. The engine reports the upstream DuckDB
version it builds on (`v2.0.1`), so extensions and database files stay compatible;
the Hardcharger Engine release is the git tag.

## [Unreleased]

## [2.0.6] - 2026-12-15

### Fixed

- Appending in-memory data to a remote catalog could send an invalid SQL statement
  containing `ColumnDataCollection`. The engine now keeps those rows local and
  passes them to the catalog’s insert path. Ordinary SQL inserts remain eligible
  for remote execution. Thanks to Lorenzo Mangani for
  [the fix](https://github.com/gizmodata/hardcharger-engine/pull/24).

## [2.0.5] - 2026-12-15

### Changed

- Combining exported aggregate states now requires matching aggregate functions and argument
  types. This prevents a state such as `max` from being read as `sum`. Queries that previously
  mixed `sum(INTEGER)` with `sum(BIGINT)`, or `arg_max` with its alias `max_by`, must use the
  same function name and input types before exporting each state.
- When several source rows match one target row in `UPDATE ... FROM`, the engine checks
  `NOT NULL` and `CHECK` constraints on every match for indexed and nested columns, including
  `LIST` and `STRUCT`. A violation on any match can reject the update.
- The projection optimizer keeps expressions wrapped by compressed materialization in the
  position chosen by that pass.

### Fixed

- Filtering a multi-file scan by filename no longer drops rows from earlier open files. Parquet scans
  also preserve statistics for row groups containing only NULLs, and Parquet writers handle 32-bit
  integer wraparound in delta encoding.
- Range joins now match two NULLs under `IS NOT DISTINCT FROM`. An `ORDER BY` with `LIMIT` no longer
  skips qualifying rows when row groups have tied extrema. Prepared statements respect the ordering
  of the executed plan.
- Merging partial `arg_min_nulls_last` and `arg_max_nulls_last` states preserves NULL ordering values.
- Grouped aggregation accounts for both the old and new pointer tables during growth. This prevents
  an allocation failure that could occur under a tight memory limit before spilling.
- Struct scans keep child values aligned after a schema change. Casting JSON to nested types keeps
  temporary values alive until the cast finishes.
- Ordered `LEAD` and `LAG` with `IGNORE NULLS` return the supplied default when the offset goes
  beyond the available values.
- When `UPDATE ... FROM` finds several matches for a row, its columns come from the same match.

## [2.0.4] - 2026-12-10

### Changed

- Release builds and full test suites use the available runner cores. Linux release tests run on
  16-core ARM64 and x64 runners ([#21](https://github.com/gizmodata/hardcharger-engine/issues/21)).
- The Linux ARM64 ThreadSanitizer SDK links instrumented static OpenSSL, omits jemalloc, and
  includes the instrumented TPC-DS generator ([#23](https://github.com/gizmodata/hardcharger-engine/issues/23)).

### Fixed

- Large Snappy-compressed Parquet pages release unused output capacity and can use the exact encoded size
  when the buffer manager cannot grant the codec’s worst-case allocation.
- The buffer manager now waits for all consumers to finish reading an eviction queue block before reusing it.
- Vectorized comparisons of `HUGEINT` and `UHUGEINT` columns now return the correct boolean results on ARM64
  builds with GCC 14.

## [2.0.3] - 2026-12-09

### Added

- Query profiles record when each physical operator ran: `operator.first_start_us` and
  `operator.last_end_us` ([#16](https://github.com/gizmodata/hardcharger-engine/pull/16)). Both are Unix
  epoch microseconds and cover the first entry into the operator through the last exit from it, across all
  execution threads, so the interval can include time spent waiting. They appear in standard and detailed
  profiles, can be left out through `tracked_metrics`, and are not collected when profiling is off. Operators
  from different processes or machines line up on one time axis only as well as those machines' clocks are
  synchronized. Hardcharger's query timeline uses them to draw operator spans.

### Fixed

- Join estimates on keys that have min/max statistics but no distinct counts (Parquet files, DuckLake tables)
  no longer collapse to the smaller side's row count when the keys span a wide range
  ([#20](https://github.com/gizmodata/hardcharger-engine/issues/20)). A key's value range was used as its
  distinct count, capped by its table's row count, and the larger of the two sides' counts became the join's
  denominator, so a large table's row count could divide away the whole join: a 2-million-row table joined to
  an 81-row lookup that every row matches was estimated at 81 rows, and a larger plan could build its hash table
  on the big side. Without distinct counts, the join now uses the smaller relation's key count, capped by that
  key's own range, as DuckDB 1.5 did before ranges were used. Distinct-count estimates (HLL or exact), when
  present, still decide the denominator. Plans over Parquet or DuckLake data can change; native tables, which
  have distinct counts, are unaffected.

## [2.0.2] - 2026-12-09

### Fixed

- ANTI joins with no key-coverage evidence keep at least the share of rows whose keys the right side cannot
  cover. Before, such an ANTI join (`NOT EXISTS`, or a `LEFT JOIN ... WHERE key IS NULL` that DuckDB 2.0
  rewrites to ANTI) was estimated to keep one fifth of its input whatever the right side held, so two
  exclusions could be underestimated 25x. A later join could then build its hash table on the large side,
  raising peak memory and spilling. The bound comes from distinct-count estimates of the join keys: at most
  `right distinct / left distinct` of the left rows can match, and a composite key matches no more often than
  its most selective column. Estimates are unchanged when the right side covers the keys or when domain
  evidence was used.

## [2.0.1] - 2026-11-21

### Added

- First Hardcharger Engine release, built on DuckDB 2.0.1 (upstream `8d78114e90a`). See the
  [differences from DuckDB 2.0.1](docs/optimizations.md).

[Unreleased]: https://github.com/gizmodata/hardcharger-engine/compare/v2.0.5...HEAD
[2.0.5]: https://github.com/gizmodata/hardcharger-engine/compare/v2.0.4...v2.0.5
[2.0.4]: https://github.com/gizmodata/hardcharger-engine/compare/v2.0.3...v2.0.4
[2.0.3]: https://github.com/gizmodata/hardcharger-engine/compare/v2.0.2...v2.0.3
[2.0.2]: https://github.com/gizmodata/hardcharger-engine/compare/v2.0.1...v2.0.2
[2.0.1]: https://github.com/gizmodata/hardcharger-engine/releases/tag/v2.0.1

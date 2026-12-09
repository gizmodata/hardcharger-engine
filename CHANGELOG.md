# Changelog

All notable changes to Hardcharger Engine are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and releases use
[semantic version](https://semver.org/) tags. The engine reports the upstream DuckDB
version it builds on (`v2.0.1`), so extensions and database files stay compatible;
the Hardcharger Engine release is the git tag.

## [Unreleased]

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

[Unreleased]: https://github.com/gizmodata/hardcharger-engine/compare/v2.0.2...HEAD
[2.0.2]: https://github.com/gizmodata/hardcharger-engine/compare/v2.0.1...v2.0.2
[2.0.1]: https://github.com/gizmodata/hardcharger-engine/releases/tag/v2.0.1

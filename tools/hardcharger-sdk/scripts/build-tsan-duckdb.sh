#!/usr/bin/env bash
# Build the server's instrumented native extension set and verify what the SDK will contain.
set -euo pipefail
[ "${1:-}" = duckdb ] && [ "$#" -eq 1 ] \
  || { echo "usage: build-tsan-duckdb.sh duckdb" >&2; exit 2; }
[[ "${CFLAGS:-}" == *-fsanitize=thread* && "${CXXFLAGS:-}" == *-fsanitize=thread* ]] \
  || { echo "TSan compiler flags are required for C and C++" >&2; exit 2; }
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
export HARDCHARGER_DEPS_DIR="${HARDCHARGER_DEPS_DIR:-$HERE/.deps}"
export OPENSSL_ROOT_DIR="$HARDCHARGER_DEPS_DIR/openssl-install"
export PKG_CONFIG_PATH="$OPENSSL_ROOT_DIR/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
export CMAKE_PREFIX_PATH="$OPENSSL_ROOT_DIR${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}"
"$HERE/scripts/deps-openssl.sh"
"$HERE/scripts/deps-duckdb.sh" linux-arm64-tsan

prefix="$HARDCHARGER_DEPS_DIR/duckdb-install"
# The server links OpenSSL directly as well. Ship the same headers and archives
# that went into libduckdb so the entire test process uses this instrumented build.
cp -R "$OPENSSL_ROOT_DIR/include/openssl" "$prefix/include/"
cp "$OPENSSL_ROOT_DIR/lib/libssl.a" "$OPENSSL_ROOT_DIR/lib/libcrypto.a" "$prefix/lib/"
lib="$prefix/lib/libduckdb.so"
loader="$prefix/share/duckdb-static/duckdb_static_extension_loader.c"
for extension in core_functions parquet json icu autocomplete tpch tpcds httpfs ducklake postgres_scanner; do
  test -s "$prefix/lib/lib${extension}_extension.a"
  grep -F "duckdb_register_static_extension(duckdb_extension_${extension}_describe)" "$loader" >/dev/null
done
# dsdgen dispatches TPC-DS tasks. Check its compiled object, not just the archive's flags.
nm -A -u "$prefix/lib/libtpcds_extension.a" | grep 'dsdgen.cpp.o:.* U __tsan_func_entry$' >/dev/null \
  || { echo "TPC-DS dsdgen lacks TSan instrumentation" >&2; exit 1; }
nm --defined-only "$lib" | awk '$NF ~ /^duckdb_je_/ { found = 1 } END {
  if (found) { print "The TSan engine contains jemalloc" > "/dev/stderr"; exit 1 }
}'
direct="$(readelf -d "$lib")"
if grep -E 'NEEDED.*lib(ssl|crypto)\.so' <<<"$direct"; then
  echo "The TSan engine directly requires system OpenSSL" >&2; exit 1
fi
dependencies="$(ldd "$lib")"
if grep -E 'lib(ssl|crypto)\.so|not found' <<<"$dependencies"; then
  echo "Unexpected runtime dependency in the TSan engine" >&2; exit 1
fi
# The TLS provider in the final ELF must be the compiled, instrumented static library.
objdump -d --disassemble=ASN1_STRING_cmp "$lib" | grep '__tsan_' >/dev/null \
  || { echo "The engine lacks statically linked, instrumented OpenSSL" >&2; exit 1; }
for archive in "$prefix/lib/libssl.a" "$prefix/lib/libcrypto.a" "$prefix"/lib/static-deps/{libpq,libroaring,libcurl}.a; do
  nm -u "$archive" | grep ' U __tsan_func_entry$' >/dev/null \
    || { echo "$archive lacks TSan instrumentation" >&2; exit 1; }
done

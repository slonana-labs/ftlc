# Linking the slonana validator with ftlc: state on 2026-12-29 (slonana v0.1.9372 sources)

All 734 files compile with `-c`. The link has no type or duplicate errors left and stops at 298 undefined
functions, all from outside libraries (and one variable, `clickhouse::Query::default_query_id`):
OpenSSL 139, clickhouse-cpp 31, libarchive 29, gnutls 21, curl 20, zstd 14, ngtcp2 14, numa 9, systemd 9,
liburing 5, zlib 4, boost context 3.

Needed per-file renames for duplicate class names that slonana really has (g++ links them silently):
IdlField (idl_deserializer.cpp), PrometheusExporter (metrics.cpp, prometheus_exporter.cpp),
SnapshotSource (files using snapshot_source_discovery.h), TarEntry (streaming_snapshot_downloader.cpp).

OpenSSL 3.0.13: 972 of 972 files compile (`ossl.sh`). Its asm `.section .init` call is replaced by
`cpuid_ctor.c`, and sm4.c is built with -DB0=SM4_B0 .. -DB3=SM4_B3.
The OpenSSL objects do NOT link yet: x509_lu.c / x509_vfy.c report a function pointer type as
incompatible with itself once p12_utl.c and bio_pk7.c are in the same program.

Known ftlc bug: system macros (termios B0 and others) are visible to every file of a program once any
file includes their header.

The scripts expect the sandbox layout they were written in (/w, /l, /f); they are a record, not a tool.

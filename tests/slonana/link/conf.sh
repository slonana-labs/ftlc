#!/bin/bash
# configure curl, libarchive, ngtcp2 (offline; gcc only probes)
cd /l/x/curl && { [ -f lib/curl_config.h ] || ./configure --with-openssl --without-zlib --without-brotli --without-zstd --without-libpsl --without-libidn2 --without-nghttp2 --disable-ldap --disable-shared >/l/curl.conf 2>&1; }; echo curl $?
cd /l/x/libarchive && { [ -f config.h ] || ./configure --without-xml2 --without-expat --without-nettle --without-openssl --without-lzma --without-bz2lib --without-lz4 --disable-acl --disable-xattr --disable-shared >/l/archive.conf 2>&1; }; echo archive $?
cd /l/x/ngtcp2 && { [ -f config.h ] || ./configure --enable-lib-only --disable-shared >/l/ngtcp2.conf 2>&1; }; echo ngtcp2 $?

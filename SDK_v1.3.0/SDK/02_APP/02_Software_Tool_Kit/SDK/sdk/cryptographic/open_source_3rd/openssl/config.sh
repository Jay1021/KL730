#!/bin/bash -xe
./Configure \
no-async \
$1 \
threads \
shared \
-DOPENSSL_SMALL_FOOTPRINT \
no-rmd160 \
no-sse2 \
no-bf \
no-cast \
no-md2 \
no-mdc2 \
no-rc2 \
no-rc5 \
no-camellia \
no-idea \
no-ripemd \
no-rc4 \
--cross-compile-prefix=$2 \
--prefix=$3

sed -i \
-e 's/MAKEDEPPROG=makedepend/MAKEDEPPROG=$(CC)/g' \
-e 's/-O3/& -g/g' \
Makefile

#!/bin/bash -xe
./Configure \
no-async \
$1 \
threads \
shared \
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

sed -i 's/MAKEDEPPROG=makedepend/MAKEDEPPROG=$(CC)/g' Makefile

#!/bin/bash -ex

ver=0.1.3
src=opencore-amr-$ver
dst=opencore-amr-$ver.pre_built

(
	tar zxvf $src.tar.gz
	trap 'rm -rf $src' EXIT

	(
		cd $src
		autoreconf -vif

		mkdir -p build
		cd build

		export PATH=$PATH:${TOOLSDIR:-/opt/vtcs_toolchain/leipzig/usr/bin}

		CC=aarch64-linux-gcc \
		CXX=aarch64-linux-g++ \
		CFLAGS=-fPIC \
		../configure \
		--host=arm-none-linux \
		--prefix=$PWD/install

		make -j$(nproc) install

		rm -rf install/{bin,share}

		cp -a install $dst

		tar jcvf $dst.tar.bz2 $dst

		mv $dst.tar.bz2 ../../
	)
)

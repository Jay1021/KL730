#!/bin/sh -e

(

usage() {
	cat <<eof
$0 -d [STR] -v [NUM]
	-d DIRECTORY (default: Resource)
	-v VALUE     (default: 1)
.e.g $0 -d Resource -v 1
eof
}

trap usage EXIT

d=Resource
v=0

while getopts "d:v:h?" ch; do
	case $ch in
		d)
			d=$OPTARG
			;;
		v)
			v=$OPTARG
			;;
		*)
			false
			;;
	esac
done

(
set -x

test $v -ge 1

sed -r -i  "\\@dwInitAESyncNum@ s@[0-9]+@$v@" $(find $d -name AutoExposure.ini)
sed -r -i  "\\@dwInitSyncNum@ s@[0-9]+@$v@" $(find $d -name AutoWhiteBalance.ini)

sync $d
)

trap - EXIT
)

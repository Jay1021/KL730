#!/bin/sh -e

(

usage() {
	cat <<eof
$0 -d [STR] -v [NUM]
	-d VIC Cfg Dir (default: Resource/VIC)
	-v Lmap Switch (default: 1)
.e.g $0 -d Resource/VIC/0 -v 0
eof
}

trap usage EXIT

d=Resource/VIC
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

sed -i "61 s@\\([0-9]\\+\\)@$v@" $(find $d -name '*.cfg' -type f | awk '/_ch[0-9]+/')
sed -i "\\@bHistEn@ s@[0-9]\\+@$v@" $(find $d -name 'VIC_PQ.cfg')

sync $d
)

trap - EXIT

)

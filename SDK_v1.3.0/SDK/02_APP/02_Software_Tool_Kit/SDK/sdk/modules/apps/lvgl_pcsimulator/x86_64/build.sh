#! /bin/bash -e

test_option() {
	if [[ $1 -ge $2 || $1 -lt 0 ]]; then
		>&2 echo "Invalid option"
		exit 1
	fi
}

set_build_type() {
	local -a build_type
	local opt

	build_type[0]='Release'
	build_type[1]='Debug'
	build_type[2]='RelWithDebInfo'
	build_type[3]='MinSizeRel'

	>&2 echo "Please enter option (default:0)"
	for ((i=0;i<${#build_type[@]};i++)); do
		>&2 echo "[$i] ${build_type[$i]}"
	done

	read -r opt

	test_option "${opt:=0}" "${#build_type[@]}"

	echo ${build_type[$opt]:+-DCMAKE_BUILD_TYPE=${build_type[$opt]}}
}

pushd "$(dirname "${BASH_SOURCE[0]}")" >/dev/null

build_type_config="$(set_build_type)"

(
set -x
rm -rf bin lib build 2>/dev/null
cmake -H. -Bbuild "$build_type_config"
make -C build -j$(nproc)
)

popd >/dev/null

How to build [Leipzig]:

step 1. Add your project
		* vi CMakeLists.txt
		->
			...
			else()
				...
				add_subdirectory(apps)
				add_subdirectory(<project>)
				...
			endif()

step 2. Configure [Leipzig]
		* cmake -H. -Bbuild -DCMAKE_TOOLCHAIN_FILE=/opt/vtcs_toolchain/leipzig/usr/share/buildroot/toolchainfile.cmake -DVTCS_ROOT=$PWD/vtcs_root_leipzig

step 3. Build [Leipzig]
		* make -C build -j$(nproc)


-[Leipzig working directory]
	|- vtcs_root_leipzig
	|	|- include
	|	|- lib
	|
	|- modules
	|	|- apps
	|	|- audiotk
	|	|- msgbroker
	|	|- open_source
	|	|- reference
	|
	|- apps
	|	|- examples
	|	|- soft
	|	|- streamer
	|
	|- <project>
	|
	|- CMakeLists.txt
	|
	|- Readme.txt


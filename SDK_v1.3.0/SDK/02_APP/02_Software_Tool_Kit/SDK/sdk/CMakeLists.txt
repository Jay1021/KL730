cmake_minimum_required(VERSION 3.24 FATAL_ERROR)
project(Leipzig LANGUAGES C CXX)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -Werror -fPIC -pthread")
set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} -O3 -Wl,-S")
set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} -O0 -g3 -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0")
set(CMAKE_C_FLAGS_RELWITHDEBINFO "${CMAKE_C_FLAGS_RELWITHDEBINFO} -O3 -g")
set(CMAKE_C_FLAGS_MINSIZEREL "${CMAKE_C_FLAGS_MINSIZEREL} -O3 -Os -Wl,-S")

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Werror -fPIC -pthread")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -Wl,-S")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -O0 -g3 -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0")
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO} -O3 -g")
set(CMAKE_CXX_FLAGS_MINSIZEREL "${CMAKE_CXX_FLAGS_MINSIZEREL} -O3 -Os -Wl,-S")

set(CMAKE_C_ARCHIVE_CREATE "<CMAKE_AR> rcsD <TARGET> <LINK_FLAGS> <OBJECTS>")
set(CMAKE_C_ARCHIVE_FINISH "")

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_LINK_LIBRARY_USING_WHOLE_ARCHIVE
	"-Wl,--whole-archive <LIBRARY> -Wl,--no-whole-archive"
	)
set(CMAKE_LINK_LIBRARY_USING_WHOLE_ARCHIVE_SUPPORTED TRUE)

option(SETUP "Setup step" OFF)

set(CROSS_CFG "CC=${CMAKE_C_COMPILER} CXX=${CMAKE_CXX_COMPILER} LD=${CMAKE_LINKER} AR=${CMAKE_AR} RANLIB=${CMAKE_RANLIB}")
set(TRIPLET_CFG "--host=arm-none-linux")

find_program(TAR tar
	HINTS ENV PATH
	NO_DEFAULT_PATH
	REQUIRED)

if (SETUP)
	add_compile_options(--include=${CMAKE_SOURCE_DIR}/submodule/util/module/edmc/mem_broker_local.h)
	add_subdirectory(leipzig_vml)
	add_subdirectory(toolkit)
	add_subdirectory(secret)
	set_directory_properties(PROPERTIES ADDITIONAL_CLEAN_FILES ${CMAKE_INSTALL_PREFIX})
else()
	include(${VTCS_ROOT}/lib/cmake/Utility.cmake)
	include(${VTCS_ROOT}/lib/cmake/Leipzig.cmake)

	macro(ADD_LIB)
		add_library(${ARGV0} SHARED IMPORTED GLOBAL)
		set_target_properties(${ARGV0} PROPERTIES
			IMPORTED_LOCATION ${VTCS_ROOT}/lib/lib${ARGV0}.so
			INTERFACE_INCLUDE_DIRECTORIES ${VTCS_ROOT}/include/${ARGV1})
	endmacro()

	ADD_LIB(nn nn)
	ADD_LIB(boot nn)
	ADD_LIB(kplus nn)
	ADD_LIB(usb-1.0 nn)

	ADD_LIB(cva cva)
	if (NOT $ENV{LEIPZIG_LIMIT})
	ADD_LIB(dce datacrypto)
	ADD_LIB(thermal tc)
	ADD_LIB(ssl openssl)
	ADD_LIB(crypto openssl)
	endif ()
	ADD_LIB(freetype freetype2)
	ADD_LIB(iniparser iniparser)
	ADD_LIB(gige gige)

    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wno-unused-result")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-unused-result")

	add_subdirectory(modules)
	add_subdirectory(apps)
	# add_subdirectory(cryptographic)
	# add_subdirectory(third_party)
endif()

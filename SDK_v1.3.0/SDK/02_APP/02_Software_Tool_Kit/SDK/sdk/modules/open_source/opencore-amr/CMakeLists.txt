set(OPENCORE-AMR-VER 0.1.3)
set(OPENCORE-AMR-DIR ${CMAKE_CURRENT_BINARY_DIR}/opencore-amr-${OPENCORE-AMR-VER}.pre_built)
execute_process(
	COMMAND ${TAR} jxvf ${CMAKE_CURRENT_SOURCE_DIR}/opencore-amr-${OPENCORE-AMR-VER}.pre_built.tar.bz2
	WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
	OUTPUT_QUIET
	)

set(OPENCORE-AMRNB-VER 0.0.3)
string(REGEX MATCH "^[0-9]+" VER_MAJOR ${OPENCORE-AMRNB-VER})

add_library(opencore-amrnb SHARED IMPORTED GLOBAL)
set_target_properties(opencore-amrnb
	PROPERTIES
	IMPORTED_LOCATION ${OPENCORE-AMR-DIR}/lib/libopencore-amrnb.so
	INTERFACE_INCLUDE_DIRECTORIES ${OPENCORE-AMR-DIR}/include/opencore-amrnb
	VERSION ${OPENCORE-AMRNB-VER}
	SOVERSION ${VER_MAJOR}
	)

set(OPENCORE-AMRWB-VER 0.0.3)
string(REGEX MATCH "^[0-9]+" VER_MAJOR ${OPENCORE-AMRWB-VER})

add_library(opencore-amrwb SHARED IMPORTED GLOBAL)
set_target_properties(opencore-amrwb
	PROPERTIES
	IMPORTED_LOCATION ${OPENCORE-AMR-DIR}/lib/libopencore-amrwb.so
	INTERFACE_INCLUDE_DIRECTORIES ${OPENCORE-AMR-DIR}/include/opencore-amrwb
	VERSION ${OPENCORE-AMRWB-VER}
	SOVERSION ${VER_MAJOR}
	)

set(OUTDIR ${CMAKE_CURRENT_SOURCE_DIR}/../../lib)
file(GLOB OPENCORE-AMR-FILE ${OPENCORE-AMR-DIR}/lib/libopencore-amr*.so*)
add_custom_target(opencore-amr_auto_copy ALL
	COMMAND ${CMAKE_COMMAND} -E make_directory ${OUTDIR}
	COMMAND cp -a ${OPENCORE-AMR-FILE} ${OUTDIR}
	)

set(FDK-AAC-VER 2.0.3)
set(FDK-AAC-DIR ${CMAKE_CURRENT_BINARY_DIR}/fdk-aac-${FDK-AAC-VER}.pre_built)
execute_process(
	COMMAND ${TAR} jxvf ${CMAKE_CURRENT_SOURCE_DIR}/fdk-aac-${FDK-AAC-VER}.pre_built.tar.bz2
	WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
	OUTPUT_QUIET
	)

string(REGEX MATCH "^[0-9]+" VER_MAJOR ${FDK-AAC-VER})

add_library(fdk-aac SHARED IMPORTED GLOBAL)
set_target_properties(fdk-aac
	PROPERTIES
	IMPORTED_LOCATION ${FDK-AAC-DIR}/lib/libfdk-aac.so
	INTERFACE_INCLUDE_DIRECTORIES ${FDK-AAC-DIR}/include/fdk-aac
	VERSION ${FDK-AAC-VER}
	SOVERSION ${VER_MAJOR}
	)

set(OUTDIR ${CMAKE_CURRENT_SOURCE_DIR}/../../lib)
file(GLOB FDK-AAC-FILE ${FDK-AAC-DIR}/lib/libfdk-aac.so*)
add_custom_target(fdk-aac_auto_copy ALL
	COMMAND ${CMAKE_COMMAND} -E make_directory ${OUTDIR}
	COMMAND cp -a ${FDK-AAC-FILE} ${OUTDIR}
	)

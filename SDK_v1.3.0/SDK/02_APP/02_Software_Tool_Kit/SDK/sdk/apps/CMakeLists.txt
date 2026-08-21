set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(EXECUTABLE_OUTPUT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/bin)

add_library(proc3a OBJECT streamer/proc3a.c streamer/msg_common.c)
target_compile_options(proc3a PRIVATE -ffunction-sections -fdata-sections)
target_link_options(proc3a INTERFACE -Wl,-gc-sections)
target_include_directories(proc3a
	PRIVATE $<TARGET_PROPERTY:vmf,INTERFACE_INCLUDE_DIRECTORIES>
	PRIVATE $<TARGET_PROPERTY:msgbroker,INTERFACE_INCLUDE_DIRECTORIES>
	PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/streamer
	)
set_source_files_properties(streamer/msg_common.c PROPERTIES COMPILE_OPTIONS "-Wp,-UNDEBUG;-fkeep-static-functions")

add_subdirectory(examples)
add_subdirectory(streamer)
add_subdirectory(soft)
add_subdirectory(cva)

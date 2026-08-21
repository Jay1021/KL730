set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_INCLUDE_CURRENT_DIR_IN_INTERFACE ON)

set(EXECUTABLE_OUTPUT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/bin)
set(LIBRARY_OUTPUT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/lib)

set(AAC_SW_DEC_ENABLE 1)
set(GAMR_SUPPORT_ENABLE 1)

add_subdirectory(msgbroker)
add_subdirectory(reference)
add_subdirectory(open_source)
add_subdirectory(audiotk)
add_subdirectory(apps)

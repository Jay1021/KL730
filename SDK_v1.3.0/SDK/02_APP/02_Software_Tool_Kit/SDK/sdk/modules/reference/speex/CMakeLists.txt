add_library(speexdsp SHARED IMPORTED GLOBAL)
set_target_properties(speexdsp PROPERTIES
    IMPORTED_LOCATION ${CMAKE_CURRENT_SOURCE_DIR}/libspeexdsp.so
    INTERFACE_INCLUDE_DIRECTORIES ${CMAKE_CURRENT_SOURCE_DIR})

set(OUTDIR ${CMAKE_CURRENT_SOURCE_DIR}/../../lib)
file(GLOB LIBS "lib*.so*")
add_custom_target(speex_all_copy ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${OUTDIR}
    COMMAND cp -a --remove-destination ${LIBS} ${OUTDIR}
    )

add_library(refvoicesyncctrl SHARED IMPORTED GLOBAL)
set_target_properties(refvoicesyncctrl PROPERTIES
    IMPORTED_LOCATION ${CMAKE_CURRENT_SOURCE_DIR}/librefvoicesyncctrl.so.1.4.0.0
    INTERFACE_INCLUDE_DIRECTORIES ${CMAKE_CURRENT_SOURCE_DIR})

set(OUTDIR ${CMAKE_CURRENT_SOURCE_DIR}/../../lib)
file(GLOB LIBS "lib*.so*")
add_custom_target(refvoicesyncctrl_all_copy ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${OUTDIR}
    COMMAND cp -a --remove-destination ${LIBS} ${OUTDIR}
    )

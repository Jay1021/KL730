macro(ADD_REF TGT)
	add_library(${TGT}enc SHARED IMPORTED GLOBAL)
	set_target_properties(${TGT}enc PROPERTIES
		IMPORTED_LOCATION ${CMAKE_CURRENT_SOURCE_DIR}/lib${TGT}enc.so
		INTERFACE_INCLUDE_DIRECTORIES ${CMAKE_CURRENT_SOURCE_DIR})

	add_library(${TGT}dec SHARED IMPORTED GLOBAL)
	set_target_properties(${TGT}dec PROPERTIES
		IMPORTED_LOCATION ${CMAKE_CURRENT_SOURCE_DIR}/lib${TGT}dec.so
		INTERFACE_INCLUDE_DIRECTORIES ${CMAKE_CURRENT_SOURCE_DIR})

	set(OUTDIR ${CMAKE_CURRENT_SOURCE_DIR}/../../lib)

	file(GLOB LIBS "lib${TGT}*.so*")
	add_custom_target(${TGT}_all_copy ALL
		COMMAND ${CMAKE_COMMAND} -E make_directory ${OUTDIR}
		COMMAND cp -a --remove-destination ${LIBS} ${OUTDIR}
		)
endmacro()

add_subdirectory(g711)
add_subdirectory(g726)
add_subdirectory(speex)
add_subdirectory(refvoicesyncctrl)

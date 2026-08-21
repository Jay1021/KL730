if (NOT GIT)
	find_program(GIT git REQUIRED)
endif()
execute_process(COMMAND ${GIT} describe --abbrev=0
	WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
	OUTPUT_VARIABLE GITVER)
string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+\\.[0-9]+" GITVER ${GITVER})

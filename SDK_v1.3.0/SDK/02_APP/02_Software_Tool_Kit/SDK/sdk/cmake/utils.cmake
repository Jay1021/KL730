### If the directory exists we call "ADD_SUBDIRECTORY"
### Name : conditional_add_subdir
### Params: dir_name
#function(conditional_add_subdir_m dir_name)
#	set(TEMP_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/${dir_name})
#	if(EXISTS "${TEMP_SRC_DIR}")
#		add_subdirectory(${dir_name})
#	else()
#		message("Warnings: ${TEMP_SRC_DIR} does not exist.")
#	endif()
#
#endfunction()

#define macro - getversion_m()
# To extract 4-digits version string from file, VERSION
macro(getversion_m lib_version version_major)
    # read data from VERSION file. e.g "1.0.0.0"
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/VERSION)
        file(READ ${CMAKE_CURRENT_SOURCE_DIR}/VERSION version_string)
        string(STRIP ${version_string} version_string)

        string(REGEX MATCH "^([0-9]+)\\.([0-9]+)\\.([0-9]+)\\.([0-9]+)$" VERSION_REGEX_MATCH ${version_string})

        set(lib_version_major    ${CMAKE_MATCH_1})
        set(lib_version_minor    ${CMAKE_MATCH_2})
        set(lib_version_platform ${CMAKE_MATCH_3})
        set(lib_version_patch    ${CMAKE_MATCH_4})
    else()
        message( FATAL_ERROR "${CMAKE_CURRENT_SOURCE_DIR}/VERSION is missing" )
    endif()

    set(${version_major} ${lib_version_major})
    set(${lib_version}
        "${lib_version_major}.${lib_version_minor}.${lib_version_platform}.${lib_version_patch}")
endmacro()

#define macro - subdirlist_m()
# To glob folders via wildcard
macro(subdirlist_m result curdir wildcard)
    file(GLOB children RELATIVE ${curdir} ${curdir}/${wildcard})

    set(dirlist "")
    foreach(child ${children})
        if(IS_DIRECTORY ${curdir}/${child})
            list(APPEND dirlist ${child})
        endif()
    endforeach()

    set(${result} ${dirlist})
endmacro()

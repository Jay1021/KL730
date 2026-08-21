# auto-scan sub-folders
subdirlist_m(SUBDIRS ${CMAKE_CURRENT_SOURCE_DIR} "*")

message(STATUS "[SOLUTION_ENTERPRISE]:" )
foreach(subdir ${SUBDIRS})
    message(STATUS "\t${subdir}" )
endforeach()

# add_subdiectory() for scanned solutions
foreach(subdir ${SUBDIRS})
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${subdir}/CMakeLists.txt)
        add_subdirectory(${subdir})
    endif()
endforeach()

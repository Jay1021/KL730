#----------------------------------------------------------------
# Generated CMake target import file for configuration "Release".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "util" for configuration "Release"
set_property(TARGET util APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(util PROPERTIES
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libutil.so.1.0.0.2"
  IMPORTED_SONAME_RELEASE "libutil.so.1"
  )

list(APPEND _cmake_import_check_targets util )
list(APPEND _cmake_import_check_files_for_util "${_IMPORT_PREFIX}/lib/libutil.so.1.0.0.2" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)

#----------------------------------------------------------------
# Generated CMake target import file for configuration "Release".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "dce" for configuration "Release"
set_property(TARGET dce APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(dce PROPERTIES
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libdce.so.1.0.0.2"
  IMPORTED_SONAME_RELEASE "libdce.so.1"
  )

list(APPEND _cmake_import_check_targets dce )
list(APPEND _cmake_import_check_files_for_dce "${_IMPORT_PREFIX}/lib/libdce.so.1.0.0.2" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)

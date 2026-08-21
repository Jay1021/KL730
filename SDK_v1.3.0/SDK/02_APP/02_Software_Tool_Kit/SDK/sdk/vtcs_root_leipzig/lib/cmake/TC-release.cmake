#----------------------------------------------------------------
# Generated CMake target import file for configuration "Release".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "thermal" for configuration "Release"
set_property(TARGET thermal APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(thermal PROPERTIES
  IMPORTED_LINK_DEPENDENT_LIBRARIES_RELEASE "dce;util"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libthermal.so.1.3.0.2"
  IMPORTED_SONAME_RELEASE "libthermal.so.1"
  )

list(APPEND _cmake_import_check_targets thermal )
list(APPEND _cmake_import_check_files_for_thermal "${_IMPORT_PREFIX}/lib/libthermal.so.1.3.0.2" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)

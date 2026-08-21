#----------------------------------------------------------------
# Generated CMake target import file for configuration "Release".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "vmf" for configuration "Release"
set_property(TARGET vmf APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(vmf PROPERTIES
  IMPORTED_LINK_DEPENDENT_LIBRARIES_RELEASE "freetype;util"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libvmf.so.1.3.0.0"
  IMPORTED_SONAME_RELEASE "libvmf.so.1"
  )

list(APPEND _cmake_import_check_targets vmf )
list(APPEND _cmake_import_check_files_for_vmf "${_IMPORT_PREFIX}/lib/libvmf.so.1.3.0.0" )

# Import target "vdec" for configuration "Release"
set_property(TARGET vdec APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(vdec PROPERTIES
  IMPORTED_LINK_DEPENDENT_LIBRARIES_RELEASE "util"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libvdec.so.0.0.0.1"
  IMPORTED_SONAME_RELEASE "libvdec.so.0"
  )

list(APPEND _cmake_import_check_targets vdec )
list(APPEND _cmake_import_check_files_for_vdec "${_IMPORT_PREFIX}/lib/libvdec.so.0.0.0.1" )

# Import target "avicontainer" for configuration "Release"
set_property(TARGET avicontainer APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(avicontainer PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "C"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libavicontainer.a"
  )

list(APPEND _cmake_import_check_targets avicontainer )
list(APPEND _cmake_import_check_files_for_avicontainer "${_IMPORT_PREFIX}/lib/libavicontainer.a" )

# Import target "avireader" for configuration "Release"
set_property(TARGET avireader APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(avireader PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "C"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libavireader.a"
  )

list(APPEND _cmake_import_check_targets avireader )
list(APPEND _cmake_import_check_files_for_avireader "${_IMPORT_PREFIX}/lib/libavireader.a" )

# Import target "mp4container" for configuration "Release"
set_property(TARGET mp4container APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(mp4container PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "C"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libmp4container.a"
  )

list(APPEND _cmake_import_check_targets mp4container )
list(APPEND _cmake_import_check_files_for_mp4container "${_IMPORT_PREFIX}/lib/libmp4container.a" )

# Import target "mp4reader" for configuration "Release"
set_property(TARGET mp4reader APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(mp4reader PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "C"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libmp4reader.a"
  )

list(APPEND _cmake_import_check_targets mp4reader )
list(APPEND _cmake_import_check_files_for_mp4reader "${_IMPORT_PREFIX}/lib/libmp4reader.a" )

# Import target "rtspclnt" for configuration "Release"
set_property(TARGET rtspclnt APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(rtspclnt PROPERTIES
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/librtspclnt.so.1.0.0.0"
  IMPORTED_SONAME_RELEASE "librtspclnt.so.1"
  )

list(APPEND _cmake_import_check_targets rtspclnt )
list(APPEND _cmake_import_check_files_for_rtspclnt "${_IMPORT_PREFIX}/lib/librtspclnt.so.1.0.0.0" )

# Import target "ortsp" for configuration "Release"
set_property(TARGET ortsp APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(ortsp PROPERTIES
  IMPORTED_LINK_DEPENDENT_LIBRARIES_RELEASE "vmf"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libortsp.so.1.0.0.0"
  IMPORTED_SONAME_RELEASE "libortsp.so.1"
  )

list(APPEND _cmake_import_check_targets ortsp )
list(APPEND _cmake_import_check_files_for_ortsp "${_IMPORT_PREFIX}/lib/libortsp.so.1.0.0.0" )

# Import target "rtspsrvr" for configuration "Release"
set_property(TARGET rtspsrvr APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(rtspsrvr PROPERTIES
  IMPORTED_LINK_DEPENDENT_LIBRARIES_RELEASE "ortsp;vmf"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/librtspsrvr.so.9.2.0.3"
  IMPORTED_SONAME_RELEASE "librtspsrvr.so.9"
  )

list(APPEND _cmake_import_check_targets rtspsrvr )
list(APPEND _cmake_import_check_files_for_rtspsrvr "${_IMPORT_PREFIX}/lib/librtspsrvr.so.9.2.0.3" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)

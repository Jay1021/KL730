ExternalProject_Add(sqlite3_target
	URL ${CMAKE_CURRENT_SOURCE_DIR}/sqlite-autoconf-3380500.tar.gz
	URL_HASH MD5=d7d14ef5e1cf2ce974bdd62a9cee347f
	PATCH_COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/patch.sh
	CONFIGURE_COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/config.sh "${CROSS_CFG}" "${TRIPLET_CFG}"
	BUILD_COMMAND $(MAKE)
	BUILD_IN_SOURCE ON
	INSTALL_COMMAND "")
ExternalProject_Get_Property(sqlite3_target SOURCE_DIR)

add_library(sqlite3 INTERFACE)
set_target_properties(sqlite3 PROPERTIES
	INTERFACE_LINK_LIBRARIES ${SOURCE_DIR}/.lib/libsqlite3.so
	INTERFACE_INCLUDE_DIRECTORIES ${SOURCE_DIR})
add_dependencies(sqlite3 sqlite3_target)

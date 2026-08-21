string(REGEX REPLACE "^(.*-)gcc$" "\\1" COMPILER_PREFIX ${CMAKE_C_COMPILER})

if (${CMAKE_SYSTEM_PROCESSOR} STREQUAL armv7l)
	set(OPENSSL_CFG linux-generic32)
elseif (${CMAKE_SYSTEM_PROCESSOR} STREQUAL aarch64)
	set(OPENSSL_CFG linux-aarch64)
endif ()

include(ExternalProject)

ExternalProject_Add(openssl_target_3.x
	URL ${CMAKE_CURRENT_SOURCE_DIR}/openssl-3.4.tar.gz
	#URL_HASH MD5=c4e7d95f782b08116afa27b30393dd27
	BUILD_IN_SOURCE ON
	#PATCH_COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/patch.sh ${CMAKE_CURRENT_SOURCE_DIR}
	CONFIGURE_COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/config.sh ${OPENSSL_CFG} ${COMPILER_PREFIX} <INSTALL_DIR>
	BUILD_COMMAND $(MAKE) depend
	COMMAND $(MAKE) --trace
	INSTALL_DIR ${CMAKE_CURRENT_SOURCE_DIR}/output
	INSTALL_COMMAND $(MAKE) install_sw)

ExternalProject_Get_Property(openssl_target_3.x SOURCE_DIR)

add_library(ssl_3.x INTERFACE)
set_target_properties(ssl_3.x PROPERTIES
	INTERFACE_LINK_LIBRARIES ${SOURCE_DIR}/libssl.so
	INTERFACE_INCLUDE_DIRECTORIES ${SOURCE_DIR}/include)
add_dependencies(ssl_3.x openssl_target_3.x)

add_library(crypto_3.x INTERFACE)
set_target_properties(crypto_3.x PROPERTIES
	INTERFACE_LINK_LIBRARIES ${SOURCE_DIR}/libcrypto.so
	INTERFACE_INCLUDE_DIRECTORIES ${SOURCE_DIR}/include)
add_dependencies(crypto_3.x openssl_target)

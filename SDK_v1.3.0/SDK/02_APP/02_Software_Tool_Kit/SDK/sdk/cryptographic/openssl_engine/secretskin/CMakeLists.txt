set(SRCS
	eng_SecretSkin.c SecretSkin_Des.c
	SecretSkin_Aes.c SecretSkin_Chacha20.c
#	SecretSkin_Aria.c
	SecretSkin_Sm4.c
	SecretSkin_Sha.c SecretSkin_Sm3.c
	SecretSkin_dh.c
#	SecretSkin_Rsa.c SecretSkin_Dsa.c
	SecretSkin_Ec.c SecretSkin_Sm2.c)

# set(SRCS
# 	eng_SecretSkin.c SecretSkin_Des.c
# 	SecretSkin_HwRSrc.c StructPool.c
# 	SecretSkin_Aes.c SecretSkin_Aria.c
# 	SecretSkin_Chacha20.c SecretSkin_Sha1.c
# 	SecretSkin_Sha256.c SecretSkin_Sha512.c
# 	SoftwareCcmGcm.c)

add_library(SecretSkin SHARED ${SRCS})
add_dependencies(SecretSkin openssl_target)

set_target_properties(SecretSkin PROPERTIES
	SOVERSION 1
	VERSION 1.0.0.0)

target_compile_definitions(SecretSkin PRIVATE ENGINE_DYNAMIC_SUPPORT;OPENSSL_THREADS;_REENTRANT;_SS_REENTRANT_)
target_include_directories(SecretSkin PRIVATE
	${VTCS_ROOT}/include)
	# 	$<TARGET_PROPERTY:dce,INTERFACE_INCLUDE_DIRECTORIES>
	# 	$<TARGET_PROPERTY:ssl,INTERFACE_INCLUDE_DIRECTORIES>)
target_link_libraries(SecretSkin PRIVATE dce util)

install(TARGETS SecretSkin DESTINATION lib)
# install(FILES SecretSkin.h DESTINATION include)

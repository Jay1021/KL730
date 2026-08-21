add_definitions(
	-DOPENSSL_LOAD_CONF
	-DOPENSSL_THREADS
	-D_REENTRANT
	-D_DCE_AES_
	-D_DCE_SHA256_
	-D_DCE_SHA512_)

include_directories(${VTCS_ROOT}/include)
add_executable(openssl_hash openssl_hash.c)
target_link_libraries(openssl_hash PRIVATE crypto ssl util)

add_executable(openssl_cipher openssl_cipher.c)
target_link_libraries(openssl_cipher PRIVATE crypto ssl util)

add_executable(openssl_ec openssl_ec.c)
target_link_libraries(openssl_ec PRIVATE crypto ssl util)

add_executable(openssl_eddsa openssl_eddsa.c)
target_link_libraries(openssl_eddsa PRIVATE crypto ssl)

add_executable(openssl_dh openssl_dh.c)
target_link_libraries(openssl_dh PRIVATE crypto ssl)

add_executable(openssl_sm2 openssl_sm2.c)
target_link_libraries(openssl_sm2 PRIVATE crypto ssl)

add_executable(openssl_rsa openssl_rsa.c)
target_link_libraries(openssl_rsa PRIVATE crypto ssl)

install(TARGETS openssl_hash openssl_cipher openssl_ec openssl_eddsa openssl_dh openssl_sm2 openssl_rsa DESTINATION bin)
add_dependencies(openssl_hash openssl_target)
add_dependencies(openssl_cipher openssl_target)
add_dependencies(openssl_ec openssl_target)
add_dependencies(crypto_1.x openssl_target)
add_dependencies(ssl_1.x openssl_target)

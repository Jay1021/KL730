add_definitions(
	-DOPENSSL_LOAD_CONF
	-DOPENSSL_THREADS
	-D_REENTRANT
	-D_DCE_AES_
	-D_DCE_SHA256_
	-D_DCE_SHA512_)

add_executable(openssl_3.x_hash openssl_3.x_hash.c)
target_link_libraries(openssl_3.x_hash PRIVATE crypto_3.x ssl_3.x util)

add_executable(openssl_3.x_cipher openssl_3.x_cipher.c)
target_link_libraries(openssl_3.x_cipher PRIVATE crypto_3.x ssl_3.x util)

add_executable(openssl_3.x_ec openssl_3.x_ec.c)
target_link_libraries(openssl_3.x_ec PRIVATE crypto_3.x ssl_3.x util)

#add_executable(openssl_3.x_eddsa openssl_3.x_eddsa.c)
#target_link_libraries(openssl_3.x_eddsa PRIVATE crypto_3.x ssl_3.x)

add_executable(openssl_3.x_dh openssl_3.x_dh.c)
target_link_libraries(openssl_3.x_dh PRIVATE crypto_3.x ssl_3.x)

add_executable(openssl_3.x_sm2 openssl_3.x_sm2.c)
target_link_libraries(openssl_3.x_sm2 PRIVATE crypto_3.x ssl_3.x)

#add_executable(openssl_3.x_rsa openssl_3.x_rsa.c)
#target_link_libraries(openssl_3.x_rsa PRIVATE crypto_3.x ssl_3.x)

#install(TARGETS openssl_3.x_hash openssl_3.x_cipher openssl_3.x_ec openssl_3.x_eddsa openssl_3.x_dh openssl_3.x_sm2 openssl_3.x_rsa DESTINATION bin)
add_dependencies(crypto_3.x openssl_target)
add_dependencies(ssl_3.x openssl_target)

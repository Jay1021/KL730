add_executable(rtmp_publisher amf.c librtmp.c log.c parseurl.c rtmp.c rtmp_publish_client.c)
target_link_libraries(rtmp_publisher PRIVATE msgbroker iniparser util)
target_compile_definitions(rtmp_publisher PRIVATE NO_CRYPTO)
target_compile_options(rtmp_publisher PRIVATE -Wno-unused-const-variable)

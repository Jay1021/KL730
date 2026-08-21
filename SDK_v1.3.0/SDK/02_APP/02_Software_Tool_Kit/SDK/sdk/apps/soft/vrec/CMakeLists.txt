set(SUPPORT_AVIV2 0)

add_executable(vrec ShrdBufferSrc.c vrec.c)
target_compile_definitions(vrec PRIVATE $<$<BOOL:${SUPPORT_AVIV2}>:AVIv2>)
target_link_libraries(vrec PRIVATE avicontainer mp4container msgbroker iniparser util vmf)

add_executable(vrec_msg_sender vrec_msg_sender.c)
target_link_libraries(vrec_msg_sender PRIVATE msgbroker)

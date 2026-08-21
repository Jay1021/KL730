add_executable(rtsps RtspSrvrApp.c RtspSrvrApp_config.c ShrdBufSink.c SRBSrc.c SCMSrc.c rtsp_server.c)
target_compile_definitions(rtsps PRIVATE _LINUX;_LINUX_ARM)
target_link_libraries(rtsps PRIVATE rtspsrvr iniparser msgbroker ortsp vmf util crypt)

add_executable(rtsps_msg_sender rtsps_msg_sender.c)
target_link_libraries(rtsps_msg_sender PRIVATE msgbroker)

add_executable(rtspc rtspc.c RtspClnt_App.c)
target_link_libraries(rtspc PRIVATE rtspclnt msgbroker iniparser util vmf vdec)
target_compile_definitions(rtspc PRIVATE _LINUX;LINUX_ARM)

add_executable(rtspc_msg_sender rtspc_msg_sender.c)
target_link_libraries(rtspc_msg_sender PRIVATE msgbroker)

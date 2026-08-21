add_executable(streamer
	encode.c
	fec.c
	fec_config.c
	fec_layout_local.c
	focus_osd.c
	source.c
	streamer.c
	)
target_link_libraries(streamer PRIVATE proc3a msgbroker iniparser util vmf)

include_directories($<TARGET_PROPERTY:vmf,INTERFACE_INCLUDE_DIRECTORIES>)

add_executable(streamer_msg_sender streamer_msg_sender.c)
target_link_libraries(streamer_msg_sender PRIVATE msgbroker util)

add_executable(asc_msg_sender asc_msg_sender.c)
target_link_libraries(asc_msg_sender PRIVATE proc3a msgbroker util)

add_library(msgbroker SHARED msg_broker.c)
set_target_properties(msgbroker PROPERTIES
	PUBLIC_HEADER msg_broker.h
	INTERFACE_INCLUDE_DIRECTORIES ${CMAKE_CURRENT_SOURCE_DIR}
	SOVERSION 0 VERSION 0.0.0.1)
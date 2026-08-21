#
# openavb_harness
#
SET(SRC_LIST openavb_harness.c)
LIST(APPEND LINK_LIST 
	map_h264
	intf_h264_gst
	avbTl	
	dce
	util
	msgbroker		
	pthread 
	rt 
	dl 		 
	m
	
)
#ADD_DEFINITIONS("-DDEBUG")
ADD_DEFINITIONS("-D_GNU_SOURCE")
add_link_options(-Wl,--export-dynamic)

INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/../include)
LINK_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/../lib)
MESSAGE("${INCLUDE_DIRECTORIES}")
SET(TARGET_NAME openavb_harness)
ADD_EXECUTABLE(${TARGET_NAME} ${SRC_LIST})
TARGET_LINK_LIBRARIES(${TARGET_NAME} ${LINK_LIST})

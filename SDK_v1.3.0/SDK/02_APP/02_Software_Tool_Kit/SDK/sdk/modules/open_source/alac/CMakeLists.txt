set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wno-cpp -Wno-multichar -Wno-sign-compare")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-cpp -Wno-multichar -Wno-sign-compare -Wno-unused-but-set-variable -Wno-missing-field-initializers -Wno-unused-parameter")

file(GLOB ALAC_C_SRCS "*.c")
file(GLOB ALAC_CXX_SRCS "*.cpp")
add_library(alac STATIC ${ALAC_C_SRCS} ${ALAC_CXX_SRCS})

file(GLOB ALAC_HDRS "ALAC*.h")
list(APPEND ALAC_HDRS ${CMAKE_CURRENT_SOURCE_DIR}/EndianPortable.h)

set_target_properties(alac PROPERTIES PUBLIC_HEADER "${ALAC_HDRS}")
target_compile_options(alac PUBLIC -Wno-cpp;-Wno-multichar;-Wno-sign-compare;-Wno-unused-but-set-variable;-Wno-missing-field-initializers;-Wno-unused-parameter)

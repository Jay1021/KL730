# this one is important
SET(CMAKE_SYSTEM_NAME Linux)
#this one not so much
SET(CMAKE_SYSTEM_VERSION 1)

SET(MY_TOOL_PATH /opt/vtcs_toolchain/leipzig/usr/)
SET(MY_TOOL_BIN_PATH /opt/vtcs_toolchain/leipzig/usr/bin)
SET(MY_CROSS_COMPILER aarch64-linux-)

# specify the cross compiler
SET(CMAKE_C_COMPILER   ${MY_TOOL_BIN_PATH}/${MY_CROSS_COMPILER}gcc)
SET(CMAKE_CXX_COMPILER ${MY_TOOL_BIN_PATH}/${MY_CROSS_COMPILER}g++)

# where is the target environment 
#SET(CMAKE_FIND_ROOT_PATH ${MY_TOOL_PATH}/arm-buildroot-linux-uclibcgnueabihf/sysroot ${MY_TOOL_PATH}/arm-buildroot-linux-uclibcgnueabihf)
#SET(CMAKE_FIND_ROOT_PATH ${MY_TOOL_PATH}/aarch64-buildroot-linux-uclibc/sysroot ${MY_TOOL_PATH}/aarch64-buildroot-linux-uclibc)
SET(CMAKE_FIND_ROOT_PATH ${MY_TOOL_PATH}/aarch64-buildroot-linux-gnu/sysroot ${MY_TOOL_PATH}/aarch64-buildroot-linux-gnu)

# search for programs in the build host directories
SET(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
# for libraries and headers in the target directories
SET(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
SET(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)


SET(TOOLSDIR /opt/vtcs_toolchain/leipzig)
set(CMAKE_ASM_COMPILER 	 ${MY_TOOL_BIN_PATH}/${MY_CROSS_COMPILER}gcc)
# Override ar and ranlib tools that CMake should use for linking lib
set(CMAKE_AR             ${MY_TOOL_BIN_PATH}/${MY_CROSS_COMPILER}ar      CACHE STRING "")
set(CMAKE_RANLIB        ${MY_TOOL_BIN_PATH}/${MY_CROSS_COMPILER}ranlib  CACHE STRING "")
set(ARCH                "AARCH64")
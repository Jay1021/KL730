CMAKE_MINIMUM_REQUIRED(VERSION 3.24)
PROJECT(VMLTK_MODULE)

# ============================================================
# 載入共用 cmake 工具函式（例如 subdirlist_m）
# ============================================================
include(${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/utils.cmake)

# ============================================================
# 編譯旗標：依 CMAKE_BUILD_TYPE 決定最佳化等級與除錯符號
#   傳入方式：cmake -DCMAKE_BUILD_TYPE=Debug | Release（預設）
#
#   Debug   (Alpha / Beta) : -O0 -g3，ASAN，開啟 DEBUG 定義，linker 加 -rdynamic
#   Release                : -O3 -s（strip symbols），定義 NDEBUG，binary 最小
# ============================================================
IF(CMAKE_BUILD_TYPE STREQUAL "Debug")
	MESSAGE("====== Debug (Alpha / Beta) mode ======")
	SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=gnu99 -O0 -fPIC -Wall -Werror -Wextra -pthread -g3 -fasynchronous-unwind-tables")
	SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wno-unused-parameter")  # by Vincent
	SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11 -O0 -Wall -Wextra -Werror -pedantic -pthread -g3 -fasynchronous-unwind-tables")
	SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -rdynamic")
	SET(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -rdynamic")
	SET(CMAKE_MODULE_LINKER_FLAGS "${CMAKE_MODULE_LINKER_FLAGS} -rdynamic")
	ADD_DEFINITIONS("-DDEBUG")
	SET(DEBUG_ENABLE true)
	# AddressSanitizer: 偵測 heap/stack buffer overflow、use-after-free 等記憶體錯誤
	# -fno-omit-frame-pointer 確保 ASan call stack 回報準確
	SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fsanitize=address -fno-omit-frame-pointer")
	SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address -fno-omit-frame-pointer")
	SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=address")
ELSE()
	MESSAGE("====== Release mode ======")
	SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=gnu11 -O3 -Wall -Werror -fPIC -Wextra -pthread -s")
	SET(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wno-unused-parameter")  # by Vincent
	SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11 -O3 -Wall -Wextra -Werror -pedantic -pthread -s")
	ADD_DEFINITIONS("-DNDEBUG")
	SET(DEBUG_ENABLE false)
ENDIF()

# ============================================================
# SDK_TYPE：區分 IPCamera / 車用黑盒等不同產品線的 compile option
#   傳入方式：cmake -DSDK_TYPE=SDK_IPCAMERA
#   新增功能旗標格式：-D[SDK名稱]_[Redmine號碼]_[功能說明]
# ============================================================
	IF(SDK_TYPE STREQUAL "SDK_IPCAMERA")
		ADD_DEFINITIONS("-DSDK_IPCAMERA")
#	ELSEIF(SDK_TYPE STREQUAL "SDK_CAR_BLACK_BOX")
#		ADD_DEFINITIONS("-DSDK_CAR_BLACK_BOX")

	ENDIF()

# ============================================================
# 平台與路徑定義
#   KDP_APPS              : 本 CMakeLists.txt 所在目錄（vmf_nnm/）
#   VTCS_SW_DEV_ROOT      : Vatics SDK root（prebuilt libs / headers）
#   MODULE_PATH           : 第三方模組目錄
#   OUTPUT_KP_FIRMWARE_PATH: build 產物最終輸出目錄
# ============================================================
ADD_DEFINITIONS("-DKL730")
MESSAGE( "[BUILD_INFO] Define KL730")
SET(PLATFORM_DIR leipzig)
SET(MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../modules")
SET(MODULE_LIB "${MODULE_PATH}/lib")
SET(MODULE_OPEN_SRC_3RD_INSTALL_DIR "${MODULE_PATH}/install_temp_open_src_3rd")

SET(KDP_APPS ${CMAKE_CURRENT_SOURCE_DIR})
SET(VMF_NNM_LIB ${CMAKE_CURRENT_SOURCE_DIR}/../../src/vmf_nnm)
SET(VTCS_SW_DEV_ROOT ${KDP_APPS}/../../vtcs_root_${PLATFORM_DIR}/)
SET(CMAKE_MODULE_DIR ${KDP_APPS}/../../cmake)
SET(OUTPUT_KP_FIRMWARE_PATH ${KDP_APPS}/bin/kp_firmware)

MESSAGE( "[BUILD_INFO] KDP_APPS")
MESSAGE( "[BUILD_INFO] VTCS_SW_DEV_ROOT: ${VTCS_SW_DEV_ROOT}")
MESSAGE( "[BUILD_INFO] PLATFORM_DIR: ${PLATFORM_DIR}")
MESSAGE( "[BUILD_INFO] MODULE_PATH: ${MODULE_PATH}")
MESSAGE( "[BUILD_INFO] MODULE_LIB: ${MODULE_LIB}")
MESSAGE( "[BUILD_INFO] MODULE_OPEN_SRC_3RD_INSTALL_DIR: ${MODULE_OPEN_SRC_3RD_INSTALL_DIR}")
MESSAGE( "[BUILD_INFO] KDP_APPS: ${KDP_APPS}")
MESSAGE( "[BUILD_INFO] OUTPUT_KP_FIRMWARE_PATH: ${OUTPUT_KP_FIRMWARE_PATH}")

# ============================================================
# 全域 include / link 路徑
#   所有 solution 子專案都繼承這些路徑，不需在各自 CMakeLists 重複宣告
# ============================================================
INCLUDE_DIRECTORIES(${VTCS_SW_DEV_ROOT}/include ${VTCS_SW_DEV_ROOT}/include/vmf ${VTCS_SW_DEV_ROOT}/include/util ${MODULE_PATH} ${MODULE_OPEN_SRC_3RD_INSTALL_DIR}/include)
LINK_DIRECTORIES(${VTCS_SW_DEV_ROOT}/lib/ ${KDP_APPS}/../lib/timer/lib ${MODULE_LIB} ${MODULE_OPEN_SRC_3RD_INSTALL_DIR}/lib)

# ============================================================
# 全域輸出路徑（build 階段直接輸出，不需 make install）
#   .so / .a  → bin/kp_firmware/lib/
#   executables → bin/kp_firmware/bin/
# ============================================================
SET(LIBRARY_OUTPUT_PATH ${OUTPUT_KP_FIRMWARE_PATH}/lib)
SET(EXECUTABLE_OUTPUT_PATH ${OUTPUT_KP_FIRMWARE_PATH}/bin)

# ============================================================
# 交叉編譯環境設定（針對 aarch64 target board）
#   CMAKE_CROSSCOMPILING 為 true 時，傳入 toolchain 的 CC/CXX/LD 等路徑
#   供需要呼叫 configure script 的第三方套件使用
# ============================================================
IF(CMAKE_CROSSCOMPILING)
	SET(HOST_CONFIG --host=arm-linux)
	GET_FILENAME_COMPONENT(MY_TOOLCHAIN_DIR ${CMAKE_C_COMPILER} DIRECTORY)
	SET(ADDITIONAL_ENV_CONFIG CC=${CMAKE_C_COMPILER} CXX=${CMAKE_CXX_COMPILER} LD=${CMAKE_LINKER} NM=${CMAKE_NM} AR=${CMAKE_AR} RANLIB=${CMAKE_RANLIB} STRIP=${CMAKE_STRIP} OBJDUMP=${CMAKE_OBJDUMP} PKG_CONFIG=${MY_TOOLCHAIN_DIR}/pkg-config)
ENDIF(CMAKE_CROSSCOMPILING)

#### Get the path of toolchain and the prefix of toolchain binaries.
#GET_FILENAME_COMPONENT(MY_TOOLCHAIN_BIN_PATH ${CMAKE_C_COMPILER} PATH)
#GET_FILENAME_COMPONENT(TEMP_CC_NAME ${CMAKE_C_COMPILER} NAME)
#STRING(REGEX REPLACE "gcc|cc$" "" MY_TOOLCHAIN_BIN_PREFIX ${TEMP_CC_NAME})

# 只在有實際動作時才印 install 訊息，減少 make install 輸出雜訊
SET(CMAKE_INSTALL_MESSAGE LAZY)

# ============================================================
# 子專案
#   solution/ : 所有 app（msi_e_mirror、msi_record 等），由 solution/CMakeLists.txt 自動掃描
#   SPL/      : kp_daemon、kp_loader 的 install 規則（libs 複製到 bin/）
# ============================================================
ADD_SUBDIRECTORY(solution)
# ADD_SUBDIRECTORY(SPL)  # kp_loader / kp_daemon，目前不需要

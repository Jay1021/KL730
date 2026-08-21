add_executable(tiny_aenc_mmap tiny_aenc_mmap.cpp)
target_link_libraries(tiny_aenc_mmap PRIVATE
	atk_audio_utils_mmap atk_encoder msgbroker util
	$<${GAMR_SUPPORT_ENABLE}:opencore-amrnb>)
target_compile_definitions(tiny_aenc_mmap PRIVATE $<$<BOOL:${GAMR_SUPPORT_ENABLE}>:GAMR_SUPPORT>)


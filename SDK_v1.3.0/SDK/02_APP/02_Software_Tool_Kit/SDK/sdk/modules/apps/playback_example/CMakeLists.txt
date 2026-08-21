add_executable(playback_example playback_example_mmap.cpp)
target_compile_definitions(playback_example PRIVATE
	"$<$<BOOL:${GAMR_SUPPORT_ENABLE}>:GAMR_SUPPORT>;$<$<BOOL:${AAC_SW_DEC_ENABLE}>:AAC_SW_DEC>")
target_compile_options(playback_example PRIVATE
	$<$<NOT:$<BOOL:${AAC_SW_DEC_ENABLE}>>:-Wno-unused-variable>)
target_link_libraries(playback_example PRIVATE
	atk_audio_utils_mmap asound util msgbroker atk_encoder g711sdec g726sdec
	$<$<BOOL:${GAMR_SUPPORT_ENABLE}>:opencore-amrnb>
	$<$<BOOL:${AAC_SW_DEC_ENABLE}>:fdk-aac>)

add_executable(playback_file_mmap playback_file_mmap.cpp)
target_link_libraries(playback_file_mmap PRIVATE atk_audio_utils_mmap asound g711sdec)

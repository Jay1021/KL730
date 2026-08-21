add_library(atk_audio_utils_mmap SHARED audio_capture_mmap.c audio_vol_ctrl.c audio_playback_mmap.c)
target_link_libraries(atk_audio_utils_mmap PRIVATE asound speexdsp refvoicesyncctrl)
set_target_properties(atk_audio_utils_mmap PROPERTIES SOVERSION 0 VERSION 0.0.0.1)
# ???
# add_dependencies(atk_audio_utils_mmap alsa-lib_target)

add_library(atk_encoder STATIC audio_encoder.c)
set_source_files_properties(audio_encoder.c PROPERTIES COMPILE_DEFINITIONS "$<$<BOOL:${GAMR_SUPPORT_ENABLE}>:GAMR_SUPPORT>")
target_link_libraries(atk_encoder PUBLIC vmf g711senc g726senc)

if (GAMR_SUPPORT_ENABLE)
	target_link_libraries(atk_encoder PUBLIC opencore-amrnb)
endif()

target_link_libraries(atk_encoder PUBLIC fdk-aac)

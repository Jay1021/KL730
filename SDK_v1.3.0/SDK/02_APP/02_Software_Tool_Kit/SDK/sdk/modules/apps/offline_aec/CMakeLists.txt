add_executable(offline_aec offline_aec.c)
target_link_libraries(offline_aec PRIVATE atk_audio_utils_mmap asound util)

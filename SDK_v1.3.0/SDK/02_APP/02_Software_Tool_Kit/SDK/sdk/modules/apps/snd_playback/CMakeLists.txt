add_executable(snd_playback gpio_sysfs_ctrl.c snd_playback.c)
target_link_libraries(snd_playback PRIVATE atk_audio_utils_mmap asound util msgbroker)
target_compile_options(snd_playback PRIVATE -Wno-sign-compare)
target_compile_definitions(snd_playback PRIVATE _GNU_SOURCE)

add_executable(audio_server_mmap audio_server_mmap.cpp audio_setting.cpp)
target_link_libraries(audio_server_mmap PRIVATE
	atk_audio_utils_mmap atk_encoder asound
	msgbroker fdk-aac g711sdec g726sdec
	vmf util)

add_executable(audio_client_mmap audio_client_mmap.cpp audio_setting.cpp)
target_link_libraries(audio_client_mmap PRIVATE
	atk_audio_utils_mmap atk_encoder asound
	msgbroker fdk-aac g711sdec g726sdec
	vmf util)

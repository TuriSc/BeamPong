cmake_minimum_required(VERSION 3.13)
 
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)
 
project(Beampong C CXX ASM)
 
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
 
pico_sdk_init()

add_subdirectory(lib/RP2040-Button button)
add_subdirectory(lib/RP2040-Battery-Check battery_check)
add_subdirectory(lib/sound_i2s sound_i2s)
add_subdirectory(lib/audio_mixer_i2s audio_mixer_i2s)
add_subdirectory(lib/RP2040-WS2812B-Animation ws2812b_animation)

add_executable(${PROJECT_NAME}
        main.c
        game/game.c
        game/beampong.c
        game/beamhop.c
        game/beamshot.c
        sound/sequencer.c
        )

target_include_directories(${PROJECT_NAME} PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
        ${CMAKE_CURRENT_LIST_DIR}/game
        ${CMAKE_CURRENT_LIST_DIR}/sound
        )

target_link_libraries(${PROJECT_NAME} PRIVATE
        pico_stdlib
        button
        sound_i2s_16bits
        audio_mixer_i2s
        ws2812b_animation
        hardware_adc
        battery_check
        )

pico_add_extra_outputs(${PROJECT_NAME})

pico_enable_stdio_usb(${PROJECT_NAME} 1)
pico_enable_stdio_uart(${PROJECT_NAME} 0)

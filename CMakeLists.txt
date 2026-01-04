cmake_minimum_required(VERSION 3.27)
project(intro_framework C)

add_library(ifwlib OBJECT)

if (WIN32)
    list(APPEND introSrc "src/winmain.c")
else()
    list(APPEND introSrc "src/main.c")
endif()

# audio-backend-system:
option(AS_USE_FTPLAY "Enable FT2Play" OFF)  # ft2play https://github.com/8bitbubsy/ft2play
option(AS_USE_CFLOD "Enable c-flod Systems" OFF) # c-flod https://github.com/rofl0r/c-flod
# C-Flod-config:
option(AS_USE_FT2 "Enable FastTracker 2" OFF)
option(AS_USE_PT "Enable ProTracker" OFF)
option(AS_USE_DW "Enable David Whittaker" OFF)
option(AS_USE_FC "Enable Future Composer" OFF)
option(AS_USE_ST "Enable SoundTracker" OFF)
option(AS_USE_SM1 "Enable SidMon1" OFF)
option(AS_USE_SM2 "Enable SidMon2" OFF)
option(AS_USE_FX "Enable SoundFX" OFF)
option(AS_USE_BP "Enable BP SoundMon" OFF)
option(AS_USE_RH "Enable Rob Hubbard" OFF)
option(AS_USE_FE "Enable Fred Editor" OFF)
option(AS_USE_JH "Enable Jochen Hippel" OFF)
option(AS_USE_D1 "Enable Deltamusic 1" OFF)
option(AS_USE_D2 "Enable Deltamusic 2" OFF)

target_sources(ifwlib PRIVATE "src/audio.c" "src/upng.c" "src/utilities.c")

if (AS_USE_CFLOD STREQUAL "ON")
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/audio_systems/flodplayer)
    if (WIN32)
        target_sources(ifwlib PRIVATE "src/simpleao.c")
    endif()
elseif(AS_USE_FTPLAY STREQUAL "ON")
    #add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/audio_systems/ft2play)
    if (MSVC)
        target_compile_definitions(ifwlib PRIVATE AUDIODRIVER_WINMM)
        target_sources(ifwlib PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/audio_systems/ft2play/audiodrivers/winmm/winmm.c")
    else()
        target_compile_definitions(ifwlib PRIVATE AUDIODRIVER_SDL)
        target_sources(ifwlib PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/audio_systems/ft2play/audiodrivers/sdl/sdldriver.c")
    endif()

    target_sources(ifwlib PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/audio_systems/ft2play/tables.c" "${CMAKE_CURRENT_SOURCE_DIR}/audio_systems/ft2play/snd_masm.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/audio_systems/ft2play/pmplay.c" "${CMAKE_CURRENT_SOURCE_DIR}/audio_systems/ft2play/pmp_mix.c" "${CMAKE_CURRENT_SOURCE_DIR}/audio_systems/ft2play/pmp_main.c")
endif()

if (MSVC)
    target_sources(ifwlib PRIVATE "src/winmain.c")
else()
    target_sources(ifwlib PRIVATE "src/main.c")
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED sdl2)
    target_compile_options(ifwlib PRIVATE $<$<CONFIG:Debug>:-Wall -Wextra -Wpedantic> $<$<CONFIG:Release>:-Os> ${SDL2_CFLAGS_OTHER} -Wno-incompatible-pointer-types)
    target_compile_options(ifwlib PRIVATE -m32)
    target_link_libraries(ifwlib PRIVATE GL m ${SDL2_LIBRARIES})    
    target_link_options(ifwlib PRIVATE -m32)    
endif()

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/audio_systems/config.h.in ${CMAKE_BINARY_DIR}/config.h)
target_include_directories(ifwlib PUBLIC ${CMAKE_CURRENT_BINARY_DIR} ${CMAKE_BINARY_DIR})
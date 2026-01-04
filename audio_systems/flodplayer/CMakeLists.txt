set(audsysSrc ByteArray.c CorePlayer.c CoreMixer.c Sample.c sdlwriter.c) 

if (AS_USE_FT2)
    list(APPEND audsysSrc SBChannel.c SBSample.c SBPlayer.c Soundblaster.c)
else()
    list(APPEND audsysSrc Amiga.c AmigaSample.c AmigaFilter.c AmigaRow.c AmigaChannel.c AmigaStep.c AmigaPlayer.c)
endif()

if (AS_USE_FT2)
    add_subdirectory(fasttracker/)
endif()

if (AS_USE_PT)
    add_subdirectory(trackers/)
endif()

if (AS_USE_DW)
    add_subdirectory(whittaker/)
endif()

if (AS_USE_FC)
    add_subdirectory(futurecomposer/)
endif()

if (AS_USE_ST)
    add_subdirectory(trackers/)
endif()

if (AS_USE_SM1)
    add_subdirectory(sidmon/)
endif()

if (AS_USE_SM2)
    add_subdirectory(sidmon/)
endif()

if (AS_USE_FX)
    add_subdirectory(soundfx/)
endif()

if (AS_USE_BP)
    add_subdirectory(soundmon/)
endif()

if (AS_USE_RH)
    add_subdirectory(hubbard/)
endif()

if (AS_USE_FE)
    add_subdirectory(fred/)
endif()

if (AS_USE_JH)
    add_subdirectory(hippel/)
endif()

if (AS_USE_D1)
    add_subdirectory(deltamusic/)
endif()

if (AS_USE_D2)
    add_subdirectory(deltamusic/)
endif()

add_library(audsys OBJECT ${audsysSrc})
target_compile_options(audsys PRIVATE -m32)
target_link_libraries(audsys PRIVATE modplayer)
target_include_directories(audsys PRIVATE ${CMAKE_BINARY_DIR})

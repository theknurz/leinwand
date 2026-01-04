if (AS_USE_PT)
    file(GLOB modSrc "PT*.c")
elseif (AS_USE_ST)
    file(GLOB modSrc "ST*.c")
endif()

add_library(modplayer OBJECT ${modSrc})
target_compile_options(modplayer PRIVATE "-m32")
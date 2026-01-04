file(GLOB modSrc "*.c")
add_library(modplayer OBJECT ${modSrc})
target_compile_options(modplayer PRIVATE -m32 -Wno-incompatible-pointer-types)
cmake_minimum_required(VERSION 3.16)
project(NESemulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Source files
set(SOURCES
    src/apu2A03.cpp
    src/audio.cpp
    src/bus.cpp
    src/cartridge.cpp
    src/color.cpp
    src/cpu6502.cpp
    src/draw.cpp
    src/main.cpp
    src/nesdisplay.cpp
    src/ppu2C02.cpp
    src/romloader.cpp
    src/window.cpp
)

# Headers (listed so CLion indexes and displays them in the project tree)
set(HEADERS
    include/graphics/color.h
    include/graphics/draw.h
    include/graphics/nesdisplay.h
    include/graphics/romloader.h
    include/graphics/window.h
    include/sound/audio.h
    include/system/apu2A03.h
    include/system/bus.h
    include/system/cartridge.h
    include/system/cpu6502.h
    include/system/ppu2C02.h
)

add_executable(NESemulator ${SOURCES} ${HEADERS})

target_include_directories(NESemulator PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Pick matching prebuilt libraries based on target architecture (x64 vs x86)
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(ARCH "x64")
else()
    set(ARCH "x86")
endif()

if(MSVC)
    set(LIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lib/msvc/${ARCH}")

    target_link_libraries(NESemulator PRIVATE
        ${LIB_DIR}/SDL2main.lib
        ${LIB_DIR}/SDL2.lib
        ${LIB_DIR}/SDL2_ttf.lib
        comdlg32
    )

    set(RUNTIME_DLLS
        ${LIB_DIR}/SDL2.dll
        ${LIB_DIR}/SDL2_ttf.dll
        ${LIB_DIR}/libfreetype-6.dll
        ${LIB_DIR}/zlib1.dll
    )
else()
    # MinGW / GCC / Clang
    set(LIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lib/${ARCH}")

    target_link_libraries(NESemulator PRIVATE
        mingw32
        ${LIB_DIR}/libSDL2main.a
        ${LIB_DIR}/libSDL2.dll.a
        ${LIB_DIR}/libSDL2_ttf.dll.a
        comdlg32
    )

    set(RUNTIME_DLLS
        ${LIB_DIR}/SDL2.dll
        ${LIB_DIR}/SDL2_ttf.dll
        ${LIB_DIR}/libfreetype-6.dll
        ${LIB_DIR}/zlib1.dll
    )

    # Statically link libgcc and libstdc++ so the exe runs anywhere without missing runtime DLLs
    target_link_options(NESemulator PRIVATE -static-libgcc -static-libstdc++)
endif()

# Copy runtime DLLs to output directory so running from CLion works out of the box
add_custom_command(TARGET NESemulator POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${RUNTIME_DLLS}
        $<TARGET_FILE_DIR:NESemulator>
    COMMENT "Copying SDL2 runtime DLLs to build directory"
)

# Copy assets folder so font and game resources are available when launching from build dir
add_custom_command(TARGET NESemulator POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:NESemulator>/assets
    COMMENT "Copying assets to build directory"
)

# Copy roms folder if it exists
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/roms")
    add_custom_command(TARGET NESemulator POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/roms
            $<TARGET_FILE_DIR:NESemulator>/roms
        COMMENT "Copying roms to build directory"
    )
endif()

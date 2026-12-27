cmake_minimum_required(VERSION 3.16)
project(romakase-ui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)

pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
option(ROMAKASE_B2D_WINDOW "Build the SDL3 overlay for external b2d games" ON)
if(ROMAKASE_B2D_WINDOW)
    pkg_check_modules(SDL3 REQUIRED IMPORTED_TARGET sdl3)
endif()
pkg_check_modules(FREETYPE REQUIRED IMPORTED_TARGET freetype2)
pkg_check_modules(WEBP REQUIRED IMPORTED_TARGET libwebp)
pkg_check_modules(PNG REQUIRED IMPORTED_TARGET libpng)
pkg_check_modules(JPEG REQUIRED IMPORTED_TARGET libjpeg)
pkg_check_modules(SNDFILE REQUIRED IMPORTED_TARGET sndfile)
pkg_check_modules(LIBARCHIVE REQUIRED IMPORTED_TARGET libarchive)
pkg_check_modules(ZLIB REQUIRED IMPORTED_TARGET zlib)
pkg_check_modules(CRYPTO REQUIRED IMPORTED_TARGET libcrypto)

add_executable(romakase-ui
    app/main.cpp
    app/archive.cpp
    app/audio.cpp
    app/community.cpp
    app/config.cpp
    app/configgen.cpp
    app/core_audio.cpp
    app/core_input.cpp
    app/core_states.cpp
    app/core_video.cpp
    app/font.cpp
    app/gl_api.cpp
    app/gl_renderer.cpp
    app/image.cpp
    app/input.cpp
    app/touch.cpp
    app/touch_draw.cpp
    app/launcher.cpp
    app/library.cpp
    app/libretro_core.cpp
    app/net_bt.cpp
    app/pad_device.cpp
    app/pause_menu.cpp
    app/phone_pad.cpp
    app/player.cpp
    app/power_button.cpp
    app/process.cpp
    app/system_update.cpp
    app/qr.cpp
    app/ui.cpp
    app/ui_community.cpp
    app/ui_home.cpp
    app/ui_shelf.cpp
    app/ui_menu.cpp
    app/ui_profiles.cpp
    app/volume_osd.cpp
    app/webdrop.cpp
    app/webdrop_auth.cpp
)

target_include_directories(romakase-ui PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)

target_compile_options(romakase-ui PRIVATE
    -Wall -Wextra -Wpedantic -Wno-unused-parameter -Werror=return-type
    $<$<CONFIG:Release>:-O3 -flto=auto -ffunction-sections -fdata-sections -fvisibility=hidden -fvisibility-inlines-hidden -fno-rtti>
)

target_link_options(romakase-ui PRIVATE
    $<$<CONFIG:Release>:-flto=auto -Wl,--gc-sections -Wl,--as-needed -Wl,-O1>
)

target_link_libraries(romakase-ui PRIVATE
    PkgConfig::SDL2
    PkgConfig::FREETYPE
    PkgConfig::WEBP
    PkgConfig::PNG
    PkgConfig::JPEG
    PkgConfig::SNDFILE
    PkgConfig::LIBARCHIVE
    PkgConfig::ZLIB
    PkgConfig::CRYPTO
    ${CMAKE_DL_LIBS}
    Threads::Threads
)

# The boot picture. The initramfs contains this program, so it needs only libc.
add_executable(romakase-splash splash.cpp)
target_compile_options(romakase-splash PRIVATE -Os -Wall -Wextra -Wpedantic -fno-exceptions -fno-rtti)
target_link_options(romakase-splash PRIVATE -Wl,--gc-sections -Wl,--as-needed)

# Loaded into LÖVE: the loading screen and the frame rate. See love_window.cpp.
add_library(love-window MODULE app/love_window.cpp)
set_target_properties(love-window PROPERTIES PREFIX "")
target_compile_options(love-window PRIVATE -Os -Wall -Wextra -Wpedantic -fno-exceptions -fno-rtti -fno-threadsafe-statics)
target_link_options(love-window PRIVATE -Wl,--as-needed)
target_link_libraries(love-window PRIVATE PkgConfig::SDL2 ${CMAKE_DL_LIBS})

install(TARGETS romakase-ui romakase-splash RUNTIME DESTINATION bin)
install(TARGETS love-window LIBRARY DESTINATION lib/romakase)

if(ROMAKASE_B2D_WINDOW)
    # The same for b2d games, which use SDL 3. See b2d_window.cpp.
    add_library(b2d-window MODULE app/b2d_window.cpp)
    set_target_properties(b2d-window PROPERTIES PREFIX "")
    target_compile_options(b2d-window PRIVATE -Os -Wall -Wextra -Wpedantic -fno-exceptions -fno-rtti -fno-threadsafe-statics)
    target_link_options(b2d-window PRIVATE -Wl,--as-needed)
    target_link_libraries(b2d-window PRIVATE PkgConfig::SDL3 ${CMAKE_DL_LIBS})
    install(TARGETS b2d-window LIBRARY DESTINATION lib/romakase)
endif()

option(ROMAKASE_TOUCH_TESTS "Build SDL touch regression tests" OFF)
if(ROMAKASE_TOUCH_TESTS)
    enable_testing()
    add_executable(touch-test tests/touch.cpp app/touch.cpp app/input.cpp app/core_input.cpp)
    target_include_directories(touch-test PRIVATE app third_party)
    target_link_libraries(touch-test PRIVATE PkgConfig::SDL2)
    add_test(NAME touch COMMAND touch-test)
endif()

# Reuse the player renderer and input model inside each engine's existing window.
# Default handheld packages keep their original small FPS/timer hooks.
option(ROMAKASE_NATIVE_TOUCH "Add the touch deck to native games" OFF)
if(ROMAKASE_NATIVE_TOUCH)
    foreach(hook love-window b2d-window)
        if(TARGET ${hook})
            target_compile_definitions(${hook} PRIVATE RK_NATIVE_TOUCH)
            target_include_directories(${hook} PRIVATE third_party)
            target_sources(${hook} PRIVATE app/native_touch.cpp app/touch.cpp app/touch_draw.cpp
                           app/gl_api.cpp app/gl_renderer.cpp app/font.cpp)
            target_link_libraries(${hook} PRIVATE PkgConfig::FREETYPE)
            target_link_options(${hook} PRIVATE -Wl,--no-undefined)
        endif()
    endforeach()
    if(TARGET b2d-window)
        target_compile_definitions(b2d-window PRIVATE RK_SDL3)
    endif()
endif()

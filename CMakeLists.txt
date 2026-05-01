cmake_minimum_required(VERSION 3.16)
project(ePass3000Manager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBUSB REQUIRED IMPORTED_TARGET libusb-1.0)

add_executable(ePass3000Manager WIN32
    src/main.cpp
    src/core/epass3000.cpp
    src/core/epass3000_crypto.cpp
    src/core/epass3000_mac.cpp
    src/ui/mainwindow.cpp
    src/ui/mainwindow_info.cpp
    src/ui/mainwindow_filesys.cpp
    src/ui/mainwindow_crypto.cpp
    src/ui/mainwindow_admin.cpp
)

target_include_directories(ePass3000Manager PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${LIBUSB_INCLUDE_DIRS}
)

target_link_libraries(ePass3000Manager PRIVATE
    Qt6::Widgets
    Qt6::Concurrent
    PkgConfig::LIBUSB
    bcrypt
)

# Copy DLLs for standalone execution
set(RUNTIME_DLLS
    "C:/msys64/mingw64/bin/Qt6Widgets.dll"
    "C:/msys64/mingw64/bin/Qt6Gui.dll"
    "C:/msys64/mingw64/bin/Qt6Core.dll"
    "C:/msys64/mingw64/bin/libusb-1.0.dll"
    "C:/msys64/mingw64/bin/libgcc_s_seh-1.dll"
    "C:/msys64/mingw64/bin/libstdc++-6.dll"
    "C:/msys64/mingw64/bin/libwinpthread-1.dll"
    "C:/msys64/mingw64/bin/libb2-1.dll"
    "C:/msys64/mingw64/bin/libbrotlidec.dll"
    "C:/msys64/mingw64/bin/libbrotlicommon.dll"
    "C:/msys64/mingw64/bin/libbz2-1.dll"
    "C:/msys64/mingw64/bin/libdouble-conversion.dll"
    "C:/msys64/mingw64/bin/libfreetype-6.dll"
    "C:/msys64/mingw64/bin/libglib-2.0-0.dll"
    "C:/msys64/mingw64/bin/libgraphite2.dll"
    "C:/msys64/mingw64/bin/libharfbuzz-0.dll"
    "C:/msys64/mingw64/bin/libiconv-2.dll"
    "C:/msys64/mingw64/bin/libicudt78.dll"
    "C:/msys64/mingw64/bin/libicuin78.dll"
    "C:/msys64/mingw64/bin/libicuuc78.dll"
    "C:/msys64/mingw64/bin/libintl-8.dll"
    "C:/msys64/mingw64/bin/libmd4c.dll"
    "C:/msys64/mingw64/bin/libpcre2-16-0.dll"
    "C:/msys64/mingw64/bin/libpcre2-8-0.dll"
    "C:/msys64/mingw64/bin/libpng16-16.dll"
    "C:/msys64/mingw64/bin/zlib1.dll"
    "C:/msys64/mingw64/bin/libzstd.dll"
)
add_custom_command(TARGET ePass3000Manager POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/dist
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:ePass3000Manager> ${CMAKE_BINARY_DIR}/dist/
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${RUNTIME_DLLS} ${CMAKE_BINARY_DIR}/dist/
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/dist/platforms
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "C:/msys64/mingw64/share/qt6/plugins/platforms/qwindows.dll"
        ${CMAKE_BINARY_DIR}/dist/platforms/
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/dist/styles
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "C:/msys64/mingw64/share/qt6/plugins/styles/qmodernwindowsstyle.dll"
        ${CMAKE_BINARY_DIR}/dist/styles/
    COMMENT "Deploying ePass3000Manager with DLLs"
)

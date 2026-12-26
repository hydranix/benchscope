cmake_minimum_required(VERSION 3.25)

project(benchscope
    VERSION 0.0.10
    DESCRIPTION "Low-latency viewer for USB microscopes on the electronics repair bench"
    HOMEPAGE_URL "https://github.com/hydranix/benchscope"
    LANGUAGES CXX)

set(BENCHSCOPE_APP_ID "io.github.hydranix.benchscope")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BENCHSCOPE_BUILD_TESTS "Build unit tests" ON)
option(BENCHSCOPE_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

find_package(ECM 6.0 REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
include(KDEInstallDirs)
include(ECMInstallIcons)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core DBus Gui Qml Quick QuickControls2 ShaderTools)
# QRhi is semi-public: the package has to be rebuilt for new Qt minor versions.
set(QT_NO_PRIVATE_MODULE_WARNING ON)
if(Qt6_VERSION VERSION_GREATER_EQUAL 6.10)
    # Provides the QRhi headers; older versions bring the target along with Gui.
    find_package(Qt6 REQUIRED COMPONENTS GuiPrivate)
endif()
find_package(KF6Kirigami 6.0 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(UDEV REQUIRED IMPORTED_TARGET libudev)
pkg_check_modules(TURBOJPEG REQUIRED IMPORTED_TARGET libturbojpeg>=3.0)

qt_standard_project_setup(REQUIRES 6.8)
set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml)

add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wno-sign-conversion)
if(BENCHSCOPE_WARNINGS_AS_ERRORS)
    add_compile_options(-Werror)
endif()

add_subdirectory(src)

if(BENCHSCOPE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)

    # The response file Qt writes for its own lint target knows the C++ types as well.
    add_test(NAME qmllint
        COMMAND Qt6::qmllint --max-warnings 0
            @${CMAKE_CURRENT_BINARY_DIR}/src/.rcc/qmllint/benchscope_core.rsp)
endif()

install(FILES data/${BENCHSCOPE_APP_ID}.desktop DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES data/${BENCHSCOPE_APP_ID}.metainfo.xml DESTINATION ${KDE_INSTALL_METAINFODIR})
install(FILES data/benchscope.1 DESTINATION ${KDE_INSTALL_MANDIR}/man1)
install(FILES data/icons/${BENCHSCOPE_APP_ID}.svg
        DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/scalable/apps)

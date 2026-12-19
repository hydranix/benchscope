cmake_minimum_required(VERSION 3.25)

project(benchscope
    VERSION 0.0.2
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

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)
find_package(KF6Kirigami 6.0 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(UDEV REQUIRED IMPORTED_TARGET libudev)

qt_standard_project_setup(REQUIRES 6.8)

add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wno-sign-conversion)
if(BENCHSCOPE_WARNINGS_AS_ERRORS)
    add_compile_options(-Werror)
endif()

add_subdirectory(src)

if(BENCHSCOPE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)

    find_program(BENCHSCOPE_QMLLINT qmllint
        HINTS ${Qt6_DIR}/../../../bin /usr/lib/qt6/bin)
    if(BENCHSCOPE_QMLLINT)
        add_test(NAME qmllint
            COMMAND ${BENCHSCOPE_QMLLINT}
                -I ${KDE_INSTALL_FULL_QMLDIR} -I ${Qt6_DIR}/../../../qml
                ${CMAKE_CURRENT_SOURCE_DIR}/src/qml/Main.qml)
    endif()
endif()

install(FILES data/${BENCHSCOPE_APP_ID}.desktop DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES data/${BENCHSCOPE_APP_ID}.metainfo.xml DESTINATION ${KDE_INSTALL_METAINFODIR})
install(FILES data/icons/${BENCHSCOPE_APP_ID}.svg
        DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/scalable/apps)

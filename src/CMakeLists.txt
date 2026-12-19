qt_add_library(benchscope_core STATIC
    app/Log.cpp
    camera/DeviceInfo.cpp
    camera/DeviceListing.cpp
    camera/DeviceListModel.cpp
    camera/DeviceMonitor.cpp
    camera/V4l2Device.cpp
)
target_include_directories(benchscope_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(benchscope_core PUBLIC Qt6::Core PRIVATE PkgConfig::UDEV)

qt_add_executable(benchscope
    main.cpp
)

configure_file(version.h.in ${CMAKE_CURRENT_BINARY_DIR}/version.h @ONLY)
target_include_directories(benchscope PRIVATE ${CMAKE_CURRENT_BINARY_DIR})

qt_add_qml_module(benchscope
    URI io.github.hydranix.benchscope
    VERSION 1.0
    QML_FILES
        qml/Main.qml
)

target_link_libraries(benchscope PRIVATE
    benchscope_core
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)

install(TARGETS benchscope RUNTIME DESTINATION ${KDE_INSTALL_BINDIR})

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
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)

install(TARGETS benchscope RUNTIME DESTINATION ${KDE_INSTALL_BINDIR})

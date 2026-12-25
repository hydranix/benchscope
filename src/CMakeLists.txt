configure_file(version.h.in ${CMAKE_CURRENT_BINARY_DIR}/version.h @ONLY)

# Everything except main() lives in a static library, so the tests can link it.
qt_add_library(benchscope_core STATIC)
qt_add_qml_module(benchscope_core
    URI io.github.hydranix.benchscope
    VERSION 1.0
    SOURCES
        app/Log.cpp app/Log.h
        app/RemoteControl.cpp app/RemoteControl.h
        app/ScreenKeeper.cpp app/ScreenKeeper.h
        app/Settings.cpp app/Settings.h
        app/ShortcutModel.cpp app/ShortcutModel.h
        app/Workbench.cpp app/Workbench.h
        camera/CameraController.cpp camera/CameraController.h
        camera/CaptureMode.cpp camera/CaptureMode.h
        camera/ControlListModel.cpp camera/ControlListModel.h
        camera/Decoder.cpp camera/Decoder.h
        camera/DeviceInfo.cpp camera/DeviceInfo.h
        camera/DeviceListing.cpp camera/DeviceListing.h
        camera/DeviceListModel.cpp camera/DeviceListModel.h
        camera/DeviceMonitor.cpp camera/DeviceMonitor.h
        camera/Frame.cpp camera/Frame.h
        camera/FrameSource.cpp camera/FrameSource.h
        camera/TestPatternSource.cpp camera/TestPatternSource.h
        camera/V4l2Device.cpp camera/V4l2Device.h
        camera/V4l2Stream.cpp camera/V4l2Stream.h
        capture/CaptureController.cpp capture/CaptureController.h
        capture/CaptureLook.cpp capture/CaptureLook.h
        capture/CaptureNaming.cpp capture/CaptureNaming.h
        capture/GalleryModel.cpp capture/GalleryModel.h
        capture/MkvWriter.cpp capture/MkvWriter.h
        capture/VideoRecorder.cpp capture/VideoRecorder.h
        focus/FocusController.cpp focus/FocusController.h
        focus/FocusStacker.cpp focus/FocusStacker.h
        focus/ImageAligner.cpp focus/ImageAligner.h
        overlay/Annotations.cpp overlay/Annotations.h
        overlay/Calibration.cpp overlay/Calibration.h
        overlay/Guides.cpp overlay/Guides.h
        overlay/OverlayItem.cpp overlay/OverlayItem.h
        overlay/Scale.cpp overlay/Scale.h
        overlay/Shape.cpp overlay/Shape.h
        render/Adjustments.cpp render/Adjustments.h
        render/ColorPipeline.cpp render/ColorPipeline.h
        render/HistogramItem.cpp render/HistogramItem.h
        render/Reference.cpp render/Reference.h
        render/VideoItem.cpp render/VideoItem.h
        render/VideoMaterial.cpp render/VideoMaterial.h
        render/ViewTransform.cpp render/ViewTransform.h
    QML_FILES
        qml/AboutPage.qml
        qml/CameraPanel.qml
        qml/CapturePanel.qml
        qml/ComparePanel.qml
        qml/ControlRow.qml
        qml/FocusMeter.qml
        qml/FocusPanel.qml
        qml/ImagePanel.qml
        qml/LivePage.qml
        qml/LiveView.qml
        qml/Main.qml
        qml/MainToolBar.qml
        qml/MeasurePanel.qml
        qml/NameDialog.qml
        qml/PanelPage.qml
        qml/RailButton.qml
        qml/SettingsPage.qml
        qml/ShortcutField.qml
        qml/SidePanel.qml
        qml/SliderRow.qml
        qml/StatusStrip.qml
        qml/ToolBarButton.qml
        qml/ToolPalette.qml
)

qt_add_shaders(benchscope_core "benchscope_shaders"
    BATCHABLE PRECOMPILE OPTIMIZED
    PREFIX "/benchscope"
    BASE "render"
    FILES
        render/shaders/video.frag
        render/shaders/video.vert
)

target_include_directories(benchscope_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_BINARY_DIR}
    PRIVATE
        # The generated type registration includes headers by file name.
        app camera capture focus overlay render
)
target_link_libraries(benchscope_core
    PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
    PRIVATE
        Qt6::DBus
        Qt6::GuiPrivate
        PkgConfig::TURBOJPEG
        PkgConfig::UDEV
)

qt_add_executable(benchscope main.cpp)
# Kirigami's plugins are loaded at run time, there is nothing to link.
set_target_properties(benchscope PROPERTIES QT_QML_MODULE_NO_IMPORT_SCAN TRUE)
target_link_libraries(benchscope PRIVATE
    benchscope_core
    benchscope_coreplugin
    Qt6::QuickControls2
)

install(TARGETS benchscope RUNTIME DESTINATION ${KDE_INSTALL_BINDIR})

// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#pragma once

#include "camera/CameraController.h"
#include "capture/CaptureLook.h"
#include "capture/GalleryModel.h"
#include "capture/VideoRecorder.h"

#include <QObject>
#include <QThreadPool>
#include <QTimer>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>
#include <functional>
#include <memory>

namespace benchscope {

// Pictures, videos and time lapses.
class CaptureController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Provided by Workbench")
    Q_PROPERTY(benchscope::GalleryModel *gallery READ gallery CONSTANT)
    Q_PROPERTY(QString folder READ folder WRITE setFolder NOTIFY settingsChanged)
    Q_PROPERTY(QString nameTemplate READ nameTemplate WRITE setNameTemplate NOTIFY settingsChanged)
    Q_PROPERTY(QString nameExample READ nameExample NOTIFY settingsChanged)
    Q_PROPERTY(QString job READ job WRITE setJob NOTIFY settingsChanged)
    Q_PROPERTY(PictureFormat pictureFormat READ pictureFormat WRITE setPictureFormat NOTIFY
            settingsChanged)
    Q_PROPERTY(int jpegQuality READ jpegQuality WRITE setJpegQuality NOTIFY settingsChanged)
    Q_PROPERTY(bool includesOverlays READ includesOverlays WRITE setIncludesOverlays NOTIFY
            settingsChanged)
    Q_PROPERTY(
        bool recordsAsShown READ recordsAsShown WRITE setRecordsAsShown NOTIFY settingsChanged)
    Q_PROPERTY(bool recording READ isRecording NOTIFY recordingChanged)
    Q_PROPERTY(bool paused READ isPaused WRITE setPaused NOTIFY recordingChanged)
    Q_PROPERTY(QString recordingTime READ recordingTime NOTIFY recordingProgress)
    Q_PROPERTY(QString recordingSize READ recordingSize NOTIFY recordingProgress)
    Q_PROPERTY(bool timelapseRunning READ isTimelapseRunning NOTIFY timelapseChanged)
    Q_PROPERTY(int timelapseInterval READ timelapseInterval WRITE setTimelapseInterval NOTIFY
            settingsChanged)
    Q_PROPERTY(
        int timelapseLimit READ timelapseLimit WRITE setTimelapseLimit NOTIFY settingsChanged)
    Q_PROPERTY(bool timelapseAsVideo READ isTimelapseAsVideo WRITE setTimelapseAsVideo NOTIFY
            settingsChanged)
    Q_PROPERTY(int timelapseTaken READ timelapseTaken NOTIFY timelapseChanged)

public:
    enum PictureFormat {
        Png,
        Jpeg,
        // The compressed picture exactly as the camera sent it.
        CameraOriginal,
    };
    Q_ENUM(PictureFormat)

    using LookProvider = std::function<CaptureLook()>;

    CaptureController(CameraController *camera, LookProvider look, QObject *parent = nullptr);
    ~CaptureController() override;

    Q_INVOKABLE void takePicture();
    Q_INVOKABLE void copyPicture();
    Q_INVOKABLE void toggleRecording();
    Q_INVOKABLE void toggleTimelapse();
    Q_INVOKABLE void openFolder();
    Q_INVOKABLE void setFolderUrl(const QUrl &url);
    Q_INVOKABLE void resetFolder();

    // Saves a picture made elsewhere, like a focus stack.
    void saveImage(const QImage &image, const QString &suffix);
    // Brings a running video up to date after the look changed.
    void updateLook();

    GalleryModel *gallery() { return &m_gallery; }
    QString folder() const { return m_folder; }
    void setFolder(const QString &folder);
    QString nameTemplate() const { return m_nameTemplate; }
    void setNameTemplate(const QString &nameTemplate);
    QString nameExample() const;
    QString job() const { return m_job; }
    void setJob(const QString &job);
    PictureFormat pictureFormat() const { return m_pictureFormat; }
    void setPictureFormat(PictureFormat format);
    int jpegQuality() const { return m_jpegQuality; }
    void setJpegQuality(int quality);
    bool includesOverlays() const { return m_includesOverlays; }
    void setIncludesOverlays(bool includes);
    bool recordsAsShown() const { return m_recordsAsShown; }
    void setRecordsAsShown(bool asShown);

    bool isRecording() const { return m_recorder != nullptr; }
    bool isPaused() const { return m_paused; }
    void setPaused(bool paused);
    QString recordingTime() const;
    QString recordingSize() const;

    bool isTimelapseRunning() const { return m_timelapseTimer.isActive(); }
    int timelapseInterval() const { return m_timelapseInterval; }
    void setTimelapseInterval(int seconds);
    int timelapseLimit() const { return m_timelapseLimit; }
    void setTimelapseLimit(int pictures);
    bool isTimelapseAsVideo() const { return m_timelapseAsVideo; }
    void setTimelapseAsVideo(bool asVideo);
    int timelapseTaken() const { return m_timelapseTaken; }

Q_SIGNALS:
    void settingsChanged();
    void recordingChanged();
    void recordingProgress();
    void timelapseChanged();
    void pictureTaken();
    void saved(const QString &fileName);
    void copied();
    void failed(const QString &message);

private:
    template <typename T>
    void store(T &member, const T &value, const char *key);

    QString jobFolder() const;
    // Creates the folder; reports the problem and returns an empty path when that fails.
    QString prepareFolder(const QString &folder);
    QString nextName() const;
    CaptureLook currentLook() const;
    void writePicture(
        const FramePtr &frame, const QString &folder, const QString &name, bool announce);
    void startRecording();
    void stopRecording();
    void takeTimelapseFrame();
    void stopTimelapse();
    void handleCameraState();

    CameraController *m_camera;
    LookProvider m_look;
    GalleryModel m_gallery;
    QThreadPool m_writers;

    QString m_folder;
    QString m_nameTemplate;
    QString m_job;
    PictureFormat m_pictureFormat = Png;
    int m_jpegQuality = 92;
    bool m_includesOverlays = true;
    bool m_recordsAsShown = false;

    std::unique_ptr<VideoRecorder> m_recorder;
    QTimer m_progressTimer;
    bool m_paused = false;

    QTimer m_timelapseTimer;
    std::unique_ptr<VideoRecorder> m_timelapseVideo;
    QString m_timelapseFolder;
    int m_timelapseInterval = 5;
    int m_timelapseLimit = 0;
    bool m_timelapseAsVideo = true;
    int m_timelapseTaken = 0;
};

} // namespace benchscope

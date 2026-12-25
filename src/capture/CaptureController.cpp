// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix

#include "capture/CaptureController.h"

#include "app/Log.h"
#include "app/Settings.h"
#include "capture/CaptureNaming.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QGuiApplication>
#include <QLocale>
#include <QSaveFile>
#include <QStandardPaths>
#include <algorithm>
#include <cmath>

namespace benchscope {

namespace {

constexpr int kTimelapsePlaybackRate = 30;

QString standardFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)
        + QStringLiteral("/BenchScope");
}

QString settingsKey(const char *key) { return QStringLiteral("capture/") + QLatin1StringView(key); }

} // namespace

CaptureController::CaptureController(CameraController *camera, LookProvider look, QObject *parent)
    : QObject(parent)
    , m_camera(camera)
    , m_look(std::move(look))
{
    const Settings settings;
    const auto read = [&](const char *key, const QVariant &standard) {
        return settings.value(settingsKey(key), standard);
    };
    m_folder = read("folder", standardFolder()).toString();
    m_nameTemplate = read("nameTemplate", QString::fromLatin1(kDefaultNameTemplate)).toString();
    m_job = read("job", QString()).toString();
    m_pictureFormat = static_cast<PictureFormat>(
        std::clamp(read("pictureFormat", Png).toInt(), int(Png), int(CameraOriginal)));
    m_jpegQuality = std::clamp(read("jpegQuality", 92).toInt(), 50, 100);
    m_includesOverlays = read("includesOverlays", true).toBool();
    m_recordsAsShown = read("recordsAsShown", false).toBool();
    m_timelapseInterval = std::max(1, read("timelapseInterval", 5).toInt());
    m_timelapseLimit = std::max(0, read("timelapseLimit", 0).toInt());
    m_timelapseAsVideo = read("timelapseAsVideo", true).toBool();

    m_writers.setMaxThreadCount(2);
    m_gallery.setFolder(jobFolder());
    m_progressTimer.setInterval(500);
    connect(&m_progressTimer, &QTimer::timeout, this, &CaptureController::recordingProgress);
    connect(&m_timelapseTimer, &QTimer::timeout, this, &CaptureController::takeTimelapseFrame);
    connect(camera, &CameraController::stateChanged, this, &CaptureController::handleCameraState);
    // A video keeps one picture size.
    connect(camera, &CameraController::frameSizeChanged, this, &CaptureController::stopRecording);
}

CaptureController::~CaptureController()
{
    m_camera->setTap({ });
    m_recorder.reset();
    m_timelapseVideo.reset();
    m_writers.waitForDone();
}

template <typename T>
void CaptureController::store(T &member, const T &value, const char *key)
{
    if (member == value) {
        return;
    }
    member = value;
    if constexpr (std::is_enum_v<T>) {
        Settings().setValue(settingsKey(key), static_cast<int>(value));
    } else {
        Settings().setValue(settingsKey(key), value);
    }
    Q_EMIT settingsChanged();
}

void CaptureController::setFolder(const QString &folder)
{
    if (!folder.isEmpty()) {
        store(m_folder, QDir::cleanPath(folder), "folder");
        m_gallery.setFolder(jobFolder());
    }
}

void CaptureController::setFolderUrl(const QUrl &url) { setFolder(url.toLocalFile()); }

void CaptureController::resetFolder() { setFolder(standardFolder()); }

void CaptureController::setNameTemplate(const QString &nameTemplate)
{
    store(m_nameTemplate,
        nameTemplate.trimmed().isEmpty() ? QString::fromLatin1(kDefaultNameTemplate)
                                         : nameTemplate.trimmed(),
        "nameTemplate");
}

void CaptureController::setJob(const QString &job)
{
    store(m_job, job.simplified(), "job");
    m_gallery.setFolder(jobFolder());
}

void CaptureController::setPictureFormat(PictureFormat format)
{
    store(m_pictureFormat, format, "pictureFormat");
}

void CaptureController::setJpegQuality(int quality)
{
    store(m_jpegQuality, std::clamp(quality, 50, 100), "jpegQuality");
}

void CaptureController::setIncludesOverlays(bool includes)
{
    store(m_includesOverlays, includes, "includesOverlays");
    updateLook();
}

void CaptureController::setRecordsAsShown(bool asShown)
{
    store(m_recordsAsShown, asShown, "recordsAsShown");
}

void CaptureController::setTimelapseInterval(int seconds)
{
    store(m_timelapseInterval, std::max(1, seconds), "timelapseInterval");
    if (m_timelapseTimer.isActive()) {
        m_timelapseTimer.setInterval(m_timelapseInterval * 1000);
    }
}

void CaptureController::setTimelapseLimit(int pictures)
{
    store(m_timelapseLimit, std::max(0, pictures), "timelapseLimit");
}

void CaptureController::setTimelapseAsVideo(bool asVideo)
{
    store(m_timelapseAsVideo, asVideo, "timelapseAsVideo");
}

QString CaptureController::jobFolder() const
{
    const QString job = sanitizedName(m_job);
    return job.isEmpty() ? m_folder : m_folder + QLatin1Char('/') + job;
}

QString CaptureController::prepareFolder(const QString &folder)
{
    if (QDir().mkpath(folder)) {
        return folder;
    }
    Q_EMIT failed(tr("Cannot create the folder %1.").arg(folder));
    return { };
}

QString CaptureController::nextName() const
{
    return expandNameTemplate(
        m_nameTemplate, { m_job, m_camera->deviceName(), QDateTime::currentDateTime() });
}

QString CaptureController::nameExample() const { return nextName(); }

CaptureLook CaptureController::currentLook() const
{
    CaptureLook look = m_look();
    look.overlays = m_includesOverlays;
    return look;
}

void CaptureController::updateLook()
{
    if (m_recorder && m_recordsAsShown) {
        m_recorder->setLook(currentLook());
    }
}

void CaptureController::writePicture(
    const FramePtr &frame, const QString &folder, const QString &name, bool announce)
{
    // Pictures taken in the same second wait for each other's names, so reserve the file now.
    const bool original = m_pictureFormat == CameraOriginal;
    const QString extension
        = m_pictureFormat == Png ? QStringLiteral("png") : QStringLiteral("jpg");
    const QString path = freePath(folder, name, extension);
    QFile reservation(path);
    if (!reservation.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        Q_EMIT failed(tr("Cannot write %1: %2").arg(path, reservation.errorString()));
        return;
    }
    reservation.close();

    const CaptureLook look = original ? CaptureLook() : currentLook();
    const int quality = m_jpegQuality;
    m_writers.start([this, frame, look, path, quality, original, announce] {
        QSaveFile file(path);
        bool ok = file.open(QIODevice::WriteOnly);
        if (ok && original) {
            const QByteArray data
                = frame->jpeg.isEmpty() ? encodeJpeg(renderFrame(*frame, { }), 97) : frame->jpeg;
            ok = file.write(data) == data.size();
        } else if (ok) {
            QImage image = look.render(*frame);
            if (look.scale.isCalibrated()) {
                // Lets other programs measure and print in the right size.
                const int dots
                    = static_cast<int>(std::lround(1000.0 / look.scale.millimetersPerPixel));
                image.setDotsPerMeterX(dots);
                image.setDotsPerMeterY(dots);
            }
            image.setText(QStringLiteral("Software"), QStringLiteral("BenchScope"));
            const bool png = path.endsWith(QLatin1String(".png"));
            // PNG quality 80 means light compression, which saves several times faster.
            ok = image.save(&file, png ? "PNG" : "JPEG", png ? 80 : quality);
        }
        ok = ok && file.commit();
        const QString error = file.errorString();
        if (!ok) {
            QFile::remove(path);
        }
        QMetaObject::invokeMethod(
            this,
            [this, ok, path, error, announce] {
                m_gallery.refresh();
                if (!ok) {
                    Q_EMIT failed(tr("Cannot write %1: %2").arg(path, error));
                } else if (announce) {
                    Q_EMIT saved(QFileInfo(path).fileName());
                }
            },
            Qt::QueuedConnection);
    });
}

void CaptureController::takePicture()
{
    const FramePtr frame = m_camera->frame();
    if (!frame) {
        return;
    }
    const QString folder = prepareFolder(jobFolder());
    if (!folder.isEmpty()) {
        Q_EMIT pictureTaken();
        writePicture(frame, folder, nextName(), true);
    }
}

void CaptureController::saveImage(const QImage &image, const QString &suffix)
{
    const QString folder = prepareFolder(jobFolder());
    if (folder.isEmpty()) {
        return;
    }
    const QString path = freePath(folder, nextName() + suffix, QStringLiteral("png"));
    m_writers.start([this, image, path] {
        const bool ok = image.save(path, "PNG", 80);
        QMetaObject::invokeMethod(
            this,
            [this, ok, path] {
                m_gallery.refresh();
                if (ok) {
                    Q_EMIT saved(QFileInfo(path).fileName());
                } else {
                    Q_EMIT failed(tr("Cannot write %1.").arg(path));
                }
            },
            Qt::QueuedConnection);
    });
}

void CaptureController::copyPicture()
{
    if (const FramePtr frame = m_camera->frame()) {
        QGuiApplication::clipboard()->setImage(currentLook().render(*frame));
        Q_EMIT pictureTaken();
        Q_EMIT copied();
    }
}

void CaptureController::toggleRecording()
{
    if (isRecording()) {
        stopRecording();
    } else {
        startRecording();
    }
}

void CaptureController::startRecording()
{
    if (m_camera->state() != CameraController::State::Streaming) {
        return;
    }
    const QString folder = prepareFolder(jobFolder());
    if (folder.isEmpty()) {
        return;
    }
    const QString path = freePath(folder, nextName(), QStringLiteral("mkv"));
    m_recorder = std::make_unique<VideoRecorder>(path,
        m_recordsAsShown ? VideoRecorder::Content::AsShown : VideoRecorder::Content::Original);
    m_recorder->setLook(currentLook());
    connect(m_recorder.get(), &VideoRecorder::failed, this, [this](const QString &message) {
        stopRecording();
        Q_EMIT failed(message);
    });
    m_recorder->start();
    m_camera->setTap(
        [recorder = m_recorder.get()](const FramePtr &frame) { recorder->push(frame); });
    m_paused = false;
    m_progressTimer.start();
    Q_EMIT recordingChanged();
    Q_EMIT recordingProgress();
}

void CaptureController::stopRecording()
{
    if (!m_recorder) {
        return;
    }
    // Once the tap is gone, no thread but this one knows the recorder.
    m_camera->setTap({ });
    m_progressTimer.stop();
    m_recorder->disconnect(this);
    m_recorder->finish();
    const QString path = m_recorder->path();
    const int written = m_recorder->framesWritten();
    if (m_recorder->framesDropped() > 0) {
        qCWarning(lcCapture) << m_recorder->framesDropped() << "frames did not reach the disk";
    }
    m_recorder.reset();
    m_paused = false;
    m_gallery.refresh();
    Q_EMIT recordingChanged();
    Q_EMIT recordingProgress();
    if (written > 0) {
        Q_EMIT saved(QFileInfo(path).fileName());
    }
}

void CaptureController::setPaused(bool paused)
{
    if (m_recorder && m_paused != paused) {
        m_paused = paused;
        m_recorder->setPaused(paused);
        Q_EMIT recordingChanged();
    }
}

QString CaptureController::recordingTime() const
{
    const qint64 seconds = m_recorder ? m_recorder->milliseconds() / 1000 : 0;
    const QLatin1Char zero('0');
    const QString tail = QStringLiteral("%1:%2")
                             .arg(seconds / 60 % 60, 2, 10, zero)
                             .arg(seconds % 60, 2, 10, zero);
    return seconds < 3600 ? tail : QStringLiteral("%1:%2").arg(seconds / 3600).arg(tail);
}

QString CaptureController::recordingSize() const
{
    return QLocale().formattedDataSize(m_recorder ? m_recorder->bytes() : 0, 1);
}

void CaptureController::toggleTimelapse()
{
    if (isTimelapseRunning()) {
        stopTimelapse();
        return;
    }
    if (m_camera->state() != CameraController::State::Streaming) {
        return;
    }
    const QString folder = prepareFolder(jobFolder());
    if (folder.isEmpty()) {
        return;
    }
    const QString name = nextName() + QStringLiteral("-timelapse");
    if (m_timelapseAsVideo) {
        m_timelapseVideo = std::make_unique<VideoRecorder>(
            freePath(folder, name, QStringLiteral("mkv")), VideoRecorder::Content::AsShown);
        m_timelapseVideo->setFixedRate(kTimelapsePlaybackRate);
        connect(
            m_timelapseVideo.get(), &VideoRecorder::failed, this, [this](const QString &message) {
                stopTimelapse();
                Q_EMIT failed(message);
            });
        m_timelapseVideo->start();
    } else {
        m_timelapseFolder = prepareFolder(folder + QLatin1Char('/') + name);
        if (m_timelapseFolder.isEmpty()) {
            return;
        }
    }
    m_timelapseTaken = 0;
    m_timelapseTimer.start(m_timelapseInterval * 1000);
    takeTimelapseFrame();
    Q_EMIT timelapseChanged();
}

void CaptureController::takeTimelapseFrame()
{
    // A frozen view must not stop the clock, so this uses the running camera.
    const FramePtr frame = m_camera->liveFrame();
    if (!frame) {
        return;
    }
    ++m_timelapseTaken;
    if (m_timelapseVideo) {
        m_timelapseVideo->setLook(currentLook());
        m_timelapseVideo->push(frame);
    } else {
        writePicture(frame, m_timelapseFolder,
            QStringLiteral("%1").arg(m_timelapseTaken, 5, 10, QLatin1Char('0')), false);
    }
    if (m_timelapseLimit > 0 && m_timelapseTaken >= m_timelapseLimit) {
        stopTimelapse();
    }
    Q_EMIT timelapseChanged();
}

void CaptureController::stopTimelapse()
{
    m_timelapseTimer.stop();
    QString name = QFileInfo(m_timelapseFolder).fileName();
    if (m_timelapseVideo) {
        m_timelapseVideo->disconnect(this);
        m_timelapseVideo->finish();
        name = QFileInfo(m_timelapseVideo->path()).fileName();
        m_timelapseVideo.reset();
    }
    m_timelapseFolder.clear();
    m_gallery.refresh();
    Q_EMIT timelapseChanged();
    if (m_timelapseTaken > 0) {
        Q_EMIT saved(name);
    }
}

void CaptureController::handleCameraState()
{
    // A lost camera must leave a complete file behind.
    if (m_camera->state() != CameraController::State::Streaming) {
        stopRecording();
    }
}

void CaptureController::openFolder()
{
    const QString folder = prepareFolder(jobFolder());
    if (!folder.isEmpty()) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
    }
}

} // namespace benchscope

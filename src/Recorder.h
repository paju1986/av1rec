#pragma once

#include <QMediaCaptureSession>
#include <QImage>
#include <QObject>
#include <QProcess>
#include <QScreenCapture>
#include <QVideoSink>

class QScreen;

// Records a region of a screen:
//   video : QScreenCapture (xdg-desktop-portal on Wayland/KDE) -> raw RGBA frames
//           piped into ffmpeg, encoded with SVT-AV1.
//   audio : ffmpeg captures the desktop audio (monitor of the default sink)
//           through the PulseAudio compatibility layer (pipewire-pulse).
class Recorder : public QObject
{
    Q_OBJECT
public:
    struct Config {
        int fps = 60;
        int crf = 25;        // SVT-AV1 CRF (lower = better/bigger)
        bool audio = true;
        QString outputPath;
    };

    explicit Recorder(QObject *parent = nullptr);
    ~Recorder() override;

    void start(QScreen *screen, QRect regionGlobal, const Config &cfg);
    void stop();

    bool isRecording() const { return m_recording; }
    qint64 frameCount() const { return m_frames; }

signals:
    void recordingStarted();
    void recordingStopped(int exitCode);
    void failed(QString message);
    void previewFrame(QImage image);

private slots:
    void onVideoFrame(const QVideoFrame &frame);
    void onCaptureError(QScreenCapture::Error error, const QString &errorString);

private:
    void launchFfmpeg(int width, int height);

    QMediaCaptureSession m_session;
    QScreenCapture m_capture;
    QVideoSink m_sink;
    QProcess m_proc;

    Config m_cfg;
    QRect m_region;            // region in the captured screen's device pixels
    int m_inFd = -1;           // write end of the video fifo (real EOF on close)
    QString m_fifoPath;
    bool m_captureStarted = false;
    bool m_recording = false;
    qint64 m_frames = 0;
};
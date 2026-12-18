#include "Recorder.h"

#include <QDir>
#include <QImage>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <csignal>
#include <QCoreApplication>
#include <QProcessEnvironment>
#include <QVideoFrame>
#include <QVideoSink>

Recorder::Recorder(QObject *parent)
    : QObject(parent)
{
    // Writes to the fifo must not kill the app if ffmpeg died.
    std::signal(SIGPIPE, SIG_IGN);
    m_session.setScreenCapture(&m_capture);
    m_session.setVideoSink(&m_sink);

    connect(&m_sink, &QVideoSink::videoFrameChanged, this, &Recorder::onVideoFrame);
    connect(&m_capture, &QScreenCapture::errorOccurred, this, &Recorder::onCaptureError);
}

Recorder::~Recorder()
{
    m_capture.stop();
    if (m_inFd >= 0) {
        ::close(m_inFd);
        m_inFd = -1;
    }
    if (!m_fifoPath.isEmpty())
        ::unlink(m_fifoPath.toUtf8().constData());
    if (m_proc.state() == QProcess::Running) {
        m_proc.terminate();
        m_proc.waitForFinished(5000);
        if (m_proc.state() == QProcess::Running)
            m_proc.kill();
    }
}

void Recorder::start(QScreen *screen, QRect regionGlobal, const Config &cfg)
{
    m_cfg = cfg;
    m_frames = 0;
    m_recording = false;
    m_captureStarted = false;

    // The portal delivers frames in physical pixels; QScreen::geometry() is
    // in logical pixels. Convert the requested region accordingly.
    const qreal dpr = screen->devicePixelRatio();
    const QRect screenGeo = screen->geometry();
    QRect region = regionGlobal.intersected(screenGeo);
    region.translate(-screenGeo.topLeft());
    m_region = QRect(qRound(region.x() * dpr), qRound(region.y() * dpr),
                     qRound(region.width() * dpr), qRound(region.height() * dpr));

    m_capture.setScreen(screen);
#if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
    m_capture.setMaximumFrameRate(m_cfg.fps);
#endif
    m_capture.start();
}

void Recorder::stop()
{
    m_capture.stop();
    m_captureStarted = false;

    if (m_proc.state() == QProcess::Running) {
        // Closing the fifo delivers a real EOF to ffmpeg (QProcess::close()
        // on the stdin pipe does not), then SIGTERM makes it write the trailer.
        if (m_inFd >= 0) {
            ::close(m_inFd);
            m_inFd = -1;
        }
        m_proc.terminate();
        if (!m_proc.waitForFinished(10000)) {
            m_proc.kill();
            m_proc.waitForFinished(5000);
        }
        if (!m_fifoPath.isEmpty()) {
            ::unlink(m_fifoPath.toUtf8().constData());
            m_fifoPath.clear();
        }
        m_recording = false;
        // 255/0 = our own shutdown request; anything else is a real error.
        const int code = m_proc.exitCode();
        emit recordingStopped((code == 0 || code == 255) ? 0 : code);
    }
}

void Recorder::onCaptureError(QScreenCapture::Error, const QString &errorString)
{
    emit failed(tr("Screen capture error: %1").arg(errorString));
}

void Recorder::launchFfmpeg(int width, int height)
{
    // Video comes from a fifo we control: closing our write end later gives
    // ffmpeg a real EOF (a QProcess stdin pipe does not deliver one reliably).
    m_fifoPath = QDir::tempPath()
                 + QStringLiteral("/av1rec_in_%1.fifo").arg(QCoreApplication::applicationPid());
    ::unlink(m_fifoPath.toUtf8().constData());
    if (::mkfifo(m_fifoPath.toUtf8().constData(), 0600) != 0) {
        emit failed(tr("Could not create the capture fifo."));
        return;
    }

    QStringList args;
    args << QStringLiteral("-hide_banner")
         << QStringLiteral("-loglevel") << QStringLiteral("error")
         << QStringLiteral("-y")
         // Video input: raw RGBA frames from the fifo.
         << QStringLiteral("-framerate") << QString::number(m_cfg.fps)
         << QStringLiteral("-f") << QStringLiteral("rawvideo")
         << QStringLiteral("-pixel_format") << QStringLiteral("rgba")
         << QStringLiteral("-video_size") << QString(QStringLiteral("%1x%2")).arg(width).arg(height)
         << QStringLiteral("-i") << m_fifoPath;

    if (m_cfg.audio) {
        // Desktop audio: monitor source of the default sink (pipewire-pulse).
        // "@DEFAULT_SINK@" proves unreliable on this stack, so resolve the
        // default sink name at runtime and use its .monitor directly.
        QString audioDevice = QStringLiteral("@DEFAULT_SINK@");
        QString sinkName;
        // Locale-independent first choice: bare sink name, no labels to parse.
        QProcess pactl;
        pactl.start(QStringLiteral("pactl"), { QStringLiteral("get-default-sink") });
        if (pactl.waitForFinished(3000)) {
            sinkName = QString::fromUtf8(pactl.readAllStandardOutput()).trimmed();
            if (sinkName.contains('\n') || sinkName.contains(' '))
                sinkName.clear();
        }
        if (sinkName.isEmpty()) {
            // Fallback: parse `pactl info` with the C locale so the labels
            // stay English even inside a translated sandbox.
            QProcess pactlInfo;
            QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
            env.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
            pactlInfo.setProcessEnvironment(env);
            pactlInfo.start(QStringLiteral("pactl"), { QStringLiteral("info") });
            if (pactlInfo.waitForFinished(3000)) {
                const QByteArray out = pactlInfo.readAllStandardOutput();
                for (const QByteArray &line : out.split('\n')) {
                    if (line.startsWith("Default Sink:")) {
                        sinkName = QString::fromUtf8(line.mid(13)).trimmed();
                        break;
                    }
                }
            }
        }
        if (!sinkName.isEmpty())
            audioDevice = sinkName + QStringLiteral(".monitor");
        args << QStringLiteral("-f") << QStringLiteral("pulse")
             << QStringLiteral("-i") << audioDevice;
    }

    // AV1 encoding (SVT-AV1).
    args << QStringLiteral("-c:v") << QStringLiteral("libsvtav1")
         << QStringLiteral("-preset") << QStringLiteral("8")
         << QStringLiteral("-crf") << QString::number(m_cfg.crf)
         << QStringLiteral("-pix_fmt") << QStringLiteral("yuv420p");

    if (m_cfg.audio) {
        args << QStringLiteral("-c:a") << QStringLiteral("libopus")
             << QStringLiteral("-b:a") << QStringLiteral("160k");
    }

    args << m_cfg.outputPath;

    m_proc.setProcessChannelMode(QProcess::ForwardedErrorChannel);
    m_proc.start(QStringLiteral("ffmpeg"), args);
    if (!m_proc.waitForStarted(5000)) {
        emit failed(tr("Could not start ffmpeg. Is it installed?"));
        ::unlink(m_fifoPath.toUtf8().constData());
        m_fifoPath.clear();
        return;
    }
    // Blocks only until ffmpeg opens the fifo for reading (it does at startup).
    m_inFd = ::open(m_fifoPath.toUtf8().constData(), O_WRONLY);
    if (m_inFd < 0) {
        emit failed(tr("Could not open the capture fifo."));
        m_proc.terminate();
        return;
    }
    m_recording = true;
    emit recordingStarted();
}

void Recorder::onVideoFrame(const QVideoFrame &frame)
{
    QImage img = frame.toImage();
    if (img.isNull())
        return;

    if (!m_recording) {
        if (m_captureStarted)
            return; // ffmpeg failed to start; drop frames.
        m_captureStarted = true;

        // Clamp the region to what the portal actually delivers.
        QRect region = m_region.intersected(QRect(0, 0, img.width(), img.height()));
        if (region.width() < 2 || region.height() < 2) {
            emit failed(tr("Selected region is outside the captured screen."));
            m_capture.stop();
            return;
        }
        launchFfmpeg(region.width(), region.height());
        if (!m_recording)
            return;
        img = img.copy(region);
    } else {
        img = img.copy(m_region.intersected(QRect(0, 0, img.width(), img.height())));
    }

    if (img.format() != QImage::Format_RGBA8888)
        img = img.convertToFormat(QImage::Format_RGBA8888);

    emit previewFrame(img);

    // Pack rows into a contiguous buffer (stride may include padding).
    const int w = img.width();
    const int h = img.height();
    QByteArray buf(static_cast<int>(qint64(w) * h * 4), 0);
    for (int y = 0; y < h; ++y)
        std::memcpy(buf.data() + y * w * 4, img.constScanLine(y), w * 4);

    if (::write(m_inFd, buf.constData(), buf.size()) < 0) {
        emit failed(tr("Lost the connection to the encoder (fifo write error)."));
        m_recording = false;
    }
    ++m_frames;
}
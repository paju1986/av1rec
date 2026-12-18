// Minimal probe: starts a QScreenCapture on the primary screen and reports
// whether the first frame arrives (verifies the xdg-desktop-portal path).
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QMediaCaptureSession>
#include <QScreenCapture>
#include <QVideoFrame>
#include <QVideoSink>
#include <QDebug>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QMediaCaptureSession session;
    QScreenCapture capture;
    QVideoSink sink;
    session.setScreenCapture(&capture);
    session.setVideoSink(&sink);

    bool got = false;
    QSize size;
    QObject::connect(&sink, &QVideoSink::videoFrameChanged,
                     [&](const QVideoFrame &frame) {
                         if (!got) {
                             got = true;
                             size = frame.size();
                         }
                     });
    QObject::connect(&capture, &QScreenCapture::errorOccurred,
                     [](QScreenCapture::Error e, const QString &s) {
                         qCritical() << "capture error:" << int(e) << s;
                     });

    capture.setScreen(QGuiApplication::primaryScreen());
    capture.start();

    QElapsedTimer t;
    t.start();
    while (!got && t.elapsed() < 30000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 100);

    fprintf(stderr, "first frame received: %d size: %dx%d\n", int(got), size.width(), size.height());
    fflush(stderr);
    return got ? 0 : 1;
}
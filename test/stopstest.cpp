// Verifies the FIFO-based shutdown recipe: ffmpeg reads video from a fifo;
// on stop we ::close() the fifo (real EOF), then SIGTERM to finalize.
#include <QCoreApplication>
#include <QProcess>
#include <QElapsedTimer>
#include <QThread>
#include <QImage>
#include <QDir>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const bool withAudio = !(argc > 1 && QString(argv[1]) == "noaudio");

    const QString fifo = QDir::tempPath() + "/stopstest_in.fifo";
    ::unlink(fifo.toUtf8().constData());
    if (::mkfifo(fifo.toUtf8().constData(), 0600) != 0) { fprintf(stderr, "mkfifo failed\n"); return 1; }

    QProcess proc;
    proc.setProcessChannelMode(QProcess::ForwardedErrorChannel);
    QStringList args;
    args << "-hide_banner" << "-loglevel" << "error" << "-y"
         << "-framerate" << "30" << "-f" << "rawvideo" << "-pixel_format" << "rgba"
         << "-video_size" << "320x240" << "-i" << fifo;
    if (withAudio)
        args << "-f" << "pulse" << "-i" << "@DEFAULT_SINK@"
             << "-c:v" << "libsvtav1" << "-preset" << "8" << "-crf" << "30"
             << "-pix_fmt" << "yuv420p" << "-c:a" << "libopus" << "-b:a" << "160k";
    else
        args << "-c:v" << "libsvtav1" << "-preset" << "8" << "-crf" << "30"
             << "-pix_fmt" << "yuv420p";
    args << (argc > 1 && QString(argv[1]) == "noaudio" ? "/tmp/stopstest_noaudio.mp4" : "/tmp/stopstest.mp4");
    proc.start("ffmpeg", args);
    if (!proc.waitForStarted(5000)) { fprintf(stderr, "no started\n"); return 1; }
    // Open the fifo for writing (blocks until ffmpeg opens it for reading).
    const int fd = ::open(fifo.toUtf8().constData(), O_WRONLY);
    if (fd < 0) { fprintf(stderr, "open fifo failed\n"); return 1; }

    QImage img(320, 240, QImage::Format_RGBA8888);
    img.fill(Qt::red);
    QByteArray buf(320 * 240 * 4, 0);
    std::memcpy(buf.data(), img.constBits(), buf.size());

    QElapsedTimer t; t.start();
    while (t.elapsed() < 3000) { ::write(fd, buf.constData(), buf.size()); QThread::msleep(33); }

    fprintf(stderr, "stopping: close fifo + terminate\n");
    ::close(fd);
    proc.terminate();
    bool fin = proc.waitForFinished(10000);
    fprintf(stderr, "finished: %d exitCode: %d exitStatus: %d\n",
            fin, proc.exitCode(), int(proc.exitStatus()));
    if (!fin) { proc.kill(); proc.waitForFinished(5000); }
    ::unlink(fifo.toUtf8().constData());
    return 0;
}
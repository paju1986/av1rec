#include "MainWindow.h"
#include "RegionOverlay.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QResizeEvent>
#include <QSpinBox>
#include <QStatusBar>
#include <QStandardPaths>
#include <QToolBar>
#include <QVBoxLayout>
#include <QWidget>

namespace {

// Red filled circle: recording indicator.
QIcon recordDotIcon()
{
    QPixmap pm(16, 16);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(224, 49, 49));
    p.drawEllipse(2, 2, 12, 12);
    return QIcon(pm);
}

// Red rounded square: stop indicator.
QIcon stopSquareIcon()
{
    QPixmap pm(16, 16);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(224, 49, 49));
    p.drawRoundedRect(3, 3, 10, 10, 2, 2);
    return QIcon(pm);
}

// Dashed selection rectangle: region indicator.
QIcon regionRectIcon()
{
    QPixmap pm(16, 16);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor(170, 178, 186), 1.6, Qt::DashLine));
    p.setBrush(QColor(170, 178, 186, 40));
    p.drawRect(2, 3, 12, 10);
    return QIcon(pm);
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("AV1 Screen Recorder"));

    auto *toolbar = new QToolBar(this);
    toolbar->setMovable(false);
    addToolBar(toolbar);

    m_regionButton = new QPushButton(tr("Record region…"), this);
    m_regionButton->setIcon(regionRectIcon());
    m_regionLabel = new QLabel(tr("No region selected"), this);
    m_fpsBox = new QComboBox(this);
    m_fpsBox->addItems({QStringLiteral("15"), QStringLiteral("24"), QStringLiteral("30"), QStringLiteral("60")});
    m_fpsBox->setCurrentText(QStringLiteral("60"));
    m_crfSpin = new QSpinBox(this);
    m_crfSpin->setRange(0, 63);
    m_crfSpin->setValue(25);
    m_crfSpin->setToolTip(tr("SVT-AV1 CRF: lower = better quality, bigger file"));
    m_audioCheck = new QCheckBox(tr("Desktop audio"), this);
    m_audioCheck->setChecked(true);
    m_recordButton = new QPushButton(tr("Record"), this);
    m_recordButton->setIcon(recordDotIcon());
    m_fullButton = new QPushButton(tr("⬤ Record full desktop"), this);
    m_fullButton->setToolTip(tr("Record the whole screen, no region selection"));

    toolbar->addWidget(m_fullButton);
    toolbar->addWidget(m_regionButton);
    toolbar->addSeparator();
    toolbar->addWidget(new QLabel(tr(" Region: "), this));
    toolbar->addWidget(m_regionLabel);
    toolbar->addSeparator();
    toolbar->addWidget(new QLabel(tr(" FPS: "), this));
    toolbar->addWidget(m_fpsBox);
    toolbar->addWidget(new QLabel(tr("  CRF: "), this));
    toolbar->addWidget(m_crfSpin);
    toolbar->addWidget(m_audioCheck);
    toolbar->addSeparator();
    toolbar->addWidget(m_recordButton);

    m_statusLabel = new QLabel(tr("Ready"), this);
    statusBar()->addWidget(m_statusLabel);

    // Central zone: live preview of the frames being recorded.
    m_previewLabel = new QLabel(this);
    m_previewLabel->setAlignment(Qt::AlignCenter);
    m_previewLabel->setMinimumSize(640, 360);
    m_previewLabel->setStyleSheet(QStringLiteral("background:#000; color:#9aa0a6;"));
    m_previewLabel->setText(tr("Live preview"));
    auto *central = new QWidget(this);
    auto *centralLayout = new QVBoxLayout(central);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->addWidget(m_previewLabel);
    setCentralWidget(central);

    connect(m_regionButton, &QPushButton::clicked, this, &MainWindow::chooseRegion);
    connect(m_recordButton, &QPushButton::clicked, this, &MainWindow::toggleRecording);
    connect(m_fullButton, &QPushButton::clicked, this, &MainWindow::recordFullDesktop);
    connect(&m_recorder, &Recorder::previewFrame, this, &MainWindow::onPreviewFrame);
    connect(&m_recorder, &Recorder::recordingStarted, this, &MainWindow::onRecordingStarted);
    connect(&m_recorder, &Recorder::recordingStopped, this, &MainWindow::onRecordingStopped);
    connect(&m_recorder, &Recorder::failed, this, &MainWindow::onRecorderFailed);

    updateUi();
    resize(1200, 620);
}

void MainWindow::chooseRegion()
{
    // Parentless so hiding the main window does not hide the overlay with it.
    auto *overlay = new RegionOverlay(nullptr);
    connect(overlay, &RegionOverlay::regionChosen, this, &MainWindow::onRegionChosen);
    connect(overlay, &RegionOverlay::cancelled, this, &MainWindow::onOverlayCancelled);
    // Clean up whichever way the overlay ends.
    connect(overlay, &RegionOverlay::regionChosen, overlay, &QObject::deleteLater);
    connect(overlay, &RegionOverlay::cancelled, overlay, &QObject::deleteLater);
    // Get the main window out of the way while the region is being picked.
    hide();
    overlay->show();
    overlay->raise();
    overlay->activateWindow();
    m_statusLabel->setText(tr("Drag on the screen to select the region to record…"));
}

void MainWindow::onRegionChosen(QScreen *screen, QRect globalRect)
{
    show();
    raise();
    activateWindow();
    m_selectedScreen = screen;
    m_selectedRegion = globalRect;
    m_statusLabel->setText(tr("Region: %1 × %2 on %3").arg(globalRect.width()).arg(globalRect.height()).arg(screen->name()));
    updateUi();
}

void MainWindow::onOverlayCancelled()
{
    show();
    raise();
    activateWindow();
    m_statusLabel->setText(tr("Region selection cancelled"));
}

void MainWindow::toggleRecording()
{
    if (m_recorder.isRecording()) {
        m_recorder.stop();
        return;
    }

    if (!m_selectedScreen || m_selectedRegion.isEmpty()) {
        QMessageBox::information(this, tr("AV1 Screen Recorder"),
                                 tr("Select a region first (button “Record region…”)."));
        return;
    }

    // Ask where to save.
    const QString path = askSavePath();
    if (path.isEmpty())
        return;

    Recorder::Config cfg;
    cfg.fps = m_fpsBox->currentText().toInt();
    cfg.crf = m_crfSpin->value();
    cfg.audio = m_audioCheck->isChecked();
    cfg.outputPath = path;

    m_statusLabel->setText(tr("Starting capture… (accept the screen-sharing prompt if KDE asks)"));
    m_recordButton->setEnabled(false);
    m_recorder.setProperty("lastPath", path);
    m_recorder.start(m_selectedScreen, m_selectedRegion, cfg);
}

void MainWindow::recordFullDesktop()
{
    if (m_recorder.isRecording())
        return;
    // Whole screen of the selected monitor (or the primary one if none).
    QScreen *screen = m_selectedScreen ? m_selectedScreen : QGuiApplication::primaryScreen();
    if (!screen)
        return;

    const QString path = askSavePath();
    if (path.isEmpty())
        return;

    Recorder::Config cfg;
    cfg.fps = m_fpsBox->currentText().toInt();
    cfg.crf = m_crfSpin->value();
    cfg.audio = m_audioCheck->isChecked();
    cfg.outputPath = path;

    m_statusLabel->setText(tr("Starting capture… (accept the screen-sharing prompt if KDE asks)"));
    m_recordButton->setEnabled(false);
    m_recorder.setProperty("lastPath", path);
    m_recorder.start(screen, screen->geometry(), cfg);
}

QString MainWindow::askSavePath()
{
    const QString videosDir = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    const QString defaultName = QStringLiteral("recording_%1.webm")
                                    .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss")));
    return QFileDialog::getSaveFileName(
        this, tr("Save recording as"), QDir(videosDir).filePath(defaultName),
        tr("WebM (*.webm);;Matroska (*.mkv);;All files (*)"));
}

void MainWindow::onRecordingStarted()
{
    m_recordButton->setIcon(stopSquareIcon());
    m_recordButton->setText(tr("Stop"));
    m_recordButton->setEnabled(true);
    m_regionButton->setEnabled(false);
    m_fullButton->setEnabled(false);
    m_fpsBox->setEnabled(false);
    m_crfSpin->setEnabled(false);
    m_audioCheck->setEnabled(false);
    m_statusLabel->setText(tr("Recording… click Stop when done"));
}

void MainWindow::onRecordingStopped(int exitCode)
{
    const QString path = m_recorder.property("lastPath").toString();
    m_recordButton->setIcon(recordDotIcon());
    m_recordButton->setText(tr("Record"));
    m_regionButton->setEnabled(true);
    m_fpsBox->setEnabled(true);
    m_crfSpin->setEnabled(true);
    m_audioCheck->setEnabled(true);

    if (exitCode == 0)
        m_statusLabel->setText(tr("Saved"));
    else
        m_statusLabel->setText(tr("ffmpeg exited with code %1").arg(exitCode));
    m_fullButton->setEnabled(true);
    clearPreview();
    updateUi();
}

void MainWindow::onRecorderFailed(QString message)
{
    m_recordButton->setIcon(recordDotIcon());
    m_recordButton->setText(tr("Record"));
    m_recordButton->setEnabled(true);
    m_fullButton->setEnabled(true);
    m_regionButton->setEnabled(true);
    m_fpsBox->setEnabled(true);
    m_crfSpin->setEnabled(true);
    m_audioCheck->setEnabled(true);
    m_statusLabel->setText(message);
    clearPreview();
    QMessageBox::warning(this, tr("AV1 Screen Recorder"), message);
}

void MainWindow::updateUi()
{
    const bool hasRegion = m_selectedScreen && !m_selectedRegion.isEmpty();
    m_recordButton->setEnabled(hasRegion && !m_recorder.isRecording());
    m_fullButton->setEnabled(!m_recorder.isRecording());
    if (hasRegion)
        m_regionLabel->setText(QStringLiteral("%1 × %2 @ %3,%4")
                                   .arg(m_selectedRegion.width())
                                   .arg(m_selectedRegion.height())
                                   .arg(m_selectedRegion.x())
                                   .arg(m_selectedRegion.y()));
    else
        m_regionLabel->setText(tr("No region selected"));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_recorder.isRecording())
        m_recorder.stop();
    event->accept();
}

void MainWindow::onPreviewFrame(const QImage &image)
{
    m_currentPreview = image;
    updatePreviewPixmap();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    updatePreviewPixmap();
}

void MainWindow::updatePreviewPixmap()
{
    if (m_currentPreview.isNull())
        return;
    m_previewLabel->setPixmap(
        QPixmap::fromImage(m_currentPreview)
            .scaled(m_previewLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void MainWindow::clearPreview()
{
    m_currentPreview = QImage();
    m_previewLabel->setPixmap(QPixmap());
    m_previewLabel->setText(tr("Live preview"));
}
#pragma once

#include <QImage>
#include <QMainWindow>

#include "Recorder.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void chooseRegion();
    void onRegionChosen(QScreen *screen, QRect globalRect);
    void onOverlayCancelled();
    void toggleRecording();
    void recordFullDesktop();
    void onRecordingStarted();
    void onRecordingStopped(int exitCode);
    void onRecorderFailed(QString message);
    void onPreviewFrame(const QImage &image);

private:
    void updateUi();
    QString askSavePath();
    void updatePreviewPixmap();
    void clearPreview();

    Recorder m_recorder;
    QScreen *m_selectedScreen = nullptr;
    QRect m_selectedRegion;   // global coordinates

    QPushButton *m_regionButton;
    QLabel *m_regionLabel;
    QComboBox *m_fpsBox;
    QSpinBox *m_crfSpin;
    QCheckBox *m_audioCheck;
    QPushButton *m_recordButton;
    QPushButton *m_fullButton;
    QLabel *m_previewLabel;
    QImage m_currentPreview;
    QLabel *m_statusLabel;
};
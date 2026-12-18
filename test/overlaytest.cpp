#include <QApplication>
#include <QSignalSpy>
#include <QTest>

#include "RegionOverlay.h"

class OverlayTest : public QObject
{
    Q_OBJECT

private slots:
    void dragSelectsRegion();
    void escapeCancels();
    void enterAccepts();
};

void OverlayTest::dragSelectsRegion()
{
    RegionOverlay overlay;
    overlay.show();
    QVERIFY(overlay.isVisible());

    QScreen *chosenScreen = nullptr;
    QRect chosen;
    connect(&overlay, &RegionOverlay::regionChosen,
            [&](QScreen *s, QRect r) { chosenScreen = s; chosen = r; });

    QTest::mousePress(&overlay, Qt::LeftButton, Qt::KeyboardModifiers(), QPoint(200, 200));
    QTest::mouseMove(&overlay, QPoint(600, 500));
    QTest::mouseRelease(&overlay, Qt::LeftButton, Qt::KeyboardModifiers(), QPoint(600, 500));

    QVERIFY2(!chosen.isNull(), "no regionChosen emitted");
    QVERIFY(chosenScreen != nullptr);
    QVERIFY(chosen.width() >= 16 && chosen.height() >= 16);
    QCOMPARE(chosen.width() % 2, 0);
    QCOMPARE(chosen.height() % 2, 0);

    // Must lie inside the screen where the drag started.
    QVERIFY(chosenScreen->geometry().contains(chosen.topLeft()));
    QVERIFY(chosenScreen->geometry().contains(chosen.bottomRight()));

    // Global coords must match the window's position (overlay covers the union).
    const QPoint uTL = overlay.geometry().topLeft();
    QVERIFY(chosen.topLeft().x() >= uTL.x() && chosen.topLeft().y() >= uTL.y());

    // Save what the overlay actually paints, for visual inspection.
    QPixmap pm = overlay.grab();
    pm.save(QStringLiteral("/home/alberto/Agents/av1rec/overlay_grab.png"));
}

void OverlayTest::escapeCancels()
{
    RegionOverlay overlay;
    overlay.show();

    QSignalSpy spy(&overlay, &RegionOverlay::cancelled);
    QTest::keyClick(&overlay, Qt::Key_Escape);
    QCOMPARE(spy.count(), 1);
}

void OverlayTest::enterAccepts()
{
    RegionOverlay overlay;
    overlay.show();

    QScreen *chosenScreen = nullptr;
    QRect chosen;
    connect(&overlay, &RegionOverlay::regionChosen,
            [&](QScreen *s, QRect r) { chosenScreen = s; chosen = r; });

    QTest::mousePress(&overlay, Qt::LeftButton, Qt::KeyboardModifiers(), QPoint(100, 100));
    QTest::mouseMove(&overlay, QPoint(400, 300));
    // Keep the button pressed, then press Enter to accept.
    QTest::keyClick(&overlay, Qt::Key_Return);

    QVERIFY2(!chosen.isNull(), "Enter did not accept the selection");
    QVERIFY(chosenScreen != nullptr);
}

QTEST_MAIN(OverlayTest)
#include "overlaytest.moc"
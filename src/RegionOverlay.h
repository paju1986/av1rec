#pragma once

#include <QRect>
#include <QWidget>

class QScreen;

// Full-virtual-desktop transparent overlay for dragging a screen region.
// The selection is clamped to the screen where the drag started.
class RegionOverlay : public QWidget
{
    Q_OBJECT
public:
    explicit RegionOverlay(QWidget *parent = nullptr);

signals:
    void regionChosen(QScreen *screen, QRect globalRect);
    void cancelled();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void clampSelectionToAnchorScreen(const QPoint &pos);

    QRect m_union;                 // bounding box of all screens (window coords == global - m_union.topLeft())
    QRect m_selection;             // selection in window-local coords, even dimensions
    QPoint m_anchor;               // drag anchor in window-local coords
    QScreen *m_anchorScreen = nullptr;
    bool m_selecting = false;
};
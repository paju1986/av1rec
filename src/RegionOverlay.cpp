#include "RegionOverlay.h"

#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>

namespace {
constexpr int kMinSize = 16;
}

RegionOverlay::RegionOverlay(QWidget *parent)
    : QWidget(parent)
{
    // Cover the whole virtual desktop (all screens).
    QRect unionRect;
    const auto screens = QGuiApplication::screens();
    for (QScreen *s : screens)
        unionRect = unionRect.united(s->geometry());
    m_union = unionRect;

    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating, false);
    setGeometry(unionRect);
    setCursor(Qt::CrossCursor);
    setFocusPolicy(Qt::StrongFocus);
    raise();
    activateWindow();
}

void RegionOverlay::clampSelectionToAnchorScreen(const QPoint &pos)
{
    if (!m_anchorScreen)
        return;

    // Build the raw selection in global coordinates.
    QPoint g1 = m_anchor + m_union.topLeft();
    QPoint g2 = pos + m_union.topLeft();
    QRect globalRounded(QPoint(qMin(g1.x(), g2.x()), qMin(g1.y(), g2.y())),
                        QPoint(qMax(g1.x(), g2.x()), qMax(g1.y(), g2.y())));

    // Clamp to the screen where the drag started, and force even dimensions
    // (required by YUV420p / AV1).
    QRect clamped = globalRounded.intersected(m_anchorScreen->geometry());
    clamped.setWidth(clamped.width() - (clamped.width() % 2));
    clamped.setHeight(clamped.height() - (clamped.height() % 2));

    // Back to window-local coordinates.
    m_selection = QRect(clamped.topLeft() - m_union.topLeft(), clamped.size());
}

void RegionOverlay::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;

    m_anchor = event->pos();
    m_selection = QRect();

    // Remember which screen the drag started on.
    const QPoint globalPos = m_anchor + m_union.topLeft();
    for (QScreen *s : QGuiApplication::screens()) {
        if (s->geometry().contains(globalPos)) {
            m_anchorScreen = s;
            break;
        }
    }
    m_selecting = true;
}

void RegionOverlay::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_selecting)
        return;
    clampSelectionToAnchorScreen(event->pos());
    update();
}

void RegionOverlay::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || !m_selecting)
        return;

    m_selecting = false;
    clampSelectionToAnchorScreen(event->pos());

    if (m_selection.width() >= kMinSize && m_selection.height() >= kMinSize && m_anchorScreen) {
        const QRect globalRect(m_selection.topLeft() + m_union.topLeft(), m_selection.size());
        emit regionChosen(m_anchorScreen, globalRect);
    }
}

void RegionOverlay::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        emit cancelled();
        return;
    }
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        if (m_selection.width() >= kMinSize && m_selection.height() >= kMinSize && m_anchorScreen) {
            const QRect globalRect(m_selection.topLeft() + m_union.topLeft(), m_selection.size());
            emit regionChosen(m_anchorScreen, globalRect);
        }
        return;
    }
    QWidget::keyPressEvent(event);
}

void RegionOverlay::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, false);

    // Dim the desktop, but leave the selected region as a "hole" showing the
    // screen at full brightness (like a normal region selector).
    const bool hasSelection = m_selection.isValid() && !m_selection.isNull()
                              && m_selection.width() > 0 && m_selection.height() > 0;
    if (hasSelection) {
        const QColor dim(0, 0, 0, 100);
        const QRect r = rect();
        const int x1 = m_selection.left(), y1 = m_selection.top();
        const int x2 = m_selection.right(), y2 = m_selection.bottom();
        p.fillRect(QRect(r.left(), r.top(), r.width(), y1 - r.top() + 1), dim);          // top
        p.fillRect(QRect(r.left(), y2 + 1, r.width(), r.bottom() - y2), dim);            // bottom
        p.fillRect(QRect(r.left(), y1, x1 - r.left(), y2 - y1 + 1), dim);                // left
        p.fillRect(QRect(x2 + 1, y1, r.right() - x2, y2 - y1 + 1), dim);                 // right
    } else {
        p.fillRect(rect(), QColor(0, 0, 0, 100));
    }

    const QFont f = font();
    QFontMetrics fm(f);

    if (hasSelection) {
        // Highlight the selected region.
        p.setPen(QPen(QColor(255, 255, 255), 2));
        p.setBrush(QColor(255, 255, 255, 30));
        p.drawRect(m_selection);

        // Size label below (or above) the selection.
        const QString sizeText = QStringLiteral("%1 × %2").arg(m_selection.width()).arg(m_selection.height());
        const QSize ts = fm.size(Qt::TextSingleLine, sizeText) + QSize(16, 8);
        QRect tb(m_selection.left(), m_selection.bottom() + 6, ts.width(), ts.height());
        if (tb.bottom() > height())
            tb.moveTo(m_selection.left(), m_selection.top() - tb.height() - 6);
        p.fillRect(tb, QColor(0, 0, 0, 200));
        p.setPen(Qt::white);
        p.drawText(tb, Qt::AlignCenter, sizeText);
    }

    // Help text, centered at the top of the primary screen area.
    const QString hint = tr("Drag to select the region to record  ·  Enter to accept  ·  Esc to cancel");
    const QSize hs = fm.size(Qt::TextSingleLine, hint) + QSize(20, 10);
    QRect hb(QPoint(m_union.width() / 2 - hs.width() / 2, 24), hs);
    p.fillRect(hb, QColor(0, 0, 0, 200));
    p.setPen(Qt::white);
    p.drawText(hb, Qt::AlignCenter, hint);
}
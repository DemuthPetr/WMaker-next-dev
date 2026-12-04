#include "region.h"

#include <LayerShellQt/Window>
#include <QApplication>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QWidget>
#include <QWindow>
#include <cstdio>

namespace {

// The selection, in global logical coordinates; shared by the displays' overlays.
QPoint g_start, g_end;
bool g_dragging = false;
QList<QWidget *> g_overlays;

void repaintAll()
{
    for (QWidget *w : g_overlays) w->update();
}

class RegionOverlay : public QWidget {
public:
    explicit RegionOverlay(QScreen *screen)
        : QWidget(nullptr, Qt::FramelessWindowHint), m_origin(screen->geometry().topLeft())
    {
        setAttribute(Qt::WA_TranslucentBackground);
        setCursor(Qt::CrossCursor);
        setMouseTracking(true);
        winId();  // Native window: the layer-shell role must be set before show().
        windowHandle()->setScreen(screen);
        auto *ls = LayerShellQt::Window::get(windowHandle());
        ls->setLayer(LayerShellQt::Window::LayerOverlay);
        ls->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityExclusive);
        ls->setScope("wmaker-next-region");
        ls->setAnchors(LayerShellQt::Window::Anchors(
            LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorBottom |
            LayerShellQt::Window::AnchorLeft | LayerShellQt::Window::AnchorRight));
        ls->setExclusiveZone(-1);
#ifdef WMN_LAYERSHELL_SET_SCREEN
        ls->setScreen(screen);
#endif
        resize(screen->geometry().size());
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.fillRect(rect(), QColor(0, 0, 0, 90));
        if (!g_dragging && g_start == g_end) {
            p.setPen(Qt::white);
            p.drawText(rect(), Qt::AlignCenter,
                       "Drag to select a region - Escape or right click to cancel");
            return;
        }
        QRect sel = QRect(g_start, g_end).normalized().translated(-m_origin);
        p.setCompositionMode(QPainter::CompositionMode_Clear);
        p.fillRect(sel, Qt::transparent);
        p.setCompositionMode(QPainter::CompositionMode_SourceOver);
        p.setPen(QPen(QColor(80, 160, 255), 2));
        p.drawRect(sel.adjusted(0, 0, -1, -1));
        QString size = QString("%1 x %2").arg(sel.width()).arg(sel.height());
        p.setPen(Qt::white);
        p.drawText(sel.bottomRight() + QPoint(-p.fontMetrics().horizontalAdvance(size) - 4,
                                              p.fontMetrics().height() + 2), size);
    }

    void mousePressEvent(QMouseEvent *ev) override
    {
        if (ev->button() == Qt::RightButton) QApplication::exit(1);
        if (ev->button() != Qt::LeftButton) return;
        g_start = g_end = ev->position().toPoint() + m_origin;
        g_dragging = true;
        grabMouse();
        repaintAll();
    }

    void mouseMoveEvent(QMouseEvent *ev) override
    {
        if (!g_dragging) return;
        g_end = ev->position().toPoint() + m_origin;
        repaintAll();
    }

    void mouseReleaseEvent(QMouseEvent *ev) override
    {
        if (!g_dragging || ev->button() != Qt::LeftButton) return;
        g_dragging = false;
        releaseMouse();
        QRect sel = QRect(g_start, ev->position().toPoint() + m_origin).normalized();
        if (sel.width() < 3 || sel.height() < 3) {   // A click: Nothing selected yet.
            g_start = g_end;
            repaintAll();
            return;
        }
        std::printf("%d %d %d %d\n", sel.x(), sel.y(), sel.width(), sel.height());
        std::fflush(stdout);
        QApplication::exit(0);
    }

    void keyPressEvent(QKeyEvent *ev) override
    {
        if (ev->key() == Qt::Key_Escape) QApplication::exit(1);
    }

private:
    QPoint m_origin;
};

}  // namespace

int runSelectRegion()
{
    for (QScreen *screen : QGuiApplication::screens()) {
        auto *w = new RegionOverlay(screen);
        g_overlays.append(w);
        w->show();
    }
    return qApp->exec();
}

#include "identify.h"

#include <LayerShellQt/Window>
#include <QApplication>
#include <QFont>
#include <QGuiApplication>
#include <QPainter>
#include <QPainterPath>
#include <QScreen>
#include <QTimer>
#include <QWidget>
#include <QWindow>

namespace {

class IdentifyWindow : public QWidget {
public:
    IdentifyWindow(QScreen *screen, int number)
        : QWidget(nullptr, Qt::FramelessWindowHint), m_number(number), m_name(screen->name())
    {
        setAttribute(Qt::WA_ShowWithoutActivating);
        setAttribute(Qt::WA_TranslucentBackground);
        resize(280, 200);
        winId();  // Native window: the layer-shell role must be set before show().
        windowHandle()->setScreen(screen);
        auto *ls = LayerShellQt::Window::get(windowHandle());
        ls->setLayer(LayerShellQt::Window::LayerOverlay);
        ls->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
        ls->setScope("wmaker-next-identify");
        ls->setAnchors(LayerShellQt::Window::Anchors());  // Centered.
        ls->setExclusiveZone(-1);
#ifdef WMN_LAYERSHELL_SET_SCREEN
        ls->setScreen(screen);
#endif
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QPainterPath box;
        box.addRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 14, 14);
        p.fillPath(box, QColor(20, 20, 24, 225));
        p.setPen(QPen(QColor(160, 170, 190), 2));
        p.drawPath(box);
        QFont f = font();
        f.setPixelSize(110);
        f.setBold(true);
        p.setFont(f);
        p.setPen(Qt::white);
        p.drawText(rect().adjusted(0, 0, 0, -40), Qt::AlignCenter, QString::number(m_number));
        f.setPixelSize(20);
        f.setBold(false);
        p.setFont(f);
        p.setPen(QColor(200, 205, 215));
        p.drawText(rect().adjusted(8, 0, -8, -14), Qt::AlignHCenter | Qt::AlignBottom, m_name);
    }

private:
    int m_number;
    QString m_name;
};

}  // namespace

int runIdentify(const QStringList &order)
{
    QList<QScreen *> screens = QGuiApplication::screens();
    int next = order.size() + 1;
    for (QScreen *screen : screens) {
        int i = order.indexOf(screen->name());
        auto *w = new IdentifyWindow(screen, i >= 0 ? i + 1 : next++);
        w->show();
    }
    QTimer::singleShot(4000, qApp, &QApplication::quit);
    return qApp->exec();
}

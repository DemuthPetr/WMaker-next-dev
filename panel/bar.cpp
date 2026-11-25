#include "bar.h"

#include <LayerShellQt/Window>
#include <QDateTime>
#include <QFontMetrics>
#include <QLinearGradient>
#include <QLocale>
#include <QPainter>
#include <QTimer>
#include <QWindow>

Bar::Bar(const PanelConfig &config)
    : QWidget(nullptr, Qt::FramelessWindowHint), m_config(config)
{
    setAttribute(Qt::WA_ShowWithoutActivating);
    setFont(QFont(config.font, config.fontSize));
    winId();  // native window: the layer-shell role must be set before show()
    auto *ls = LayerShellQt::Window::get(windowHandle());
    ls->setLayer(LayerShellQt::Window::LayerTop);
    ls->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    ls->setScope("wmaker-next-panel");
    const bool bottom = config.position == "bottom";
    ls->setAnchors(LayerShellQt::Window::Anchors(
        LayerShellQt::Window::AnchorLeft | LayerShellQt::Window::AnchorRight |
        (bottom ? LayerShellQt::Window::AnchorBottom : LayerShellQt::Window::AnchorTop)));
    // Maximized windows stay clear of the bar.
    ls->setExclusiveZone(config.height);
    setFixedHeight(config.height);

    m_clockTimer = new QTimer(this);
    connect(m_clockTimer, &QTimer::timeout, this, [this] {
        QWidget::update(clockRect());
        // Re-align to the next full second.
        m_clockTimer->start(1000 - QTime::currentTime().msec());
    });
    m_clockTimer->start(1000 - QTime::currentTime().msec());
}

QRect Bar::clockRect() const
{
    QFontMetrics fm(font());
    const QString sample = QLocale().toString(QDateTime::currentDateTime(), m_config.clockFormat);
    const int w = fm.horizontalAdvance(sample) + 24;
    return QRect(width() - w, 0, w, height());
}

void Bar::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const QRect r = rect();
    // Window Maker style: a vertical grey gradient with a bevel.
    QLinearGradient g(r.topLeft(), r.bottomLeft());
    g.setColorAt(0, m_config.background.lighter(115));
    g.setColorAt(1, m_config.background.darker(115));
    p.fillRect(r, g);
    p.setPen(m_config.background.lighter(150));
    p.drawLine(r.topLeft(), r.topRight());
    p.setPen(m_config.background.darker(200));
    p.drawLine(r.bottomLeft(), r.bottomRight());

    // Clock, in a sunken box like Window Maker's clip/dock apps.
    QRect c = clockRect().adjusted(4, 3, -4, -3);
    p.fillRect(c, m_config.background.darker(110));
    p.setPen(m_config.background.darker(200));
    p.drawLine(c.topLeft(), c.topRight());
    p.drawLine(c.topLeft(), c.bottomLeft());
    p.setPen(m_config.background.lighter(150));
    p.drawLine(c.bottomLeft(), c.bottomRight());
    p.drawLine(c.topRight(), c.bottomRight());
    p.setPen(m_config.text);
    p.drawText(c, Qt::AlignCenter,
               QLocale().toString(QDateTime::currentDateTime(), m_config.clockFormat));
}

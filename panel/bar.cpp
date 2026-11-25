#include "bar.h"

#include "appicons.h"
#include "toplevels.h"

#include <LayerShellQt/Window>
#include <QDateTime>
#include <QFontMetrics>
#include <QLinearGradient>
#include <QLocale>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include <QWindow>

namespace {
constexpr int kGap = 3;

// Window Maker style bevel: light top-left, dark bottom-right (or inverted
// for a pressed, sunken box).
void bevel(QPainter &p, const QRect &r, const QColor &base, bool sunken)
{
    const QColor light = base.lighter(150), dark = base.darker(200);
    p.setPen(sunken ? dark : light);
    p.drawLine(r.topLeft(), r.topRight());
    p.drawLine(r.topLeft(), r.bottomLeft());
    p.setPen(sunken ? light : dark);
    p.drawLine(r.bottomLeft(), r.bottomRight());
    p.drawLine(r.topRight(), r.bottomRight());
}
}  // namespace

Bar::Bar(const PanelConfig &config, ToplevelManager *toplevels)
    : QWidget(nullptr, Qt::FramelessWindowHint), m_config(config), m_toplevels(toplevels)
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

    if (m_toplevels) {
        connect(m_toplevels, &ToplevelManager::listChanged, this,
                [this] { QWidget::update(); });
    }
}

QRect Bar::clockRect() const
{
    QFontMetrics fm(font());
    const QString sample = QLocale().toString(QDateTime::currentDateTime(), m_config.clockFormat);
    const int w = fm.horizontalAdvance(sample) + 24;
    return QRect(width() - w, 0, w, height());
}

QRect Bar::showDesktopRect() const
{
    if (!m_config.showDesktopButton) return {};
    return QRect(kGap, kGap, height() - 2 * kGap, height() - 2 * kGap);
}

Toplevel *Bar::activeToplevel() const
{
    if (!m_toplevels) return nullptr;
    for (Toplevel *t : m_toplevels->toplevels()) {
        if (t->isActivated() && !t->isMinimized()) return t;
    }
    return nullptr;
}

QRect Bar::appMenuRect() const
{
    if (!m_config.appMenu) return {};
    QFont bold = font();
    bold.setBold(true);
    Toplevel *t = activeToplevel();
    QString name = t ? appName(t->appId()) : QString();
    if (name.isEmpty() && t) name = t->appId();
    if (name.isEmpty()) name = tr("Desktop");
    const int left = showDesktopRect().isNull() ? kGap : showDesktopRect().right() + 1 + 2 * kGap;
    const int w = qMin(QFontMetrics(bold).horizontalAdvance(name + "  ▾") + 16, 260);
    return QRect(left, kGap, w, height() - 2 * kGap);
}

QList<QPair<QRect, Toplevel *>> Bar::taskButtons() const
{
    QList<QPair<QRect, Toplevel *>> buttons;
    if (!m_toplevels || !m_config.showTaskbar) return buttons;
    const auto list = m_toplevels->toplevels();
    if (list.isEmpty()) return buttons;
    int left = showDesktopRect().isNull() ? kGap : showDesktopRect().right() + 1 + 2 * kGap;
    if (!appMenuRect().isNull()) left = appMenuRect().right() + 1 + 2 * kGap;
    const int right = clockRect().left() - kGap;
    const int available = right - left;
    if (available <= 0) return buttons;
    const int w = qMin(m_config.taskbarButtonWidth,
                       (available - kGap * (int(list.size()) - 1)) / int(list.size()));
    if (w < 24) return buttons;
    for (Toplevel *t : list) {
        buttons.append({QRect(left, kGap, w, height() - 2 * kGap), t});
        left += w + kGap;
    }
    return buttons;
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

    const int iconSize = height() - 4 * kGap;

    // Show Desktop button.
    if (!showDesktopRect().isNull()) {
        QRect b = showDesktopRect();
        bevel(p, b, m_config.background, !m_shownDesktop.isEmpty());
        QIcon icon = QIcon::fromTheme("user-desktop", QIcon::fromTheme("desktop"));
        icon.paint(&p, b.adjusted(kGap, kGap, -kGap, -kGap));
    }

    // App menu: The active application's name, as on a menu bar.
    if (!appMenuRect().isNull()) {
        QRect a = appMenuRect();
        Toplevel *t = activeToplevel();
        QString name = t ? appName(t->appId()) : QString();
        if (name.isEmpty() && t) name = t->appId();
        if (name.isEmpty()) name = tr("Desktop");
        QFont bold = font();
        bold.setBold(true);
        p.setFont(bold);
        p.setPen(m_config.text);
        p.drawText(a.adjusted(8, 0, -4, 0), Qt::AlignVCenter | Qt::AlignLeft,
                   QFontMetrics(bold).elidedText(name + "  ▾", Qt::ElideRight, a.width() - 12));
        p.setFont(font());
    }

    // Task buttons: icon and title; the active one sunken.
    for (const auto &[b, t] : taskButtons()) {
        if (t->isActivated()) p.fillRect(b, m_config.background.darker(110));
        bevel(p, b, m_config.background, t->isActivated());
        QRect iconRect(b.left() + kGap, b.top() + (b.height() - iconSize) / 2,
                       iconSize, iconSize);
        appIcon(t->appId()).paint(&p, iconRect, Qt::AlignCenter,
                                  t->isMinimized() ? QIcon::Disabled : QIcon::Normal);
        QRect textRect = b.adjusted(iconSize + 2 * kGap + 2, 0, -kGap, 0);
        QString title = t->title().isEmpty() ? appName(t->appId()) : t->title();
        if (t->isMinimized()) title = "(" + title + ")";
        QFont f = font();
        f.setBold(t->isActivated());
        p.setFont(f);
        p.setPen(t->isMinimized() ? m_config.text.lighter(300) : m_config.text);
        p.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft,
                   QFontMetrics(f).elidedText(title, Qt::ElideRight, textRect.width()));
    }
    p.setFont(font());

    // Clock, in a sunken box like Window Maker's clip/dock apps.
    QRect c = clockRect().adjusted(4, 3, -4, -3);
    p.fillRect(c, m_config.background.darker(110));
    bevel(p, c, m_config.background, true);
    p.setPen(m_config.text);
    p.drawText(c, Qt::AlignCenter,
               QLocale().toString(QDateTime::currentDateTime(), m_config.clockFormat));
}

void Bar::mouseReleaseEvent(QMouseEvent *event)
{
    const QPoint pos = event->position().toPoint();
    if (showDesktopRect().contains(pos) && event->button() == Qt::LeftButton) {
        toggleShowDesktop();
        return;
    }
    if (appMenuRect().contains(pos)) {
        if (Toplevel *t = activeToplevel()) {
            showAppMenu(t, mapToGlobal(appMenuRect().bottomLeft()));
        }
        return;
    }
    for (const auto &[b, t] : taskButtons()) {
        if (!b.contains(pos)) continue;
        if (event->button() == Qt::LeftButton) {
            // As common taskbars: Clicking the active window minimizes it.
            if (t->isActivated() && !t->isMinimized()) t->setMinimizedState(true);
            else t->activateWindow();
        } else if (event->button() == Qt::MiddleButton) {
            t->closeWindow();
        } else if (event->button() == Qt::RightButton) {
            showWindowMenu(t, event->globalPosition().toPoint());
        }
        return;
    }
}

void Bar::toggleShowDesktop()
{
    if (!m_toplevels) return;
    bool anyVisible = false;
    for (Toplevel *t : m_toplevels->toplevels()) anyVisible |= !t->isMinimized();
    if (anyVisible) {
        m_shownDesktop.clear();
        for (Toplevel *t : m_toplevels->toplevels()) {
            if (t->isMinimized()) continue;
            t->setMinimizedState(true);
            m_shownDesktop.append(t);
        }
    } else {
        for (const auto &t : m_shownDesktop) {
            if (t) t->activateWindow();
        }
        m_shownDesktop.clear();
    }
    QWidget::update();
}

void Bar::showAppMenu(Toplevel *toplevel, const QPoint &globalPos)
{
    QPointer<Toplevel> t(toplevel);
    const QString appId = toplevel->appId();
    QString name = appName(appId);
    if (name.isEmpty()) name = appId;
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->addSection(appIcon(appId), name);
    menu->addAction(tr("Minimize Window"), this, [t] { if (t) t->setMinimizedState(true); });
    menu->addAction(t->isMaximized() ? tr("Unmaximize Window") : tr("Maximize Window"), this,
                    [t] { if (t) t->setMaximizedState(!t->isMaximized()); });
    menu->addAction(tr("Close Window"), this, [t] { if (t) t->closeWindow(); });
    menu->addSeparator();
    // Application-wide, as Window Maker's Hide and an application's Quit.
    auto sameApp = [this, appId] {
        QList<QPointer<Toplevel>> list;
        if (m_toplevels) {
            for (Toplevel *o : m_toplevels->toplevels()) {
                if (o->appId() == appId) list.append(o);
            }
        }
        return list;
    };
    menu->addAction(tr("Hide %1").arg(name), this, [sameApp] {
        for (const auto &o : sameApp()) if (o) o->setMinimizedState(true);
    });
    menu->addAction(tr("Hide Others"), this, [this, appId] {
        if (!m_toplevels) return;
        for (Toplevel *o : m_toplevels->toplevels()) {
            if (o->appId() != appId && !o->isMinimized()) o->setMinimizedState(true);
        }
    });
    menu->addSeparator();
    menu->addAction(tr("Quit %1").arg(name), this, [sameApp] {
        for (const auto &o : sameApp()) if (o) o->closeWindow();
    });
    menu->popup(globalPos);
}

void Bar::showWindowMenu(Toplevel *toplevel, const QPoint &globalPos)
{
    QPointer<Toplevel> t(toplevel);
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    if (t->isMinimized()) {
        menu->addAction(tr("Restore"), this, [t] { if (t) t->activateWindow(); });
    } else {
        menu->addAction(tr("Minimize"), this, [t] { if (t) t->setMinimizedState(true); });
    }
    menu->addAction(t->isMaximized() ? tr("Unmaximize") : tr("Maximize"), this,
                    [t] { if (t) t->setMaximizedState(!t->isMaximized()); });
    menu->addSeparator();
    menu->addAction(tr("Close"), this, [t] { if (t) t->closeWindow(); });
    menu->popup(globalPos);
}

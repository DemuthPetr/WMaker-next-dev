// The panel bar: docked to a screen edge, shows the taskbar and the clock.
#pragma once

#include "config.h"

#include <QList>
#include <QPointer>
#include <QWidget>

class QTimer;
class Toplevel;
class ToplevelManager;

class Bar : public QWidget
{
    Q_OBJECT
public:
    Bar(const PanelConfig &config, ToplevelManager *toplevels);

protected:
    void paintEvent(QPaintEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;

private:
    QRect clockRect() const;
    QRect showDesktopRect() const;
    QRect appMenuRect() const;
    Toplevel *activeToplevel() const;
    void showAppMenu(Toplevel *toplevel, const QPoint &globalPos);
    QList<QPair<QRect, Toplevel *>> taskButtons() const;
    void toggleShowDesktop();
    void showWindowMenu(Toplevel *toplevel, const QPoint &globalPos);

    const PanelConfig &m_config;
    ToplevelManager *m_toplevels;
    QTimer *m_clockTimer;
    // Windows minimized by the Show Desktop button, restored on the toggle.
    QList<QPointer<Toplevel>> m_shownDesktop;
};

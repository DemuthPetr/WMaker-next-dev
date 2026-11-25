// The panel bar: docked to a screen edge, shows the clock (and taskbar).
#pragma once

#include "config.h"

#include <QWidget>

class QTimer;

class Bar : public QWidget
{
    Q_OBJECT
public:
    explicit Bar(const PanelConfig &config);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QRect clockRect() const;

    const PanelConfig &m_config;
    QTimer *m_clockTimer;
};

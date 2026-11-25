#include "config.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

QString PanelConfig::path()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
           + "/wmaker-next/panel.ini";
}

PanelConfig PanelConfig::load()
{
    PanelConfig c;
    QSettings s(path(), QSettings::IniFormat);
    s.beginGroup("Bar");
    c.position = s.value("Position", c.position).toString();
    c.height = qBound(14, s.value("Height", c.height).toInt(), 96);
    c.clockFormat = s.value("ClockFormat", c.clockFormat).toString();
    c.showTaskbar = s.value("ShowTaskbar", c.showTaskbar).toBool();
    c.taskbarButtonWidth = qBound(60, s.value("TaskbarButtonWidth", c.taskbarButtonWidth).toInt(), 600);
    c.showDesktopButton = s.value("ShowDesktopButton", c.showDesktopButton).toBool();
    c.appMenu = s.value("AppMenu", c.appMenu).toBool();
    s.endGroup();
    s.beginGroup("Notifications");
    c.notifications = s.value("Enabled", c.notifications).toBool();
    c.notificationCorner = s.value("Corner", c.notificationCorner).toString();
    c.notificationWidth = qBound(160, s.value("Width", c.notificationWidth).toInt(), 900);
    c.notificationTimeoutMs = qBound(1000, s.value("TimeoutMs", c.notificationTimeoutMs).toInt(), 120000);
    s.endGroup();
    s.beginGroup("Look");
    c.background = QColor(s.value("Background", c.background.name()).toString());
    c.titleBackground = QColor(s.value("TitleBackground", c.titleBackground.name()).toString());
    c.titleText = QColor(s.value("TitleText", c.titleText.name()).toString());
    c.text = QColor(s.value("Text", c.text.name()).toString());
    c.font = s.value("Font", c.font).toString();
    c.fontSize = qBound(6, s.value("FontSize", c.fontSize).toInt(), 32);
    s.endGroup();
    return c;
}

void PanelConfig::save() const
{
    QDir().mkpath(QFileInfo(path()).absolutePath());
    QSettings s(path(), QSettings::IniFormat);
    s.beginGroup("Bar");
    s.setValue("Position", position);
    s.setValue("Height", height);
    s.setValue("ClockFormat", clockFormat);
    s.setValue("ShowTaskbar", showTaskbar);
    s.setValue("TaskbarButtonWidth", taskbarButtonWidth);
    s.setValue("ShowDesktopButton", showDesktopButton);
    s.setValue("AppMenu", appMenu);
    s.endGroup();
    s.beginGroup("Notifications");
    s.setValue("Enabled", notifications);
    s.setValue("Corner", notificationCorner);
    s.setValue("Width", notificationWidth);
    s.setValue("TimeoutMs", notificationTimeoutMs);
    s.endGroup();
    s.beginGroup("Look");
    s.setValue("Background", background.name());
    s.setValue("TitleBackground", titleBackground.name());
    s.setValue("TitleText", titleText.name());
    s.setValue("Text", text.name());
    s.setValue("Font", font);
    s.setValue("FontSize", fontSize);
    s.endGroup();
}

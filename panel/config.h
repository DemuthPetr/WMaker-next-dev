// WMaker-Next panel configuration: ~/.config/wmaker-next/panel.ini
#pragma once

#include <QColor>
#include <QString>

struct PanelConfig {
    // Bar
    QString position = "top";        // top | bottom | none
    int height = 22;                 // pixels
    QString clockFormat = "ddd d. M.  HH:mm";
    bool showTaskbar = true;         // window buttons (needs foreign-toplevel)
    int taskbarButtonWidth = 180;
    bool showDesktopButton = true;   // left of the taskbar
    bool appMenu = false;            // active app's name + menu, left of the taskbar

    // Notifications
    bool notifications = true;
    QString notificationCorner = "top-right";  // top-left | top-right | bottom-left | bottom-right
    int notificationWidth = 340;
    int notificationTimeoutMs = 6000;          // when the client leaves it to us

    // Window Maker look: bevelled grey, black titles.
    QColor background = QColor(0xaa, 0xaa, 0xaa);
    QColor titleBackground = QColor(0x00, 0x00, 0x00);
    QColor titleText = QColor(0xff, 0xff, 0xff);
    QColor text = QColor(0x00, 0x00, 0x00);
    QString font = "Helvetica";
    int fontSize = 10;

    static QString path();
    static PanelConfig load();
    void save() const;               // writes defaults for missing keys
};

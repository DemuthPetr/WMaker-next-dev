// wmaker-next-panel: clock bar, notification server and system tray for WMaker-Next.
#include "bar.h"
#include "config.h"
#include "identify.h"
#include "region.h"
#include "notifications.h"
#include "toplevels.h"
#include "tray.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QIcon>
#include <QSettings>
#include <QTextStream>
#include <cstdio>

namespace {
// Outside Plasma Qt loads no KDE platform theme: take the icon theme from
// kdeglobals ourselves, so notification icons resolve.
void useDesktopIconTheme()
{
    QSettings kde(QDir::homePath() + "/.config/kdeglobals", QSettings::IniFormat);
    QString theme = kde.value("Icons/Theme", "breeze").toString();
    QStringList paths = QIcon::themeSearchPaths();
    paths << QDir::homePath() + "/.local/share/icons"
          << "/var/lib/flatpak/exports/share/icons"
          << QDir::homePath() + "/.local/share/flatpak/exports/share/icons";
    QIcon::setThemeSearchPaths(paths);
    if (QIcon::themeName().isEmpty() || QIcon::themeName() == "hicolor") {
        QIcon::setThemeName(theme);
    }
    QIcon::setFallbackThemeName("breeze");
}
}  // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setApplicationName("wmaker-next-panel");
    app.setDesktopFileName("wmaker-next-panel");
    app.setQuitOnLastWindowClosed(false);
    useDesktopIconTheme();

    // `--identify [NAME,NAME,...]`: Show the displays' numbers, then exit.
    QStringList args = app.arguments();
    int identify = args.indexOf("--identify");
    if (identify >= 0) {
        QStringList order;
        if (identify + 1 < args.size()) order = args[identify + 1].split(',', Qt::SkipEmptyParts);
        return runIdentify(order);
    }
    // `--select-region`: Drag a rectangle (for screenshots), print it, then exit.
    if (args.contains("--select-region")) return runSelectRegion();

    PanelConfig config = PanelConfig::load();
    if (!QFile::exists(PanelConfig::path())) config.save();

    NotificationServer server(config);
    if (config.notifications && !server.registerService()) {
        std::fprintf(stderr, "wmaker-next-panel: org.freedesktop.Notifications is taken, "
                             "not serving notifications.\n");
    }

    // Window list for the taskbar; inactive if the compositor lacks it.
    ToplevelManager toplevels;

    Bar *bar = nullptr;
    if (config.position == "top" || config.position == "bottom") {
        bar = new Bar(config, &toplevels);
        bar->show();
    }

    // System tray pane (State.plist "Tray"); follows its settings live.
    TrayController tray;
    return app.exec();
}

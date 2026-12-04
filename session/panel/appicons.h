// Application icons by app ID, as desktop menus find them.
#pragma once

#include <QIcon>
#include <QString>

// Looks up the desktop entry for `appId` (by file name, or StartupWMClass,
// incl. Flatpak exports) and returns its icon. Falls back to the app ID as
// icon name, then to a generic window icon. Results are cached.
QIcon appIcon(const QString &appId);

// The desktop entry's display name for `appId`, or empty if unknown.
QString appName(const QString &appId);

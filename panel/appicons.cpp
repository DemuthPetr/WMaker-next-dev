#include "appicons.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QHash>
#include <QStandardPaths>
#include <QTextStream>

namespace {
struct Entry {
    QString icon;
    QString name;
};

QStringList applicationDirs()
{
    QStringList dirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    for (const QString &d : {QDir::homePath() + "/.local/share/flatpak/exports/share/applications",
                             QStringLiteral("/var/lib/flatpak/exports/share/applications")}) {
        if (!dirs.contains(d)) dirs << d;
    }
    return dirs;
}

// Reads Icon, Name and StartupWMClass of the [Desktop Entry] group.
QHash<QString, QString> readEntry(const QString &path)
{
    QHash<QString, QString> values;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return values;
    QTextStream in(&file);
    bool inEntry = false;
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.startsWith('[')) {
            inEntry = line == "[Desktop Entry]";
            continue;
        }
        if (!inEntry) continue;
        const int eq = line.indexOf('=');
        if (eq <= 0) continue;
        const QString key = line.left(eq).trimmed();
        if (key == "Icon" || key == "Name" || key == "StartupWMClass") {
            if (!values.contains(key)) values.insert(key, line.mid(eq + 1).trimmed());
        }
    }
    return values;
}

Entry lookup(const QString &appId)
{
    const QStringList dirs = applicationDirs();
    for (const QString &d : dirs) {
        const QString path = d + "/" + appId + ".desktop";
        if (QFile::exists(path)) {
            auto v = readEntry(path);
            return {v.value("Icon"), v.value("Name")};
        }
    }
    // Name (or its last dotted part) or StartupWMClass, ignoring case.
    for (const QString &d : dirs) {
        QDirIterator it(d, {"*.desktop"}, QDir::Files);
        while (it.hasNext()) {
            const QString path = it.next();
            QString base = it.fileInfo().completeBaseName();
            const QString last = base.section('.', -1);
            auto v = readEntry(path);
            if (base.compare(appId, Qt::CaseInsensitive) == 0 ||
                last.compare(appId, Qt::CaseInsensitive) == 0 ||
                v.value("StartupWMClass").compare(appId, Qt::CaseInsensitive) == 0) {
                return {v.value("Icon"), v.value("Name")};
            }
        }
    }
    return {};
}

QHash<QString, Entry> &cache()
{
    static QHash<QString, Entry> c;
    return c;
}

const Entry &entry(const QString &appId)
{
    auto &c = cache();
    auto it = c.find(appId);
    if (it == c.end()) it = c.insert(appId, appId.isEmpty() ? Entry{} : lookup(appId));
    return *it;
}
}  // namespace

QIcon appIcon(const QString &appId)
{
    const Entry &e = entry(appId);
    QIcon icon;
    if (!e.icon.isEmpty()) icon = e.icon.startsWith('/') ? QIcon(e.icon) : QIcon::fromTheme(e.icon);
    if (icon.isNull() && !appId.isEmpty()) icon = QIcon::fromTheme(appId.toLower());
    if (icon.isNull()) icon = QIcon::fromTheme("application-x-executable");
    return icon;
}

QString appName(const QString &appId)
{
    return entry(appId).name;
}

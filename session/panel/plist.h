// Reads GNUstep-style text plists, as WMaker-Next writes them (State.plist,
// Config.plist, themes): dicts become QVariantMap, arrays QVariantList,
// everything else QString.
#pragma once

#include <QColor>
#include <QString>
#include <QVariant>

namespace plist {

// Parses `text`; an invalid QVariant on errors.
QVariant parse(const QString &text);

// Reads and parses the file at `path`; an invalid QVariant if that fails.
QVariant load(const QString &path);

// Value at a "Key/Sub/Key" path of nested dicts; invalid if missing.
QVariant value(const QVariant &root, const QString &path);

// Color from WMaker-Next's "argb32:aarrggbb"; `fallback` if not one.
QColor color(const QVariant &v, const QColor &fallback);

}  // namespace plist

// "Identify displays": Shows each display's number and name on that display,
// for a few seconds. Run as `wmaker-next-panel --identify [NAME,NAME,...]`:
// the names' order gives the numbers (as the settings tool shows them).
#pragma once

#include <QStringList>

int runIdentify(const QStringList &order);

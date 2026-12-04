// org.freedesktop.Notifications server, with Window Maker styled popups.
#pragma once

#include "config.h"

#include <QDBusContext>
#include <QHash>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QVariantMap>
#include <QWidget>

class QTimer;

class NotificationPopup : public QWidget
{
    Q_OBJECT
public:
    NotificationPopup(const PanelConfig &config, uint id, const QString &appName,
                      const QString &icon, const QString &summary, const QString &body,
                      const QStringList &actions, const QVariantMap &hints);
    uint id() const { return m_id; }
    void update(const QString &appName, const QString &icon, const QString &summary,
                const QString &body, const QStringList &actions, const QVariantMap &hints);
    void placeAt(int offset);       // distance from the anchored corner

signals:
    void actionInvoked(uint id, const QString &key);
    void dismissed(uint id);

protected:
    void paintEvent(QPaintEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;

private:
    void relayout();

    const PanelConfig &m_config;
    uint m_id;
    QString m_appName, m_summary, m_body;
    QStringList m_actions;
    QPixmap m_icon;
};

class NotificationServer : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")

public:
    explicit NotificationServer(const PanelConfig &config, QObject *parent = nullptr);
    bool registerService();          // false if another server owns the name

public slots:
    Q_SCRIPTABLE QStringList GetCapabilities();
    Q_SCRIPTABLE uint Notify(const QString &app_name, uint replaces_id, const QString &app_icon,
                             const QString &summary, const QString &body,
                             const QStringList &actions, const QVariantMap &hints,
                             int expire_timeout);
    Q_SCRIPTABLE void CloseNotification(uint id);
    Q_SCRIPTABLE QString GetServerInformation(QString &vendor, QString &version,
                                              QString &spec_version);

signals:
    Q_SCRIPTABLE void NotificationClosed(uint id, uint reason);
    Q_SCRIPTABLE void ActionInvoked(uint id, const QString &action_key);

private:
    void close(uint id, uint reason);
    void restack();

    const PanelConfig &m_config;
    uint m_nextId = 1;
    QList<QPointer<NotificationPopup>> m_popups;   // newest first
    QHash<uint, QTimer *> m_timers;
};

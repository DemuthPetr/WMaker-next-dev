// System tray: StatusNotifierItem (KDE/freedesktop SNI) host, with a minimal
// watcher for when no desktop service (kded) provides one. Apps such as
// nm-applet, KDE Connect, Discord or Steam publish their tray icons here.
#pragma once

#include <QDBusMessage>
#include <QIcon>
#include <QImage>
#include <QList>
#include <QObject>
#include <QPoint>
#include <QRect>
#include <QSet>
#include <QStringList>

// Where a menu opens: Beside `rect` (the clicked tile, in the parent window),
// on its `anchor` side, growing towards `gravity`; the compositor may still
// slide or flip it to stay on screen. Without it, the menu opens at the pointer.
struct MenuAnchor {
    QRect rect;
    Qt::Edges anchor;
    Qt::Edges gravity;
    bool isValid() const { return rect.isValid(); }
};

class QDBusServiceWatcher;
class QMenu;
class QWidget;

// org.kde.StatusNotifierWatcher, registered only if no one else serves it.
class SniWatcher : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierWatcher")
    Q_PROPERTY(QStringList RegisteredStatusNotifierItems READ registeredItems)
    Q_PROPERTY(bool IsStatusNotifierHostRegistered READ isHostRegistered)
    Q_PROPERTY(int ProtocolVersion READ protocolVersion)

public:
    explicit SniWatcher(QObject *parent = nullptr);
    bool registerService();  // false if another watcher runs

    QStringList registeredItems() const { return m_items; }
    bool isHostRegistered() const { return !m_hosts.isEmpty(); }
    int protocolVersion() const { return 0; }

public Q_SLOTS:
    void RegisterStatusNotifierItem(const QString &serviceOrPath, const QDBusMessage &message);
    void RegisterStatusNotifierHost(const QString &service);

Q_SIGNALS:
    void StatusNotifierItemRegistered(const QString &item);
    void StatusNotifierItemUnregistered(const QString &item);
    void StatusNotifierHostRegistered();

private:
    void serviceGone(const QString &service);

    QStringList m_items;
    QSet<QString> m_hosts;
    QDBusServiceWatcher *m_serviceWatcher;
};

// One app's tray icon.
class SniItem : public QObject {
    Q_OBJECT

public:
    SniItem(const QString &service, const QString &path, QObject *parent = nullptr);

    QString key() const { return m_service + m_path; }
    QString title() const { return m_title; }
    QString toolTip() const;
    QString status() const { return m_status; }   // Passive | Active | NeedsAttention
    QIcon icon() const;
    bool loaded() const { return m_loaded; }

    void activate(const QPoint &pos, QWidget *menuParent, const MenuAnchor &anchor = {});
    void secondaryActivate(const QPoint &pos);                        // middle click
    void contextMenu(const QPoint &pos, QWidget *menuParent, const MenuAnchor &anchor = {});
    void scroll(int delta, Qt::Orientation orientation);

Q_SIGNALS:
    void changed();

private Q_SLOTS:
    void scheduleRefresh();

private:
    void refresh();
    void call(const QString &method, const QVariantList &args,
              std::function<void(const QDBusMessage &)> onReply = {});
    void showMenu(const QPoint &pos, QWidget *menuParent, const MenuAnchor &anchor);

    QString m_service, m_path;
    bool m_loaded = false, m_refreshPending = false;
    QString m_id, m_title, m_status = "Active", m_iconName, m_attentionIconName;
    QString m_iconThemePath, m_menuPath, m_toolTipTitle, m_toolTipText;
    QList<QImage> m_pixmaps, m_attentionPixmaps;
    bool m_itemIsMenu = false;
};

// Hosts the tray: tracks the items a watcher knows of.
class SniHost : public QObject {
    Q_OBJECT

public:
    explicit SniHost(QObject *parent = nullptr);
    QList<SniItem *> items() const { return m_items; }

Q_SIGNALS:
    void itemsChanged();

private Q_SLOTS:
    void itemRegistered(const QString &item);
    void itemUnregistered(const QString &item);

private:
    void connectWatcher();
    void removeItem(int index);

    QString m_hostService;
    SniWatcher *m_ownWatcher = nullptr;
    QDBusServiceWatcher *m_watcherWatcher;
    QDBusServiceWatcher *m_itemWatcher;
    QList<SniItem *> m_items;
};

// com.canonical.dbusmenu: an app's tray menu, shown as a QMenu.
namespace dbusmenu {
void popup(const QString &service, const QString &path, const QPoint &pos, QWidget *parent,
           const MenuAnchor &anchor = {});
}

#include "sni.h"

#include <QAction>
#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusPendingCallWatcher>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QDateTime>
#include <QFileInfo>
#include <QMenu>
#include <QPointer>
#include <QTimer>
#include <QWidget>
#include <QWindow>

#include <cstdio>

namespace {
const QString kWatcherService = QStringLiteral("org.kde.StatusNotifierWatcher");
const QString kWatcherPath = QStringLiteral("/StatusNotifierWatcher");
const QString kWatcherIface = QStringLiteral("org.kde.StatusNotifierWatcher");
const QString kItemIface = QStringLiteral("org.kde.StatusNotifierItem");
const QString kPropsIface = QStringLiteral("org.freedesktop.DBus.Properties");

// "service/path", or a bare service with the default path.
void splitItem(const QString &item, QString *service, QString *path)
{
    const int slash = item.indexOf('/');
    *service = slash < 0 ? item : item.left(slash);
    *path = slash < 0 ? QStringLiteral("/StatusNotifierItem") : item.mid(slash);
}

// a(iiay): ARGB32 images in network byte order.
QList<QImage> readPixmaps(const QDBusArgument &arg)
{
    QList<QImage> out;
    arg.beginArray();
    while (!arg.atEnd()) {
        int w = 0, h = 0;
        QByteArray data;
        arg.beginStructure();
        arg >> w >> h >> data;
        arg.endStructure();
        if (w <= 0 || h <= 0 || w > 1024 || h > 1024 || data.size() < w * h * 4) continue;
        QImage img(w, h, QImage::Format_ARGB32);
        const auto *src = reinterpret_cast<const uchar *>(data.constData());
        for (int y = 0; y < h; ++y) {
            auto *line = reinterpret_cast<QRgb *>(img.scanLine(y));
            for (int x = 0; x < w; ++x) {
                const uchar *p = src + 4 * (y * w + x);
                line[x] = qRgba(p[1], p[2], p[3], p[0]);
            }
        }
        out.append(img);
    }
    arg.endArray();
    return out;
}

QList<QImage> pixmapsOf(const QVariant &v)
{
    if (!v.canConvert<QDBusArgument>()) return {};
    return readPixmaps(v.value<QDBusArgument>());
}

QIcon iconFrom(const QString &name, const QString &themePath, const QList<QImage> &pixmaps)
{
    if (!name.isEmpty()) {
        if (name.startsWith('/') && QFileInfo::exists(name)) return QIcon(name);
        if (!themePath.isEmpty()) {
            for (const char *ext : {".png", ".svg", ".xpm"}) {
                const QString f = themePath + "/" + name + ext;
                if (QFileInfo::exists(f)) return QIcon(f);
            }
            if (!QIcon::themeSearchPaths().contains(themePath)) {
                QIcon::setThemeSearchPaths(QIcon::themeSearchPaths() << themePath);
            }
        }
        const QIcon themed = QIcon::fromTheme(name);
        if (!themed.isNull()) return themed;
    }
    if (!pixmaps.isEmpty()) {
        QIcon icon;
        for (const QImage &img : pixmaps) icon.addPixmap(QPixmap::fromImage(img));
        return icon;
    }
    return {};
}
}  // namespace

// == Watcher ==================================================================

SniWatcher::SniWatcher(QObject *parent)
    : QObject(parent),
      m_serviceWatcher(new QDBusServiceWatcher(this))
{
    m_serviceWatcher->setConnection(QDBusConnection::sessionBus());
    m_serviceWatcher->setWatchMode(QDBusServiceWatcher::WatchForUnregistration);
    connect(m_serviceWatcher, &QDBusServiceWatcher::serviceUnregistered,
            this, &SniWatcher::serviceGone);
}

bool SniWatcher::registerService()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerObject(kWatcherPath, this, QDBusConnection::ExportAllContents)) return false;
    if (!bus.registerService(kWatcherService)) {
        bus.unregisterObject(kWatcherPath);
        return false;
    }
    return true;
}

void SniWatcher::RegisterStatusNotifierItem(const QString &serviceOrPath,
                                            const QDBusMessage &message)
{
    // Ayatana/libappindicator pass their object path; others a bus name.
    const QString service = serviceOrPath.startsWith('/') ? message.service() : serviceOrPath;
    const QString path = serviceOrPath.startsWith('/') ? serviceOrPath
                                                       : QStringLiteral("/StatusNotifierItem");
    const QString item = service + path;
    if (m_items.contains(item)) return;
    m_items.append(item);
    m_serviceWatcher->addWatchedService(service);
    emit StatusNotifierItemRegistered(item);
}

void SniWatcher::RegisterStatusNotifierHost(const QString &service)
{
    if (m_hosts.contains(service)) return;
    m_hosts.insert(service);
    m_serviceWatcher->addWatchedService(service);
    emit StatusNotifierHostRegistered();
}

void SniWatcher::serviceGone(const QString &service)
{
    m_hosts.remove(service);
    for (int i = m_items.size() - 1; i >= 0; --i) {
        QString s, p;
        splitItem(m_items.at(i), &s, &p);
        if (s != service) continue;
        const QString item = m_items.takeAt(i);
        emit StatusNotifierItemUnregistered(item);
    }
    m_serviceWatcher->removeWatchedService(service);
}

// == Item =====================================================================

SniItem::SniItem(const QString &service, const QString &path, QObject *parent)
    : QObject(parent), m_service(service), m_path(path)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    for (const char *signal : {"NewIcon", "NewAttentionIcon", "NewOverlayIcon", "NewTitle",
                               "NewToolTip", "NewStatus", "NewMenu"}) {
        bus.connect(m_service, m_path, kItemIface, QString::fromLatin1(signal), this,
                    SLOT(scheduleRefresh()));
    }
    refresh();
}

QString SniItem::toolTip() const
{
    QString t = m_toolTipTitle.isEmpty() ? m_title : m_toolTipTitle;
    if (!m_toolTipText.isEmpty()) t += (t.isEmpty() ? "" : "<br>") + m_toolTipText;
    return t.isEmpty() ? m_id : t;
}

QIcon SniItem::icon() const
{
    QIcon icon;
    if (m_status == "NeedsAttention") {
        icon = iconFrom(m_attentionIconName, m_iconThemePath, m_attentionPixmaps);
    }
    if (icon.isNull()) icon = iconFrom(m_iconName, m_iconThemePath, m_pixmaps);
    if (icon.isNull()) icon = QIcon::fromTheme(m_id.toLower());
    if (icon.isNull()) icon = QIcon::fromTheme("application-x-executable");
    return icon;
}

void SniItem::scheduleRefresh()
{
    // Coalesce bursts (some apps re-send their icon many times a second).
    if (m_refreshPending) return;
    m_refreshPending = true;
    QTimer::singleShot(50, this, [this] {
        m_refreshPending = false;
        refresh();
    });
}

void SniItem::refresh()
{
    QDBusMessage msg = QDBusMessage::createMethodCall(m_service, m_path, kPropsIface, "GetAll");
    msg << kItemIface;
    auto *w = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusMessage reply = w->reply();
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) return;
        const QVariantMap props = qdbus_cast<QVariantMap>(reply.arguments().first());
        m_id = props.value("Id").toString();
        m_title = props.value("Title").toString();
        m_status = props.value("Status", "Active").toString();
        m_iconName = props.value("IconName").toString();
        m_attentionIconName = props.value("AttentionIconName").toString();
        m_iconThemePath = props.value("IconThemePath").toString();
        m_pixmaps = pixmapsOf(props.value("IconPixmap"));
        m_attentionPixmaps = pixmapsOf(props.value("AttentionIconPixmap"));
        m_itemIsMenu = props.value("ItemIsMenu").toBool();
        m_menuPath = props.value("Menu").value<QDBusObjectPath>().path();
        m_toolTipTitle.clear();
        m_toolTipText.clear();
        const QVariant tip = props.value("ToolTip");
        if (tip.canConvert<QDBusArgument>()) {
            // (sa(iiay)ss): icon name, icon pixmaps, title, text.
            const QDBusArgument arg = tip.value<QDBusArgument>();
            QString iconName;
            arg.beginStructure();
            arg >> iconName;
            readPixmaps(arg);
            arg >> m_toolTipTitle >> m_toolTipText;
            arg.endStructure();
        }
        m_loaded = true;
        emit changed();
    });
}

void SniItem::call(const QString &method, const QVariantList &args,
                   std::function<void(const QDBusMessage &)> onReply)
{
    QDBusMessage msg = QDBusMessage::createMethodCall(m_service, m_path, kItemIface, method);
    msg.setArguments(args);
    auto *w = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg), this);
    connect(w, &QDBusPendingCallWatcher::finished, this,
            [onReply](QDBusPendingCallWatcher *w) {
                w->deleteLater();
                if (onReply) onReply(w->reply());
            });
}

void SniItem::showMenu(const QPoint &pos, QWidget *menuParent, const MenuAnchor &anchor)
{
    if (!m_menuPath.isEmpty() && m_menuPath != "/" && m_menuPath != "/NO_DBUSMENU") {
        dbusmenu::popup(m_service, m_menuPath, pos, menuParent, anchor);
    } else {
        call("ContextMenu", {pos.x(), pos.y()});
    }
}

void SniItem::activate(const QPoint &pos, QWidget *menuParent, const MenuAnchor &anchor)
{
    if (m_itemIsMenu) {
        showMenu(pos, menuParent, anchor);
        return;
    }
    QPointer<QWidget> parent(menuParent);
    call("Activate", {pos.x(), pos.y()}, [this, pos, parent, anchor](const QDBusMessage &reply) {
        // No Activate (eg. libappindicator): its menu is what a click shows.
        if (reply.type() == QDBusMessage::ErrorMessage && parent) showMenu(pos, parent, anchor);
    });
}

void SniItem::secondaryActivate(const QPoint &pos)
{
    call("SecondaryActivate", {pos.x(), pos.y()});
}

void SniItem::contextMenu(const QPoint &pos, QWidget *menuParent, const MenuAnchor &anchor)
{
    showMenu(pos, menuParent, anchor);
}

void SniItem::scroll(int delta, Qt::Orientation orientation)
{
    call("Scroll", {delta, orientation == Qt::Horizontal ? QStringLiteral("horizontal")
                                                         : QStringLiteral("vertical")});
}

// == Host =====================================================================

SniHost::SniHost(QObject *parent)
    : QObject(parent),
      m_hostService(QStringLiteral("org.kde.StatusNotifierHost-%1")
                        .arg(QCoreApplication::applicationPid())),
      m_watcherWatcher(new QDBusServiceWatcher(kWatcherService, QDBusConnection::sessionBus(),
                                               QDBusServiceWatcher::WatchForOwnerChange, this)),
      m_itemWatcher(new QDBusServiceWatcher(this))
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.registerService(m_hostService);
    bus.connect(kWatcherService, kWatcherPath, kWatcherIface, "StatusNotifierItemRegistered",
                this, SLOT(itemRegistered(QString)));
    bus.connect(kWatcherService, kWatcherPath, kWatcherIface, "StatusNotifierItemUnregistered",
                this, SLOT(itemUnregistered(QString)));

    m_itemWatcher->setConnection(bus);
    m_itemWatcher->setWatchMode(QDBusServiceWatcher::WatchForUnregistration);
    connect(m_itemWatcher, &QDBusServiceWatcher::serviceUnregistered, this,
            [this](const QString &service) {
                for (int i = m_items.size() - 1; i >= 0; --i) {
                    if (m_items.at(i)->key().startsWith(service + "/")) removeItem(i);
                }
                m_itemWatcher->removeWatchedService(service);
            });
    // The watcher (kded) restarted, or went: Register again, or take over.
    connect(m_watcherWatcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &) {
                QTimer::singleShot(200, this, &SniHost::connectWatcher);
            });
    connectWatcher();
}

void SniHost::connectWatcher()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.interface()->isServiceRegistered(kWatcherService)) {
        if (!m_ownWatcher) m_ownWatcher = new SniWatcher(this);
        if (!m_ownWatcher->registerService()) return;
    }
    QDBusMessage reg = QDBusMessage::createMethodCall(kWatcherService, kWatcherPath, kWatcherIface,
                                                      "RegisterStatusNotifierHost");
    reg << m_hostService;
    bus.asyncCall(reg);

    QDBusMessage get = QDBusMessage::createMethodCall(kWatcherService, kWatcherPath, kPropsIface,
                                                      "Get");
    get << kWatcherIface << QStringLiteral("RegisteredStatusNotifierItems");
    auto *w = new QDBusPendingCallWatcher(bus.asyncCall(get), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusMessage reply = w->reply();
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) return;
        const QStringList items =
            reply.arguments().first().value<QDBusVariant>().variant().toStringList();
        for (const QString &item : items) itemRegistered(item);
    });
}

void SniHost::itemRegistered(const QString &item)
{
    QString service, path;
    splitItem(item, &service, &path);
    for (SniItem *i : m_items) {
        if (i->key() == service + path) return;
    }
    auto *i = new SniItem(service, path, this);
    connect(i, &SniItem::changed, this, &SniHost::itemsChanged);
    m_items.append(i);
    m_itemWatcher->addWatchedService(service);
    emit itemsChanged();
}

void SniHost::itemUnregistered(const QString &item)
{
    QString service, path;
    splitItem(item, &service, &path);
    for (int i = m_items.size() - 1; i >= 0; --i) {
        if (m_items.at(i)->key() == service + path) removeItem(i);
    }
}

void SniHost::removeItem(int index)
{
    m_items.takeAt(index)->deleteLater();
    emit itemsChanged();
}

// == dbusmenu =================================================================

namespace dbusmenu {
namespace {
const QString kMenuIface = QStringLiteral("com.canonical.dbusmenu");

struct Node {
    int id = 0;
    QVariantMap props;
    QList<Node> children;
};

// (ia{sv}av): id, properties, children (each a variant holding a node).
Node parseNode(const QDBusArgument &arg, int depth = 0)
{
    Node n;
    arg.beginStructure();
    arg >> n.id >> n.props;
    arg.beginArray();
    while (!arg.atEnd()) {
        QDBusVariant v;
        arg >> v;
        const QVariant inner = v.variant();
        if (depth < 16 && inner.canConvert<QDBusArgument>()) {
            n.children.append(parseNode(inner.value<QDBusArgument>(), depth + 1));
        }
    }
    arg.endArray();
    arg.endStructure();
    return n;
}

// dbusmenu marks mnemonics with '_' ("__" for a literal one); Qt uses '&'.
QString mnemonic(QString label)
{
    label.replace("&", "&&");
    label.replace("__", QChar(0x1));
    label.replace("_", "&");
    label.replace(QChar(0x1), "_");
    return label;
}

void sendEvent(const QString &service, const QString &path, int id, const QString &event)
{
    QDBusMessage msg = QDBusMessage::createMethodCall(service, path, kMenuIface, "Event");
    msg << id << event << QVariant::fromValue(QDBusVariant(QVariant(0)))
        << static_cast<uint>(QDateTime::currentSecsSinceEpoch());
    QDBusConnection::sessionBus().asyncCall(msg);
}

void build(QMenu *menu, const Node &node, const QString &service, const QString &path)
{
    for (const Node &c : node.children) {
        const QVariantMap &p = c.props;
        if (!p.value("visible", true).toBool()) continue;
        if (p.value("type").toString() == "separator") {
            menu->addSeparator();
            continue;
        }
        QIcon icon;
        const QString iconName = p.value("icon-name").toString();
        if (!iconName.isEmpty()) icon = QIcon::fromTheme(iconName);
        const QByteArray iconData = p.value("icon-data").toByteArray();
        if (icon.isNull() && !iconData.isEmpty()) {
            QPixmap pm;
            if (pm.loadFromData(iconData)) icon = QIcon(pm);
        }
        const QString label = mnemonic(p.value("label").toString());
        const bool enabled = p.value("enabled", true).toBool();
        if (!c.children.isEmpty() || p.value("children-display").toString() == "submenu") {
            QMenu *sub = menu->addMenu(icon, label);
            sub->setEnabled(enabled);
            const int id = c.id;
            QObject::connect(sub, &QMenu::aboutToShow, sub, [service, path, id] {
                QDBusMessage msg =
                    QDBusMessage::createMethodCall(service, path, kMenuIface, "AboutToShow");
                msg << id;
                QDBusConnection::sessionBus().asyncCall(msg);
            });
            build(sub, c, service, path);
            continue;
        }
        QAction *a = menu->addAction(icon, label);
        a->setEnabled(enabled);
        const QString toggle = p.value("toggle-type").toString();
        if (toggle == "checkmark" || toggle == "radio") {
            a->setCheckable(true);
            a->setChecked(p.value("toggle-state").toInt() == 1);
        }
        const int id = c.id;
        QObject::connect(a, &QAction::triggered, a,
                         [service, path, id] { sendEvent(service, path, id, "clicked"); });
    }
}
}  // namespace

void popup(const QString &service, const QString &path, const QPoint &pos, QWidget *parent,
           const MenuAnchor &anchor)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    QDBusMessage about = QDBusMessage::createMethodCall(service, path, kMenuIface, "AboutToShow");
    about << 0;
    bus.asyncCall(about);

    QDBusMessage get = QDBusMessage::createMethodCall(service, path, kMenuIface, "GetLayout");
    get << 0 << -1 << QStringList();
    auto *w = new QDBusPendingCallWatcher(bus.asyncCall(get), parent);
    QPointer<QWidget> p(parent);
    QObject::connect(w, &QDBusPendingCallWatcher::finished, w,
                     [service, path, pos, p, anchor](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusMessage reply = w->reply();
        if (!p || reply.type() != QDBusMessage::ReplyMessage || reply.arguments().size() < 2) {
            return;
        }
        const Node root = parseNode(reply.arguments().at(1).value<QDBusArgument>());
        if (root.children.isEmpty()) return;
        auto *menu = new QMenu(p);
        menu->setAttribute(Qt::WA_DeleteOnClose);
        build(menu, root, service, path);
        if (qEnvironmentVariableIsSet("WMAKER_NEXT_TRAY_TEST")) {
            QStringList labels;
            for (QAction *a : menu->actions()) {
                labels << (a->isSeparator() ? QStringLiteral("---")
                           : a->text() + (a->menu() ? "[" + QString::number(a->menu()->actions().size()) + "]" : "")
                                 + (a->isCheckable() ? (a->isChecked() ? "(x)" : "( )") : ""));
            }
            fprintf(stderr, "tray test: menu %s\n", qPrintable(labels.join(" | ")));
            if (!menu->actions().isEmpty()) menu->actions().first()->trigger();
        }
        if (anchor.isValid()) {
            // xdg-positioner hints (Qt Wayland): Beside the tile, away from
            // the screen edge; slide or flip if it still doesn't fit.
            menu->winId();
            QWindow *w = menu->windowHandle();
            w->setProperty("_q_waylandPopupAnchorRect", anchor.rect);
            w->setProperty("_q_waylandPopupAnchor", QVariant::fromValue(anchor.anchor));
            w->setProperty("_q_waylandPopupGravity", QVariant::fromValue(anchor.gravity));
            w->setProperty("_q_waylandPopupConstraintAdjustment", 1u | 2u | 4u | 8u);
        }
        menu->popup(pos);
    });
}
}  // namespace dbusmenu

#include "notifications.h"

#include <LayerShellQt/Window>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QFontMetrics>
#include <QIcon>
#include <QImage>
#include <QMouseEvent>
#include <QPainter>
#include <QTextDocument>
#include <QTimer>
#include <QWindow>

namespace {
constexpr int kTitleHeight = 18;
constexpr int kPadding = 8;
constexpr int kIconSize = 48;
constexpr int kGap = 6;
constexpr int kMaxBodyLines = 6;

// Notification spec reasons for NotificationClosed.
constexpr uint kReasonExpired = 1;
constexpr uint kReasonDismissed = 2;
constexpr uint kReasonClosedByCall = 3;

QPixmap iconFrom(const QString &icon, const QVariantMap &hints)
{
    // image-data (iiibiiay) as sent by eg. Chromium.
    for (const char *key : {"image-data", "image_data", "icon_data"}) {
        if (!hints.contains(key)) continue;
        const QDBusArgument arg = hints.value(key).value<QDBusArgument>();
        int w, h, stride, bps, channels;
        bool alpha;
        QByteArray data;
        arg.beginStructure();
        arg >> w >> h >> stride >> alpha >> bps >> channels >> data;
        arg.endStructure();
        if (w > 0 && h > 0 && data.size() >= stride * h) {
            QImage img(reinterpret_cast<const uchar *>(data.constData()), w, h, stride,
                       alpha ? QImage::Format_RGBA8888 : QImage::Format_RGB888);
            return QPixmap::fromImage(img.copy()).scaled(
                kIconSize, kIconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
    }
    QString path = hints.value("image-path", hints.value("image_path")).toString();
    if (path.isEmpty()) path = icon;
    if (path.startsWith("file://")) path = path.mid(7);
    if (path.isEmpty()) return {};
    QIcon qicon = path.startsWith('/') ? QIcon(path) : QIcon::fromTheme(path);
    return qicon.isNull() ? QPixmap() : qicon.pixmap(kIconSize, kIconSize);
}

QString plain(const QString &body)
{
    // Bodies may carry simple markup; show them as plain text.
    QTextDocument doc;
    doc.setHtml(body);
    return doc.toPlainText();
}
}  // namespace

/* == NotificationPopup ==================================================== */

NotificationPopup::NotificationPopup(const PanelConfig &config, uint id, const QString &appName,
                                     const QString &icon, const QString &summary,
                                     const QString &body, const QStringList &actions,
                                     const QVariantMap &hints)
    : QWidget(nullptr, Qt::FramelessWindowHint), m_config(config), m_id(id)
{
    setAttribute(Qt::WA_TranslucentBackground, false);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_DeleteOnClose);
    setFont(QFont(config.font, config.fontSize));
    winId();  // native window: the layer-shell role must be set before show()
    auto *ls = LayerShellQt::Window::get(windowHandle());
    ls->setLayer(LayerShellQt::Window::LayerOverlay);
    ls->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    ls->setScope("wmaker-next-notification");
    ls->setExclusiveZone(0);
    LayerShellQt::Window::Anchors anchors;
    const QString &c = config.notificationCorner;
    anchors |= c.startsWith("bottom") ? LayerShellQt::Window::AnchorBottom
                                      : LayerShellQt::Window::AnchorTop;
    anchors |= c.endsWith("left") ? LayerShellQt::Window::AnchorLeft
                                  : LayerShellQt::Window::AnchorRight;
    ls->setAnchors(anchors);
    update(appName, icon, summary, body, actions, hints);
}

void NotificationPopup::update(const QString &appName, const QString &icon,
                               const QString &summary, const QString &body,
                               const QStringList &actions, const QVariantMap &hints)
{
    m_appName = appName;
    m_summary = summary;
    m_body = plain(body);
    m_actions = actions;
    m_icon = iconFrom(icon, hints);
    relayout();
    QWidget::update();
}

void NotificationPopup::relayout()
{
    const int w = m_config.notificationWidth;
    const int textLeft = kPadding + (m_icon.isNull() ? 0 : kIconSize + kPadding);
    QFont bold = font();
    bold.setBold(true);
    QFontMetrics fm(font()), fmb(bold);
    const int textWidth = w - textLeft - kPadding;
    QRect summaryRect = fmb.boundingRect(QRect(0, 0, textWidth, 1000),
                                         Qt::TextWordWrap, m_summary);
    QRect bodyRect = fm.boundingRect(QRect(0, 0, textWidth, fm.lineSpacing() * kMaxBodyLines),
                                     Qt::TextWordWrap, m_body);
    int contentHeight = summaryRect.height() + (m_body.isEmpty() ? 0 : 4 + bodyRect.height());
    contentHeight = qMax(contentHeight, m_icon.isNull() ? 0 : kIconSize);
    setFixedSize(w, kTitleHeight + 2 * kPadding + contentHeight);
}

void NotificationPopup::placeAt(int offset)
{
    auto *ls = LayerShellQt::Window::get(windowHandle());
    const bool bottom = m_config.notificationCorner.startsWith("bottom");
    // The bar's exclusive zone already moves us off the bar; keep a gap.
    ls->setMargins(QMargins(kGap, bottom ? 0 : kGap + offset, kGap,
                            bottom ? kGap + offset : 0));
}

void NotificationPopup::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const QRect r = rect();
    // Window Maker style: black title, grey body with a bevel.
    p.fillRect(r, m_config.background);
    p.setPen(m_config.background.lighter(140));
    p.drawLine(r.left(), r.top(), r.right(), r.top());
    p.drawLine(r.left(), r.top(), r.left(), r.bottom());
    p.setPen(m_config.background.darker(180));
    p.drawLine(r.left(), r.bottom(), r.right(), r.bottom());
    p.drawLine(r.right(), r.top(), r.right(), r.bottom());

    QRect title(1, 1, r.width() - 2, kTitleHeight);
    p.fillRect(title, m_config.titleBackground);
    QFont bold = font();
    bold.setBold(true);
    p.setFont(bold);
    p.setPen(m_config.titleText);
    p.drawText(title.adjusted(6, 0, -18, 0), Qt::AlignVCenter | Qt::AlignLeft,
               QFontMetrics(bold).elidedText(m_appName.isEmpty() ? tr("Notification") : m_appName,
                                             Qt::ElideRight, title.width() - 24));
    // Close mark, as on Window Maker titlebars.
    QRect x(title.right() - 14, title.top() + 4, 9, 9);
    p.drawLine(x.topLeft(), x.bottomRight());
    p.drawLine(x.topRight(), x.bottomLeft());

    int top = kTitleHeight + kPadding;
    int left = kPadding;
    if (!m_icon.isNull()) {
        p.drawPixmap(left, top, m_icon);
        left += kIconSize + kPadding;
    }
    const int textWidth = r.width() - left - kPadding;
    p.setPen(m_config.text);
    QRect summaryRect = QFontMetrics(bold).boundingRect(QRect(0, 0, textWidth, 1000),
                                                        Qt::TextWordWrap, m_summary);
    p.drawText(QRect(left, top, textWidth, summaryRect.height()), Qt::TextWordWrap, m_summary);
    if (!m_body.isEmpty()) {
        p.setFont(font());
        QFontMetrics fm(font());
        p.drawText(QRect(left, top + summaryRect.height() + 4, textWidth,
                         fm.lineSpacing() * kMaxBodyLines),
                   Qt::TextWordWrap, m_body);
    }
}

void NotificationPopup::mouseReleaseEvent(QMouseEvent *event)
{
    // Left click: the default action, if any. Any click dismisses.
    if (event->button() == Qt::LeftButton && event->position().y() > kTitleHeight) {
        for (int i = 0; i + 1 < m_actions.size(); i += 2) {
            if (m_actions[i] == "default") {
                emit actionInvoked(m_id, m_actions[i]);
                break;
            }
        }
    }
    emit dismissed(m_id);
}

/* == NotificationServer =================================================== */

NotificationServer::NotificationServer(const PanelConfig &config, QObject *parent)
    : QObject(parent), m_config(config)
{
}

bool NotificationServer::registerService()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerObject("/org/freedesktop/Notifications", this,
                            QDBusConnection::ExportScriptableSlots |
                                QDBusConnection::ExportScriptableSignals)) {
        return false;
    }
    // Replace an activation helper waiting for Plasma, but don't fight a
    // real notification server.
    auto reply = bus.interface()->registerService(
        "org.freedesktop.Notifications", QDBusConnectionInterface::ReplaceExistingService,
        QDBusConnectionInterface::AllowReplacement);
    return reply.isValid() &&
           reply.value() == QDBusConnectionInterface::ServiceRegistered;
}

QStringList NotificationServer::GetCapabilities()
{
    return {"body", "actions", "icon-static", "persistence"};
}

QString NotificationServer::GetServerInformation(QString &vendor, QString &version,
                                                 QString &spec_version)
{
    vendor = "WMaker-Next";
    version = "1.0";
    spec_version = "1.2";
    return "wmaker-next-panel";
}

uint NotificationServer::Notify(const QString &app_name, uint replaces_id,
                                const QString &app_icon, const QString &summary,
                                const QString &body, const QStringList &actions,
                                const QVariantMap &hints, int expire_timeout)
{
    NotificationPopup *popup = nullptr;
    for (const auto &p : m_popups) {
        if (p && replaces_id != 0 && p->id() == replaces_id) popup = p;
    }
    uint id = popup ? replaces_id : m_nextId++;
    if (m_nextId == 0) m_nextId = 1;

    if (!m_config.notifications) {
        // Accepted, but not shown: callers must not wait on us.
        return id;
    }

    if (popup) {
        popup->update(app_name, app_icon, summary, body, actions, hints);
    } else {
        popup = new NotificationPopup(m_config, id, app_name, app_icon, summary, body,
                                      actions, hints);
        connect(popup, &NotificationPopup::actionInvoked, this,
                [this](uint i, const QString &key) { emit ActionInvoked(i, key); });
        connect(popup, &NotificationPopup::dismissed, this,
                [this](uint i) { close(i, kReasonDismissed); });
        m_popups.prepend(popup);
    }

    // Timeout: -1 = ours, 0 = never (until dismissed), else milliseconds.
    // Critical notifications (urgency 2) stay until dismissed.
    int timeout = expire_timeout < 0 ? m_config.notificationTimeoutMs : expire_timeout;
    if (hints.value("urgency").toInt() == 2) timeout = 0;
    if (m_timers.contains(id)) {
        m_timers.take(id)->deleteLater();
    }
    if (timeout > 0) {
        auto *timer = new QTimer(this);
        timer->setSingleShot(true);
        connect(timer, &QTimer::timeout, this, [this, id] { close(id, kReasonExpired); });
        timer->start(timeout);
        m_timers.insert(id, timer);
    }

    restack();
    popup->show();
    return id;
}

void NotificationServer::CloseNotification(uint id)
{
    close(id, kReasonClosedByCall);
}

void NotificationServer::close(uint id, uint reason)
{
    if (m_timers.contains(id)) m_timers.take(id)->deleteLater();
    bool found = false;
    for (int i = 0; i < m_popups.size(); ++i) {
        if (m_popups[i] && m_popups[i]->id() == id) {
            m_popups[i]->close();
            m_popups.removeAt(i);
            found = true;
            break;
        }
    }
    if (found) {
        emit NotificationClosed(id, reason);
        restack();
    }
}

void NotificationServer::restack()
{
    int offset = 0;
    for (const auto &p : m_popups) {
        if (!p) continue;
        p->placeAt(offset);
        offset += p->height() + kGap;
    }
}

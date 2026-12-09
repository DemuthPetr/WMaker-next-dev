#include "tray.h"

#include "plist.h"
#include "sni.h"

#include <LayerShellQt/Window>
#include <algorithm>
#include <QDir>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QGuiApplication>
#include <QHelpEvent>
#include <QLinearGradient>
#include <QMargins>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QTimer>
#include <QToolTip>
#include <QWheelEvent>
#include <QWindow>

namespace {
QString configHome()
{
    const QString env = qEnvironmentVariable("XDG_CONFIG_HOME");
    return env.isEmpty() ? QDir::homePath() + "/.config" : env;
}

QStringList dataDirs()
{
    const QString home = qEnvironmentVariable("XDG_DATA_HOME");
    QStringList dirs{home.isEmpty() ? QDir::homePath() + "/.local/share" : home};
    QString sys = qEnvironmentVariable("XDG_DATA_DIRS");
    if (sys.isEmpty()) sys = "/usr/local/share:/usr/share";
    dirs << sys.split(':', Qt::SkipEmptyParts);
    return dirs;
}

// The theme WMaker-Next uses: Config.plist's ThemeFile, else Themes/Default.plist.
QString themeFile()
{
    const QString configured =
        plist::value(plist::load(configHome() + "/wmaker-next/Config.plist"), "ThemeFile").toString();
    if (!configured.isEmpty() && QFileInfo::exists(configured)) return configured;
    for (const QString &d : dataDirs()) {
        const QString f = d + "/wmaker-next/Themes/Default.plist";
        if (QFileInfo::exists(f)) return f;
    }
    return {};
}

bool isTrue(const QVariant &v, bool fallback)
{
    const QString s = v.toString().toLower();
    if (s.isEmpty()) return fallback;
    return s == "true" || s == "yes" || s == "1";
}
// The name of a pane's screen (State.plist's "Output"), "*" if any.
QString outputName(const QVariant &pane)
{
    const QString name = plist::value(plist::value(pane, "Output"), "Name").toString();
    return name.isEmpty() ? QStringLiteral("*") : name;
}

// The connected screen of that name, else nullptr.
QScreen *screenNamed(const QString &name)
{
    for (QScreen *screen : QGuiApplication::screens()) {
        if (screen->name() == name) return screen;
    }
    return nullptr;
}
}  // namespace

// == Config ===================================================================

TrayConfig TrayConfig::load()
{
    TrayConfig c;
    const QVariant tray = plist::value(plist::load(configHome() + "/wmaker-next/State.plist"), "Tray");
    const QString edge = plist::value(tray, "Edge").toString().toUpper();
    if (QStringList{"TOP", "BOTTOM", "LEFT", "RIGHT"}.contains(edge)) c.edge = edge;
    const bool horizontal = c.edge == "TOP" || c.edge == "BOTTOM";
    const QString anchor = plist::value(tray, "Anchor").toString().toUpper();
    const QStringList anchors = horizontal ? QStringList{"LEFT", "RIGHT", "CENTER"}
                                           : QStringList{"TOP", "BOTTOM", "CENTER"};
    c.anchor = anchors.contains(anchor) ? anchor : anchors.first();
    const int size = plist::value(tray, "TileSize").toInt();
    if (size >= 16 && size <= 128) c.tileSize = size;
    c.enabled = isTrue(plist::value(tray, "Enabled"), true);
    const int lines = plist::value(tray, "Lines").toInt();
    if (lines >= 1 && lines <= 3) c.lines = lines;
    c.snake = plist::value(tray, "Order").toString() != "Straight";
    c.sortByName = plist::value(tray, "Sort").toString() == "Name";
    c.showPassive = isTrue(plist::value(tray, "ShowPassive"), false);
    c.below = plist::value(tray, "Layer").toString().compare("Bottom", Qt::CaseInsensitive) == 0;
    c.output = outputName(tray);
    c.outputPresent = c.output != "*" && screenNamed(c.output);

    const QVariant theme = plist::load(themeFile());
    const QVariant tile = plist::value(theme, "Tile");

    // WMaker-Next's panes at the same edge and corner: Stay clear of them, one
    // row (or column) of their tiles further from the edge per line.
    const QVariant state = plist::load(configHome() + "/wmaker-next/State.plist");
    int themeTile = plist::value(tile, "Size").toInt();
    if (themeTile < 16 || themeTile > 256) themeTile = 64;
    for (const char *pane : {"IconArea", "Dock", "Clip"}) {
        const QVariant p = plist::value(state, pane);
        if (!p.isValid()) continue;
        if (plist::value(p, "Edge").toString().toUpper() != c.edge ||
            plist::value(p, "Anchor").toString().toUpper() != c.anchor) continue;
        if (QString(pane) != "Clip" && !isTrue(plist::value(p, "Enabled"), true)) continue;
        if (outputName(p) != c.output) continue;  // On another screen.
        int paneTile = plist::value(p, "TileSize").toInt();
        if (paneTile < 16 || paneTile > 256) paneTile = themeTile;
        int paneLines = QString(pane) == "Clip" ? 1 : plist::value(p, "Lines").toInt();
        paneLines = qBound(1, paneLines, 3);
        c.edgeMargin = qMax(c.edgeMargin, paneTile * paneLines);
    }
    const QVariant fill = plist::value(tile, "Fill");
    const QString type = plist::value(fill, "Type").toString().toUpper();
    if (type == "SOLID") {
        c.fillType = type;
        c.fillFrom = c.fillTo = plist::color(plist::value(fill, "Color"), c.fillFrom);
    } else if (!type.isEmpty()) {
        c.fillType = type;
        c.fillFrom = plist::color(plist::value(fill, "From"), c.fillFrom);
        c.fillTo = plist::color(plist::value(fill, "To"), c.fillTo);
    }
    const QVariant bezel = plist::value(tile, "BezelWidth");
    if (bezel.isValid()) c.bezel = qBound(0, bezel.toInt(), 8);
    return c;
}

QStringList TrayConfig::watchedDirs()
{
    QStringList dirs{configHome() + "/wmaker-next"};
    const QString theme = themeFile();
    if (!theme.isEmpty()) dirs << QFileInfo(theme).absolutePath();
    return dirs;
}

bool TrayConfig::samePlacement(const TrayConfig &o) const
{
    return enabled == o.enabled && edge == o.edge && anchor == o.anchor &&
           tileSize == o.tileSize && showPassive == o.showPassive && lines == o.lines &&
           snake == o.snake && sortByName == o.sortByName && edgeMargin == o.edgeMargin &&
           below == o.below && output == o.output && outputPresent == o.outputPresent;
}

// == Window ===================================================================

TrayWindow::TrayWindow(const TrayConfig &config, SniHost *host)
    : QWidget(nullptr, Qt::FramelessWindowHint), m_config(config), m_host(host)
{
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_TranslucentBackground);
    winId();  // native window: the layer-shell role must be set before show()
    auto *ls = LayerShellQt::Window::get(windowHandle());
    // On the configured screen, if connected. Else where the compositor puts it.
    if (QScreen *screen = config.outputPresent ? screenNamed(config.output) : nullptr) {
        windowHandle()->setScreen(screen);
#ifdef WMN_LAYERSHELL_SET_SCREEN
        ls->setScreen(screen);
#endif
    }
    ls->setLayer(config.below ? LayerShellQt::Window::LayerBottom : LayerShellQt::Window::LayerTop);
    ls->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    ls->setScope("wmaker-next-tray");
    auto anchorOf = [](const QString &e) {
        if (e == "TOP") return LayerShellQt::Window::AnchorTop;
        if (e == "BOTTOM") return LayerShellQt::Window::AnchorBottom;
        if (e == "LEFT") return LayerShellQt::Window::AnchorLeft;
        return LayerShellQt::Window::AnchorRight;
    };
    // Anchored to the edge only: Centered along it.
    ls->setAnchors(config.anchor == "CENTER"
                       ? LayerShellQt::Window::Anchors(anchorOf(config.edge))
                       : LayerShellQt::Window::Anchors(anchorOf(config.edge) | anchorOf(config.anchor)));
    // Like the dock: on top, not reserving space; kept clear of the bar.
    ls->setExclusiveZone(0);
    // Clear of WMaker-Next's panes at the same edge & corner (see TrayConfig).
    QMargins margins;
    if (config.edge == "TOP") margins.setTop(config.edgeMargin);
    else if (config.edge == "BOTTOM") margins.setBottom(config.edgeMargin);
    else if (config.edge == "LEFT") margins.setLeft(config.edgeMargin);
    else margins.setRight(config.edgeMargin);
    ls->setMargins(margins);

    connect(m_host, &SniHost::itemsChanged, this, &TrayWindow::relayout);
    relayout();
}

void TrayWindow::setLook(const TrayConfig &config)
{
    m_config.fillType = config.fillType;
    m_config.fillFrom = config.fillFrom;
    m_config.fillTo = config.fillTo;
    m_config.bezel = config.bezel;
    update();
}

QList<SniItem *> TrayWindow::shownItems() const
{
    QList<SniItem *> out;
    for (SniItem *i : m_host->items()) {
        if (i->loaded() && (m_config.showPassive || i->status() != "Passive")) out.append(i);
    }
    if (m_config.sortByName) {
        std::stable_sort(out.begin(), out.end(), [](SniItem *a, SniItem *b) {
            const QString ka = a->title().isEmpty() ? a->toolTip() : a->title();
            const QString kb = b->title().isEmpty() ? b->toolTip() : b->title();
            return ka.compare(kb, Qt::CaseInsensitive) < 0;
        });
    }
    return out;
}

void TrayWindow::relayout()
{
    m_shown = shownItems();
    const int n = m_shown.size();
    if (n == 0) {
        hide();
        return;
    }
    setFixedSize(layoutSize(n));
    update();
    if (!isVisible()) show();

    // Test hook (headless tests have no pointer): WMAKER_NEXT_TRAY_TEST=activate,menu
    // clicks the first tile, once: left, then right.
    static bool tested = false;
    const QStringList test = qEnvironmentVariable("WMAKER_NEXT_TRAY_TEST").split(',', Qt::SkipEmptyParts);
    if (!tested && !test.isEmpty()) {
        tested = true;
        int delay = 800;
        for (const QString &what : test) {
            QTimer::singleShot(delay, this, [this, what] {
                if (m_shown.isEmpty()) return;
                const QPoint at = mapToGlobal(tileRect(0, m_shown.size()).center());
                if (what == "activate") m_shown.first()->activate(at, this, menuAnchor(0));
                if (what == "menu") m_shown.first()->contextMenu(at, this, menuAnchor(0));
            });
            delay += 1200;
        }
    }
}

QSize TrayWindow::layoutSize(int count) const
{
    const int s = m_config.tileSize;
    const int lines = qBound(1, m_config.lines, qMax(1, count));
    const int perLine = (count + lines - 1) / lines;
    const bool horizontal = m_config.edge == "TOP" || m_config.edge == "BOTTOM";
    return horizontal ? QSize(perLine * s, lines * s) : QSize(lines * s, perLine * s);
}

QRect TrayWindow::tileRect(int index, int count) const
{
    // As the dock: Line 0 along the screen edge, each line filled from the
    // anchor; with snake order, every other line runs back toward it.
    const int s = m_config.tileSize;
    const int lines = qBound(1, m_config.lines, qMax(1, count));
    const int perLine = (count + lines - 1) / lines;
    const int line = index / perLine;
    int k = index % perLine;
    if (m_config.snake && (line & 1)) k = perLine - 1 - k;
    const bool fromEnd = m_config.anchor == "RIGHT" || m_config.anchor == "BOTTOM";
    const int along = fromEnd ? perLine - 1 - k : k;
    const bool edgeAtEnd = m_config.edge == "RIGHT" || m_config.edge == "BOTTOM";
    const int across = edgeAtEnd ? lines - 1 - line : line;
    const bool horizontal = m_config.edge == "TOP" || m_config.edge == "BOTTOM";
    return horizontal ? QRect(along * s, across * s, s, s) : QRect(across * s, along * s, s, s);
}

int TrayWindow::indexAt(const QPoint &pos) const
{
    for (int i = 0; i < m_shown.size(); ++i) {
        if (tileRect(i, m_shown.size()).contains(pos)) return i;
    }
    return -1;
}

SniItem *TrayWindow::itemAt(const QPoint &pos) const
{
    const int i = indexAt(pos);
    return i < 0 ? nullptr : m_shown.at(i);
}

MenuAnchor TrayWindow::menuAnchor(int index) const
{
    // Menus open away from the screen edge, lined up with the tile.
    MenuAnchor a;
    a.rect = tileRect(index, m_shown.size());
    if (m_config.edge == "BOTTOM") {
        a.anchor = Qt::TopEdge | Qt::LeftEdge;
        a.gravity = Qt::TopEdge | Qt::RightEdge;
    } else if (m_config.edge == "TOP") {
        a.anchor = Qt::BottomEdge | Qt::LeftEdge;
        a.gravity = Qt::BottomEdge | Qt::RightEdge;
    } else if (m_config.edge == "LEFT") {
        a.anchor = Qt::RightEdge | Qt::TopEdge;
        a.gravity = Qt::RightEdge | Qt::BottomEdge;
    } else {
        a.anchor = Qt::LeftEdge | Qt::TopEdge;
        a.gravity = Qt::LeftEdge | Qt::BottomEdge;
    }
    return a;
}

void TrayWindow::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const int n = m_shown.size();
    for (int i = 0; i < n; ++i) {
        const QRect r = tileRect(i, n);
        // Tile background, as WMaker-Next draws its tiles.
        QLinearGradient g;
        if (m_config.fillType == "HGRADIENT") {
            g = QLinearGradient(r.topLeft(), r.topRight());
        } else if (m_config.fillType == "VGRADIENT") {
            g = QLinearGradient(r.topLeft(), r.bottomLeft());
        } else if (m_config.fillType == "ADGRADIENT") {
            g = QLinearGradient(r.bottomLeft(), r.topRight());
        } else {
            g = QLinearGradient(r.topLeft(), r.bottomRight());
        }
        g.setColorAt(0, m_config.fillFrom);
        g.setColorAt(1, m_config.fillTo);
        p.fillRect(r, g);
        // Bezel: Lit from the top left.
        for (int b = 0; b < m_config.bezel; ++b) {
            const QRect e = r.adjusted(b, b, -1 - b, -1 - b);
            p.setPen(QColor(255, 255, 255, 110));
            p.drawLine(e.topLeft(), e.topRight());
            p.drawLine(e.topLeft(), e.bottomLeft());
            p.setPen(QColor(0, 0, 0, 110));
            p.drawLine(e.bottomLeft(), e.bottomRight());
            p.drawLine(e.topRight(), e.bottomRight());
        }
        SniItem *item = m_shown.at(i);
        const int iconSize = r.width() * 2 / 3;
        const QRect ir(r.center().x() - iconSize / 2 + 1, r.center().y() - iconSize / 2 + 1,
                       iconSize, iconSize);
        item->icon().paint(&p, ir);
        if (item->status() == "NeedsAttention") {
            p.setPen(QPen(QColor(0xff, 0x8c, 0x00), 2));
            p.setBrush(Qt::NoBrush);
            p.drawRect(r.adjusted(m_config.bezel + 1, m_config.bezel + 1,
                                  -m_config.bezel - 2, -m_config.bezel - 2));
        }
    }
}

void TrayWindow::mouseReleaseEvent(QMouseEvent *event)
{
    const int index = indexAt(event->position().toPoint());
    if (index < 0) return;
    SniItem *item = m_shown.at(index);
    const QPoint global = event->globalPosition().toPoint();
    switch (event->button()) {
    case Qt::LeftButton: item->activate(global, this, menuAnchor(index)); break;
    case Qt::MiddleButton: item->secondaryActivate(global); break;
    case Qt::RightButton: item->contextMenu(global, this, menuAnchor(index)); break;
    default: break;
    }
}

void TrayWindow::wheelEvent(QWheelEvent *event)
{
    SniItem *item = itemAt(event->position().toPoint());
    if (!item) return;
    const QPoint d = event->angleDelta();
    if (d.y() != 0) item->scroll(d.y(), Qt::Vertical);
    else if (d.x() != 0) item->scroll(d.x(), Qt::Horizontal);
}

bool TrayWindow::event(QEvent *event)
{
    if (event->type() == QEvent::ToolTip) {
        auto *help = static_cast<QHelpEvent *>(event);
        SniItem *item = itemAt(help->pos());
        if (item) {
            QToolTip::showText(help->globalPos(), item->toolTip(), this);
        } else {
            QToolTip::hideText();
        }
        return true;
    }
    return QWidget::event(event);
}

// == Controller ===============================================================

TrayController::TrayController(QObject *parent)
    : QObject(parent), m_watcher(new QFileSystemWatcher(this)), m_debounce(new QTimer(this))
{
    m_debounce->setSingleShot(true);
    m_debounce->setInterval(300);
    connect(m_debounce, &QTimer::timeout, this, &TrayController::reload);
    // Settings are written by replacing files: watch the directories.
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, m_debounce,
            qOverload<>(&QTimer::start));
    // The configured screen may come and go (eg. on a dock).
    connect(qGuiApp, &QGuiApplication::screenAdded, m_debounce, qOverload<>(&QTimer::start));
    connect(qGuiApp, &QGuiApplication::screenRemoved, m_debounce, qOverload<>(&QTimer::start));
    m_config = TrayConfig::load();
    m_config.enabled = !m_config.enabled;  // Forces the first reload to set up.
    reload();
}

void TrayController::reload()
{
    const TrayConfig c = TrayConfig::load();
    const QStringList dirs = TrayConfig::watchedDirs();
    if (!m_watcher->directories().isEmpty()) m_watcher->removePaths(m_watcher->directories());
    for (const QString &d : dirs) {
        if (QFileInfo(d).isDir()) m_watcher->addPath(d);
    }

    if (c.samePlacement(m_config)) {
        if (m_window) m_window->setLook(c);
        m_config = c;
        return;
    }
    m_config = c;
    delete m_window;
    if (!c.enabled) return;
    if (!m_host) m_host = new SniHost(this);
    m_window = new TrayWindow(c, m_host);
}

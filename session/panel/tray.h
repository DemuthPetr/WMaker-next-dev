// The system tray pane: Tray icons as Window Maker tiles, in WMaker-Next
// theme's tile style. Placed along a screen edge like the dock, clip and
// mini-windows: State.plist's "Tray" dict (Edge, Anchor, TileSize, ...),
// set in wmaker-next-settings -> Placement.
#pragma once

#include <QColor>
#include <QPointer>
#include <QString>
#include <QWidget>

class QFileSystemWatcher;
class QTimer;
class SniHost;
class SniItem;
struct MenuAnchor;

struct TrayConfig {
    bool enabled = true;
    QString edge = "TOP";        // TOP | BOTTOM | LEFT | RIGHT
    QString anchor = "LEFT";     // Where the tiles start: an end of the edge, or CENTER.
    int tileSize = 48;
    int lines = 1;               // Rows (or columns) of tiles, 1..3.
    bool snake = true;           // Every other line runs back toward the anchor.
    bool sortByName = false;     // Else in the order the apps appeared.
    bool showPassive = false;    // Items in "Passive" (idle) state.
    bool below = false;          // "Layer = Bottom": Below the windows, not above.
    QString output = "*";        // The screen's name, or "*": as the compositor places it.
    bool outputPresent = false;  // Whether that screen is connected.
    // Distance from the edge: Clear of WMaker-Next's panes (mini-windows, dock,
    // clip) placed at the same edge and corner, which the tray would cover.
    int edgeMargin = 0;

    // Tile look, from the WMaker-Next theme.
    QString fillType = "DGRADIENT";
    QColor fillFrom = QColor(0xa6, 0xa6, 0xb6), fillTo = QColor(0x51, 0x55, 0x61);
    int bezel = 2;

    static TrayConfig load();
    static QStringList watchedDirs();
    bool samePlacement(const TrayConfig &o) const;
};

class TrayWindow : public QWidget {
    Q_OBJECT

public:
    TrayWindow(const TrayConfig &config, SniHost *host);
    void setLook(const TrayConfig &config);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    bool event(QEvent *event) override;

private:
    void relayout();
    QList<SniItem *> shownItems() const;
    QRect tileRect(int index, int count) const;
    QSize layoutSize(int count) const;
    SniItem *itemAt(const QPoint &pos) const;
    int indexAt(const QPoint &pos) const;
    struct MenuAnchor menuAnchor(int index) const;

    TrayConfig m_config;
    SniHost *m_host;
    QList<SniItem *> m_shown;
};

// Keeps the tray in line with its configuration: (Re-)creates the window when
// the placement changes, restyles it when the theme does.
class TrayController : public QObject {
    Q_OBJECT

public:
    explicit TrayController(QObject *parent = nullptr);

private:
    void reload();

    TrayConfig m_config;
    SniHost *m_host = nullptr;
    QPointer<TrayWindow> m_window;
    QFileSystemWatcher *m_watcher;
    QTimer *m_debounce;
};

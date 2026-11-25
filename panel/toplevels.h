// Window list for the taskbar, via wlr-foreign-toplevel-management.
#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QtWaylandClient/QWaylandClientExtensionTemplate>

#include "qwayland-wlr-foreign-toplevel-management-unstable-v1.h"

class Toplevel : public QObject, public QtWayland::zwlr_foreign_toplevel_handle_v1
{
    Q_OBJECT
public:
    explicit Toplevel(struct ::zwlr_foreign_toplevel_handle_v1 *handle);
    ~Toplevel() override;

    QString title() const { return m_title; }
    QString appId() const { return m_appId; }
    bool isActivated() const { return m_activated; }
    bool isMinimized() const { return m_minimized; }
    bool isMaximized() const { return m_maximized; }

    void activateWindow();
    void setMinimizedState(bool minimized);
    void setMaximizedState(bool maximized);
    void closeWindow();

signals:
    void changed();
    void closedByServer();

protected:
    void zwlr_foreign_toplevel_handle_v1_title(const QString &title) override;
    void zwlr_foreign_toplevel_handle_v1_app_id(const QString &app_id) override;
    void zwlr_foreign_toplevel_handle_v1_state(wl_array *state) override;
    void zwlr_foreign_toplevel_handle_v1_done() override;
    void zwlr_foreign_toplevel_handle_v1_closed() override;

private:
    QString m_title, m_appId;
    bool m_activated = false, m_minimized = false, m_maximized = false;
    // Pending values, applied on `done`.
    QString m_pendingTitle, m_pendingAppId;
    bool m_pendingActivated = false, m_pendingMinimized = false, m_pendingMaximized = false;
};

class ToplevelManager : public QWaylandClientExtensionTemplate<ToplevelManager>,
                        public QtWayland::zwlr_foreign_toplevel_manager_v1
{
    Q_OBJECT
public:
    ToplevelManager();
    QList<Toplevel *> toplevels() const { return m_toplevels; }

signals:
    void listChanged();

protected:
    void zwlr_foreign_toplevel_manager_v1_toplevel(
        struct ::zwlr_foreign_toplevel_handle_v1 *toplevel) override;

private:
    QList<Toplevel *> m_toplevels;
};

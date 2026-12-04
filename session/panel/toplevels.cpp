#include "toplevels.h"

#include <QGuiApplication>

namespace {
wl_seat *seat()
{
    auto *wl = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    return wl ? wl->seat() : nullptr;
}
}  // namespace

/* == Toplevel ============================================================= */

Toplevel::Toplevel(struct ::zwlr_foreign_toplevel_handle_v1 *handle)
    : QtWayland::zwlr_foreign_toplevel_handle_v1(handle)
{
}

Toplevel::~Toplevel()
{
    if (isInitialized()) destroy();
}

void Toplevel::activateWindow()
{
    if (wl_seat *s = seat()) activate(s);
}

void Toplevel::setMinimizedState(bool minimized)
{
    if (minimized) set_minimized();
    else unset_minimized();
}

void Toplevel::setMaximizedState(bool maximized)
{
    if (maximized) set_maximized();
    else unset_maximized();
}

void Toplevel::closeWindow()
{
    close();
}

void Toplevel::zwlr_foreign_toplevel_handle_v1_title(const QString &title)
{
    m_pendingTitle = title;
}

void Toplevel::zwlr_foreign_toplevel_handle_v1_app_id(const QString &app_id)
{
    m_pendingAppId = app_id;
}

void Toplevel::zwlr_foreign_toplevel_handle_v1_state(wl_array *state)
{
    m_pendingActivated = m_pendingMinimized = m_pendingMaximized = false;
    const auto *values = static_cast<const uint32_t *>(state->data);
    for (size_t i = 0; i < state->size / sizeof(uint32_t); ++i) {
        switch (values[i]) {
        case state_activated: m_pendingActivated = true; break;
        case state_minimized: m_pendingMinimized = true; break;
        case state_maximized: m_pendingMaximized = true; break;
        default: break;
        }
    }
}

void Toplevel::zwlr_foreign_toplevel_handle_v1_done()
{
    m_title = m_pendingTitle;
    m_appId = m_pendingAppId;
    m_activated = m_pendingActivated;
    m_minimized = m_pendingMinimized;
    m_maximized = m_pendingMaximized;
    emit changed();
}

void Toplevel::zwlr_foreign_toplevel_handle_v1_closed()
{
    emit closedByServer();
}

/* == ToplevelManager ====================================================== */

ToplevelManager::ToplevelManager()
    : QWaylandClientExtensionTemplate<ToplevelManager>(3)
{
    initialize();
}

void ToplevelManager::zwlr_foreign_toplevel_manager_v1_toplevel(
    struct ::zwlr_foreign_toplevel_handle_v1 *handle)
{
    auto *toplevel = new Toplevel(handle);
    m_toplevels.append(toplevel);
    connect(toplevel, &Toplevel::changed, this, &ToplevelManager::listChanged);
    connect(toplevel, &Toplevel::closedByServer, this, [this, toplevel] {
        m_toplevels.removeAll(toplevel);
        toplevel->deleteLater();
        emit listChanged();
    });
}

/* ========================================================================= */
/**
 * @file positions.c
 *
 * @copyright
 * Copyright 2026 Petr Demuth
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * https://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "positions.h"

#include <libbase/libbase.h>
#include <libbase/plist.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wayland-server-core.h>

#define WLR_USE_UNSTABLE
#include <wlr/types/wlr_output_layout.h>
#undef WLR_USE_UNSTABLE

#include "toolkit/toolkit.h"

/* == Declarations ========================================================= */

/** Where an application's window was. */
typedef struct {
    /** Node of @ref neowmaker_positions_t::entries. */
    bs_dllist_node_t          dlnode;
    /** Application ID. */
    char                      *app_id_ptr;
    /** Position. */
    int64_t                   x, y;
} _neowmaker_position_t;

/** Remembered window positions. */
struct _neowmaker_positions_t {
    /** Back-link. */
    neowmaker_server_t          *server_ptr;
    /** The positions, @ref _neowmaker_position_t. */
    bs_dllist_t               entries;
    /** Highest window serial seen mapping: Higher ones are new windows. */
    uint64_t                  last_serial;
    /** Listener for @ref wlmtk_root_events_t::window_mapped. */
    struct wl_listener        window_mapped_listener;
    /** Listener for @ref wlmtk_root_events_t::window_unmapped. */
    struct wl_listener        window_unmapped_listener;
};

static char *_neowmaker_positions_path(void);
static void _neowmaker_positions_load(neowmaker_positions_t *positions_ptr);
static bool _neowmaker_positions_save(neowmaker_positions_t *positions_ptr);
static _neowmaker_position_t *_neowmaker_positions_find(
    neowmaker_positions_t *positions_ptr,
    const char *app_id_ptr);
static void _neowmaker_position_destroy(
    bs_dllist_node_t *dlnode_ptr, void *ud_ptr);
static bool _neowmaker_positions_app_has_other_window(
    neowmaker_positions_t *positions_ptr,
    wlmtk_window_t *window_ptr,
    const char *app_id_ptr);
static void _neowmaker_positions_handle_window_mapped(
    struct wl_listener *listener_ptr, void *data_ptr);
static void _neowmaker_positions_handle_window_unmapped(
    struct wl_listener *listener_ptr, void *data_ptr);

/* == Data ================================================================= */

/** Descriptor of a position. */
static const bspl_desc_t _neowmaker_position_desc[] = {
    BSPL_DESC_STRING("AppId", true, _neowmaker_position_t,
                     app_id_ptr, app_id_ptr, ""),
    BSPL_DESC_INT64("X", true, _neowmaker_position_t, x, x, 0),
    BSPL_DESC_INT64("Y", true, _neowmaker_position_t, y, y, 0),
    BSPL_DESC_SENTINEL()
};

/* == Exported methods ===================================================== */

/* ------------------------------------------------------------------------- */
neowmaker_positions_t *neowmaker_positions_create(neowmaker_server_t *server_ptr)
{
    neowmaker_positions_t *positions_ptr = logged_calloc(
        1, sizeof(*positions_ptr));
    if (NULL == positions_ptr) return NULL;
    positions_ptr->server_ptr = server_ptr;

    _neowmaker_positions_load(positions_ptr);
    wlmtk_util_connect_listener_signal(
        &wlmtk_root_events(server_ptr->root_ptr)->window_mapped,
        &positions_ptr->window_mapped_listener,
        _neowmaker_positions_handle_window_mapped);
    wlmtk_util_connect_listener_signal(
        &wlmtk_root_events(server_ptr->root_ptr)->window_unmapped,
        &positions_ptr->window_unmapped_listener,
        _neowmaker_positions_handle_window_unmapped);
    return positions_ptr;
}

/* ------------------------------------------------------------------------- */
void neowmaker_positions_destroy(neowmaker_positions_t *positions_ptr)
{
    wlmtk_util_disconnect_listener(&positions_ptr->window_unmapped_listener);
    wlmtk_util_disconnect_listener(&positions_ptr->window_mapped_listener);
    bs_dllist_for_each(&positions_ptr->entries,
                       _neowmaker_position_destroy, NULL);
    free(positions_ptr);
}

/* == Local (static) methods =============================================== */

/* ------------------------------------------------------------------------- */
/** Path to `WindowPositions.plist`, in $XDG_CONFIG_HOME/neowmaker. */
char *_neowmaker_positions_path(void)
{
    const char *config_ptr = getenv("XDG_CONFIG_HOME");
    if (NULL != config_ptr && '\0' != *config_ptr) {
        return bs_strdupf("%s/neowmaker/WindowPositions.plist", config_ptr);
    }
    const char *home_ptr = getenv("HOME");
    if (NULL == home_ptr) return NULL;
    return bs_strdupf("%s/.config/neowmaker/WindowPositions.plist", home_ptr);
}

/* ------------------------------------------------------------------------- */
/** Loads the positions into @ref neowmaker_positions_t::entries. */
void _neowmaker_positions_load(neowmaker_positions_t *positions_ptr)
{
    char *path_ptr = _neowmaker_positions_path();
    if (NULL == path_ptr) return;
    if (0 != access(path_ptr, R_OK)) {
        free(path_ptr);
        return;
    }
    bspl_object_t *obj_ptr = bspl_create_object_from_plist_file(path_ptr);
    free(path_ptr);
    bspl_dict_t *dict_ptr = bspl_dict_from_object(obj_ptr);
    bspl_array_t *array_ptr = (NULL != dict_ptr) ?
        bspl_dict_get_array(dict_ptr, "Windows") : NULL;
    for (size_t i = 0; NULL != array_ptr && i < bspl_array_size(array_ptr); ++i) {
        bspl_dict_t *p_ptr = bspl_dict_from_object(bspl_array_at(array_ptr, i));
        _neowmaker_position_t *pos_ptr = logged_calloc(1, sizeof(*pos_ptr));
        if (NULL == pos_ptr) break;
        if (NULL == p_ptr ||
            !bspl_decode_dict(p_ptr, _neowmaker_position_desc, pos_ptr) ||
            NULL != _neowmaker_positions_find(positions_ptr, pos_ptr->app_id_ptr)) {
            _neowmaker_position_destroy(&pos_ptr->dlnode, NULL);
            continue;
        }
        bs_dllist_push_back(&positions_ptr->entries, &pos_ptr->dlnode);
    }
    if (NULL != obj_ptr) bspl_object_unref(obj_ptr);
}

/* ------------------------------------------------------------------------- */
/** Writes the positions, through a temporary file. */
bool _neowmaker_positions_save(neowmaker_positions_t *positions_ptr)
{
    char *path_ptr = _neowmaker_positions_path();
    if (NULL == path_ptr) return false;
    char *tmp_ptr = bs_strdupf("%s.tmp", path_ptr);
    FILE *f = (NULL != tmp_ptr) ? fopen(tmp_ptr, "w") : NULL;
    if (NULL == f) {
        bs_log(BS_WARNING | BS_ERRNO, "Failed to write %s", path_ptr);
        free(tmp_ptr);
        free(path_ptr);
        return false;
    }
    fprintf(f, "// Written by NeoWMaker: Where application windows were.\n"
            "{\n  Windows = (\n");
    for (bs_dllist_node_t *dlnode_ptr = positions_ptr->entries.head_ptr;
         NULL != dlnode_ptr;
         dlnode_ptr = dlnode_ptr->next_ptr) {
        _neowmaker_position_t *pos_ptr = BS_CONTAINER_OF(
            dlnode_ptr, _neowmaker_position_t, dlnode);
        fputs("    {\n      AppId = \"", f);
        for (const char *s = pos_ptr->app_id_ptr; '\0' != *s; ++s) {
            if ('"' == *s || '\\' == *s) fputc('\\', f);
            fputc(*s, f);
        }
        fprintf(f, "\";\n      X = \"%"PRId64"\";\n      Y = \"%"PRId64"\";\n"
                "    }%s\n", pos_ptr->x, pos_ptr->y,
                NULL != dlnode_ptr->next_ptr ? "," : "");
    }
    fprintf(f, "  );\n}\n");
    bool rv = (0 == fclose(f)) && (0 == rename(tmp_ptr, path_ptr));
    if (!rv) bs_log(BS_WARNING | BS_ERRNO, "Failed to write %s", path_ptr);
    free(tmp_ptr);
    free(path_ptr);
    return rv;
}

/* ------------------------------------------------------------------------- */
/** The application's position, or NULL. */
_neowmaker_position_t *_neowmaker_positions_find(
    neowmaker_positions_t *positions_ptr,
    const char *app_id_ptr)
{
    for (bs_dllist_node_t *dlnode_ptr = positions_ptr->entries.head_ptr;
         NULL != dlnode_ptr;
         dlnode_ptr = dlnode_ptr->next_ptr) {
        _neowmaker_position_t *pos_ptr = BS_CONTAINER_OF(
            dlnode_ptr, _neowmaker_position_t, dlnode);
        if (0 == strcmp(pos_ptr->app_id_ptr, app_id_ptr)) return pos_ptr;
    }
    return NULL;
}

/* ------------------------------------------------------------------------- */
/** Dtor for a @ref _neowmaker_position_t. */
void _neowmaker_position_destroy(
    bs_dllist_node_t *dlnode_ptr,
    __UNUSED__ void *ud_ptr)
{
    _neowmaker_position_t *pos_ptr = BS_CONTAINER_OF(
        dlnode_ptr, _neowmaker_position_t, dlnode);
    bspl_decoded_destroy(_neowmaker_position_desc, pos_ptr);
    free(pos_ptr);
}

/* ------------------------------------------------------------------------- */
/** Whether another window of the application is open, on any workspace. */
bool _neowmaker_positions_app_has_other_window(
    neowmaker_positions_t *positions_ptr,
    wlmtk_window_t *window_ptr,
    const char *app_id_ptr)
{
    for (bs_dllist_node_t *wsdl_ptr = wlmtk_root_get_workspaces(
             positions_ptr->server_ptr->root_ptr)->head_ptr;
         NULL != wsdl_ptr;
         wsdl_ptr = wsdl_ptr->next_ptr) {
        wlmtk_workspace_t *ws_ptr = wlmtk_workspace_from_dlnode(wsdl_ptr);
        for (bs_dllist_node_t *wdl_ptr =
                 wlmtk_workspace_get_windows_dllist(ws_ptr)->head_ptr;
             NULL != wdl_ptr;
             wdl_ptr = wdl_ptr->next_ptr) {
            wlmtk_window_t *w = wlmtk_window_from_dlnode(wdl_ptr);
            const char *id_ptr = wlmtk_window_get_app_id(w);
            if (w != window_ptr && NULL != id_ptr &&
                0 == strcmp(id_ptr, app_id_ptr)) return true;
        }
    }
    return false;
}

/* ------------------------------------------------------------------------- */
/**
 * A window mapped: If new, and the first of its application, puts it where
 * the application's window last was. Only if that is still on a display.
 */
void _neowmaker_positions_handle_window_mapped(
    struct wl_listener *listener_ptr,
    void *data_ptr)
{
    neowmaker_positions_t *positions_ptr = BS_CONTAINER_OF(
        listener_ptr, neowmaker_positions_t, window_mapped_listener);
    wlmtk_window_t *window_ptr = data_ptr;

    // Mapped before (eg. moved to another workspace): Not a new window.
    uint64_t serial = wlmtk_window_get_serial(window_ptr);
    if (serial <= positions_ptr->last_serial) return;
    positions_ptr->last_serial = serial;

    const char *app_id_ptr = wlmtk_window_get_app_id(window_ptr);
    if (!wlmtk_behavior_get()->remember_positions ||
        !wlmtk_window_is_iconifiable(window_ptr) ||
        wlmtk_window_is_maximized(window_ptr) ||
        wlmtk_window_is_fullscreen(window_ptr) ||
        NULL == app_id_ptr || '\0' == *app_id_ptr) return;
    _neowmaker_position_t *pos_ptr = _neowmaker_positions_find(
        positions_ptr, app_id_ptr);
    if (NULL == pos_ptr ||
        _neowmaker_positions_app_has_other_window(
            positions_ptr, window_ptr, app_id_ptr)) return;

    wlmtk_workspace_t *workspace_ptr = wlmtk_window_get_workspace(window_ptr);
    struct wlr_box box = wlmtk_window_get_size(window_ptr);
    if (NULL == workspace_ptr ||
        !wlr_output_layout_contains_point(
            positions_ptr->server_ptr->wlr_output_layout_ptr, NULL,
            pos_ptr->x + box.width / 2, pos_ptr->y + 10)) return;
    wlmtk_workspace_set_window_position(
        workspace_ptr, window_ptr, pos_ptr->x, pos_ptr->y);
}

/* ------------------------------------------------------------------------- */
/** A window unmapped (eg. closed): Remembers where it was. */
void _neowmaker_positions_handle_window_unmapped(
    struct wl_listener *listener_ptr,
    void *data_ptr)
{
    neowmaker_positions_t *positions_ptr = BS_CONTAINER_OF(
        listener_ptr, neowmaker_positions_t, window_unmapped_listener);
    wlmtk_window_t *window_ptr = data_ptr;

    const char *app_id_ptr = wlmtk_window_get_app_id(window_ptr);
    // Maximized, fullscreen or tiled: Its own place stays as it was.
    if (!wlmtk_behavior_get()->remember_positions ||
        !wlmtk_window_is_iconifiable(window_ptr) ||
        wlmtk_window_is_maximized(window_ptr) ||
        wlmtk_window_is_fullscreen(window_ptr) ||
        wlmtk_window_is_minimized(window_ptr) ||
        0 != wlmtk_window_get_tiled_edges(window_ptr) ||
        NULL == app_id_ptr || '\0' == *app_id_ptr) return;

    int x, y;
    wlmtk_element_get_position(wlmtk_window_element(window_ptr), &x, &y);
    _neowmaker_position_t *pos_ptr = _neowmaker_positions_find(
        positions_ptr, app_id_ptr);
    if (NULL != pos_ptr && pos_ptr->x == x && pos_ptr->y == y) return;
    if (NULL == pos_ptr) {
        pos_ptr = logged_calloc(1, sizeof(*pos_ptr));
        if (NULL == pos_ptr) return;
        pos_ptr->app_id_ptr = logged_strdup(app_id_ptr);
        if (NULL == pos_ptr->app_id_ptr) {
            free(pos_ptr);
            return;
        }
        bs_dllist_push_back(&positions_ptr->entries, &pos_ptr->dlnode);
    }
    pos_ptr->x = x;
    pos_ptr->y = y;
    _neowmaker_positions_save(positions_ptr);
}

/* == End of positions.c =================================================== */

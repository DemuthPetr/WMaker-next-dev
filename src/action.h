/* ========================================================================= */
/**
 * @file action.h
 *
 * @copyright
 * Copyright (c) 2026 Philipp Kaeser (kaeser@gubbe.ch)
 * Copyright 2024 Google LLC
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
#ifndef __NEOWMAKER_ACTION_H__
#define __NEOWMAKER_ACTION_H__

#include <libbase/libbase.h>
#include <libbase/plist.h>
#include <stdbool.h>

#include "task_list.h"

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

/** neowmaker actions. Can be bound to keys. Also @see neowmaker_action_desc. */
typedef enum {
    NEOWMAKER_ACTION_NONE,

    NEOWMAKER_ACTION_QUIT,
    NEOWMAKER_ACTION_SUSPEND,
    NEOWMAKER_ACTION_REBOOT,
    NEOWMAKER_ACTION_POWER_OFF,
    NEOWMAKER_ACTION_LOCK_SCREEN,
    NEOWMAKER_ACTION_LOCK_INHIBIT_BEGIN,
    NEOWMAKER_ACTION_LOCK_INHIBIT_END,
    NEOWMAKER_ACTION_LAUNCH_TERMINAL,
    NEOWMAKER_ACTION_SHELL_EXECUTE,
    NEOWMAKER_ACTION_EXECUTE,

    NEOWMAKER_ACTION_WORKSPACE_TO_PREVIOUS,
    NEOWMAKER_ACTION_WORKSPACE_TO_NEXT,
    NEOWMAKER_ACTION_WORKSPACE_ADD,
    NEOWMAKER_ACTION_WORKSPACE_DESTROY_LAST,

    NEOWMAKER_ACTION_TASK_TO_PREVIOUS,
    NEOWMAKER_ACTION_TASK_TO_NEXT,

    NEOWMAKER_ACTION_WINDOW_RAISE,
    NEOWMAKER_ACTION_WINDOW_LOWER,
    NEOWMAKER_ACTION_WINDOW_TOGGLE_FULLSCREEN,
    NEOWMAKER_ACTION_WINDOW_TOGGLE_MAXIMIZED,

    NEOWMAKER_ACTION_WINDOW_MAXIMIZE,
    NEOWMAKER_ACTION_WINDOW_UNMAXIMIZE,
    NEOWMAKER_ACTION_WINDOW_FULLSCREEN,
    NEOWMAKER_ACTION_WINDOW_MINIMIZE,
    NEOWMAKER_ACTION_HIDE_APPLICATION,
    NEOWMAKER_ACTION_HIDE_OTHERS,
    NEOWMAKER_ACTION_SHOW_DESKTOP,
    NEOWMAKER_ACTION_EXPOSE,
    NEOWMAKER_ACTION_WINDOW_SHADE,
    NEOWMAKER_ACTION_WINDOW_UNSHADE,
    NEOWMAKER_ACTION_WINDOW_CLOSE,
    NEOWMAKER_ACTION_WINDOW_KILL,
    NEOWMAKER_ACTION_WINDOW_ATTRIBUTES,
    NEOWMAKER_ACTION_WINDOW_ADD_TO_DOCK,
    NEOWMAKER_ACTION_SESSION_SAVE,
    NEOWMAKER_ACTION_SESSION_CLEAR,
    NEOWMAKER_ACTION_WINDOW_TILE_LEFT,
    NEOWMAKER_ACTION_WINDOW_TILE_RIGHT,
    NEOWMAKER_ACTION_WINDOW_TILE_TOP,
    NEOWMAKER_ACTION_WINDOW_TILE_BOTTOM,
    NEOWMAKER_ACTION_WINDOW_TILE_TOP_LEFT,
    NEOWMAKER_ACTION_WINDOW_TILE_TOP_RIGHT,
    NEOWMAKER_ACTION_WINDOW_TILE_BOTTOM_LEFT,
    NEOWMAKER_ACTION_WINDOW_TILE_BOTTOM_RIGHT,
    NEOWMAKER_ACTION_WINDOW_UNTILE,
    NEOWMAKER_ACTION_WINDOW_CENTER,
    NEOWMAKER_ACTION_WINDOW_TOGGLE_ON_TOP,
    NEOWMAKER_ACTION_WINDOW_TOGGLE_AT_BOTTOM,
    NEOWMAKER_ACTION_WINDOW_TOGGLE_OMNIPRESENT,
    NEOWMAKER_ACTION_WINDOW_TO_NEXT_WORKSPACE,
    NEOWMAKER_ACTION_WINDOW_TO_PREVIOUS_WORKSPACE,

    // Note: Keep these numbered consecutively.
    NEOWMAKER_ACTION_WORKSPACE_1,
    NEOWMAKER_ACTION_WORKSPACE_2,
    NEOWMAKER_ACTION_WORKSPACE_3,
    NEOWMAKER_ACTION_WORKSPACE_4,
    NEOWMAKER_ACTION_WORKSPACE_5,
    NEOWMAKER_ACTION_WORKSPACE_6,
    NEOWMAKER_ACTION_WORKSPACE_7,
    NEOWMAKER_ACTION_WORKSPACE_8,
    NEOWMAKER_ACTION_WORKSPACE_9,
    NEOWMAKER_ACTION_WORKSPACE_10,

    // Note: Keep these numbered consecutively.
    NEOWMAKER_ACTION_WINDOW_TO_WORKSPACE_1,
    NEOWMAKER_ACTION_WINDOW_TO_WORKSPACE_2,
    NEOWMAKER_ACTION_WINDOW_TO_WORKSPACE_3,
    NEOWMAKER_ACTION_WINDOW_TO_WORKSPACE_4,
    NEOWMAKER_ACTION_WINDOW_TO_WORKSPACE_5,
    NEOWMAKER_ACTION_WINDOW_TO_WORKSPACE_6,
    NEOWMAKER_ACTION_WINDOW_TO_WORKSPACE_7,
    NEOWMAKER_ACTION_WINDOW_TO_WORKSPACE_8,
    NEOWMAKER_ACTION_WINDOW_TO_WORKSPACE_9,
    NEOWMAKER_ACTION_WINDOW_TO_WORKSPACE_10,

    NEOWMAKER_ACTION_ROOT_MENU,
    NEOWMAKER_ACTION_WINDOW_LIST,

    NEOWMAKER_ACTION_THEME_LOAD_FROM_FILE,

    NEOWMAKER_ACTION_OUTPUT_MAGNIFY,
    NEOWMAKER_ACTION_OUTPUT_REDUCE,
    NEOWMAKER_ACTION_OUTPUT_SAVE_STATE,

    // Note: Keep these numbered consecutively.
    NEOWMAKER_ACTION_SWITCH_TO_VT1,
    NEOWMAKER_ACTION_SWITCH_TO_VT2,
    NEOWMAKER_ACTION_SWITCH_TO_VT3,
    NEOWMAKER_ACTION_SWITCH_TO_VT4,
    NEOWMAKER_ACTION_SWITCH_TO_VT5,
    NEOWMAKER_ACTION_SWITCH_TO_VT6,
    NEOWMAKER_ACTION_SWITCH_TO_VT7,
    NEOWMAKER_ACTION_SWITCH_TO_VT8,
    NEOWMAKER_ACTION_SWITCH_TO_VT9,
    NEOWMAKER_ACTION_SWITCH_TO_VT10,
    NEOWMAKER_ACTION_SWITCH_TO_VT11,
    NEOWMAKER_ACTION_SWITCH_TO_VT12,

} neowmaker_action_t;

extern const char *neowmaker_action_config_dict_key;

extern const bspl_enum_desc_t neowmaker_action_desc[];

/** Forward declaration: Handle for bound actions. */
typedef struct _neowmaker_action_handle_t neowmaker_action_handle_t;

/**
 * Binds the actions specified in the config dictionary.
 *
 * @param server_ptr
 * @param keybindings_dict_ptr
 * @param add_logo            Whether to add `Logo` to all modifiers.
 *
 * @return A bound action handle, or NULL on error.
 */
neowmaker_action_handle_t *neowmaker_action_bind_keys(
    neowmaker_server_t *server_ptr,
    bspl_dict_t *keybindings_dict_ptr,
    bool add_logo);

/**
 * Unbinds actions previously bound by @ref neowmaker_action_bind_keys.
 *
 * @param handle_ptr
 */
void neowmaker_action_unbind_keys(neowmaker_action_handle_t *handle_ptr);

/**
 * Loads a theme file and applies it: To windows, menus, background, cursor,
 * and through @ref neowmaker_server_t::theme_changed_event to docks & clip.
 *
 * @param server_ptr
 * @param fname_ptr           Theme file, or NULL for the default theme.
 *
 * @return true on success.
 */
bool neowmaker_action_theme_load(
    neowmaker_server_t *server_ptr,
    const char *fname_ptr);

/**
 * Executes the given action on neowmaker.
 *
 * @param server_ptr
 * @param action
 * @param arg_ptr
 */
void neowmaker_action_execute(
    neowmaker_server_t *server_ptr,
    neowmaker_action_t action,
    void *arg_ptr);

/** Unit test set. */
extern const bs_test_set_t   neowmaker_action_test_set;

#ifdef __cplusplus
}  // extern "C"
#endif  // __cplusplus

#endif /* __ACTION_H__ */
/* == End of action.h ====================================================== */

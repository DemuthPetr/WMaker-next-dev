/* ========================================================================= */
/**
 * @file action_item.h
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
#ifndef __NEOWMAKER_ACTION_ITEM_H__
#define __NEOWMAKER_ACTION_ITEM_H__

#include <libbase/libbase.h>
#include <stdbool.h>
#include <stddef.h>

/** Forward declaration: An action-triggering menu item. */
typedef struct _neowmaker_action_item_t neowmaker_action_item_t;

#include "action.h"
#include "server.h"
#include "toolkit/toolkit.h"

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

/** Descriptor for creating a menu item triggering an action. */
typedef struct {
    /** Text for the menu item. */
    const char                *text_ptr;
    /** The action to trigger. */
    neowmaker_action_t          action;
    /** Extra argument for @ref neowmaker_action_execute. */
    char                      *action_arg_ptr;
    /**
     * Where to store the @ref neowmaker_action_item_t, relative to the
     * `dest_ptr` argument of @ref neowmaker_action_item_create_from_desc.
     */
    size_t                    destination_ofs;
} neowmaker_action_item_desc_t;

/**
 * Creates a menu item that triggers a @ref neowmaker_action_t.
 *
 * @param text_ptr
 * @param style_ref_ptr
 * @param action
 * @param action_arg_ptr      Extra argument. Will be duplicated.
 * @param server_ptr
 *
 * @return Pointer to the menu item's handle or NULL on error.
 */
neowmaker_action_item_t *neowmaker_action_item_create(
    const char *text_ptr,
    wlmtk_menu_style_ref_t *style_ref_ptr,
    neowmaker_action_t action,
    const char *action_arg_ptr,
    neowmaker_server_t *server_ptr);

/**
 * Creates a menu item triggering an action item from a descriptor.
 *
 * @param desc_ptr
 * @param dest_ptr
 * @param style_ref_ptr
 * @param server_ptr
 *
 * @return Pointer to the item's handle or NULL on error.
 */
neowmaker_action_item_t *neowmaker_action_item_create_from_desc(
    const neowmaker_action_item_desc_t *desc_ptr,
    void *dest_ptr,
    wlmtk_menu_style_ref_t *style_ref_ptr,
    neowmaker_server_t *server_ptr);

/** @returns pointer to the superclass @ref wlmtk_menu_item_t. */
wlmtk_menu_item_t *neowmaker_action_item_menu_item(
    neowmaker_action_item_t *action_item_ptr);

/**
 * Binds an action to a menu item.
 *
 * @param menu_item_ptr
 * @param action
 * @param action_arg_ptr
 * @param server_ptr
 *
 * @return true on success.
 */
bool neowmaker_menu_item_bind_action(
    wlmtk_menu_item_t* menu_item_ptr,
    neowmaker_action_t action,
    const char *action_arg_ptr,
    neowmaker_server_t *server_ptr);

/** Unit test set. */
extern const bs_test_set_t   neowmaker_action_item_test_set;

#ifdef __cplusplus
}  // extern "C"
#endif  // __cplusplus

#endif /* __NEOWMAKER_ACTION_ITEM_H__ */
/* == End of action_item.h ================================================= */

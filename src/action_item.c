/* ========================================================================= */
/**
 * @file action_item.c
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

#include "action_item.h"

#include <libbase/libbase.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <wayland-server-core.h>

#include "root_menu.h"

/* == Declarations ========================================================= */

/** State of an action item that triggers a @ref neowmaker_action_t. */
struct _neowmaker_action_item_t {
    /** Composed from a menu item. */
    wlmtk_menu_item_t         *menu_item_ptr;

    /** Action to execute when triggered. */
    neowmaker_action_t          action;
    /** Argument for the action. May be NULL. */
    char                      *action_arg_ptr;
    /** Back-link to @ref neowmaker_server_t, for executing the action. */
    neowmaker_server_t          *server_ptr;

    /** Listener for @ref wlmtk_menu_item_events_t::triggered. */
    struct wl_listener        triggered_listener;
    /** Listener for @ref wlmtk_menu_item_events_t::destroy. */
    struct wl_listener        destroy_listener;
};

static void _neowmaker_action_item_destroy(
    neowmaker_action_item_t *action_item_ptr);

static void _neowmaker_action_item_handle_triggered(
    struct wl_listener *listener_ptr,
    void *data_ptr);
static void _neowmaker_action_item_handle_destroy(
    struct wl_listener *listener_ptr,
    void *data_ptr);

/* == Exported methods ===================================================== */

/* ------------------------------------------------------------------------- */
neowmaker_action_item_t *neowmaker_action_item_create(
    const char *text_ptr,
    wlmtk_menu_style_ref_t *style_ref_ptr,
    neowmaker_action_t action,
    const char *action_arg_ptr,
    neowmaker_server_t *server_ptr)
{
    neowmaker_action_item_t *action_item_ptr = logged_calloc(
        1, sizeof(neowmaker_action_item_t));
    if (NULL == action_item_ptr) return NULL;
    action_item_ptr->action = action;
    if (NULL != action_arg_ptr) {
        action_item_ptr->action_arg_ptr = logged_strdup(action_arg_ptr);
        if (NULL == action_item_ptr->action_arg_ptr) {
            _neowmaker_action_item_destroy(action_item_ptr);
            return NULL;
        }
    }
    action_item_ptr->server_ptr = server_ptr;

    action_item_ptr->menu_item_ptr = wlmtk_menu_item_create(style_ref_ptr);
    if (NULL == action_item_ptr->menu_item_ptr) {
        _neowmaker_action_item_destroy(action_item_ptr);
        return NULL;
    }
    wlmtk_util_connect_listener_signal(
        &wlmtk_menu_item_events(action_item_ptr->menu_item_ptr)->triggered,
        &action_item_ptr->triggered_listener,
        _neowmaker_action_item_handle_triggered);
    wlmtk_util_connect_listener_signal(
        &wlmtk_menu_item_events(action_item_ptr->menu_item_ptr)->destroy,
        &action_item_ptr->destroy_listener,
        _neowmaker_action_item_handle_destroy);

    if (!wlmtk_menu_item_set_text(action_item_ptr->menu_item_ptr, text_ptr)) {
        _neowmaker_action_item_destroy(action_item_ptr);
        return NULL;
    }

    return action_item_ptr;
}

/* ------------------------------------------------------------------------- */
neowmaker_action_item_t *neowmaker_action_item_create_from_desc(
    const neowmaker_action_item_desc_t *desc_ptr,
    void *dest_ptr,
    wlmtk_menu_style_ref_t *style_ref_ptr,
    neowmaker_server_t *server_ptr)
{
    neowmaker_action_item_t *action_item_ptr = neowmaker_action_item_create(
        desc_ptr->text_ptr,
        style_ref_ptr,
        desc_ptr->action,
        NULL,
        server_ptr);
    if (NULL == action_item_ptr) return NULL;

    *(neowmaker_action_item_t**)(
        (uint8_t*)dest_ptr + desc_ptr->destination_ofs) = action_item_ptr;
    return action_item_ptr;
}

/* ------------------------------------------------------------------------- */
wlmtk_menu_item_t *neowmaker_action_item_menu_item(
    neowmaker_action_item_t *action_item_ptr)
{
    return action_item_ptr->menu_item_ptr;
}

/* ------------------------------------------------------------------------- */
bool neowmaker_menu_item_bind_action(
    wlmtk_menu_item_t* menu_item_ptr,
    neowmaker_action_t action,
    const char *action_arg_ptr,
    neowmaker_server_t *server_ptr)
{
    neowmaker_action_item_t *action_item_ptr = logged_calloc(
        1, sizeof(neowmaker_action_item_t));
    if (NULL == action_item_ptr) return false;

    action_item_ptr->action = action;
    if (NULL != action_arg_ptr) {
        action_item_ptr->action_arg_ptr = logged_strdup(action_arg_ptr);
        if (NULL == action_item_ptr->action_arg_ptr) {
            _neowmaker_action_item_destroy(action_item_ptr);
            return false;
        }
    }
    action_item_ptr->server_ptr = server_ptr;

    action_item_ptr->menu_item_ptr = BS_ASSERT_NOTNULL(menu_item_ptr);
    wlmtk_util_connect_listener_signal(
        &wlmtk_menu_item_events(menu_item_ptr)->triggered,
        &action_item_ptr->triggered_listener,
        _neowmaker_action_item_handle_triggered);
    wlmtk_util_connect_listener_signal(
        &wlmtk_menu_item_events(menu_item_ptr)->destroy,
        &action_item_ptr->destroy_listener,
        _neowmaker_action_item_handle_destroy);

    return true;
}

/* == Local (static) methods =============================================== */

/* ------------------------------------------------------------------------- */
/** dtor for @ref neowmaker_action_item_t. */
void _neowmaker_action_item_destroy(neowmaker_action_item_t *action_item_ptr)
{
    if (NULL != action_item_ptr->menu_item_ptr) {
        wlmtk_util_disconnect_listener(&action_item_ptr->destroy_listener);
        wlmtk_util_disconnect_listener(&action_item_ptr->triggered_listener);

        wlmtk_menu_item_destroy(action_item_ptr->menu_item_ptr);
        action_item_ptr->menu_item_ptr = NULL;
    }

    if (NULL != action_item_ptr->action_arg_ptr) {
        free(action_item_ptr->action_arg_ptr);
        action_item_ptr->action_arg_ptr = NULL;
    }
    free(action_item_ptr);
}

/* ------------------------------------------------------------------------- */
/** Handles @ref wlmtk_menu_item_events_t::triggered. Triggers the action */
void _neowmaker_action_item_handle_triggered(
    struct wl_listener *listener_ptr,
    __UNUSED__ void *data_ptr)
{
    neowmaker_action_item_t *action_item_ptr = BS_CONTAINER_OF(
        listener_ptr, neowmaker_action_item_t, triggered_listener);

    neowmaker_action_execute(
        action_item_ptr->server_ptr,
        action_item_ptr->action,
        action_item_ptr->action_arg_ptr);

    if (NULL != action_item_ptr->server_ptr->root_menu_ptr) {
        wlmtk_menu_set_open(
            neowmaker_root_menu_menu(action_item_ptr->server_ptr->root_menu_ptr),
            false);
    }
}

/* ------------------------------------------------------------------------- */
/** Handles @ref wlmtk_menu_item_events_t::destroy. Destroy the action item. */
void _neowmaker_action_item_handle_destroy(
    struct wl_listener *listener_ptr,
    __UNUSED__ void *data_ptr)
{
    neowmaker_action_item_t *action_item_ptr = BS_CONTAINER_OF(
        listener_ptr, neowmaker_action_item_t, destroy_listener);

    // Clear the reference to the menu item. It is already being destroyed.
    wlmtk_util_disconnect_listener(&action_item_ptr->destroy_listener);
    wlmtk_util_disconnect_listener(&action_item_ptr->triggered_listener);
    action_item_ptr->menu_item_ptr = NULL;
    _neowmaker_action_item_destroy(action_item_ptr);
}

/* == Unit tests =========================================================== */

static void _neowmaker_action_item_test_create(bs_test_t *test_ptr);
static void _neowmaker_action_item_test_menu_dtor(bs_test_t *test_ptr);
static void _neowmaker_action_item_test_bind(bs_test_t *test_ptr);

/** Test cases for action items. */
static const bs_test_case_t   neowmaker_action_item_test_cases[] = {
    { true, "create", _neowmaker_action_item_test_create },
    { true, "menu_dtor", _neowmaker_action_item_test_menu_dtor },
    { true, "bind", _neowmaker_action_item_test_bind },
    BS_TEST_CASE_SENTINEL()
};

const bs_test_set_t neowmaker_action_item_test_set = BS_TEST_SET(
    true, "action_item", neowmaker_action_item_test_cases);

/** Test data: style for the menu item. */
static const struct wlmtk_menu_style _neowmaker_action_item_menu_style = {};
/** Test data: Descriptor for the action item used in tests. */
static const neowmaker_action_item_desc_t _neowmaker_action_item_desc = {
    "text", 42, NULL, 0
};

/* ------------------------------------------------------------------------- */
/** Tests creation the menu item. */
void _neowmaker_action_item_test_create(bs_test_t *test_ptr)
{
    neowmaker_action_item_t *ai_ptr = NULL;
    neowmaker_server_t server = {};

    struct wlmtk_menu_style *s = wlmtk_menu_style_create();
    *s = _neowmaker_action_item_menu_style;
    BS_TEST_VERIFY_TRUE(
        test_ptr,
        neowmaker_action_item_create_from_desc(
            &_neowmaker_action_item_desc,
            &ai_ptr,
            wlmtk_menu_style_to_ref(s),
            &server));
    BS_TEST_VERIFY_NEQ(test_ptr, NULL, ai_ptr);
    _neowmaker_action_item_destroy(ai_ptr);
    wlmtk_menu_style_ref_release(wlmtk_menu_style_to_ref(s));
}

/* ------------------------------------------------------------------------- */
/** Tests that dtors are called as deisred from the menu. */
void _neowmaker_action_item_test_menu_dtor(bs_test_t *test_ptr)
{
    wlmtk_menu_t *menu_ptr;
    neowmaker_action_item_t *ai_ptr;
    neowmaker_server_t server = {};

    struct wlmtk_menu_style *s = wlmtk_menu_style_create();
    *s = _neowmaker_action_item_menu_style;
    menu_ptr = wlmtk_menu_create(wlmtk_menu_style_to_ref(s));
    BS_TEST_VERIFY_NEQ_OR_RETURN(test_ptr, NULL, menu_ptr);

    ai_ptr = neowmaker_action_item_create_from_desc(
        &_neowmaker_action_item_desc,
        &ai_ptr,
        wlmtk_menu_style_to_ref(s),
        &server);
    BS_TEST_VERIFY_NEQ_OR_RETURN(test_ptr, NULL, ai_ptr);
    wlmtk_menu_add_item(menu_ptr, neowmaker_action_item_menu_item(ai_ptr));

    wlmtk_menu_destroy(menu_ptr);
    wlmtk_menu_style_ref_release(wlmtk_menu_style_to_ref(s));
}

/* ------------------------------------------------------------------------- */
/** Tests that binding works and cleanup leaves no leaks. */
void _neowmaker_action_item_test_bind(bs_test_t *test_ptr)
{
    struct wlmtk_menu_style *s = wlmtk_menu_style_create();
    *s = _neowmaker_action_item_menu_style;
    wlmtk_menu_item_t *menu_item_ptr = wlmtk_menu_item_create(
        wlmtk_menu_style_to_ref(s));

    BS_TEST_VERIFY_NEQ_OR_RETURN(test_ptr, NULL, menu_item_ptr);
    BS_TEST_VERIFY_TRUE(
        test_ptr,
        neowmaker_menu_item_bind_action(menu_item_ptr, 42, 0, NULL));
    wlmtk_menu_item_destroy(menu_item_ptr);
    wlmtk_menu_style_ref_release(wlmtk_menu_style_to_ref(s));
}

/* == End of action_item.c ================================================= */

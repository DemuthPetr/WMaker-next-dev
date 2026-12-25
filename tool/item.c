/* ========================================================================= */
/**
 * @file item.c
 *
 * @copyright
 * Copyright (c) 2026 Philipp Kaeser (kaeser@gubbe.ch)
 * Copyright (c) 2026 Google LLC and Philipp Kaeser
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

#include "item.h"

#include <stdlib.h>
#include <string.h>
#include <libbase/libbase.h>
#include <libbase/plist.h>

/* == Declarations ========================================================= */

/** Abstract definition of a menu item. Can hold a submenu, or a file item. */
struct neowmtool_item {
    /** To prevent duplicate entries. Node of @ref neowmtool_menu::tree_ptr. */
    bs_avltree_node_t         avlnode;
    /** Item of @ref neowmtool_menu::items. */
    bs_dllist_node_t          dlnode;
    /** Key used for @ref neowmtool_menu::tree_ptr. */
    const char                *key_ptr;
    /** Item title, used for sorting in the double-linked list. */
    const char                *title_ptr;
    /** Dtor for this item. */
    void (*destroy)(struct neowmtool_item *item_ptr);
    /** Constructs an array from this item. */
    bspl_array_t *(*create_array)(struct neowmtool_item *item_ptr);
};

/** Menu item: A menu. */
struct neowmtool_menu {
    /** Parent class: An item. */
    struct neowmtool_item       menu_item;
    /** To disambiguate duplicate entries, and to lookup by key. */
    bs_avltree_t              *tree_ptr;
    /** Items, through @ref neowmtool_item::dlnode. Defines the order. */
    bs_dllist_t               items;
    /** The menu's title. */
    bspl_string_t             *title_ptr;
};

/** Menu item. */
struct neowmtool_entry {
    /** Parent class: An item. */
    struct neowmtool_item       menu_item;
    /** Plist array describing the item: (Title, Action, ...). */
    bspl_array_t              *array_ptr;
    /** Duplicate of the lookup key to use. To take ownership.*/
    char                      *key_ptr;
};

static void _neowmtool_item_destroy_dlnode(
    bs_dllist_node_t *dlnode_ptr,
    void *ud_ptr);
static int _neowmtool_item_cmp(
    const bs_avltree_node_t *node_ptr,
    const void *key_ptr);
static int _neowmtool_item_dlnode_cmp(
    const bs_dllist_node_t *n1,
    const bs_dllist_node_t *n2);
static bool _neowmtool_item_dlnode_add_to_array(
    bs_dllist_node_t *dlnode_ptr,
    void *ud_ptr);

static void _neowmtool_menu_destroy_item(struct neowmtool_item *item_ptr);
static bspl_array_t *_neowmtool_menu_create_array(
    struct neowmtool_item *item_ptr);

static void _neowmtool_entry_destroy(struct neowmtool_item *item_ptr);
static bspl_array_t *_neowmtool_entry_create_array(
    struct neowmtool_item *item_ptr);

/* == Exported methods ===================================================== */

/* ------------------------------------------------------------------------- */
void neowmtool_item_destroy(struct neowmtool_item *item_ptr)
{
    item_ptr->destroy(item_ptr);
}

/* ------------------------------------------------------------------------- */
bspl_array_t *neowmtool_item_create_array(struct neowmtool_item *item_ptr)
{
    return item_ptr->create_array(item_ptr);
}

/* ------------------------------------------------------------------------- */
struct neowmtool_menu *neowmtool_menu_create(const char *title_ptr)
{
    struct neowmtool_menu *menu_ptr = logged_calloc(1, sizeof(*menu_ptr));
    if (NULL == menu_ptr) return NULL;
    menu_ptr->menu_item.destroy = _neowmtool_menu_destroy_item;
    menu_ptr->menu_item.create_array = _neowmtool_menu_create_array;

    menu_ptr->tree_ptr = bs_avltree_create(_neowmtool_item_cmp, NULL);
    if (NULL == menu_ptr->tree_ptr) {
        neowmtool_item_destroy(&menu_ptr->menu_item);
        return NULL;
    }

    menu_ptr->title_ptr = bspl_string_create(title_ptr);
    if (NULL == menu_ptr->title_ptr) {
        neowmtool_item_destroy(&menu_ptr->menu_item);
        return NULL;
    }
    menu_ptr->menu_item.key_ptr = bspl_string_value(menu_ptr->title_ptr);
    menu_ptr->menu_item.title_ptr = bspl_string_value(menu_ptr->title_ptr);

    return menu_ptr;
}

/* ------------------------------------------------------------------------- */
struct neowmtool_item *neowmtool_item_from_menu(struct neowmtool_menu *menu_ptr)
{
    return &menu_ptr->menu_item;
}

/* ------------------------------------------------------------------------- */
/** Adds an item to the menu. */
bool neowmtool_menu_add_item(
    struct neowmtool_menu *menu_ptr,
    struct neowmtool_item *item_ptr)
{
    if (!bs_avltree_insert(menu_ptr->tree_ptr,
                           item_ptr->key_ptr,
                           &item_ptr->avlnode,
                           false)) return false;
    bs_dllist_push_back(&menu_ptr->items, &item_ptr->dlnode);
    return true;
}

/* ------------------------------------------------------------------------- */
/** Returns a submenu for key, if it exists. If not, create it. */
struct neowmtool_menu *neowmtool_menu_get_or_create_submenu(
    struct neowmtool_menu *menu_ptr,
    const void *key_ptr)
{
    bs_avltree_node_t *a_ptr = bs_avltree_lookup(menu_ptr->tree_ptr, key_ptr);
    if (NULL != a_ptr) {
        return BS_CONTAINER_OF(a_ptr, struct neowmtool_menu, menu_item.avlnode);
    }

    struct neowmtool_menu *submenu_ptr = neowmtool_menu_create(key_ptr);
    if (NULL == submenu_ptr) return NULL;

    if (!neowmtool_menu_add_item(menu_ptr, &submenu_ptr->menu_item)) {
        bs_log(BS_ERROR, "Failed to add category \"%s\"",
               (const char*)key_ptr);
        neowmtool_item_destroy(&submenu_ptr->menu_item);
        return NULL;
    }

    return submenu_ptr;
}

/* ------------------------------------------------------------------------- */
struct neowmtool_item *neowmtool_file_action_create(
    const char *title_ptr,
    const char *action_ptr,
    const char *resolved_path_ptr)
{
    const char *args[4] = {
        [0] = title_ptr,
        [1] = action_ptr,
        [2] = resolved_path_ptr,
        [3] = NULL
    };
    return neowmtool_entry_create(resolved_path_ptr, args);
}

/* ------------------------------------------------------------------------- */
struct neowmtool_item *neowmtool_entry_create(
    const char *key_ptr,
    const char **args_ptr)
{
    if (NULL == args_ptr || NULL == *args_ptr) return NULL;

    struct neowmtool_entry *entry_ptr = logged_calloc(1, sizeof(*entry_ptr));
    if (NULL == entry_ptr) return NULL;
    entry_ptr->menu_item.destroy = _neowmtool_entry_destroy;
    entry_ptr->menu_item.create_array = _neowmtool_entry_create_array;

    entry_ptr->array_ptr = bspl_array_create();
    if (NULL == entry_ptr->array_ptr) goto error;

    for (const char **i_pp = args_ptr; NULL != *i_pp; ++i_pp) {
        bspl_string_t *s = bspl_string_create(*i_pp);
        if (NULL == s) goto error;
        if (!bspl_array_push_back(entry_ptr->array_ptr,
                                  bspl_object_from_string(s))) goto error;
        if (*i_pp == *args_ptr) {
            entry_ptr->menu_item.title_ptr = bspl_string_value(s);
        }
        if (key_ptr == *i_pp) {
            entry_ptr->menu_item.key_ptr = bspl_string_value(s);
        }
        bspl_string_unref(s);
    }

    if (NULL == entry_ptr->menu_item.key_ptr) {
        entry_ptr->key_ptr = logged_strdup(key_ptr);
        if (NULL == entry_ptr->key_ptr) goto error;
        entry_ptr->menu_item.key_ptr = entry_ptr->key_ptr;
    }

    return &entry_ptr->menu_item;

error:
    _neowmtool_entry_destroy(&entry_ptr->menu_item);
    return NULL;
}

/* == Local (static) methods =============================================== */

/* ------------------------------------------------------------------------- */
/** Callback for bs_dllist_each(), destroy the item at `dlnode_ptr`. */
void _neowmtool_item_destroy_dlnode(
    bs_dllist_node_t *dlnode_ptr,
    __UNUSED__ void *ud_ptr)
{
    struct neowmtool_item *item_ptr = BS_CONTAINER_OF(
        dlnode_ptr, struct neowmtool_item, dlnode);
    item_ptr->destroy(item_ptr);
}

/* ------------------------------------------------------------------------- */
/** Comparator for the AVL tree. */
int _neowmtool_item_cmp(
    const bs_avltree_node_t *node_ptr,
    const void *key_ptr)
{
    struct neowmtool_item *item_ptr = BS_CONTAINER_OF(
        node_ptr, struct neowmtool_item, avlnode);
    return strcmp(item_ptr->key_ptr, key_ptr);
}

/* ------------------------------------------------------------------------- */
/** Comparator for the double-linked list. */
int _neowmtool_item_dlnode_cmp(
    const bs_dllist_node_t *n1,
    const bs_dllist_node_t *n2)
{
    struct neowmtool_item *i1 = BS_CONTAINER_OF(n1, struct neowmtool_item, dlnode);
    struct neowmtool_item *i2 = BS_CONTAINER_OF(n2, struct neowmtool_item, dlnode);
    return strcmp(i1->title_ptr, i2->title_ptr);
}

/* ------------------------------------------------------------------------- */
/** Creates array from item at `dlnode_ptr` and adds to array at `ud_ptr`. */
bool _neowmtool_item_dlnode_add_to_array(
    bs_dllist_node_t *dlnode_ptr,
    void *ud_ptr)
{
    struct neowmtool_item *item_ptr = BS_CONTAINER_OF(
        dlnode_ptr, struct neowmtool_item, dlnode);
    bspl_array_t *parent_array_ptr = ud_ptr;

    bspl_array_t *array_ptr = item_ptr->create_array(item_ptr);
    if (NULL == array_ptr) return false;

    bspl_array_push_back(parent_array_ptr, bspl_object_from_array(array_ptr));
    bspl_array_unref(array_ptr);
    return true;
}

/* ------------------------------------------------------------------------- */
/** Implements @ref neowmtool_item::destroy. */
void _neowmtool_menu_destroy_item(struct neowmtool_item *item_ptr)
{
    struct neowmtool_menu *menu_ptr = BS_CONTAINER_OF(
        item_ptr, struct neowmtool_menu, menu_item);

    if (NULL != menu_ptr->title_ptr) {
        bspl_string_unref(menu_ptr->title_ptr);
        menu_ptr->title_ptr = NULL;
    }

    if (NULL != menu_ptr->tree_ptr) {
        bs_avltree_destroy(menu_ptr->tree_ptr);
        menu_ptr->tree_ptr = NULL;
    }

    bs_dllist_for_each(&menu_ptr->items, _neowmtool_item_destroy_dlnode, NULL);
    free(menu_ptr);
}

/* ------------------------------------------------------------------------- */
/**
 * Creates a plist array representing the menu and it's items.
 *
 * @note The menu's items will be sorted, meaning: will change order.
 *
 * @param item_ptr
 *
 * @return the plist array, or NULL on error.
 */
bspl_array_t *_neowmtool_menu_create_array(struct neowmtool_item *item_ptr)
{
    struct neowmtool_menu *menu_ptr = BS_CONTAINER_OF(
        item_ptr, struct neowmtool_menu, menu_item);

    bspl_array_t *array_ptr = bspl_array_create();
    if (NULL == array_ptr) return NULL;

    bspl_array_push_back(
        array_ptr, bspl_object_from_string(menu_ptr->title_ptr));
    bs_dllist_sort(&menu_ptr->items, _neowmtool_item_dlnode_cmp);
    if (bs_dllist_all(
            &menu_ptr->items,
            _neowmtool_item_dlnode_add_to_array,
            array_ptr)) return array_ptr;

    bs_log(BS_ERROR, "Failed to create plist array from menu \"%s\"",
           bspl_string_value(menu_ptr->title_ptr));
    bspl_array_unref(array_ptr);
    return NULL;
}

/* ------------------------------------------------------------------------- */
/** Implements @ref neowmtool_item::destroy. Dtor for the entry. */
void _neowmtool_entry_destroy(struct neowmtool_item *item_ptr)
{
    struct neowmtool_entry *entry_ptr = BS_CONTAINER_OF(
        item_ptr, struct neowmtool_entry, menu_item);

    if (NULL != entry_ptr->array_ptr) {
        bspl_array_unref(entry_ptr->array_ptr);
        entry_ptr->array_ptr = NULL;
    }

    if (NULL != entry_ptr->key_ptr) {
        free(entry_ptr->key_ptr);
        entry_ptr->key_ptr = NULL;
    }

    free(entry_ptr);
}

/* ------------------------------------------------------------------------- */
/** @return A plist array for the entry, or NULL on error. */
bspl_array_t *_neowmtool_entry_create_array(
    struct neowmtool_item *item_ptr)
{
    struct neowmtool_entry *entry_ptr = BS_CONTAINER_OF(
        item_ptr, struct neowmtool_entry, menu_item);
    return bspl_array_ref(entry_ptr->array_ptr);

}

/* == Unit Tests =========================================================== */

static void _neowmaker_item_test_create(bs_test_t *test_ptr);
static void _neowmaker_item_test_array(bs_test_t *test_ptr);

/** Test cases for the menu item classes. */
static const bs_test_case_t   _neowmtool_item_test_cases[] = {
    { true, "create", _neowmaker_item_test_create },
    { true, "array", _neowmaker_item_test_array },
    BS_TEST_CASE_SENTINEL(),
};

const bs_test_set_t           neowmtool_item_test_set = BS_TEST_SET(
    true, "item", _neowmtool_item_test_cases);

/* ------------------------------------------------------------------------- */
/** Tests item creation and destruction. */
void _neowmaker_item_test_create(bs_test_t *test_ptr)
{
    struct neowmtool_menu *menu_ptr = neowmtool_menu_create("Menu");
    BS_TEST_VERIFY_NEQ_OR_RETURN(test_ptr, NULL, menu_ptr);

    struct neowmtool_menu *submenu_ptr = neowmtool_menu_get_or_create_submenu(
        menu_ptr, "Submenu");
    BS_TEST_VERIFY_NEQ_OR_RETURN(test_ptr, NULL, submenu_ptr);
    // Second "get_or_create" must return the same.
    BS_TEST_VERIFY_EQ(
        test_ptr,
        submenu_ptr,
        neowmtool_menu_get_or_create_submenu(menu_ptr, "Submenu"));

    struct neowmtool_item *item_ptr = neowmtool_file_action_create("a", "b", "c");
    BS_TEST_VERIFY_NEQ_OR_RETURN(test_ptr, NULL, item_ptr);
    BS_TEST_VERIFY_TRUE(test_ptr, neowmtool_menu_add_item(menu_ptr, item_ptr));

    // Second addition with same "file" must fail.
    item_ptr = neowmtool_file_action_create("x", "y", "c");
    BS_TEST_VERIFY_FALSE_OR_RETURN(
        test_ptr, neowmtool_menu_add_item(menu_ptr, item_ptr));
    neowmtool_item_destroy(item_ptr);

    neowmtool_item_destroy(neowmtool_item_from_menu(menu_ptr));
}

/* ------------------------------------------------------------------------- */
/** Tests plist array creation. */
void _neowmaker_item_test_array(bs_test_t *test_ptr)
{
    struct neowmtool_menu *m = neowmtool_menu_create("Menu");
    BS_TEST_VERIFY_NEQ_OR_RETURN(test_ptr, NULL, m);
    struct neowmtool_item *i0 = neowmtool_file_action_create("a0", "b0", "c0");
    BS_TEST_VERIFY_NEQ_OR_RETURN(test_ptr, NULL, i0);
    struct neowmtool_item *i1 = neowmtool_file_action_create("a1", "b1", "c1");
    BS_TEST_VERIFY_NEQ_OR_RETURN(test_ptr, NULL, i1);

    BS_TEST_VERIFY_TRUE(test_ptr, neowmtool_menu_add_item(m, i0));
    BS_TEST_VERIFY_TRUE(test_ptr, neowmtool_menu_add_item(m, i1));

    bspl_array_t *a = neowmtool_item_create_array(neowmtool_item_from_menu(m));
    BS_TEST_VERIFY_NEQ_OR_RETURN(test_ptr, NULL, a);

    BS_TEST_VERIFY_STREQ(test_ptr, "Menu", bspl_array_string_value_at(a, 0));
    bspl_array_t *ai = bspl_array_from_object(bspl_array_at(a, 1));
    BS_TEST_VERIFY_NEQ_OR_RETURN(test_ptr, NULL, ai);
    BS_TEST_VERIFY_STREQ(test_ptr, "a0", bspl_array_string_value_at(ai, 0));
    BS_TEST_VERIFY_STREQ(test_ptr, "b0", bspl_array_string_value_at(ai, 1));
    BS_TEST_VERIFY_STREQ(test_ptr, "c0", bspl_array_string_value_at(ai, 2));
    ai = bspl_array_from_object(bspl_array_at(a, 2));
    BS_TEST_VERIFY_NEQ_OR_RETURN(test_ptr, NULL, ai);
    BS_TEST_VERIFY_STREQ(test_ptr, "a1", bspl_array_string_value_at(ai, 0));
    BS_TEST_VERIFY_STREQ(test_ptr, "b1", bspl_array_string_value_at(ai, 1));
    BS_TEST_VERIFY_STREQ(test_ptr, "c1", bspl_array_string_value_at(ai, 2));
    bspl_array_unref(a);

    neowmtool_item_destroy(neowmtool_item_from_menu(m));
}

/* == End of item.c ======================================================== */

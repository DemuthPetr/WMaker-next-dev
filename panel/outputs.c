// wmaker-next-outputs: Prints the compositor's displays as JSON, through
// wlr-output-management. The settings tool uses it for the display modes
// and the current arrangement, which Qt doesn't tell.
//
//   [{"name": "DP-1", "description": "...", "make": "...", "model": "...",
//     "serial": "...", "enabled": true, "x": 0, "y": 0, "transform": 0,
//     "scale": 1.0, "width_mm": 600, "height_mm": 340,
//     "modes": [{"width": 2560, "height": 1440, "refresh": 59951,
//                "preferred": true, "current": true}, ...]}, ...]
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wayland-client.h>

#include "wlr-output-management-unstable-v1-client-protocol.h"

struct mode {
    struct zwlr_output_mode_v1 *mode;
    int width, height, refresh;
    bool preferred;
    struct mode *next;
};

struct head {
    char *name, *description, *make, *model, *serial;
    bool enabled;
    int x, y, transform, width_mm, height_mm;
    double scale;
    struct zwlr_output_mode_v1 *current;
    struct mode *modes;
    struct head *next;
};

static struct zwlr_output_manager_v1 *manager;
static struct head *heads;
static bool done;

static void set_str(char **dest, const char *s) {
    free(*dest);
    *dest = strdup(s);
}

static void mode_size(void *data, struct zwlr_output_mode_v1 *m, int32_t w, int32_t h) {
    struct mode *mode = data;
    mode->width = w;
    mode->height = h;
}
static void mode_refresh(void *data, struct zwlr_output_mode_v1 *m, int32_t r) {
    ((struct mode *)data)->refresh = r;
}
static void mode_preferred(void *data, struct zwlr_output_mode_v1 *m) {
    ((struct mode *)data)->preferred = true;
}
static void mode_finished(void *data, struct zwlr_output_mode_v1 *m) {}
static const struct zwlr_output_mode_v1_listener mode_listener = {
    mode_size, mode_refresh, mode_preferred, mode_finished,
};

static void head_name(void *d, struct zwlr_output_head_v1 *h, const char *s) {
    set_str(&((struct head *)d)->name, s);
}
static void head_description(void *d, struct zwlr_output_head_v1 *h, const char *s) {
    set_str(&((struct head *)d)->description, s);
}
static void head_physical_size(void *d, struct zwlr_output_head_v1 *h, int32_t w, int32_t hh) {
    ((struct head *)d)->width_mm = w;
    ((struct head *)d)->height_mm = hh;
}
static void head_mode(void *d, struct zwlr_output_head_v1 *h, struct zwlr_output_mode_v1 *m) {
    struct head *head = d;
    struct mode *mode = calloc(1, sizeof(*mode));
    mode->mode = m;
    // Keep the compositor's order: Append.
    struct mode **p = &head->modes;
    while (*p) p = &(*p)->next;
    *p = mode;
    zwlr_output_mode_v1_add_listener(m, &mode_listener, mode);
}
static void head_enabled(void *d, struct zwlr_output_head_v1 *h, int32_t e) {
    ((struct head *)d)->enabled = e;
}
static void head_current_mode(void *d, struct zwlr_output_head_v1 *h, struct zwlr_output_mode_v1 *m) {
    ((struct head *)d)->current = m;
}
static void head_position(void *d, struct zwlr_output_head_v1 *h, int32_t x, int32_t y) {
    ((struct head *)d)->x = x;
    ((struct head *)d)->y = y;
}
static void head_transform(void *d, struct zwlr_output_head_v1 *h, int32_t t) {
    ((struct head *)d)->transform = t;
}
static void head_scale(void *d, struct zwlr_output_head_v1 *h, wl_fixed_t s) {
    ((struct head *)d)->scale = wl_fixed_to_double(s);
}
static void head_finished(void *d, struct zwlr_output_head_v1 *h) {}
static void head_make(void *d, struct zwlr_output_head_v1 *h, const char *s) {
    set_str(&((struct head *)d)->make, s);
}
static void head_model(void *d, struct zwlr_output_head_v1 *h, const char *s) {
    set_str(&((struct head *)d)->model, s);
}
static void head_serial(void *d, struct zwlr_output_head_v1 *h, const char *s) {
    set_str(&((struct head *)d)->serial, s);
}
static void head_adaptive_sync(void *d, struct zwlr_output_head_v1 *h, uint32_t s) {}
static const struct zwlr_output_head_v1_listener head_listener = {
    head_name, head_description, head_physical_size, head_mode, head_enabled,
    head_current_mode, head_position, head_transform, head_scale, head_finished,
    head_make, head_model, head_serial, head_adaptive_sync,
};

static void manager_head(void *d, struct zwlr_output_manager_v1 *m, struct zwlr_output_head_v1 *h) {
    struct head *head = calloc(1, sizeof(*head));
    head->scale = 1.0;
    struct head **p = &heads;
    while (*p) p = &(*p)->next;
    *p = head;
    zwlr_output_head_v1_add_listener(h, &head_listener, head);
}
static void manager_done(void *d, struct zwlr_output_manager_v1 *m, uint32_t serial) {
    done = true;
}
static void manager_finished(void *d, struct zwlr_output_manager_v1 *m) {}
static const struct zwlr_output_manager_v1_listener manager_listener = {
    manager_head, manager_done, manager_finished,
};

static void registry_global(void *d, struct wl_registry *r, uint32_t name,
                            const char *iface, uint32_t version) {
    if (0 == strcmp(iface, zwlr_output_manager_v1_interface.name)) {
        manager = wl_registry_bind(r, name, &zwlr_output_manager_v1_interface,
                                   version < 4 ? version : 4);
        zwlr_output_manager_v1_add_listener(manager, &manager_listener, NULL);
    }
}
static void registry_remove(void *d, struct wl_registry *r, uint32_t name) {}
static const struct wl_registry_listener registry_listener = {
    registry_global, registry_remove,
};

// JSON string, escaped.
static void json_str(const char *s) {
    putchar('"');
    for (; s && *s; ++s) {
        unsigned char c = (unsigned char)*s;
        if ('"' == c || '\\' == c) printf("\\%c", c);
        else if (c < 0x20) printf("\\u%04x", c);
        else putchar(c);
    }
    putchar('"');
}

int main(void) {
    struct wl_display *display = wl_display_connect(NULL);
    if (!display) {
        fprintf(stderr, "wmaker-next-outputs: cannot connect to the Wayland display\n");
        return 1;
    }
    wl_registry_add_listener(wl_display_get_registry(display), &registry_listener, NULL);
    wl_display_roundtrip(display);
    if (!manager) {
        fprintf(stderr, "wmaker-next-outputs: no wlr-output-management\n");
        return 2;
    }
    while (!done && wl_display_dispatch(display) != -1) {}
    wl_display_roundtrip(display);   // The modes' events.

    printf("[");
    for (struct head *h = heads; h; h = h->next) {
        printf("%s\n {\"name\": ", h == heads ? "" : ",");
        json_str(h->name);
        printf(", \"description\": "); json_str(h->description);
        printf(", \"make\": "); json_str(h->make);
        printf(", \"model\": "); json_str(h->model);
        printf(", \"serial\": "); json_str(h->serial);
        printf(", \"enabled\": %s, \"x\": %d, \"y\": %d, \"transform\": %d, \"scale\": %g,"
               " \"width_mm\": %d, \"height_mm\": %d, \"modes\": [",
               h->enabled ? "true" : "false", h->x, h->y, h->transform, h->scale,
               h->width_mm, h->height_mm);
        for (struct mode *m = h->modes; m; m = m->next) {
            printf("%s{\"width\": %d, \"height\": %d, \"refresh\": %d, \"preferred\": %s, \"current\": %s}",
                   m == h->modes ? "" : ", ", m->width, m->height, m->refresh,
                   m->preferred ? "true" : "false", m->mode == h->current ? "true" : "false");
        }
        printf("]}");
    }
    printf("\n]\n");
    wl_display_disconnect(display);
    return 0;
}

// wmaker-next-screenshot: Saves a screenshot as PNG, through wlr-screencopy.
//
//   wmaker-next-screenshot [--output NAME] [--region] [--delay SECONDS] [FILE]
//
// Without --output, all displays are captured, arranged as in the layout.
// --region lets you drag a rectangle first (wmaker-next-panel --select-region).
// FILE defaults to ~/Pictures/Screenshots/Screenshot_YYYY-MM-DD_HH-MM-SS.png
// (XDG_PICTURES_DIR). Prints the file's path, and notifies (notify-send).
#define _GNU_SOURCE
#include <cairo.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <wayland-client.h>

#include "wlr-screencopy-unstable-v1-client-protocol.h"
#include "xdg-output-unstable-v1-client-protocol.h"

struct output {
    struct wl_output *wl_output;
    struct zxdg_output_v1 *xdg_output;
    char *name;
    int x, y, width, height;             // Logical, in the layout.
    int transform;
    // The capture.
    struct zwlr_screencopy_frame_v1 *frame;
    uint32_t format, buf_width, buf_height, stride;
    uint32_t flags;
    void *data;
    struct wl_buffer *buffer;
    bool have_buffer_info, done, failed;
    struct output *next;
};

static struct wl_shm *shm;
static struct zwlr_screencopy_manager_v1 *screencopy;
static struct zxdg_output_manager_v1 *xdg_output_manager;
static struct output *outputs;

// -- xdg-output: Logical position, size and name. ------------------------------
static void xo_position(void *d, struct zxdg_output_v1 *o, int32_t x, int32_t y) {
    ((struct output *)d)->x = x; ((struct output *)d)->y = y;
}
static void xo_size(void *d, struct zxdg_output_v1 *o, int32_t w, int32_t h) {
    ((struct output *)d)->width = w; ((struct output *)d)->height = h;
}
static void xo_done(void *d, struct zxdg_output_v1 *o) {}
static void xo_name(void *d, struct zxdg_output_v1 *o, const char *name) {
    struct output *out = d;
    free(out->name);
    out->name = strdup(name);
}
static void xo_description(void *d, struct zxdg_output_v1 *o, const char *s) {}
static const struct zxdg_output_v1_listener xo_listener = {
    xo_position, xo_size, xo_done, xo_name, xo_description,
};

// -- wl_output: The transform. --------------------------------------------------
static void wo_geometry(void *d, struct wl_output *o, int32_t x, int32_t y, int32_t pw, int32_t ph,
                        int32_t subpixel, const char *make, const char *model, int32_t transform) {
    ((struct output *)d)->transform = transform;
}
static void wo_mode(void *d, struct wl_output *o, uint32_t f, int32_t w, int32_t h, int32_t r) {}
static void wo_done(void *d, struct wl_output *o) {}
static void wo_scale(void *d, struct wl_output *o, int32_t s) {}
static void wo_name(void *d, struct wl_output *o, const char *name) {
    struct output *out = d;
    if (!out->name) out->name = strdup(name);
}
static void wo_description(void *d, struct wl_output *o, const char *s) {}
static const struct wl_output_listener wo_listener = {
    wo_geometry, wo_mode, wo_done, wo_scale, wo_name, wo_description,
};

// -- Screencopy -----------------------------------------------------------------
static void f_buffer(void *d, struct zwlr_screencopy_frame_v1 *f, uint32_t format,
                     uint32_t w, uint32_t h, uint32_t stride) {
    struct output *o = d;
    o->format = format; o->buf_width = w; o->buf_height = h; o->stride = stride;
    o->have_buffer_info = true;
}
static void f_flags(void *d, struct zwlr_screencopy_frame_v1 *f, uint32_t flags) {
    ((struct output *)d)->flags = flags;
}
static void f_ready(void *d, struct zwlr_screencopy_frame_v1 *f, uint32_t a, uint32_t b, uint32_t c) {
    ((struct output *)d)->done = true;
}
static void f_failed(void *d, struct zwlr_screencopy_frame_v1 *f) {
    ((struct output *)d)->failed = true;
}
static void f_damage(void *d, struct zwlr_screencopy_frame_v1 *f, uint32_t x, uint32_t y,
                     uint32_t w, uint32_t h) {}
static void f_linux_dmabuf(void *d, struct zwlr_screencopy_frame_v1 *f, uint32_t fo,
                           uint32_t w, uint32_t h) {}
static void f_buffer_done(void *d, struct zwlr_screencopy_frame_v1 *f) {}
static const struct zwlr_screencopy_frame_v1_listener frame_listener = {
    f_buffer, f_flags, f_ready, f_failed, f_damage, f_linux_dmabuf, f_buffer_done,
};

static void registry_global(void *d, struct wl_registry *r, uint32_t name, const char *iface,
                            uint32_t version) {
    if (!strcmp(iface, wl_shm_interface.name)) {
        shm = wl_registry_bind(r, name, &wl_shm_interface, 1);
    } else if (!strcmp(iface, zwlr_screencopy_manager_v1_interface.name)) {
        screencopy = wl_registry_bind(r, name, &zwlr_screencopy_manager_v1_interface, 1);
    } else if (!strcmp(iface, zxdg_output_manager_v1_interface.name)) {
        xdg_output_manager = wl_registry_bind(r, name, &zxdg_output_manager_v1_interface,
                                              version < 3 ? version : 3);
    } else if (!strcmp(iface, wl_output_interface.name)) {
        struct output *o = calloc(1, sizeof(*o));
        o->wl_output = wl_registry_bind(r, name, &wl_output_interface, version < 4 ? version : 4);
        wl_output_add_listener(o->wl_output, &wo_listener, o);
        struct output **p = &outputs;
        while (*p) p = &(*p)->next;
        *p = o;
    }
}
static void registry_remove(void *d, struct wl_registry *r, uint32_t name) {}
static const struct wl_registry_listener registry_listener = { registry_global, registry_remove };

static bool capture(struct wl_display *display, struct output *o) {
    o->frame = zwlr_screencopy_manager_v1_capture_output(screencopy, 0, o->wl_output);
    zwlr_screencopy_frame_v1_add_listener(o->frame, &frame_listener, o);
    while (!o->have_buffer_info && !o->failed && wl_display_dispatch(display) != -1) {}
    if (o->failed) return false;
    size_t size = (size_t)o->stride * o->buf_height;
    int fd = memfd_create("wmaker-next-screenshot", MFD_CLOEXEC);
    if (fd < 0 || ftruncate(fd, size) < 0) return false;
    o->data = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (MAP_FAILED == o->data) return false;
    struct wl_shm_pool *pool = wl_shm_create_pool(shm, fd, size);
    o->buffer = wl_shm_pool_create_buffer(pool, 0, o->buf_width, o->buf_height, o->stride, o->format);
    wl_shm_pool_destroy(pool);
    close(fd);
    zwlr_screencopy_frame_v1_copy(o->frame, o->buffer);
    while (!o->done && !o->failed && wl_display_dispatch(display) != -1) {}
    return o->done;
}

// Draws an output's capture into its logical rectangle, scaled by k: Undoes
// the output's rotation and y-inversion.
static void draw_output(cairo_t *cr, struct output *o, double k, int ox, int oy) {
    // XRGB/ARGB8888 match cairo's native-endian ARGB32 layout.
    cairo_surface_t *s = cairo_image_surface_create_for_data(
        o->data, CAIRO_FORMAT_RGB24, o->buf_width, o->buf_height, o->stride);
    cairo_save(cr);
    cairo_translate(cr, (o->x - ox) * k, (o->y - oy) * k);
    double w = o->width * k, h = o->height * k;   // Target, logical orientation.
    cairo_rectangle(cr, 0, 0, w, h);
    cairo_clip(cr);
    int t = o->transform & 3;                     // Ignores the flipped variants.
    double bw = o->buf_width, bh = o->buf_height;
    // Map the buffer onto the target: Rotate back, then scale to fit.
    cairo_translate(cr, w / 2, h / 2);
    cairo_rotate(cr, -t * M_PI / 2);
    if (t & 1) cairo_scale(cr, h / bw, w / bh); else cairo_scale(cr, w / bw, h / bh);
    if (o->flags & ZWLR_SCREENCOPY_FRAME_V1_FLAGS_Y_INVERT) cairo_scale(cr, 1, -1);
    cairo_translate(cr, -bw / 2, -bh / 2);
    cairo_set_source_surface(cr, s, 0, 0);
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
    cairo_paint(cr);
    cairo_restore(cr);
    cairo_surface_destroy(s);
}

static char *pictures_dir(void) {
    const char *home = getenv("HOME");
    char path[4096], line[4096];
    snprintf(path, sizeof(path), "%s/.config/user-dirs.dirs",
             getenv("XDG_CONFIG_HOME") ? "" : home);
    if (getenv("XDG_CONFIG_HOME")) snprintf(path, sizeof(path), "%s/user-dirs.dirs", getenv("XDG_CONFIG_HOME"));
    FILE *f = fopen(path, "r");
    char *dir = NULL;
    while (f && fgets(line, sizeof(line), f)) {
        if (strncmp(line, "XDG_PICTURES_DIR=\"", 18)) continue;
        char *v = line + 18, *end = strchr(v, '"');
        if (!end) break;
        *end = '\0';
        if (!strncmp(v, "$HOME", 5)) asprintf(&dir, "%s%s", home, v + 5);
        else dir = strdup(v);
        break;
    }
    if (f) fclose(f);
    if (!dir) asprintf(&dir, "%s/Pictures", home);
    return dir;
}

static int usage(void) {
    fprintf(stderr, "Usage: wmaker-next-screenshot [--output NAME] [--region] [--delay SECONDS] [FILE]\n");
    return 2;
}

int main(int argc, char **argv) {
    const char *only = NULL, *file = NULL;
    bool region = false;
    int delay = 0;
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--output") && i + 1 < argc) only = argv[++i];
        else if (!strcmp(argv[i], "--region")) region = true;
        else if (!strcmp(argv[i], "--delay") && i + 1 < argc) delay = atoi(argv[++i]);
        else if (argv[i][0] == '-') return usage();
        else file = argv[i];
    }

    // The region first: The selection overlay must be gone before the capture.
    int rx = 0, ry = 0, rw = 0, rh = 0;
    if (region) {
        FILE *p = popen("wmaker-next-panel --select-region", "r");
        if (!p || 4 != fscanf(p, "%d %d %d %d", &rx, &ry, &rw, &rh) || rw <= 0 || rh <= 0) {
            if (p) pclose(p);
            fprintf(stderr, "wmaker-next-screenshot: no region selected\n");
            return 1;
        }
        pclose(p);
        usleep(150 * 1000);   // Let the compositor drop the overlay from the screen.
    }
    if (delay > 0) sleep(delay);

    struct wl_display *display = wl_display_connect(NULL);
    if (!display) {
        fprintf(stderr, "wmaker-next-screenshot: cannot connect to the Wayland display\n");
        return 1;
    }
    wl_registry_add_listener(wl_display_get_registry(display), &registry_listener, NULL);
    wl_display_roundtrip(display);
    if (!shm || !screencopy || !xdg_output_manager || !outputs) {
        fprintf(stderr, "wmaker-next-screenshot: the compositor lacks screencopy or xdg-output\n");
        return 1;
    }
    for (struct output *o = outputs; o; o = o->next) {
        o->xdg_output = zxdg_output_manager_v1_get_xdg_output(xdg_output_manager, o->wl_output);
        zxdg_output_v1_add_listener(o->xdg_output, &xo_listener, o);
    }
    wl_display_roundtrip(display);
    wl_display_roundtrip(display);

    // Which outputs, and the logical area they cover.
    int x0 = 1 << 30, y0 = 1 << 30, x1 = -(1 << 30), y1 = -(1 << 30);
    double k = 1.0;   // Output pixels per logical pixel: The largest, to keep detail.
    int n = 0;
    for (struct output *o = outputs; o; o = o->next) {
        if (only && (!o->name || strcmp(o->name, only))) continue;
        if (o->width <= 0 || o->height <= 0) continue;
        if (!capture(display, o)) {
            fprintf(stderr, "wmaker-next-screenshot: capturing %s failed\n", o->name ? o->name : "?");
            continue;
        }
        double ok = (double)((o->transform & 1) ? o->buf_height : o->buf_width) / o->width;
        if (ok > k) k = ok;
        if (o->x < x0) x0 = o->x;
        if (o->y < y0) y0 = o->y;
        if (o->x + o->width > x1) x1 = o->x + o->width;
        if (o->y + o->height > y1) y1 = o->y + o->height;
        ++n;
    }
    if (!n) {
        fprintf(stderr, "wmaker-next-screenshot: nothing captured%s%s\n",
                only ? " for " : "", only ? only : "");
        return 1;
    }
    if (region) {   // Intersect with the captured area.
        if (rx > x0) x0 = rx;
        if (ry > y0) y0 = ry;
        if (rx + rw < x1) x1 = rx + rw;
        if (ry + rh < y1) y1 = ry + rh;
        if (x1 <= x0 || y1 <= y0) {
            fprintf(stderr, "wmaker-next-screenshot: the region is off the displays\n");
            return 1;
        }
    }

    int W = (int)((x1 - x0) * k + 0.5), H = (int)((y1 - y0) * k + 0.5);
    cairo_surface_t *img = cairo_image_surface_create(CAIRO_FORMAT_RGB24, W, H);
    cairo_t *cr = cairo_create(img);
    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_paint(cr);
    for (struct output *o = outputs; o; o = o->next) {
        if (o->done) draw_output(cr, o, k, x0, y0);
    }
    cairo_destroy(cr);

    char *path = NULL;
    if (file) {
        path = strdup(file);
    } else {
        char *dir = pictures_dir();
        char *shots;
        asprintf(&shots, "%s/Screenshots", dir);
        mkdir(dir, 0755);
        mkdir(shots, 0755);
        char stamp[64];
        time_t now = time(NULL);
        strftime(stamp, sizeof(stamp), "%Y-%m-%d_%H-%M-%S", localtime(&now));
        asprintf(&path, "%s/Screenshot_%s.png", shots, stamp);
        free(dir);
        free(shots);
    }
    cairo_status_t st = cairo_surface_write_to_png(img, path);
    cairo_surface_destroy(img);
    if (CAIRO_STATUS_SUCCESS != st) {
        fprintf(stderr, "wmaker-next-screenshot: cannot write %s: %s\n", path, cairo_status_to_string(st));
        return 1;
    }
    printf("%s\n", path);
    if (!file && 0 == access("/usr/bin/notify-send", X_OK)) {
        pid_t pid = fork();
        if (0 == pid) {
            execl("/usr/bin/notify-send", "notify-send", "-a", "WMaker-Next", "-i", path,
                  "Screenshot saved", path, (char *)NULL);
            _exit(127);
        }
    }
    wl_display_disconnect(display);
    return 0;
}

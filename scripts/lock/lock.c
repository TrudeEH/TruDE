#define _GNU_SOURCE
#include <cairo/cairo.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <math.h>
#include <pango/pangocairo.h>
#include <poll.h>
#include <pwd.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <wayland-client.h>

#include "ext-session-lock-v1.h"

#if __has_include(<security/pam_appl.h>)
#include <security/pam_appl.h>
#else
typedef struct pam_handle pam_handle_t;
#define PAM_SUCCESS 0
#define PAM_CONV_ERR 19
#define PAM_PROMPT_ECHO_OFF 1
#define PAM_PROMPT_ECHO_ON 2
#define PAM_ERROR_MSG 3
#define PAM_TEXT_INFO 4
#define PAM_REFRESH_CRED 0x0010
struct pam_message {
    int msg_style;
    const char *msg;
};
struct pam_response {
    char *resp;
    int resp_retcode;
};
struct pam_conv {
    int (*conv)(int num_msg, const struct pam_message **msg,
                struct pam_response **resp, void *appdata_ptr);
    void *appdata_ptr;
};
int pam_start(const char *service_name, const char *user,
              const struct pam_conv *pam_conversation, pam_handle_t **pamh);
int pam_authenticate(pam_handle_t *pamh, int flags);
int pam_setcred(pam_handle_t *pamh, int flags);
int pam_end(pam_handle_t *pamh, int pam_status);
#endif

#if __has_include(<xkbcommon/xkbcommon.h>)
#include <xkbcommon/xkbcommon.h>
#include <xkbcommon/xkbcommon-compose.h>
#include <xkbcommon/xkbcommon-keysyms.h>
#include <xkbcommon/xkbcommon-names.h>
#else
struct xkb_context;
struct xkb_keymap;
struct xkb_state;
struct xkb_compose_table;
struct xkb_compose_state;
typedef uint32_t xkb_keycode_t;
typedef uint32_t xkb_keysym_t;
typedef uint32_t xkb_mod_mask_t;
typedef uint32_t xkb_layout_index_t;
enum xkb_context_flags { XKB_CONTEXT_NO_FLAGS = 0 };
enum xkb_keymap_format { XKB_KEYMAP_FORMAT_TEXT_V1 = 1 };
enum xkb_keymap_compile_flags { XKB_KEYMAP_COMPILE_NO_FLAGS = 0 };
enum xkb_state_component { XKB_STATE_MODS_EFFECTIVE = (1 << 3) };
enum xkb_compose_compile_flags { XKB_COMPOSE_COMPILE_NO_FLAGS = 0 };
enum xkb_compose_state_flags { XKB_COMPOSE_STATE_NO_FLAGS = 0 };
enum xkb_compose_feed_result {
    XKB_COMPOSE_FEED_IGNORED = 0,
    XKB_COMPOSE_FEED_ACCEPTED = 1
};
enum xkb_compose_status {
    XKB_COMPOSE_NOTHING = 0,
    XKB_COMPOSE_COMPOSING = 1,
    XKB_COMPOSE_COMPOSED = 2,
    XKB_COMPOSE_CANCELLED = 3
};
#define XKB_MOD_NAME_CAPS "Lock"
#define XKB_MOD_NAME_CTRL "Control"
#define XKB_MOD_NAME_ALT "Mod1"
#define XKB_MOD_NAME_LOGO "Mod4"
#define XKB_KEY_BackSpace 0xff08
#define XKB_KEY_Return 0xff0d
#define XKB_KEY_Escape 0xff1b
#define XKB_KEY_KP_Enter 0xff8d
#define XKB_KEY_u 0x0075
#define XKB_KEY_U 0x0055
struct xkb_context *xkb_context_new(enum xkb_context_flags flags);
void xkb_context_unref(struct xkb_context *context);
struct xkb_keymap *xkb_keymap_new_from_string(struct xkb_context *context,
                                              const char *string,
                                              enum xkb_keymap_format format,
                                              enum xkb_keymap_compile_flags flags);
void xkb_keymap_unref(struct xkb_keymap *keymap);
int xkb_keymap_key_repeats(struct xkb_keymap *keymap, xkb_keycode_t key);
struct xkb_state *xkb_state_new(struct xkb_keymap *keymap);
void xkb_state_unref(struct xkb_state *state);
enum xkb_state_component xkb_state_update_mask(struct xkb_state *state,
                                               xkb_mod_mask_t depressed_mods,
                                               xkb_mod_mask_t latched_mods,
                                               xkb_mod_mask_t locked_mods,
                                               xkb_layout_index_t depressed_layout,
                                               xkb_layout_index_t latched_layout,
                                               xkb_layout_index_t locked_layout);
xkb_keysym_t xkb_state_key_get_one_sym(struct xkb_state *state, xkb_keycode_t key);
int xkb_state_key_get_utf8(struct xkb_state *state, xkb_keycode_t key,
                           char *buffer, size_t size);
int xkb_state_mod_name_is_active(struct xkb_state *state, const char *name,
                                 enum xkb_state_component type);
struct xkb_compose_table *xkb_compose_table_new_from_locale(
    struct xkb_context *context, const char *locale,
    enum xkb_compose_compile_flags flags);
void xkb_compose_table_unref(struct xkb_compose_table *table);
struct xkb_compose_state *xkb_compose_state_new(
    struct xkb_compose_table *table, enum xkb_compose_state_flags flags);
void xkb_compose_state_unref(struct xkb_compose_state *state);
enum xkb_compose_feed_result xkb_compose_state_feed(
    struct xkb_compose_state *state, xkb_keysym_t keysym);
void xkb_compose_state_reset(struct xkb_compose_state *state);
enum xkb_compose_status xkb_compose_state_get_status(
    struct xkb_compose_state *state);
int xkb_compose_state_get_utf8(struct xkb_compose_state *state,
                               char *buffer, size_t size);
#endif

#define MAX_OUTPUTS 16
#define MAX_PASS_BYTES 256
#define UI_BOX_W 520
#define UI_BOX_H 480
#define FAIL_TIMEOUT_MS 2000

struct shm_buf {
    struct wl_buffer *buffer;
    void *data;
    size_t size;
    int w, h;
    bool busy;
    bool initialized;
};

struct lock_output {
    bool active;
    uint32_t global_name;
    struct wl_output *wl_output;
    struct wl_surface *surface;
    struct ext_session_lock_surface_v1 *lock_surface;
    int scale;
    uint32_t width, height;
    bool configured;
    bool dirty;
    struct shm_buf bufs[2];
};

enum auth_state {
    AUTH_IDLE = 0,
    AUTH_CHECKING,
    AUTH_FAILED,
};

static struct wl_display *display;
static struct wl_registry *registry;
static struct wl_compositor *compositor;
static struct wl_shm *shm;
static struct wl_seat *seat;
static struct wl_keyboard *keyboard;
static struct wl_pointer *pointer;
static struct ext_session_lock_manager_v1 *lock_manager;
static struct ext_session_lock_v1 *session_lock;

static struct xkb_context *xkb_ctx;
static struct xkb_keymap *xkb_keymap;
static struct xkb_state *xkb_state;
static struct xkb_compose_table *xkb_compose_table;
static struct xkb_compose_state *xkb_compose_state;

static struct lock_output outputs[MAX_OUTPUTS];

static bool locked;
static bool running = true;
static bool unlocked;
static bool caps_lock;

static char username[128] = "user";
static char password[MAX_PASS_BYTES];
static size_t pass_len;
static int pass_chars;

static enum auth_state auth_state = AUTH_IDLE;
static int auth_fd = -1;
static pid_t auth_pid = -1;
static int64_t fail_deadline_ms;

static int32_t repeat_rate = 25;
static int32_t repeat_delay = 400;
static uint32_t repeat_key;
static bool repeat_active;
static int64_t repeat_deadline_ms;

static int last_minute = -1;

/* Pure-black OLED defaults, overridden by ~/.config/TruDE/theme.env. */
static unsigned col_bg0 = 0x000000;
static unsigned col_bg1 = 0x141416;
static unsigned col_fg = 0xf0f0f2;
static unsigned col_fg_muted = 0x8e8e96;
static unsigned col_accent = 0xffbe6f;
static unsigned col_warn = 0xf0d455;
static unsigned col_crit = 0xf26d6d;

static int64_t monotonic_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static void mark_all_dirty(void) {
    for (int i = 0; i < MAX_OUTPUTS; i++) {
        if (outputs[i].active) outputs[i].dirty = true;
    }
}

static void load_theme(void) {
    char path[PATH_MAX];
    const char *cfg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    if (cfg && *cfg) {
        snprintf(path, sizeof path, "%s/TruDE/theme.env", cfg);
    } else if (home && *home) {
        snprintf(path, sizeof path, "%s/.config/TruDE/theme.env", home);
    } else {
        return;
    }

    FILE *f = fopen(path, "r");
    if (!f) return;

    char line[256];
    while (fgets(line, sizeof line, f)) {
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        char *val = eq + 1;
        val[strcspn(val, "\r\n")] = '\0';
        size_t len = strlen(val);
        if (len >= 2 && (val[0] == '\'' || val[0] == '"') && val[len - 1] == val[0]) {
            val[len - 1] = '\0';
            val++;
        }
        if (*val == '#') val++;
        if (strlen(val) != 6) continue;
        char *end = NULL;
        unsigned long rgb = strtoul(val, &end, 16);
        if (!end || *end) continue;
        unsigned u = (unsigned)rgb;

        if (!strcmp(line, "THEME_BG0")) col_bg0 = u;
        else if (!strcmp(line, "THEME_BG1")) col_bg1 = u;
        else if (!strcmp(line, "THEME_FG")) col_fg = u;
        else if (!strcmp(line, "THEME_FG_MUTED")) col_fg_muted = u;
        else if (!strcmp(line, "THEME_ACCENT")) col_accent = u;
        else if (!strcmp(line, "THEME_WARN")) col_warn = u;
        else if (!strcmp(line, "THEME_CRIT")) col_crit = u;
    }
    fclose(f);
}

static void load_username(void) {
    struct passwd *pw = getpwuid(getuid());
    if (pw && pw->pw_name && *pw->pw_name) {
        snprintf(username, sizeof username, "%s", pw->pw_name);
        return;
    }
    const char *env = getenv("USER");
    if (env && *env) {
        snprintf(username, sizeof username, "%s", env);
    }
}

static void clear_password(void) {
    explicit_bzero(password, sizeof password);
    pass_len = 0;
    pass_chars = 0;
}

/* ---------- PAM authentication (forked child worker) ---------- */

struct pam_cred_ctx {
    const char *user;
    const char *pass;
};

static int pam_conv_cb(int num_msg, const struct pam_message **msg,
                       struct pam_response **resp, void *appdata_ptr) {
    struct pam_cred_ctx *ctx = appdata_ptr;
    if (num_msg <= 0 || !msg || !resp || !ctx) return PAM_CONV_ERR;

    struct pam_response *r = calloc((size_t)num_msg, sizeof *r);
    if (!r) return PAM_CONV_ERR;

    for (int i = 0; i < num_msg; i++) {
        switch (msg[i]->msg_style) {
        case PAM_PROMPT_ECHO_OFF:
            r[i].resp = strdup(ctx->pass);
            if (!r[i].resp) goto fail;
            break;
        case PAM_PROMPT_ECHO_ON:
            r[i].resp = strdup(ctx->user);
            if (!r[i].resp) goto fail;
            break;
        case PAM_ERROR_MSG:
        case PAM_TEXT_INFO:
            break;
        default:
            goto fail;
        }
    }
    *resp = r;
    return PAM_SUCCESS;

fail:
    for (int i = 0; i < num_msg; i++) {
        if (r[i].resp) {
            explicit_bzero(r[i].resp, strlen(r[i].resp));
            free(r[i].resp);
        }
    }
    free(r);
    return PAM_CONV_ERR;
}

static bool write_all(int fd, const void *buf, size_t n) {
    const unsigned char *p = buf;
    while (n > 0) {
        ssize_t w = write(fd, p, n);
        if (w < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        p += w;
        n -= (size_t)w;
    }
    return true;
}

static bool read_all(int fd, void *buf, size_t n) {
    unsigned char *p = buf;
    while (n > 0) {
        ssize_t r = read(fd, p, n);
        if (r < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        if (r == 0) return false;
        p += r;
        n -= (size_t)r;
    }
    return true;
}

static void start_auth(void) {
    if (auth_state == AUTH_CHECKING || pass_len == 0) return;

    int pw_pipe[2], res_pipe[2];
    if (pipe2(pw_pipe, O_CLOEXEC) < 0) return;
    if (pipe2(res_pipe, O_CLOEXEC) < 0) {
        close(pw_pipe[0]);
        close(pw_pipe[1]);
        return;
    }

    pid_t pid = fork();
    if (pid < 0) {
        close(pw_pipe[0]);
        close(pw_pipe[1]);
        close(res_pipe[0]);
        close(res_pipe[1]);
        return;
    }

    if (pid == 0) {
        /* Child: close Wayland fd and unused pipe ends, run PAM, return 1 byte. */
        close(pw_pipe[1]);
        close(res_pipe[0]);
        if (display) {
            int wfd = wl_display_get_fd(display);
            if (wfd >= 0) close(wfd);
        }
        clear_password();

        uint16_t len = 0;
        char pw_buf[MAX_PASS_BYTES + 1];
        memset(pw_buf, 0, sizeof pw_buf);
        unsigned char ok = 0;

        if (read_all(pw_pipe[0], &len, sizeof len) && len > 0 && len <= MAX_PASS_BYTES &&
            read_all(pw_pipe[0], pw_buf, len)) {
            pw_buf[len] = '\0';
            struct pam_cred_ctx ctx = { .user = username, .pass = pw_buf };
            struct pam_conv conv = { .conv = pam_conv_cb, .appdata_ptr = &ctx };
            pam_handle_t *pamh = NULL;
            int rc = pam_start("trude-lock", username, &conv, &pamh);
            if (rc == PAM_SUCCESS && pamh) {
                rc = pam_authenticate(pamh, 0);
                if (rc == PAM_SUCCESS) {
                    (void)pam_setcred(pamh, PAM_REFRESH_CRED);
                    ok = 1;
                }
                pam_end(pamh, rc);
            }
        }
        explicit_bzero(pw_buf, sizeof pw_buf);
        close(pw_pipe[0]);
        (void)write_all(res_pipe[1], &ok, 1);
        close(res_pipe[1]);
        _exit(0);
    }

    /* Parent: pass password to child, wipe our copy immediately. */
    close(pw_pipe[0]);
    close(res_pipe[1]);
    uint16_t len = (uint16_t)pass_len;
    (void)write_all(pw_pipe[1], &len, sizeof len);
    (void)write_all(pw_pipe[1], password, pass_len);
    close(pw_pipe[1]);
    clear_password();

    auth_pid = pid;
    auth_fd = res_pipe[0];
    auth_state = AUTH_CHECKING;
    repeat_active = false;
    mark_all_dirty();
}

static void finish_auth(void) {
    unsigned char ok = 0;
    ssize_t n = read(auth_fd, &ok, 1);
    close(auth_fd);
    auth_fd = -1;
    if (auth_pid > 0) {
        while (waitpid(auth_pid, NULL, 0) < 0 && errno == EINTR) {}
        auth_pid = -1;
    }

    if (n == 1 && ok == 1) {
        unlocked = true;
        running = false;
        return;
    }

    auth_state = AUTH_FAILED;
    fail_deadline_ms = monotonic_ms() + FAIL_TIMEOUT_MS;
    mark_all_dirty();
}

/* ---------- Rendering (Cairo + Pango on Wayland SHM) ---------- */

static void set_rgb(cairo_t *cr, unsigned rgb) {
    cairo_set_source_rgb(cr,
                         ((rgb >> 16) & 255) / 255.0,
                         ((rgb >> 8) & 255) / 255.0,
                         (rgb & 255) / 255.0);
}

static void rounded_rect(cairo_t *cr, double x, double y, double w, double h, double r) {
    const double pi = 3.14159265358979323846;
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -pi / 2.0, 0.0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0.0, pi / 2.0);
    cairo_arc(cr, x + r, y + h - r, r, pi / 2.0, pi);
    cairo_arc(cr, x + r, y + r, r, pi, 1.5 * pi);
    cairo_close_path(cr);
}

static void draw_centered_text(cairo_t *cr, double cx, double cy,
                               const char *text, int size_px,
                               PangoWeight weight, unsigned rgb) {
    PangoLayout *layout = pango_cairo_create_layout(cr);
    PangoFontDescription *font = pango_font_description_new();
    pango_font_description_set_family(font, "JetBrainsMono Nerd Font");
    pango_font_description_set_weight(font, weight);
    pango_font_description_set_absolute_size(font, size_px * PANGO_SCALE);
    pango_layout_set_font_description(layout, font);
    pango_font_description_free(font);
    pango_layout_set_text(layout, text, -1);

    int tw = 0, th = 0;
    pango_layout_get_pixel_size(layout, &tw, &th);
    set_rgb(cr, rgb);
    cairo_move_to(cr, round(cx - tw / 2.0), round(cy - th / 2.0));
    pango_cairo_show_layout(cr, layout);
    g_object_unref(layout);
}

static void draw_user_line(cairo_t *cr, double cx, double cy) {
    char markup[256];
    char *escaped = g_markup_escape_text(username, -1);
    snprintf(markup, sizeof markup,
             "<span foreground=\"#%06x\">󰌾</span> %s",
             col_accent & 0xffffff, escaped ? escaped : username);
    g_free(escaped);

    PangoLayout *layout = pango_cairo_create_layout(cr);
    PangoFontDescription *font = pango_font_description_new();
    pango_font_description_set_family(font, "JetBrainsMono Nerd Font");
    pango_font_description_set_weight(font, PANGO_WEIGHT_SEMIBOLD);
    pango_font_description_set_absolute_size(font, 16 * PANGO_SCALE);
    pango_layout_set_font_description(layout, font);
    pango_font_description_free(font);

    GError *err = NULL;
    PangoAttrList *attrs = NULL;
    char *parsed = NULL;
    if (pango_parse_markup(markup, -1, 0, &attrs, &parsed, NULL, &err)) {
        pango_layout_set_text(layout, parsed, -1);
        pango_layout_set_attributes(layout, attrs);
        pango_attr_list_unref(attrs);
        g_free(parsed);
    } else {
        g_clear_error(&err);
        pango_layout_set_text(layout, username, -1);
    }

    int tw = 0, th = 0;
    pango_layout_get_pixel_size(layout, &tw, &th);
    set_rgb(cr, col_fg);
    cairo_move_to(cr, round(cx - tw / 2.0), round(cy - th / 2.0));
    pango_cairo_show_layout(cr, layout);
    g_object_unref(layout);
}

static void buf_release(void *data, struct wl_buffer *buffer) {
    (void)buffer;
    struct shm_buf *b = data;
    b->busy = false;
}

static const struct wl_buffer_listener buf_listener = {
    .release = buf_release,
};

static void destroy_buf(struct shm_buf *b) {
    if (b->buffer) wl_buffer_destroy(b->buffer);
    if (b->data && b->data != MAP_FAILED) munmap(b->data, b->size);
    memset(b, 0, sizeof *b);
}

static struct shm_buf *acquire_buf(struct lock_output *out) {
    int pw = (int)out->width * out->scale;
    int ph = (int)out->height * out->scale;
    if (pw <= 0 || ph <= 0) return NULL;

    struct shm_buf *b = NULL;
    for (int i = 0; i < 2; i++) {
        if (!out->bufs[i].busy) {
            b = &out->bufs[i];
            break;
        }
    }
    if (!b) return NULL;

    if (b->buffer && (b->w != pw || b->h != ph)) {
        destroy_buf(b);
    }
    if (!b->buffer) {
        size_t stride = (size_t)pw * 4;
        size_t size = stride * (size_t)ph;
        int fd = memfd_create("TruDE-lock", MFD_CLOEXEC);
        if (fd < 0) return NULL;
        if (ftruncate(fd, (off_t)size) < 0) {
            close(fd);
            return NULL;
        }
        void *data = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (data == MAP_FAILED) {
            close(fd);
            return NULL;
        }
        struct wl_shm_pool *pool = wl_shm_create_pool(shm, fd, (int32_t)size);
        b->buffer = wl_shm_pool_create_buffer(pool, 0, pw, ph, (int32_t)stride,
                                              WL_SHM_FORMAT_XRGB8888);
        wl_shm_pool_destroy(pool);
        close(fd);
        if (!b->buffer) {
            munmap(data, size);
            return NULL;
        }
        wl_buffer_add_listener(b->buffer, &buf_listener, b);
        b->data = data;
        b->size = size;
        b->w = pw;
        b->h = ph;
        b->initialized = false;
    }
    return b;
}

static void render_output(struct lock_output *out) {
    if (!out->configured || !out->dirty || !out->surface) return;
    struct shm_buf *b = acquire_buf(out);
    if (!b) return;

    int w = (int)out->width;
    int h = (int)out->height;
    double cx = w / 2.0;
    double cy = h / 2.0;

    int box_w = UI_BOX_W < w ? UI_BOX_W : w;
    int box_h = UI_BOX_H < h ? UI_BOX_H : h;
    int box_x = (w - box_w) / 2;
    int box_y = (h - box_h) / 2;

    cairo_surface_t *cs = cairo_image_surface_create_for_data(
        b->data, CAIRO_FORMAT_RGB24, b->w, b->h, b->w * 4);
    cairo_t *cr = cairo_create(cs);
    cairo_scale(cr, out->scale, out->scale);

    /*
     * Pure-black OLED optimization: a fresh memfd is already demand-zeroed
     * (0x000000 in XRGB8888). When col_bg0 == 0, only clip and paint the
     * centered UI box so untouched screen pages stay uncommitted (0 RSS).
     */
    bool full_damage = !b->initialized;
    if (!b->initialized && col_bg0 != 0) {
        set_rgb(cr, col_bg0);
        cairo_paint(cr);
    } else {
        cairo_rectangle(cr, box_x, box_y, box_w, box_h);
        cairo_clip(cr);
        set_rgb(cr, col_bg0);
        cairo_paint(cr);
    }

    time_t now = time(NULL);
    struct tm tm;
    localtime_r(&now, &tm);
    last_minute = tm.tm_hour * 60 + tm.tm_min;

    char time_buf[16];
    char date_buf[64];
    strftime(time_buf, sizeof time_buf, "%H:%M", &tm);
    strftime(date_buf, sizeof date_buf, "%A, %d %B", &tm);

    /* Clock & date */
    draw_centered_text(cr, cx, cy - 155.0, time_buf, 84, PANGO_WEIGHT_BOLD, col_fg);
    draw_centered_text(cr, cx, cy - 72.0, date_buf, 15, PANGO_WEIGHT_MEDIUM, col_fg_muted);

    /* User label */
    draw_user_line(cr, cx, cy + 4.0);

    /* Password input field */
    const double field_w = 364.0;
    const double field_h = 54.0;
    const double field_x = cx - field_w / 2.0;
    const double field_y = cy + 35.0;
    const double field_cy = field_y + field_h / 2.0;

    unsigned outline = col_accent;
    if (auth_state == AUTH_CHECKING) outline = col_fg_muted;
    else if (auth_state == AUTH_FAILED) outline = col_crit;
    else if (caps_lock) outline = col_warn;

    rounded_rect(cr, field_x, field_y, field_w, field_h, 12.0);
    set_rgb(cr, col_bg1);
    cairo_fill_preserve(cr);
    set_rgb(cr, outline);
    cairo_set_line_width(cr, 2.0);
    cairo_stroke(cr);

    if (auth_state == AUTH_CHECKING) {
        draw_centered_text(cr, cx, field_cy, "Checking...", 14, PANGO_WEIGHT_MEDIUM, col_fg_muted);
    } else if (auth_state == AUTH_FAILED) {
        draw_centered_text(cr, cx, field_cy, "Incorrect password", 14, PANGO_WEIGHT_BOLD, col_crit);
    } else if (pass_chars == 0) {
        draw_centered_text(cr, cx, field_cy, "Enter password", 14, PANGO_WEIGHT_NORMAL, col_fg_muted);
    } else {
        int shown = pass_chars > 20 ? 20 : pass_chars;
        const double radius = 5.5;
        const double spacing = 16.0;
        double total_w = (shown - 1) * spacing;
        double start_x = cx - total_w / 2.0;
        set_rgb(cr, col_fg);
        for (int i = 0; i < shown; i++) {
            cairo_new_sub_path(cr);
            cairo_arc(cr, start_x + i * spacing, field_cy, radius, 0, 2.0 * 3.14159265358979323846);
            cairo_fill(cr);
        }
    }

    /* Caps Lock indicator (driven by XKB modifier events, zero polling) */
    if (caps_lock) {
        draw_centered_text(cr, cx, cy + 114.0, "󰘲 Caps Lock is on", 12, PANGO_WEIGHT_SEMIBOLD, col_warn);
    }

    cairo_destroy(cr);
    cairo_surface_destroy(cs);

    if (!b->initialized) {
        struct wl_region *opaque = wl_compositor_create_region(compositor);
        if (opaque) {
            wl_region_add(opaque, 0, 0, w, h);
            wl_surface_set_opaque_region(out->surface, opaque);
            wl_region_destroy(opaque);
        }
    }

    wl_surface_set_buffer_scale(out->surface, out->scale);
    wl_surface_attach(out->surface, b->buffer, 0, 0);
    if (full_damage) {
        wl_surface_damage_buffer(out->surface, 0, 0, b->w, b->h);
    } else {
        wl_surface_damage_buffer(out->surface,
                                 box_x * out->scale, box_y * out->scale,
                                 box_w * out->scale, box_h * out->scale);
    }
    wl_surface_commit(out->surface);

    b->busy = true;
    b->initialized = true;
    out->dirty = false;
}

/* ---------- Keyboard & Pointer ---------- */

static void handle_key_action(uint32_t keycode) {
    if (!xkb_state || auth_state == AUTH_CHECKING) return;

    xkb_keysym_t sym = xkb_state_key_get_one_sym(xkb_state, keycode);
    bool ctrl = xkb_state_mod_name_is_active(xkb_state, XKB_MOD_NAME_CTRL,
                                             XKB_STATE_MODS_EFFECTIVE) > 0;
    bool alt = xkb_state_mod_name_is_active(xkb_state, XKB_MOD_NAME_ALT,
                                            XKB_STATE_MODS_EFFECTIVE) > 0;
    bool logo = xkb_state_mod_name_is_active(xkb_state, XKB_MOD_NAME_LOGO,
                                             XKB_STATE_MODS_EFFECTIVE) > 0;

    if (auth_state == AUTH_FAILED &&
        sym != XKB_KEY_Return && sym != XKB_KEY_KP_Enter) {
        auth_state = AUTH_IDLE;
        mark_all_dirty();
    }

    if (sym == XKB_KEY_Return || sym == XKB_KEY_KP_Enter) {
        if (pass_len > 0) {
            start_auth();
        }
        return;
    }

    if (sym == XKB_KEY_Escape || (ctrl && (sym == XKB_KEY_u || sym == XKB_KEY_U))) {
        if (xkb_compose_state) xkb_compose_state_reset(xkb_compose_state);
        if (pass_len > 0 || auth_state == AUTH_FAILED) {
            clear_password();
            auth_state = AUTH_IDLE;
            mark_all_dirty();
        }
        return;
    }

    if (sym == XKB_KEY_BackSpace) {
        if (xkb_compose_state) xkb_compose_state_reset(xkb_compose_state);
        if (ctrl) {
            if (pass_len > 0) {
                clear_password();
                mark_all_dirty();
            }
            return;
        }
        if (pass_len > 0) {
            /* Delete one UTF-8 code point safely. */
            do {
                password[--pass_len] = '\0';
            } while (pass_len > 0 && ((unsigned char)password[pass_len] & 0xC0) == 0x80);
            if (pass_chars > 0) pass_chars--;
            mark_all_dirty();
        }
        return;
    }

    if (ctrl || alt || logo) return;

    char utf8[16];
    int n = 0;
    if (xkb_compose_state &&
        xkb_compose_state_feed(xkb_compose_state, sym) == XKB_COMPOSE_FEED_ACCEPTED) {
        enum xkb_compose_status status = xkb_compose_state_get_status(xkb_compose_state);
        if (status == XKB_COMPOSE_COMPOSING || status == XKB_COMPOSE_CANCELLED) {
            return;
        }
        if (status == XKB_COMPOSE_COMPOSED) {
            n = xkb_compose_state_get_utf8(xkb_compose_state, utf8, sizeof utf8);
        } else {
            n = xkb_state_key_get_utf8(xkb_state, keycode, utf8, sizeof utf8);
        }
    } else {
        n = xkb_state_key_get_utf8(xkb_state, keycode, utf8, sizeof utf8);
    }
    if (n <= 0) return;
    if (n == 1 && ((unsigned char)utf8[0] < 0x20 || (unsigned char)utf8[0] == 0x7f)) {
        return;
    }
    if (pass_len + (size_t)n <= MAX_PASS_BYTES) {
        memcpy(password + pass_len, utf8, (size_t)n);
        pass_len += (size_t)n;
        pass_chars++;
        mark_all_dirty();
    }
    explicit_bzero(utf8, sizeof utf8);
}

static void kb_keymap(void *data, struct wl_keyboard *kb, uint32_t format,
                      int32_t fd, uint32_t size) {
    (void)data; (void)kb;
    if (format != WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1 || size == 0) {
        close(fd);
        return;
    }
    char *map = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (map == MAP_FAILED) return;

    struct xkb_keymap *km = xkb_keymap_new_from_string(
        xkb_ctx, map, XKB_KEYMAP_FORMAT_TEXT_V1, XKB_KEYMAP_COMPILE_NO_FLAGS);
    munmap(map, size);
    if (!km) return;

    struct xkb_state *st = xkb_state_new(km);
    if (!st) {
        xkb_keymap_unref(km);
        return;
    }
    if (xkb_state) xkb_state_unref(xkb_state);
    if (xkb_keymap) xkb_keymap_unref(xkb_keymap);
    xkb_keymap = km;
    xkb_state = st;
}

static void kb_enter(void *data, struct wl_keyboard *kb, uint32_t serial,
                     struct wl_surface *surface, struct wl_array *keys) {
    (void)data; (void)kb; (void)serial; (void)surface; (void)keys;
}

static void kb_leave(void *data, struct wl_keyboard *kb, uint32_t serial,
                     struct wl_surface *surface) {
    (void)data; (void)kb; (void)serial; (void)surface;
    repeat_active = false;
}

static void kb_key(void *data, struct wl_keyboard *kb, uint32_t serial,
                   uint32_t time_ms, uint32_t key, uint32_t state) {
    (void)data; (void)kb; (void)serial; (void)time_ms;
    uint32_t xkb_code = key + 8;
    if (state == WL_KEYBOARD_KEY_STATE_PRESSED) {
        xkb_keysym_t sym = xkb_state ? xkb_state_key_get_one_sym(xkb_state, xkb_code) : 0;
        handle_key_action(xkb_code);
        if (xkb_keymap && repeat_rate > 0 &&
            sym != XKB_KEY_Return && sym != XKB_KEY_KP_Enter && sym != XKB_KEY_Escape &&
            xkb_keymap_key_repeats(xkb_keymap, xkb_code)) {
            repeat_key = xkb_code;
            repeat_active = true;
            repeat_deadline_ms = monotonic_ms() + repeat_delay;
        }
    } else {
        if (repeat_active && repeat_key == xkb_code) {
            repeat_active = false;
        }
    }
}

static void kb_modifiers(void *data, struct wl_keyboard *kb, uint32_t serial,
                         uint32_t depressed, uint32_t latched,
                         uint32_t locked_mods, uint32_t group) {
    (void)data; (void)kb; (void)serial;
    if (!xkb_state) return;
    xkb_state_update_mask(xkb_state, depressed, latched, locked_mods, 0, 0, group);
    bool new_caps = xkb_state_mod_name_is_active(xkb_state, XKB_MOD_NAME_CAPS,
                                                 XKB_STATE_MODS_EFFECTIVE) > 0;
    if (new_caps != caps_lock) {
        caps_lock = new_caps;
        mark_all_dirty();
    }
}

static void kb_repeat_info(void *data, struct wl_keyboard *kb,
                           int32_t rate, int32_t delay) {
    (void)data; (void)kb;
    repeat_rate = rate;
    repeat_delay = delay;
}

static const struct wl_keyboard_listener kb_listener = {
    .keymap = kb_keymap,
    .enter = kb_enter,
    .leave = kb_leave,
    .key = kb_key,
    .modifiers = kb_modifiers,
    .repeat_info = kb_repeat_info,
};

static void ptr_enter(void *data, struct wl_pointer *ptr, uint32_t serial,
                      struct wl_surface *surface, wl_fixed_t sx, wl_fixed_t sy) {
    (void)data; (void)surface; (void)sx; (void)sy;
    wl_pointer_set_cursor(ptr, serial, NULL, 0, 0);
}
static void ptr_leave(void *d, struct wl_pointer *p, uint32_t s, struct wl_surface *sf) {
    (void)d; (void)p; (void)s; (void)sf;
}
static void ptr_motion(void *d, struct wl_pointer *p, uint32_t t, wl_fixed_t x, wl_fixed_t y) {
    (void)d; (void)p; (void)t; (void)x; (void)y;
}
static void ptr_button(void *d, struct wl_pointer *p, uint32_t s, uint32_t t, uint32_t b, uint32_t st) {
    (void)d; (void)p; (void)s; (void)t; (void)b; (void)st;
}
static void ptr_axis(void *d, struct wl_pointer *p, uint32_t t, uint32_t a, wl_fixed_t v) {
    (void)d; (void)p; (void)t; (void)a; (void)v;
}
static void ptr_frame(void *d, struct wl_pointer *p) { (void)d; (void)p; }
static void ptr_axis_source(void *d, struct wl_pointer *p, uint32_t s) { (void)d; (void)p; (void)s; }
static void ptr_axis_stop(void *d, struct wl_pointer *p, uint32_t t, uint32_t a) { (void)d; (void)p; (void)t; (void)a; }
static void ptr_axis_discrete(void *d, struct wl_pointer *p, uint32_t a, int32_t v) { (void)d; (void)p; (void)a; (void)v; }
static void ptr_axis_value120(void *d, struct wl_pointer *p, uint32_t a, int32_t v) { (void)d; (void)p; (void)a; (void)v; }
static void ptr_axis_relative_direction(void *d, struct wl_pointer *p, uint32_t a, uint32_t dir) { (void)d; (void)p; (void)a; (void)dir; }

static const struct wl_pointer_listener ptr_listener = {
    .enter = ptr_enter,
    .leave = ptr_leave,
    .motion = ptr_motion,
    .button = ptr_button,
    .axis = ptr_axis,
    .frame = ptr_frame,
    .axis_source = ptr_axis_source,
    .axis_stop = ptr_axis_stop,
    .axis_discrete = ptr_axis_discrete,
    .axis_value120 = ptr_axis_value120,
    .axis_relative_direction = ptr_axis_relative_direction,
};

static void seat_capabilities(void *data, struct wl_seat *s, uint32_t caps) {
    (void)data;
    if ((caps & WL_SEAT_CAPABILITY_KEYBOARD) && !keyboard) {
        keyboard = wl_seat_get_keyboard(s);
        wl_keyboard_add_listener(keyboard, &kb_listener, NULL);
    } else if (!(caps & WL_SEAT_CAPABILITY_KEYBOARD) && keyboard) {
        wl_keyboard_destroy(keyboard);
        keyboard = NULL;
    }

    if ((caps & WL_SEAT_CAPABILITY_POINTER) && !pointer) {
        pointer = wl_seat_get_pointer(s);
        wl_pointer_add_listener(pointer, &ptr_listener, NULL);
    } else if (!(caps & WL_SEAT_CAPABILITY_POINTER) && pointer) {
        wl_pointer_destroy(pointer);
        pointer = NULL;
    }
}

static void seat_name(void *d, struct wl_seat *s, const char *n) { (void)d; (void)s; (void)n; }

static const struct wl_seat_listener seat_listener = {
    .capabilities = seat_capabilities,
    .name = seat_name,
};

/* ---------- Outputs & ext-session-lock-v1 ---------- */

static void lock_surface_configure(void *data,
                                   struct ext_session_lock_surface_v1 *surf,
                                   uint32_t serial, uint32_t width, uint32_t height) {
    struct lock_output *out = data;
    out->width = width;
    out->height = height;
    out->configured = true;
    out->dirty = true;
    ext_session_lock_surface_v1_ack_configure(surf, serial);
    render_output(out);
}

static const struct ext_session_lock_surface_v1_listener lock_surface_listener = {
    .configure = lock_surface_configure,
};

static void create_lock_surface(struct lock_output *out) {
    if (!session_lock || !compositor || !out->wl_output || out->lock_surface) return;
    out->surface = wl_compositor_create_surface(compositor);
    if (!out->surface) return;
    out->lock_surface = ext_session_lock_v1_get_lock_surface(
        session_lock, out->surface, out->wl_output);
    if (!out->lock_surface) {
        wl_surface_destroy(out->surface);
        out->surface = NULL;
        return;
    }
    ext_session_lock_surface_v1_add_listener(out->lock_surface,
                                             &lock_surface_listener, out);
}

static void destroy_output_resources(struct lock_output *out) {
    for (int i = 0; i < 2; i++) destroy_buf(&out->bufs[i]);
    if (out->lock_surface) ext_session_lock_surface_v1_destroy(out->lock_surface);
    if (out->surface) wl_surface_destroy(out->surface);
    if (out->wl_output) wl_output_destroy(out->wl_output);
    memset(out, 0, sizeof *out);
}

static void out_geometry(void *d, struct wl_output *o, int32_t x, int32_t y,
                         int32_t pw, int32_t ph, int32_t sp,
                         const char *make, const char *model, int32_t tr) {
    (void)d; (void)o; (void)x; (void)y; (void)pw; (void)ph;
    (void)sp; (void)make; (void)model; (void)tr;
}
static void out_mode(void *d, struct wl_output *o, uint32_t fl,
                     int32_t w, int32_t h, int32_t r) {
    (void)d; (void)o; (void)fl; (void)w; (void)h; (void)r;
}
static void out_done(void *d, struct wl_output *o) { (void)d; (void)o; }
static void out_scale(void *data, struct wl_output *o, int32_t factor) {
    (void)o;
    struct lock_output *out = data;
    if (factor < 1) factor = 1;
    if (out->scale != factor) {
        out->scale = factor;
        out->dirty = true;
    }
}
static void out_name(void *d, struct wl_output *o, const char *n) { (void)d; (void)o; (void)n; }
static void out_description(void *d, struct wl_output *o, const char *desc) { (void)d; (void)o; (void)desc; }

static const struct wl_output_listener output_listener = {
    .geometry = out_geometry,
    .mode = out_mode,
    .done = out_done,
    .scale = out_scale,
    .name = out_name,
    .description = out_description,
};

static void lock_locked(void *data, struct ext_session_lock_v1 *lock) {
    (void)data; (void)lock;
    locked = true;
}

static void lock_finished(void *data, struct ext_session_lock_v1 *lock) {
    (void)data; (void)lock;
    running = false;
}

static const struct ext_session_lock_v1_listener session_lock_listener = {
    .locked = lock_locked,
    .finished = lock_finished,
};

static void reg_global(void *data, struct wl_registry *reg, uint32_t name,
                       const char *iface, uint32_t version) {
    (void)data;
    if (!strcmp(iface, wl_compositor_interface.name)) {
        uint32_t v = version < 4 ? version : 4;
        compositor = wl_registry_bind(reg, name, &wl_compositor_interface, v);
    } else if (!strcmp(iface, wl_shm_interface.name)) {
        shm = wl_registry_bind(reg, name, &wl_shm_interface, 1);
    } else if (!strcmp(iface, wl_seat_interface.name) && !seat) {
        uint32_t v = version < 5 ? version : 5;
        seat = wl_registry_bind(reg, name, &wl_seat_interface, v);
        wl_seat_add_listener(seat, &seat_listener, NULL);
    } else if (!strcmp(iface, ext_session_lock_manager_v1_interface.name)) {
        lock_manager = wl_registry_bind(reg, name,
                                        &ext_session_lock_manager_v1_interface, 1);
    } else if (!strcmp(iface, wl_output_interface.name)) {
        struct lock_output *out = NULL;
        for (int i = 0; i < MAX_OUTPUTS; i++) {
            if (!outputs[i].active) {
                out = &outputs[i];
                break;
            }
        }
        if (!out) return;
        memset(out, 0, sizeof *out);
        out->active = true;
        out->global_name = name;
        out->scale = 1;
        uint32_t v = version < 4 ? version : 4;
        out->wl_output = wl_registry_bind(reg, name, &wl_output_interface, v);
        wl_output_add_listener(out->wl_output, &output_listener, out);
        if (session_lock) {
            create_lock_surface(out);
        }
    }
}

static void reg_global_remove(void *data, struct wl_registry *reg, uint32_t name) {
    (void)data; (void)reg;
    for (int i = 0; i < MAX_OUTPUTS; i++) {
        if (outputs[i].active && outputs[i].global_name == name) {
            destroy_output_resources(&outputs[i]);
            break;
        }
    }
}

static const struct wl_registry_listener reg_listener = {
    .global = reg_global,
    .global_remove = reg_global_remove,
};

/* ---------- Main event loop ---------- */

static int compute_timeout_ms(void) {
    time_t now = time(NULL);
    struct tm tm;
    localtime_r(&now, &tm);
    int64_t timeout = (int64_t)(60 - tm.tm_sec) * 1000 + 50;
    if (timeout < 100) timeout = 100;

    int64_t mono = monotonic_ms();
    if (auth_state == AUTH_FAILED) {
        int64_t rem = fail_deadline_ms - mono;
        if (rem < 0) rem = 0;
        if (rem < timeout) timeout = rem;
    }
    if (repeat_active && repeat_rate > 0) {
        int64_t rem = repeat_deadline_ms - mono;
        if (rem < 0) rem = 0;
        if (rem < timeout) timeout = rem;
    }
    return timeout > INT_MAX ? INT_MAX : (int)timeout;
}

int main(void) {
    struct rlimit rl = { 0, 0 };
    (void)setrlimit(RLIMIT_CORE, &rl);
    (void)prctl(PR_SET_DUMPABLE, 0);

    signal(SIGPIPE, SIG_IGN);
    signal(SIGINT, SIG_IGN);
    signal(SIGHUP, SIG_IGN);

    load_theme();
    load_username();

    xkb_ctx = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    if (!xkb_ctx) {
        fprintf(stderr, "TruDE-lock: failed to create XKB context\n");
        return 1;
    }

    const char *locale = getenv("LC_ALL");
    if (!locale || !*locale) locale = getenv("LC_CTYPE");
    if (!locale || !*locale) locale = getenv("LANG");
    if (!locale || !*locale) locale = "C";
    xkb_compose_table = xkb_compose_table_new_from_locale(
        xkb_ctx, locale, XKB_COMPOSE_COMPILE_NO_FLAGS);
    if (xkb_compose_table) {
        xkb_compose_state = xkb_compose_state_new(
            xkb_compose_table, XKB_COMPOSE_STATE_NO_FLAGS);
    }

    display = wl_display_connect(NULL);
    if (!display) {
        fprintf(stderr, "TruDE-lock: failed to connect to Wayland display\n");
        xkb_context_unref(xkb_ctx);
        return 1;
    }

    registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &reg_listener, NULL);
    wl_display_roundtrip(display);
    wl_display_roundtrip(display); /* receive initial wl_output.scale events */

    if (!compositor || !shm || !lock_manager) {
        fprintf(stderr, "TruDE-lock: compositor does not support ext-session-lock-v1\n");
        wl_display_disconnect(display);
        xkb_context_unref(xkb_ctx);
        return 1;
    }

    session_lock = ext_session_lock_manager_v1_lock(lock_manager);
    ext_session_lock_v1_add_listener(session_lock, &session_lock_listener, NULL);
    for (int i = 0; i < MAX_OUTPUTS; i++) {
        if (outputs[i].active) create_lock_surface(&outputs[i]);
    }
    wl_display_flush(display);

    int wl_fd = wl_display_get_fd(display);
    while (running) {
        for (int i = 0; i < MAX_OUTPUTS; i++) {
            if (outputs[i].active) render_output(&outputs[i]);
        }

        while (wl_display_prepare_read(display) != 0) {
            if (wl_display_dispatch_pending(display) < 0) {
                running = false;
                break;
            }
        }
        if (!running) break;

        bool need_write = false;
        if (wl_display_flush(display) < 0) {
            if (errno == EAGAIN) {
                need_write = true;
            } else {
                wl_display_cancel_read(display);
                break;
            }
        }

        struct pollfd pfds[2];
        nfds_t nfds = 1;
        pfds[0].fd = wl_fd;
        pfds[0].events = POLLIN | (need_write ? POLLOUT : 0);
        if (auth_fd >= 0) {
            pfds[1].fd = auth_fd;
            pfds[1].events = POLLIN;
            nfds = 2;
        }

        int timeout = compute_timeout_ms();
        int ret = poll(pfds, nfds, timeout);
        if (ret < 0) {
            wl_display_cancel_read(display);
            if (errno == EINTR) continue;
            break;
        }

        if (ret > 0 && (pfds[0].revents & (POLLIN | POLLERR | POLLHUP))) {
            if (wl_display_read_events(display) < 0 ||
                wl_display_dispatch_pending(display) < 0) {
                break;
            }
        } else {
            wl_display_cancel_read(display);
        }

        if (nfds == 2 && (pfds[1].revents & (POLLIN | POLLHUP | POLLERR))) {
            finish_auth();
            if (!running) break;
        }

        int64_t mono = monotonic_ms();
        if (auth_state == AUTH_FAILED && mono >= fail_deadline_ms) {
            auth_state = AUTH_IDLE;
            mark_all_dirty();
        }
        if (repeat_active && repeat_rate > 0 && mono >= repeat_deadline_ms) {
            handle_key_action(repeat_key);
            repeat_deadline_ms = mono + (1000 / repeat_rate);
        }

        time_t now = time(NULL);
        struct tm tm;
        localtime_r(&now, &tm);
        int cur_minute = tm.tm_hour * 60 + tm.tm_min;
        if (cur_minute != last_minute) {
            mark_all_dirty();
        }
    }

    clear_password();
    if (auth_fd >= 0) close(auth_fd);
    if (auth_pid > 0) {
        kill(auth_pid, SIGKILL);
        while (waitpid(auth_pid, NULL, 0) < 0 && errno == EINTR) {}
    }

    if (session_lock) {
        if (locked && unlocked) {
            ext_session_lock_v1_unlock_and_destroy(session_lock);
        } else if (!locked) {
            ext_session_lock_v1_destroy(session_lock);
        }
        session_lock = NULL;
    }

    for (int i = 0; i < MAX_OUTPUTS; i++) {
        if (outputs[i].active) destroy_output_resources(&outputs[i]);
    }

    if (unlocked) {
        wl_display_roundtrip(display);
    }

    if (pointer) wl_pointer_destroy(pointer);
    if (keyboard) wl_keyboard_destroy(keyboard);
    if (seat) wl_seat_destroy(seat);
    if (lock_manager) ext_session_lock_manager_v1_destroy(lock_manager);
    if (shm) wl_shm_destroy(shm);
    if (compositor) wl_compositor_destroy(compositor);
    if (registry) wl_registry_destroy(registry);
    wl_display_disconnect(display);

    if (xkb_compose_state) xkb_compose_state_unref(xkb_compose_state);
    if (xkb_compose_table) xkb_compose_table_unref(xkb_compose_table);
    if (xkb_state) xkb_state_unref(xkb_state);
    if (xkb_keymap) xkb_keymap_unref(xkb_keymap);
    if (xkb_ctx) xkb_context_unref(xkb_ctx);

    return unlocked ? 0 : 1;
}

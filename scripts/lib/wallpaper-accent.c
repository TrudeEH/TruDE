/* Extract a dark/OLED-friendly accent color (#rrggbb) from a wallpaper image. */
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define BINS 36

static double clamp01(double v) { return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v); }

static void rgb_to_hsl(double r, double g, double b, double *h, double *s, double *l) {
    double mx = fmax(r, fmax(g, b));
    double mn = fmin(r, fmin(g, b));
    double d = mx - mn;
    *l = 0.5 * (mx + mn);
    if (d < 1e-6) {
        *h = 0.0;
        *s = 0.0;
        return;
    }
    *s = *l > 0.5 ? d / (2.0 - mx - mn) : d / (mx + mn);
    if (mx == r) *h = 60.0 * fmod((g - b) / d + 6.0, 6.0);
    else if (mx == g) *h = 60.0 * ((b - r) / d + 2.0);
    else *h = 60.0 * ((r - g) / d + 4.0);
}

static double hue_to_rgb(double p, double q, double t) {
    if (t < 0.0) t += 1.0;
    if (t > 1.0) t -= 1.0;
    if (t < 1.0 / 6.0) return p + (q - p) * 6.0 * t;
    if (t < 0.5) return q;
    if (t < 2.0 / 3.0) return p + (q - p) * (2.0 / 3.0 - t) * 6.0;
    return p;
}

static void hsl_to_rgb(double h, double s, double l, double *r, double *g, double *b) {
    if (s < 1e-6) {
        *r = *g = *b = l;
        return;
    }
    double q = l < 0.5 ? l * (1.0 + s) : l + s - l * s;
    double p = 2.0 * l - q;
    double hk = fmod(h / 360.0 + 1.0, 1.0);
    *r = hue_to_rgb(p, q, hk + 1.0 / 3.0);
    *g = hue_to_rgb(p, q, hk);
    *b = hue_to_rgb(p, q, hk - 1.0 / 3.0);
}

static double perceived_luma(double r, double g, double b) {
    return 0.2126 * r + 0.7152 * g + 0.0722 * b;
}

int main(int argc, char **argv) {
    if (argc != 2) return 1;
    GError *err = NULL;
    GdkPixbuf *pix = gdk_pixbuf_new_from_file_at_scale(argv[1], 96, 96, TRUE, &err);
    if (!pix) {
        if (err) g_error_free(err);
        return 1;
    }

    int w = gdk_pixbuf_get_width(pix);
    int h = gdk_pixbuf_get_height(pix);
    int stride = gdk_pixbuf_get_rowstride(pix);
    int nch = gdk_pixbuf_get_n_channels(pix);
    int has_alpha = gdk_pixbuf_get_has_alpha(pix);
    const guchar *pixels = gdk_pixbuf_get_pixels(pix);

    double bin_w[BINS] = {0}, bin_cos[BINS] = {0}, bin_sin[BINS] = {0}, bin_s[BINS] = {0};
    double total_w = 0.0;
    int counted = 0;

    for (int y = 0; y < h; y++) {
        const guchar *row = pixels + y * stride;
        for (int x = 0; x < w; x++) {
            const guchar *p = row + x * nch;
            if (has_alpha && p[3] < 128) continue;
            counted++;
            double r = p[0] / 255.0, g = p[1] / 255.0, b = p[2] / 255.0;
            double hue, sat, light;
            rgb_to_hsl(r, g, b, &hue, &sat, &light);
            if (sat < 0.14 || light < 0.08 || light > 0.94) continue;
            double weight = sat * sat * (1.0 - fabs(light - 0.52) * 1.15);
            if (weight <= 0.0) continue;
            int bin = (int)(hue / (360.0 / BINS)) % BINS;
            if (bin < 0) bin += BINS;
            double rad = hue * M_PI / 180.0;
            bin_w[bin] += weight;
            bin_cos[bin] += cos(rad) * weight;
            bin_sin[bin] += sin(rad) * weight;
            bin_s[bin] += sat * weight;
            total_w += weight;
        }
    }
    g_object_unref(pix);

    /* Fall back to neutral slate for genuinely monochrome wallpapers. */
    if (counted == 0 || total_w < counted * 0.008) {
        puts("#c0c4cc");
        return 0;
    }

    int best = 0;
    double best_score = -1.0;
    for (int i = 0; i < BINS; i++) {
        int prev = (i + BINS - 1) % BINS;
        int next = (i + 1) % BINS;
        double score = bin_w[prev] * 0.5 + bin_w[i] + bin_w[next] * 0.5;
        if (score > best_score) {
            best_score = score;
            best = i;
        }
    }

    int prev = (best + BINS - 1) % BINS;
    int next = (best + 1) % BINS;
    double wsum = bin_w[prev] * 0.5 + bin_w[best] + bin_w[next] * 0.5;
    double csum = bin_cos[prev] * 0.5 + bin_cos[best] + bin_cos[next] * 0.5;
    double ssum = bin_sin[prev] * 0.5 + bin_sin[best] + bin_sin[next] * 0.5;
    double sat_sum = bin_s[prev] * 0.5 + bin_s[best] + bin_s[next] * 0.5;

    double out_h = fmod(atan2(ssum, csum) * 180.0 / M_PI + 360.0, 360.0);
    double out_s = clamp01(sat_sum / wsum);
    if (out_s < 0.52) out_s = 0.52;
    if (out_s > 0.85) out_s = 0.85;

    /* Adjust HSL lightness so perceptual brightness sits in the sweet spot for
     * dark and pure-black OLED surfaces across all hues (blues to yellows). */
    double lo = 0.35, hi = 0.84, target_luma = 0.66;
    double r = 0.0, g = 0.0, b = 0.0;
    for (int iter = 0; iter < 16; iter++) {
        double mid = 0.5 * (lo + hi);
        hsl_to_rgb(out_h, out_s, mid, &r, &g, &b);
        if (perceived_luma(r, g, b) < target_luma) lo = mid;
        else hi = mid;
    }

    int ir = (int)lround(clamp01(r) * 255.0);
    int ig = (int)lround(clamp01(g) * 255.0);
    int ib = (int)lround(clamp01(b) * 255.0);
    printf("#%02x%02x%02x\n", ir, ig, ib);
    return 0;
}

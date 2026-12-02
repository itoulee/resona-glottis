// SPDX-License-Identifier: GPL-3.0-or-later
// Box screen, 320x172. Upper encoder selects and changes page.
// Lower encoder edits. LINK (default on) is the coupling:
//   vowel x gender x shift  ->  F1..F5
//   source                   ->  how much of BREATH is actually used
#include "ui.h"

#include "dsp.h"

static const uint16_t COL_BG = RESONA_RGB(18, 17, 14);
static const uint16_t COL_FG = RESONA_RGB(244, 236, 223);
static const uint16_t COL_DIM = RESONA_RGB(154, 145, 127);
static const uint16_t COL_GOLD = RESONA_RGB(215, 161, 90);
static const uint16_t COL_ACCENT = RESONA_RGB(226, 91, 42);
static const uint16_t COL_TRACK = RESONA_RGB(58, 52, 40);

static const char *kPageName[3] = {"LINK", "TONE", "OUT"};
static const uint8_t kPageLen[3] = {3, 4, 2};
static const uint8_t kPageParam[3][4] = {
    {P_VOWEL, P_GENDER, P_LINK, 0},
    {P_SOURCE, P_BREATH, P_SHIFT, P_GLIDE},
    {P_LEVEL, P_MIX, 0, 0},
};

static const char *kTitle = "GLOTTIS";

static float clampf(float x, float a, float b) {
    if (x < a) return a;
    if (x > b) return b;
    return x;
}

static float log2_approx(float x) {
    int e = 0;
    if (x < 1.0f) x = 1.0f;
    while (x >= 2.0f) {
        x *= 0.5f;
        e += 1;
    }
    float m = x - 1.0f;
    return (float)e + m * (1.0f - 0.5f * m);
}

static float hz_norm(float hz) {
    float u = (log2_approx(hz) - log2_approx(180.0f)) / (log2_approx(5400.0f) - log2_approx(180.0f));
    return clampf(u, 0.0f, 1.0f);
}

static void targets(const Screen &s, float out[5]) {
    glottis_formants(s.v[P_VOWEL], s.v[P_GENDER] * 0.01f, s.v[P_SHIFT], s.v[P_LINK], out);
}

static void copy_lit(char *b, int cap, const char *s) {
    int i = 0;
    if (cap <= 0) return;
    while (s[i] && i < cap - 1) {
        b[i] = s[i];
        i += 1;
    }
    b[i] = 0;
}

static int write_int(char *b, int cap, int v) {
    if (cap <= 1) {
        if (cap == 1) b[0] = 0;
        return 0;
    }
    char tmp[12];
    int n = 0;
    int neg = v < 0;
    unsigned u = neg ? (unsigned)(-v) : (unsigned)v;
    if (u == 0) tmp[n++] = '0';
    while (u && n < 12) {
        tmp[n++] = (char)('0' + (u % 10u));
        u /= 10u;
    }
    int i = 0;
    if (neg && i < cap - 1) b[i++] = '-';
    while (n > 0 && i < cap - 1) b[i++] = tmp[--n];
    b[i] = 0;
    return i;
}

static void append_int(char *b, int cap, int v) {
    int i = 0;
    while (b[i]) i += 1;
    if (i < cap) write_int(b + i, cap - i, v);
}

static void append_lit(char *b, int cap, const char *s) {
    int i = 0;
    while (b[i]) i += 1;
    int k = 0;
    while (s[k] && i < cap - 1) b[i++] = s[k++];
    b[i] = 0;
}

static void format_value(uint32_t p, float v, char *b, int cap) {
    if (p == P_VOWEL) {
        static const char *name[5] = {"A  AH", "E  EH", "I  IY", "O  OH", "U  UW"};
        int i = (int)(v + 0.5f);
        if (i < 0) i = 0;
        if (i > 4) i = 4;
        copy_lit(b, cap, name[i]);
        return;
    }
    if (p == P_LINK) {
        copy_lit(b, cap, v > 0.5f ? "ON" : "OFF");
        return;
    }
    int iv = (int)(v >= 0.0f ? v + 0.5f : v - 0.5f);
    if (p == P_SHIFT) {
        if (iv > 0) {
            b[0] = '+';
            b[1] = 0;
            write_int(b + 1, cap - 1, iv);
        } else {
            write_int(b, cap, iv);
        }
        append_lit(b, cap, " st");
        return;
    }
    write_int(b, cap, iv);
    if (p == P_LEVEL) append_lit(b, cap, " dB");
}

void screen_init(Screen &s, const char *) {
    s.page = 0;
    s.focus = 0;
    for (uint32_t i = 0; i < P_COUNT; ++i) s.v[i] = kParams[i].def;
    float f[5];
    targets(s, f);
    for (uint32_t i = 0; i < 5; ++i) s.bar[i] = hz_norm(f[i]);
}

void screen_set(Screen &s, uint32_t index, float value) {
    if (index < P_COUNT) s.v[index] = value;
}

void screen_tick(Screen &s) {
    float f[5];
    targets(s, f);
    for (uint32_t i = 0; i < 5; ++i) {
        float n = hz_norm(f[i]);
        s.bar[i] += (n - s.bar[i]) * 0.45f;
    }
}

static void draw_towers(const resona_ui *ui, const Screen &s, int x, int y, int h) {
    static const char *lab[5] = {"1", "2", "3", "4", "5"};
    for (int i = 0; i < 5; ++i) {
        int col = x + i * 26;
        int fill = (int)(s.bar[i] * (float)h);
        if (fill < 3) fill = 3;
        if (fill > h) fill = h;
        ui->rect(ui->ctx, col, y, 14, h, COL_TRACK);
        ui->rect(ui->ctx, col, y + h - fill, 14, fill, i < 2 ? COL_ACCENT : (i == 2 ? COL_GOLD : COL_DIM));
        ui->text(ui->ctx, col + 4, y + h + 3, 1, i < 3 ? COL_GOLD : COL_DIM, lab[i]);
    }
}

static void draw_mouth(const resona_ui *ui, const Screen &s) {
    const int cx = 78;
    const int cy = 104;
    int rx = 8 + (int)(s.bar[1] * 26.0f);
    int ry = 6 + (int)(s.bar[0] * 16.0f);
    if (rx > 32) rx = 32;
    if (ry > 18) ry = 18;
    resona_ui_ellipse(ui, cx, cy, rx + 7, ry + 6, s.v[P_LINK] > 0.5f ? COL_GOLD : COL_DIM);
    resona_ui_ellipse_fill(ui, cx, cy, rx, ry, COL_TRACK);
    resona_ui_ellipse(ui, cx, cy, rx > 4 ? rx - 3 : 2, ry > 3 ? ry - 2 : 2, COL_ACCENT);
    int slit = 3 + (int)(s.v[P_SOURCE] * 0.14f);
    if (slit > 16) slit = 16;
    resona_ui_ellipse_fill(ui, cx, cy + ry + 12, slit, 3, COL_ACCENT);
}

static void draw_meter(const resona_ui *ui, int x, int y, int h, float amount, uint16_t color, const char *label) {
    if (amount < 0.0f) amount = 0.0f;
    if (amount > 1.0f) amount = 1.0f;
    int fill = (int)(amount * (float)h);
    ui->rect(ui->ctx, x, y, 18, h, COL_TRACK);
    if (fill > 0) ui->rect(ui->ctx, x, y + h - fill, 18, fill, color);
    ui->text(ui->ctx, x, y + h + 3, 1, COL_DIM, label);
}

static void draw_pages(const resona_ui *ui, int page) {
    for (int i = 0; i < 3; ++i) {
        int x = 168 + i * 50;
        if (i == page) ui->rect(ui->ctx, x, 5, 46, 16, COL_ACCENT);
        ui->text(ui->ctx, x + 6, 8, 1, i == page ? COL_BG : COL_DIM, kPageName[i]);
    }
}

static void draw_focus(const resona_ui *ui, const Screen &s) {
    char value[16];
    uint32_t p = kPageParam[s.page][s.focus];
    format_value(p, s.v[p], value, (int)sizeof value);
    float span = kParams[p].max - kParams[p].min;
    float t = span > 0.0f ? (s.v[p] - kParams[p].min) / span : 0.0f;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    int w = (int)(t * 150.0f);
    ui->rect(ui->ctx, 8, 158, 150, 6, COL_TRACK);
    if (w > 0) ui->rect(ui->ctx, 8, 158, w > 150 ? 150 : w, 6, COL_GOLD);
    ui->text(ui->ctx, 166, 154, 1, COL_DIM, kParams[p].name);
    ui->text(ui->ctx, 230, 150, 2, COL_FG, value);
}

void screen_draw(const Screen &s, const resona_ui *ui) {
    int vowel = (int)(s.v[P_VOWEL] + 0.5f);
    if (vowel < 0) vowel = 0;
    if (vowel > 4) vowel = 4;
    static const char *glyph[5] = {"A", "E", "I", "O", "U"};
    static const char *spoken[5] = {"AH", "EH", "IY", "OH", "UW"};
    char hz[24];
    float f[5];

    ui->clear(ui->ctx, COL_BG);
    ui->rect(ui->ctx, 0, 24, 320, 1, COL_TRACK);
    ui->text(ui->ctx, 8, 6, 2, COL_FG, kTitle);
    draw_pages(ui, s.page);

    targets(s, f);
    hz[0] = 0;
    append_int(hz, (int)sizeof hz, (int)(f[0] + 0.5f));
    append_lit(hz, (int)sizeof hz, " ");
    append_int(hz, (int)sizeof hz, (int)(f[1] + 0.5f));
    append_lit(hz, (int)sizeof hz, " ");
    append_int(hz, (int)sizeof hz, (int)(f[2] + 0.5f));

    if (s.page == 0) {
        ui->text(ui->ctx, 12, 34, 4, COL_FG, glyph[vowel]);
        ui->text(ui->ctx, 16, 66, 1, COL_GOLD, spoken[vowel]);
        ui->text(ui->ctx, 8, 140, 1, COL_DIM, hz);
        draw_mouth(ui, s);
    } else if (s.page == 1) {
        draw_meter(ui, 16, 36, 72, s.v[P_SOURCE] * 0.01f, COL_ACCENT, "SRC");
        draw_meter(ui, 44, 36, 72, s.v[P_BREATH] * 0.01f, COL_GOLD, "AIR");
        if (s.v[P_LINK] > 0.5f) {
            draw_meter(ui, 72, 36, 72, s.v[P_BREATH] * s.v[P_SOURCE] * 0.0001f, COL_FG, "USE");
        }
        ui->text(ui->ctx, 16, 132, 1, COL_DIM, hz);
    } else {
        float level = (s.v[P_LEVEL] + 18.0f) / 30.0f;
        float mix = s.v[P_MIX] * 0.01f;
        int lw = (int)(clampf(level, 0.0f, 1.0f) * 120.0f);
        int mw = (int)(clampf(mix, 0.0f, 1.0f) * 120.0f);
        ui->text(ui->ctx, 16, 40, 1, COL_DIM, "OUT");
        ui->rect(ui->ctx, 16, 54, 120, 16, COL_TRACK);
        if (lw > 0) ui->rect(ui->ctx, 16, 54, lw, 16, COL_ACCENT);
        ui->text(ui->ctx, 16, 78, 1, COL_DIM, "WET");
        ui->rect(ui->ctx, 16, 92, 120, 16, COL_TRACK);
        if (mw > 0) ui->rect(ui->ctx, 16 + 120 - mw, 92, mw, 16, COL_GOLD);
        ui->text(ui->ctx, 16, 120, 1, COL_DIM, hz);
    }

    draw_towers(ui, s, 176, 36, 88);
    draw_focus(ui, s);
}

static void nudge(Screen &s, int32_t detents) {
    if (detents == 0) return;
    uint32_t p = kPageParam[s.page][s.focus];
    if (p == P_LINK) {
        s.v[p] = detents > 0 ? 1.0f : 0.0f;
        return;
    }
    float step = 1.0f;
    if (p == P_VOWEL) step = 0.25f;
    else if (p == P_SHIFT || p == P_LEVEL) step = 1.0f;
    else step = (kParams[p].max - kParams[p].min) / 40.0f;
    s.v[p] = clampf(s.v[p] + step * (float)detents, kParams[p].min, kParams[p].max);
}

int screen_event(Screen &s, const resona_event &e) {
    const int len = kPageLen[s.page];
    if (e.input == RESONA_INPUT_SELECTOR) {
        if (e.kind == RESONA_EVENT_TURN) {
            int f = s.focus + (e.value >= 0 ? 1 : -1);
            if (e.value < 0 && s.focus == 0) f = len - 1;
            if (e.value > 0 && s.focus == len - 1) f = 0;
            if (e.value == 0) return -1;
            s.focus = f;
            return -1;
        }
        if (e.kind == RESONA_EVENT_CLICK) {
            s.page = (s.page + 1) % 3;
            s.focus = 0;
            return -1;
        }
        return -1;
    }
    if (e.input == RESONA_INPUT_CUSTOMIZE) {
        uint32_t p = kPageParam[s.page][s.focus];
        if (e.kind == RESONA_EVENT_TURN) {
            nudge(s, e.value);
            return (int)p;
        }
        if (e.kind == RESONA_EVENT_CLICK) {
            if (p == P_LINK) s.v[p] = s.v[p] > 0.5f ? 0.0f : 1.0f;
            else s.v[p] = kParams[p].def;
            return (int)p;
        }
    }
    return -1;
}

float screen_value(const Screen &s, uint32_t index) {
    return index < P_COUNT ? s.v[index] : 0.0f;
}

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

static void draw_row(const resona_ui *ui, int y, int on, const char *label, const char *value) {
    if (on) ui->rect(ui->ctx, 6, y, 150, 22, COL_ACCENT);
    ui->text(ui->ctx, 12, y + 4, 1, on ? COL_BG : COL_DIM, label);
    ui->text(ui->ctx, 78, y + 4, 1, on ? COL_BG : COL_FG, value);
}

static void draw_formants(const resona_ui *ui, const Screen &s, int x, int y) {
    float f[5];
    targets(s, f);
    static const char *lab[5] = {"F1", "F2", "F3", "F4", "F5"};
    for (uint32_t i = 0; i < 5; ++i) {
        int row = y + (int)i * 18;
        char hz[8];
        write_int(hz, (int)sizeof hz, (int)(f[i] + 0.5f));
        ui->text(ui->ctx, x, row, 1, i < 3 ? COL_GOLD : COL_DIM, lab[i]);
        ui->rect(ui->ctx, x + 22, row + 2, 92, 8, COL_TRACK);
        int w = (int)(s.bar[i] * 92.0f);
        if (w > 0) ui->rect(ui->ctx, x + 22, row + 2, w, 8, i < 3 ? COL_ACCENT : COL_GOLD);
        ui->text(ui->ctx, x + 118, row, 1, COL_FG, hz);
    }
}

void screen_draw(const Screen &s, const resona_ui *ui) {
    char page[8];
    char value[16];
    ui->clear(ui->ctx, COL_BG);
    ui->text(ui->ctx, 8, 6, 2, COL_FG, kTitle);
    page[0] = (char)('1' + s.page);
    page[1] = '/';
    page[2] = '3';
    page[3] = 0;
    ui->text(ui->ctx, 250, 8, 1, COL_GOLD, kPageName[s.page]);
    ui->text(ui->ctx, 292, 8, 1, COL_DIM, page);

    const int n = kPageLen[s.page];
    for (int i = 0; i < n; ++i) {
        uint32_t p = kPageParam[s.page][i];
        format_value(p, s.v[p], value, (int)sizeof value);
        draw_row(ui, 28 + i * 26, i == s.focus, kParams[p].name, value);
    }

    if (s.page == 0) {
        draw_formants(ui, s, 164, 30);
        ui->text(ui->ctx, 8, 112, 1, COL_DIM, s.v[P_LINK] > 0.5f ? "F TRACKS VOWEL TRACT PITCH" : "F TRACKS VOWEL AND TRACT");
        ui->text(ui->ctx, 8, 128, 1, COL_DIM, s.v[P_LINK] > 0.5f ? "BREATH FOLLOWS SOURCE" : "BREATH IS INDEPENDENT");
    } else if (s.page == 1 && s.v[P_LINK] > 0.5f) {
        char ghost[16];
        int eff = (int)(s.v[P_BREATH] * s.v[P_SOURCE] * 0.01f + 0.5f);
        copy_lit(ghost, (int)sizeof ghost, "AIR ");
        write_int(ghost + 4, (int)sizeof ghost - 4, eff);
        ui->text(ui->ctx, 8, 140, 1, COL_GOLD, ghost);
        draw_formants(ui, s, 164, 28);
    } else {
        draw_formants(ui, s, 164, 28);
    }

    ui->text(ui->ctx, 8, 156, 1, COL_DIM, "SEL pick/page   CUS edit");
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

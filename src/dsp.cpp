// Glottis: monophonic source-filter voice.
// Pitch of the input drives a polyBLEP glottal buzz (or the input itself),
// then five cascade formants and a lip differentiator.
// LINK ties formants to pitch, and breath to the glottal/source crossfade.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "dsp.h"

#include <resona/math.h>

static const float kVow[5][3] = {
    {730.0f, 1090.0f, 2440.0f},
    {530.0f, 1840.0f, 2480.0f},
    {270.0f, 2290.0f, 3010.0f},
    {570.0f, 840.0f, 2410.0f},
    {300.0f, 870.0f, 2240.0f},
};

static const float kBw[5] = {78.0f, 90.0f, 140.0f, 200.0f, 280.0f};

static float clampf(float x, float a, float b) {
    if (x < a) return a;
    if (x > b) return b;
    return x;
}

void glottis_formants(float vowel, float gender, float shift, float link, float out[5]) {
    float x = clampf(vowel, 0.0f, 3.999f);
    uint32_t i = (uint32_t)x;
    float t = x - (float)i;
    float scale = 0.88f + gender * 0.5f;
    if (link > 0.5f) {
        scale *= resona_powf(2.0f, shift * 0.06f / 12.0f);
    }
    out[0] = (kVow[i][0] * (1.0f - t) + kVow[i + 1][0] * t) * scale;
    out[1] = (kVow[i][1] * (1.0f - t) + kVow[i + 1][1] * t) * scale;
    out[2] = (kVow[i][2] * (1.0f - t) + kVow[i + 1][2] * t) * scale;
    out[3] = 3400.0f * scale;
    out[4] = 4500.0f * scale;
    if (out[4] > 5400.0f) out[4] = 5400.0f;
    if (out[0] < 90.0f) out[0] = 90.0f;
}

static float noise(Dsp &d) {
    uint32_t x = d.noise;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    d.noise = x;
    return (float)(x & 65535u) * (1.0f / 32768.0f) - 1.0f;
}

static float polyblep(float t, float dt) {
    if (t < dt) {
        float p = t / dt;
        return p + p - p * p - 1.0f;
    }
    if (t > 1.0f - dt) {
        float p = (t - 1.0f) / dt;
        return p * p + p + p + 1.0f;
    }
    return 0.0f;
}

static float breath_amount(const Dsp &d) {
    if (d.link > 0.5f) return d.breath * d.source;
    return d.breath;
}

static void retarget(Dsp &d) {
    float next[5];
    glottis_formants(d.vowel, d.gender, d.shift, d.link, next);
    for (uint32_t k = 0; k < 5; ++k) {
        d.f[k] += (next[k] - d.f[k]) * 0.35f;
        float bw = kBw[k] * (0.9f + d.gender * 0.25f);
        float R = resona_expf(-RESONA_PI * bw / d.sr);
        if (R > 0.992f) R = 0.992f;
        float th = 2.0f * RESONA_PI * d.f[k] / d.sr;
        d.b1[k] = 2.0f * R * resona_cosf(th);
        d.b2[k] = -R * R;
        d.a[k] = 1.0f - d.b1[k] - d.b2[k];
        if (d.a[k] < 0.0008f) d.a[k] = 0.0008f;
    }
}

static void clear_audio(Dsp &d);

void dsp_init(Dsp &d) {
    d.sr = 48000.0f;
    d.vowel = 2.0f;
    d.gender = 0.35f;
    d.source = 0.7f;
    d.breath = 0.18f;
    d.shift = 0.0f;
    d.glide = 0.4f;
    d.level = 1.0f;
    d.mix = 1.0f;
    d.link = 1.0f;
    clear_audio(d);
    retarget(d);
}

static void clear_audio(Dsp &d) {
    for (uint32_t k = 0; k < 5; ++k) {
        d.f[k] = 0.0f;
        d.a[k] = 1.0f;
        d.b1[k] = 0.0f;
        d.b2[k] = 0.0f;
        d.y1[k] = 0.0f;
        d.y2[k] = 0.0f;
    }
    d.lp = 0.0f;
    d.env = 0.0f;
    d.period = 240.0f;
    d.period_target = 240.0f;
    d.phase = 0.0f;
    d.pre = 0.0f;
    d.lip = 0.0f;
    d.dc_x = 0.0f;
    d.dc_y = 0.0f;
    d.since = 0;
    d.high = 0;
    d.noise = 0x6d2b79f5u;
}

void dsp_reset(Dsp &d) {
    clear_audio(d);
    retarget(d);
}

void dsp_param(Dsp &d, uint32_t index, float value) {
    switch (index) {
    case P_VOWEL:
        d.vowel = value;
        break;
    case P_GENDER:
        d.gender = value * 0.01f;
        break;
    case P_SOURCE:
        d.source = value * 0.01f;
        break;
    case P_BREATH:
        d.breath = value * 0.01f;
        break;
    case P_SHIFT:
        d.shift = value;
        break;
    case P_GLIDE:
        d.glide = value * 0.01f;
        break;
    case P_LEVEL:
        d.level = resona_db_to_lin(value);
        break;
    case P_MIX:
        d.mix = value * 0.01f;
        break;
    case P_LINK:
        d.link = value > 0.5f ? 1.0f : 0.0f;
        break;
    default:
        break;
    }
}

void dsp_process(Dsp &d, const float *in, float *out, uint32_t frames) {
    retarget(d);
    const float g = 0.002f + d.glide * 0.02f;
    const float breath = breath_amount(d);
    for (uint32_t n = 0; n < frames; ++n) {
        const float x = in[n];
        d.lp += (x - d.lp) * 0.11f;
        d.env += (resona_fabsf(x) - d.env) * 0.0025f;
        const float th = d.env * 0.55f > 0.008f ? d.env * 0.55f : 0.008f;
        d.since += 1;
        if (!d.high && d.lp > th) {
            if (d.since > 48u && d.since < 700u) {
                d.period_target = d.period_target * 0.65f + (float)d.since * 0.35f;
            }
            d.since = 0;
            d.high = 1;
        } else if (d.high && d.lp < -th * 0.6f) {
            d.high = 0;
        }
        d.period += (d.period_target - d.period) * g;
        d.period = clampf(d.period, 48.0f, 700.0f);

        const float pre = x - 0.96f * d.pre;
        d.pre = x;

        const float freq = (d.sr / d.period) * resona_powf(2.0f, d.shift / 12.0f);
        float inc = freq / d.sr;
        if (inc > 0.45f) inc = 0.45f;
        d.phase += inc;
        if (d.phase >= 1.0f) d.phase -= 1.0f;
        float saw = 2.0f * d.phase - 1.0f;
        saw -= polyblep(d.phase, inc);
        const float dc = saw - d.dc_x + 0.995f * d.dc_y;
        d.dc_x = saw;
        d.dc_y = dc;

        float amp = d.env * 7.0f;
        amp = clampf(amp, 0.0f, 1.0f);
        const float air = noise(d) * breath * (0.15f + amp);
        const float glo = (dc * (1.0f - breath * 0.85f) + air) * (0.2f + 0.8f * amp);
        const float excit = pre * (1.0f - d.source) + glo * d.source;

        float y = excit;
        for (uint32_t k = 0; k < 5; ++k) {
            const float o = d.a[k] * y + d.b1[k] * d.y1[k] + d.b2[k] * d.y2[k];
            d.y2[k] = d.y1[k];
            d.y1[k] = o;
            y = o;
        }
        const float lip = y - d.lip;
        d.lip = y;
        float wet = lip * 2.4f * d.level;
        wet = clampf(wet, -3.0f, 3.0f);
        wet = resona_tanhf(wet);
        out[n] = x * (1.0f - d.mix) + wet * d.mix;
    }
}

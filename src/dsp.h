// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef DSP_H
#define DSP_H

#include <stdint.h>

#include "params.h"

struct Dsp {
    float sr;
    float vowel;
    float gender;
    float source;
    float breath;
    float shift;
    float glide;
    float level;
    float mix;
    float link;

    float f[5];
    float a[5];
    float b1[5];
    float b2[5];
    float y1[5];
    float y2[5];

    float lp;
    float env;
    float period;
    float period_target;
    float phase;
    float pre;
    float lip;
    float dc_x;
    float dc_y;
    uint32_t since;
    uint32_t noise;
    uint8_t high;
};

void dsp_init(Dsp &d);
void dsp_reset(Dsp &d);
void dsp_param(Dsp &d, uint32_t index, float value);
void dsp_process(Dsp &d, const float *in, float *out, uint32_t frames);

// Target formant frequencies in Hz. gender is 0..1, shift is semitones.
// link > 0.5 ties the tract to pitch (about +6% per octave).
void glottis_formants(float vowel, float gender, float shift, float link, float out[5]);

#endif

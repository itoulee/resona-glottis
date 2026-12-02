// Glottis — physical source-filter voice for the Resona Box.
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef PARAMS_H
#define PARAMS_H

#include <stdint.h>

#include <resona/module.h>

enum Param : uint32_t {
    P_VOWEL,
    P_GENDER,
    P_SOURCE,
    P_BREATH,
    P_SHIFT,
    P_GLIDE,
    P_LEVEL,
    P_MIX,
    P_LINK,
    P_COUNT,
};

// name (12 characters at most), minimum, maximum, default, unit
const resona_param kParams[P_COUNT] = {
    {"VOWEL", 0.0f, 4.0f, 2.0f, ""},
    {"GENDER", 0.0f, 100.0f, 35.0f, "%"},
    {"SOURCE", 0.0f, 100.0f, 70.0f, "%"},
    {"BREATH", 0.0f, 100.0f, 18.0f, "%"},
    {"SHIFT", -12.0f, 12.0f, 0.0f, "st"},
    {"GLIDE", 0.0f, 100.0f, 40.0f, "%"},
    {"LEVEL", -18.0f, 12.0f, 0.0f, "dB"},
    {"MIX", 0.0f, 100.0f, 100.0f, "%"},
    {"LINK", 0.0f, 1.0f, 1.0f, ""},
};

#endif

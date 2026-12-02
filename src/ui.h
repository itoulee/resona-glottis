// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef UI_H
#define UI_H

#include <resona/module.h>
#include <resona/ui.h>

#include "params.h"

// Two-encoder screen. Page 0 is the link view: vowel, tract and LINK
// move F1–F5 together. The box font has no CJK, so vowels are A E I O U.
struct Screen {
    float v[P_COUNT];
    int page;
    int focus;
    float bar[5];
};

void screen_init(Screen &s, const char *title);
void screen_set(Screen &s, uint32_t index, float value);
void screen_tick(Screen &s);
void screen_draw(const Screen &s, const resona_ui *ui);
int screen_event(Screen &s, const resona_event &e);
float screen_value(const Screen &s, uint32_t index);

#endif

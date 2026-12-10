// params.h: parameters for Trance Saw Lead (org.jemaeld.trance-saw-lead).
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef PARAMS_H
#define PARAMS_H

#include <stdint.h>

#include <resona/module.h>

// Three pages of four knobs:
//   1: MIX, LEVEL, OCTAVE, DETUNE
//   2: CUTOFF, RESO, FILT ENV, GLIDE
//   3: SCOOP, SCOOP MS, DELAY, DLY TIME
enum Param : uint32_t {
    P_MIX = 0,
    P_LEVEL,
    P_OCTAVE,
    P_DETUNE,
    P_CUTOFF,
    P_RESO,
    P_FENV,
    P_GLIDE,
    P_SCOOP,
    P_SCOOP_MS,
    P_DELAY,
    P_DLY_TIME,
    P_COUNT,
};

// name (12 characters at most), minimum, maximum, default, unit
const resona_param kParams[P_COUNT] = {
    {"MIX",       0.0f,   100.0f,  100.0f, "%"},
    {"LEVEL",   -24.0f,     6.0f,   -6.0f, "dB"},
    {"OCTAVE",   -2.0f,     1.0f,    0.0f, ""},
    {"DETUNE",    0.0f,    50.0f,   14.0f, "ct"},
    {"CUTOFF",  200.0f, 12000.0f, 2400.0f, "Hz"},
    {"RESO",      0.0f,   100.0f,   25.0f, "%"},
    {"FILT ENV",  0.0f,   100.0f,   45.0f, "%"},
    {"GLIDE",     0.0f,   300.0f,   40.0f, "ms"},
    {"SCOOP",     0.0f,    12.0f,    2.0f, "st"},
    {"SCOOP MS", 10.0f,   300.0f,   70.0f, "ms"},
    {"DELAY",     0.0f,   100.0f,   35.0f, "%"},
    {"DLY TIME", 50.0f,   650.0f,  346.0f, "ms"},
};

#endif

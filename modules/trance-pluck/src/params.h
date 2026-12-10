// params.h: parameters for Trance Pluck (org.jemaeld.trance-pluck).
// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef PARAMS_H
#define PARAMS_H

#include <stdint.h>

#include <resona/module.h>

// Three pages of four knobs:
//   1: MIX, LEVEL, OCTAVE, WAVE
//   2: CUTOFF, RESO, FILT ENV, FILT DEC
//   3: DECAY, DETUNE, DELAY, DLY TIME
enum Param : uint32_t {
    P_MIX = 0,
    P_LEVEL,
    P_OCTAVE,
    P_WAVE,
    P_CUTOFF,
    P_RESO,
    P_FENV,
    P_FDEC,
    P_DECAY,
    P_DETUNE,
    P_DELAY,
    P_DLY_TIME,
    P_COUNT,
};

// name (12 characters at most), minimum, maximum, default, unit
const resona_param kParams[P_COUNT] = {
    {"MIX",       0.0f,   100.0f,  100.0f, "%"},
    {"LEVEL",   -24.0f,     6.0f,    0.0f, "dB"},
    {"OCTAVE",   -2.0f,     1.0f,    0.0f, ""},
    {"WAVE",      0.0f,   100.0f,   30.0f, "%"},
    {"CUTOFF",   80.0f,  8000.0f,  350.0f, "Hz"},
    {"RESO",      0.0f,   100.0f,   60.0f, "%"},
    {"FILT ENV",  0.0f,   100.0f,   80.0f, "%"},
    {"FILT DEC", 20.0f,  1000.0f,  160.0f, "ms"},
    {"DECAY",    40.0f,  2000.0f,  320.0f, "ms"},
    {"DETUNE",    0.0f,    50.0f,   10.0f, "ct"},
    {"DELAY",     0.0f,   100.0f,   35.0f, "%"},
    {"DLY TIME", 50.0f,   650.0f,  354.0f, "ms"},
};

#endif

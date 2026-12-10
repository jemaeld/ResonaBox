// dsp.h: state and entry points for Trance Saw Lead (org.jemaeld.trance-saw-lead).
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The pitch tracker is adapted from ITG Whammy DSP by Isamu Sam (isamutheguitar),
// https://github.com/isamutheguitar/Resona-ITG-Whammy (GPL-3.0).
#ifndef DSP_H
#define DSP_H

#include <stdint.h>

#include "params.h"

struct Dsp {
    // ---- Parameters (user units) ----
    float mix;          // 0..100 %  (0 = guitar only, 100 = synth only)
    float level_db;     // synth output level
    int32_t octave;     // -2..+1
    float detune_ct;    // spread of the outer saws, cents
    float cutoff_hz;
    float reso;         // 0..100 %
    float fenv;         // 0..100 % filter-envelope depth
    float glide_ms;
    float scoop_st;     // semitones the note slides up from
    float scoop_ms;
    float delay_pct;
    float dly_time_ms;

    // ---- Derived (computed in dsp_param) ----
    float dry_gain, wet_gain;
    float level_lin;
    float detune_up, detune_dn;     // frequency ratios of the outer saws
    float glide_coef;               // per control tick
    float scoop_decay;              // per control tick
    float res_k;                    // SVF damping (1/Q)
    float delay_target;             // samples
    float delay_wet;

    // ---- Pitch tracker (16 kHz YIN, adapted from ITG Whammy) ----
    static constexpr uint32_t kYinBufSize = 1024u;
    static constexpr uint32_t kYinBufMask = kYinBufSize - 1u;
    static constexpr uint32_t kYinWindow = 256u;
    static constexpr uint32_t kTauMin = 12u;    // ~1333 Hz
    static constexpr uint32_t kTauMax = 200u;   // ~80 Hz
    float lpf_b0, lpf_b1, lpf_b2, lpf_a1, lpf_a2;
    float lpf_z1, lpf_z2;
    float yin_buf[kYinBufSize];
    float yin_diff[kTauMax + 1u];
    uint32_t yin_write, yin_snap_write, yin_ds_cnt;
    float yin_ds_acc;
    uint32_t yin_tau, yin_half;
    float yin_partial_sum, yin_running_sum;
    float block_energy;
    uint32_t energy_cnt;
    float last_period_16k;      // 0 = no pitch
    float cand_period_16k;
    uint32_t cand_count;
    float env_fast, env_slow;
    uint32_t attack_hold;

    // ---- Note / gate ----
    float gate_env;             // ~10 ms power follower
    bool gate_open;
    bool note_on;
    bool retrigger;             // a picked attack was seen
    uint32_t ctrl_cnt;

    // ---- Voice (control rate: every 16 samples) ----
    float pitch_l2;             // current log2(Hz), after glide
    float scoop_now;            // semitones below the note, decaying to 0
    float fenv_now;             // 1 -> 0
    float amp_target;
    float amp;
    float phase[3];
    float dt[3];
    // TPT state-variable low-pass
    float svf_a1, svf_a2, svf_a3, svf_k;
    float svf_ic1, svf_ic2;

    // ---- Delay (synth only) ----
    static constexpr uint32_t kDlySize = 32768u;   // 682 ms at 48 kHz
    static constexpr uint32_t kDlyMask = kDlySize - 1u;
    int16_t dly_buf[kDlySize];
    uint32_t dly_write;
    float dly_cur;              // smoothed delay time in samples
    float dly_lp;               // feedback tone filter state
};

void dsp_init(Dsp &d);
void dsp_reset(Dsp &d);
void dsp_param(Dsp &d, uint32_t index, float value);
void dsp_process(Dsp &d, const float *in, float *out, uint32_t frames);

#endif

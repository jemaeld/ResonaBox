// dsp.h: state and entry points for Trance Pluck (org.jemaeld.trance-pluck).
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
    float level_db;
    int32_t octave;     // -2..+1
    float wave;         // 0 = saw, 100 = square
    float cutoff_hz;
    float reso;
    float fenv;         // 0..100 % (up to +6 octaves)
    float fdec_ms;
    float decay_ms;
    float detune_ct;
    float delay_pct;
    float dly_time_ms;

    // ---- Derived (computed in dsp_param) ----
    float dry_gain, wet_gain;
    float level_lin;
    float sq_mix;                   // 0..1
    float detune_up, detune_dn;
    float fenv_decay;               // per control tick
    float amp_decay;                // per sample
    float res_k;
    float delay_target;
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
    uint32_t est_seq;           // counts accepted pitch estimates
    float env_fast, env_slow;
    uint32_t attack_hold;

    // ---- Triggering ----
    float gate_env;
    bool gate_open;
    bool pick_pending;          // a pick was seen; waiting for its fresh pitch
    uint32_t pick_seq;          // est_seq at the pick
    uint32_t pick_wait;         // control ticks waited
    float note_l2;              // log2 Hz of the sounding note (0 = none)
    uint32_t ctrl_cnt;

    // ---- Voice ----
    float fenv_now;             // 1 -> 0, control rate
    float amp_env;              // AD envelope, per sample
    float amp_peak;             // velocity of the current pluck
    bool amp_attack;
    float amp_gate;             // 1 while the string sounds, fades out after
    float phase[2];
    float dt[2];
    float svf_a1, svf_a2, svf_a3, svf_k;
    float svf_ic1, svf_ic2;

    // ---- Delay (synth only) ----
    static constexpr uint32_t kDlySize = 32768u;   // 682 ms at 48 kHz
    static constexpr uint32_t kDlyMask = kDlySize - 1u;
    int16_t dly_buf[kDlySize];
    uint32_t dly_write;
    float dly_cur;
    float dly_lp;
};

void dsp_init(Dsp &d);
void dsp_reset(Dsp &d);
void dsp_param(Dsp &d, uint32_t index, float value);
void dsp_process(Dsp &d, const float *in, float *out, uint32_t frames);

#endif

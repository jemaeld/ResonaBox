// dsp.cpp: Trance Pluck — every picked note fires a resonant synth pluck (Insomnia-era trance).
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Signal flow
//   guitar -> 600 Hz LPF -> 16 kHz YIN (pitch) + level follower (gate) + pick detector
//   pick   -> wait for the new note's pitch (max ~40 ms) -> trigger
//   note   -> 2 detuned PolyBLEP oscillators (saw..square) -> resonant TPT low-pass whose
//             cutoff snaps open and decays -> soft clip -> AD envelope -> feedback delay -> mix
//
// The YIN tracker (step_yin / finish_yin) is adapted from ITG Whammy DSP by
// Isamu Sam (isamutheguitar), GPL-3.0: https://github.com/isamutheguitar/Resona-ITG-Whammy
#include "dsp.h"

#include <resona/math.h>

namespace {

constexpr float kFs = 48000.0f;
constexpr float kYinFs = 16000.0f;
constexpr uint32_t kCtrl = 16u;                 // control-rate divider (0.33 ms)
constexpr float kNoiseGatePower = 1.0e-6f;      // YIN gives up below -60 dB
constexpr float kYinThreshold = 0.12f;
constexpr uint32_t kAttackHoldSamples = 600u;   // 12.5 ms: ignore pitch during the pick
constexpr float kGateOpen = 1.0e-5f;            // -50 dB (power)
constexpr float kGateClose = 3.0e-6f;           // -55 dB: hysteresis
constexpr float kGateCoef = 0.002f;             // ~10 ms power follower
constexpr float kAmpAttackStep = 1.0f / 96.0f; // 2 ms linear attack
constexpr float kGateRelease = 0.0004f;         // per sample: ~50 ms once the string stops
constexpr uint32_t kPickTimeout = 120u;         // control ticks: 40 ms
constexpr float kDlyFeedback = 0.42f;
constexpr float kSynthGain = 0.8f;

inline float clampf(float x, float lo, float hi)
{
    if (!(x == x)) {
        return 0.0f;
    }
    return x < lo ? lo : (x > hi ? hi : x);
}

inline float flush(float x)
{
    return (x > -1.0e-20f && x < 1.0e-20f) ? 0.0f : x;
}

// Cheap soft clip, monotonic up to |x| = 3 and clamped beyond.
inline float soft_clip(float x)
{
    x = clampf(x, -3.0f, 3.0f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

inline float poly_blep(float t, float dt)
{
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

// One-pole coefficient that reaches 1/e after `ms`, applied every `period` samples.
inline float tick_coef(float ms, float period)
{
    if (ms <= 0.0f) {
        return 1.0f;
    }
    return 1.0f - resona_expf(-period / (ms * 0.001f * kFs));
}

inline float poly_square(float t, float dt)
{
    float t2 = t + 0.5f;
    if (t2 >= 1.0f) t2 -= 1.0f;
    const float naive = t < 0.5f ? 1.0f : -1.0f;
    return naive + poly_blep(t, dt) - poly_blep(t2, dt);
}

void update_mix(Dsp &d)
{
    const float m = d.mix;
    if (m <= 50.0f) {
        d.dry_gain = 1.0f;
        d.wet_gain = m * 0.02f;
    } else {
        d.dry_gain = (100.0f - m) * 0.02f;
        d.wet_gain = 1.0f;
    }
}

void compute_tracker_lpf(Dsp &d)
{
    // 2nd-order Butterworth LPF at 600 Hz (sidechain for YIN)
    const float w0 = 2.0f * RESONA_PI * 600.0f / kFs;
    const float c = resona_cosf(w0);
    const float alpha = resona_sinf(w0) / 1.41421356f;
    const float a0 = 1.0f / (1.0f + alpha);
    d.lpf_b0 = (1.0f - c) * 0.5f * a0;
    d.lpf_b1 = (1.0f - c) * a0;
    d.lpf_b2 = d.lpf_b0;
    d.lpf_a1 = -2.0f * c * a0;
    d.lpf_a2 = (1.0f - alpha) * a0;
}

// ---------------- Pitch tracker (adapted from ITG Whammy) ----------------

uint32_t local_min(const float *diff, uint32_t lo, uint32_t hi, float *val)
{
    if (lo < Dsp::kTauMin) lo = Dsp::kTauMin;
    if (hi > Dsp::kTauMax) hi = Dsp::kTauMax;
    if (lo > hi) lo = hi;
    uint32_t best = lo;
    float best_val = diff[lo];
    for (uint32_t t = lo + 1u; t <= hi; ++t) {
        if (diff[t] < best_val) {
            best_val = diff[t];
            best = t;
        }
    }
    *val = best_val;
    return best;
}

void finish_yin(Dsp &d)
{
    uint32_t best_tau = 0u;
    float min_val = 1.0e9f;
    uint32_t min_tau = Dsp::kTauMin;

    for (uint32_t tau = Dsp::kTauMin; tau < Dsp::kTauMax; ++tau) {
        const float val = d.yin_diff[tau];
        if (val < min_val) {
            min_val = val;
            min_tau = tau;
        }
        if (val < kYinThreshold) {
            while (tau + 1u < Dsp::kTauMax && d.yin_diff[tau + 1u] < d.yin_diff[tau]) {
                ++tau;
            }
            best_tau = tau;
            break;
        }
    }

    if (best_tau == 0u) {
        if (min_val < 0.20f && d.last_period_16k > 0.0f) {
            const float r = (float)min_tau / d.last_period_16k;
            if (r >= 0.80f && r <= 1.25f) {
                best_tau = min_tau;
            } else {
                return;
            }
        } else {
            return;
        }
    }

    // Octave guard 1: prefer 2x / 3x period when the first dip is imperfect.
    if (d.yin_diff[best_tau] >= 0.025f) {
        for (uint32_t mult = 2u; mult <= 3u; ++mult) {
            if (best_tau * mult <= Dsp::kTauMax) {
                const uint32_t c = best_tau * mult;
                float v = 1.0f;
                const uint32_t t = local_min(d.yin_diff, c > 2u ? c - 2u : Dsp::kTauMin, c + 2u, &v);
                if (v < 0.12f && v < d.yin_diff[best_tau] * 0.65f) {
                    best_tau = t;
                }
            }
        }
    }

    // Octave guard 2: no sudden octave jumps during a sustained note.
    if (d.last_period_16k > 0.0f) {
        const float ratio = (float)best_tau / d.last_period_16k;
        if ((ratio > 0.44f && ratio < 0.58f) || ratio > 1.75f) {
            float v = 1.0f;
            const uint32_t t = local_min(d.yin_diff, (uint32_t)(d.last_period_16k * 0.88f),
                                         (uint32_t)(d.last_period_16k * 1.12f), &v);
            if (v < 0.18f && (ratio > 1.75f || d.yin_diff[best_tau] > v * 0.60f)) {
                best_tau = t;
            }
        }
    }

    // Parabolic interpolation
    float tau_est = (float)best_tau;
    if (best_tau > Dsp::kTauMin && best_tau < Dsp::kTauMax) {
        const float s0 = d.yin_diff[best_tau - 1u];
        const float s1 = d.yin_diff[best_tau];
        const float s2 = d.yin_diff[best_tau + 1u];
        const float den = 2.0f * (s0 - 2.0f * s1 + s2);
        if (resona_fabsf(den) > 1.0e-9f) {
            const float delta = (s0 - s2) / den;
            if (delta > -1.0f && delta < 1.0f) {
                tau_est += delta;
            }
        }
    }
    if (tau_est < (float)Dsp::kTauMin || tau_est > (float)Dsp::kTauMax) {
        return;
    }

    // Large jumps (> 25 %) need two agreeing estimates.
    if (d.last_period_16k > 0.0f) {
        const float rel = tau_est / d.last_period_16k;
        if (rel < 0.80f || rel > 1.25f) {
            const float cr = d.cand_period_16k > 0.0f ? tau_est / d.cand_period_16k : 0.0f;
            // Right after a pick the jump is expected: accept it at once (lower latency).
            if (d.pick_pending || (d.cand_count >= 1u && cr >= 0.85f && cr <= 1.18f)) {
                d.cand_count = 0u;
            } else {
                d.cand_period_16k = tau_est;
                d.cand_count = 1u;
                return;
            }
        } else {
            d.cand_count = 0u;
        }
    }
    d.last_period_16k = tau_est;
    ++d.est_seq;
}

// One slice of the YIN difference function per sample (128 MACs), a full estimate every
// ~400 samples (8.3 ms).
void step_yin(Dsp &d)
{
    if (d.yin_tau <= Dsp::kTauMax) {
        const uint32_t mask = Dsp::kYinBufMask;
        const uint32_t tau = d.yin_tau;
        if (tau == 1u && d.yin_half == 0u) {
            d.yin_snap_write = d.yin_write;
            d.yin_running_sum = 0.0f;
        }
        const uint32_t w = d.yin_snap_write;
        const uint32_t j0 = d.yin_half == 0u ? 0u : 128u;
        const uint32_t j1 = d.yin_half == 0u ? 128u : Dsp::kYinWindow;
        float sum = 0.0f;
        for (uint32_t j = j0; j < j1; ++j) {
            const float x0 = d.yin_buf[(w - 1u - j) & mask];
            const float x1 = d.yin_buf[(w - 1u - j - tau) & mask];
            const float df = x0 - x1;
            sum += df * df;
        }
        if (d.yin_half == 0u) {
            d.yin_partial_sum = sum;
            d.yin_half = 1u;
        } else {
            sum += d.yin_partial_sum;
            d.yin_running_sum += sum;
            d.yin_diff[tau] = d.yin_running_sum > 1.0e-12f ? sum * ((float)tau / d.yin_running_sum) : 1.0f;
            d.yin_half = 0u;
            ++d.yin_tau;
        }
    } else {
        const float mean_power = d.energy_cnt > 0u ? d.block_energy / (float)d.energy_cnt : 0.0f;
        d.block_energy = 0.0f;
        d.energy_cnt = 0u;
        d.yin_tau = 1u;
        d.yin_half = 0u;
        if (mean_power <= kNoiseGatePower) {
            d.last_period_16k = 0.0f;
            d.cand_count = 0u;
        } else if (d.attack_hold == 0u) {
            finish_yin(d);
        }
    }
}

// ---------------- Voice (control rate) ----------------

void set_osc(Dsp &d)
{
    const float f = clampf(resona_exp2f(d.note_l2), 20.0f, 6000.0f);
    const float dt = f / kFs;
    d.dt[0] = dt * d.detune_up;
    d.dt[1] = dt * d.detune_dn;
}

void trigger(Dsp &d)
{
    d.note_l2 = resona_log2f(kYinFs / d.last_period_16k) + (float)d.octave;
    set_osc(d);
    // Velocity from the picking level, compressed.
    const float rms = resona_sqrtf(d.gate_env);
    d.amp_peak = 0.45f + 0.55f * resona_sqrtf(clampf(rms * 8.0f, 0.0f, 1.0f));
    d.amp_attack = true;
    d.amp_gate = 1.0f;
    d.fenv_now = 1.0f;
    // Hard-sync the oscillators so every pluck has the same bite.
    d.phase[0] = 0.0f;
    d.phase[1] = 0.25f;
}

void control_tick(Dsp &d)
{
    const bool have_pitch = d.last_period_16k > 0.0f;

    if (d.gate_open) {
        if (d.gate_env < kGateClose) {
            d.gate_open = false;
        }
    } else if (d.gate_env > kGateOpen) {
        d.gate_open = true;
        // A note from silence counts as a pick even if the detector missed the transient.
        if (!d.pick_pending) {
            d.pick_pending = true;
            d.pick_seq = d.est_seq;
            d.pick_wait = 0u;
        }
    }

    if (d.pick_pending) {
        ++d.pick_wait;
        const bool fresh = have_pitch && d.est_seq != d.pick_seq && d.attack_hold == 0u;
        if (fresh || (d.pick_wait >= kPickTimeout && have_pitch)) {
            d.pick_pending = false;
            trigger(d);
        } else if (d.pick_wait >= kPickTimeout) {
            d.pick_pending = false;   // no pitch found: skip this pick
        }
    } else if (have_pitch && d.note_l2 > 0.0f) {
        // Hammer-ons and pull-offs: a new note without a pick re-fires the pluck.
        const float l2 = resona_log2f(kYinFs / d.last_period_16k) + (float)d.octave;
        const float diff = l2 - d.note_l2;
        if ((diff > 0.06f || diff < -0.06f) && d.gate_open) {
            trigger(d);
        } else {
            d.note_l2 += 0.2f * diff;   // follow bends and vibrato
            set_osc(d);
        }
    }

    if (!d.gate_open) {
        d.amp_gate = 0.0f;
    }

    d.fenv_now *= d.fenv_decay;

    // Filter: snaps up to 6 octaves above CUTOFF, tracks the note a little.
    const float f = resona_exp2f(d.note_l2 > 0.0f ? d.note_l2 : 7.0f);
    float fc = d.cutoff_hz * resona_exp2f(d.fenv * 0.06f * d.fenv_now) * (0.7f + f * (0.6f / 1000.0f));
    fc = clampf(fc, 40.0f, 18000.0f);
    const float w = RESONA_PI * fc / kFs;
    const float g = resona_sinf(w) / resona_cosf(w);
    d.svf_a1 = 1.0f / (1.0f + g * (g + d.svf_k));
    d.svf_a2 = g * d.svf_a1;
    d.svf_a3 = g * d.svf_a2;
}

}  // namespace

void dsp_init(Dsp &d)
{
    for (uint32_t i = 0u; i < P_COUNT; ++i) {
        dsp_param(d, i, kParams[i].def);
    }
    compute_tracker_lpf(d);
    dsp_reset(d);
}

void dsp_reset(Dsp &d)
{
    d.lpf_z1 = d.lpf_z2 = 0.0f;
    for (uint32_t i = 0u; i < Dsp::kYinBufSize; ++i) d.yin_buf[i] = 0.0f;
    for (uint32_t i = 0u; i <= Dsp::kTauMax; ++i) d.yin_diff[i] = 0.0f;
    d.yin_diff[0] = 1.0f;
    d.yin_write = d.yin_snap_write = d.yin_ds_cnt = 0u;
    d.yin_ds_acc = 0.0f;
    d.yin_tau = 1u;
    d.yin_half = 0u;
    d.yin_partial_sum = d.yin_running_sum = 0.0f;
    d.block_energy = 0.0f;
    d.energy_cnt = 0u;
    d.last_period_16k = d.cand_period_16k = 0.0f;
    d.cand_count = 0u;
    d.est_seq = 0u;
    d.env_fast = d.env_slow = 0.0f;
    d.attack_hold = 0u;

    d.gate_env = 0.0f;
    d.gate_open = d.pick_pending = false;
    d.pick_seq = d.pick_wait = 0u;
    d.note_l2 = 0.0f;
    d.ctrl_cnt = 0u;

    d.fenv_now = 0.0f;
    d.amp_env = d.amp_peak = d.amp_gate = 0.0f;
    d.amp_attack = false;
    d.phase[0] = d.phase[1] = 0.0f;
    d.dt[0] = d.dt[1] = 0.0f;
    d.svf_k = d.res_k;
    d.svf_ic1 = d.svf_ic2 = 0.0f;
    control_tick(d);

    for (uint32_t i = 0u; i < Dsp::kDlySize; ++i) d.dly_buf[i] = 0;
    d.dly_write = 0u;
    d.dly_cur = d.delay_target;
    d.dly_lp = 0.0f;
}

void dsp_param(Dsp &d, uint32_t index, float v)
{
    switch (index) {
    case P_MIX:
        d.mix = clampf(v, 0.0f, 100.0f);
        update_mix(d);
        break;
    case P_LEVEL:
        d.level_db = v;
        d.level_lin = resona_exp2f(v * (3.32192809f / 20.0f));
        break;
    case P_OCTAVE:
        d.octave = (int32_t)(v + (v >= 0.0f ? 0.5f : -0.5f));
        break;
    case P_WAVE:
        d.wave = v;
        d.sq_mix = clampf(v, 0.0f, 100.0f) * 0.01f;
        break;
    case P_CUTOFF:
        d.cutoff_hz = v;
        break;
    case P_RESO:
        d.reso = v;
        d.res_k = 2.0f - 1.92f * clampf(v, 0.0f, 100.0f) * 0.01f;   // 1/Q: 2.0 .. 0.08
        d.svf_k = d.res_k;
        break;
    case P_FENV:
        d.fenv = v;
        break;
    case P_FDEC:
        d.fdec_ms = v;
        d.fenv_decay = 1.0f - tick_coef(v, (float)kCtrl);
        break;
    case P_DECAY:
        d.decay_ms = v;
        d.amp_decay = 1.0f - tick_coef(v, 1.0f);
        break;
    case P_DETUNE:
        d.detune_ct = v;
        d.detune_up = resona_exp2f(v * 0.5f / 1200.0f);
        d.detune_dn = resona_exp2f(-v * 0.5f / 1200.0f);
        break;
    case P_DELAY:
        d.delay_pct = v;
        d.delay_wet = clampf(v, 0.0f, 100.0f) * 0.01f;
        break;
    case P_DLY_TIME:
        d.dly_time_ms = v;
        d.delay_target = clampf(v * 0.001f * kFs, 64.0f, (float)(Dsp::kDlySize - 4u));
        break;
    default:
        break;
    }
}

void dsp_process(Dsp &d, const float *in, float *out, uint32_t frames)
{
    for (uint32_t i = 0u; i < frames; ++i) {
        const float x = clampf(in[i], -8.0f, 8.0f);
        const float p = x * x;

        // Pick detector: holds the tracker through the attack and arms a trigger.
        d.env_fast += 0.05f * (p - d.env_fast);
        d.env_slow += 0.0008f * (p - d.env_slow);
        if (d.attack_hold > 0u) {
            --d.attack_hold;
        } else if (d.env_fast > d.env_slow * 6.0f && d.env_fast > 1.0e-4f) {
            d.attack_hold = kAttackHoldSamples;
            d.pick_pending = true;
            d.pick_seq = d.est_seq;
            d.pick_wait = 0u;
        }
        d.gate_env = flush(d.gate_env + kGateCoef * (p - d.gate_env));

        const float y = d.lpf_b0 * x + d.lpf_z1;
        d.lpf_z1 = flush(d.lpf_b1 * x - d.lpf_a1 * y + d.lpf_z2);
        d.lpf_z2 = flush(d.lpf_b2 * x - d.lpf_a2 * y);
        d.yin_ds_acc += y;
        if (++d.yin_ds_cnt >= 3u) {
            d.yin_ds_cnt = 0u;
            d.yin_buf[d.yin_write] = d.yin_ds_acc * (1.0f / 3.0f);
            d.yin_ds_acc = 0.0f;
            d.yin_write = (d.yin_write + 1u) & Dsp::kYinBufMask;
        }
        d.block_energy += p;
        ++d.energy_cnt;
        step_yin(d);

        if (++d.ctrl_cnt >= kCtrl) {
            d.ctrl_cnt = 0u;
            control_tick(d);
        }

        // Two detuned oscillators, each a saw..square blend.
        float osc = 0.0f;
        for (uint32_t k = 0u; k < 2u; ++k) {
            float ph = d.phase[k];
            const float dt = d.dt[k];
            if (dt > 0.0f) {
                const float saw = 2.0f * ph - 1.0f - poly_blep(ph, dt);
                const float sq = poly_square(ph, dt);
                osc += saw + d.sq_mix * (sq - saw);
                ph += dt;
                if (ph >= 1.0f) ph -= 1.0f;
                d.phase[k] = ph;
            }
        }
        osc *= 0.5f;

        // Resonant TPT low-pass.
        const float v3 = osc - d.svf_ic2;
        const float v1 = d.svf_a1 * d.svf_ic1 + d.svf_a2 * v3;
        const float v2 = d.svf_ic2 + d.svf_a2 * d.svf_ic1 + d.svf_a3 * v3;
        d.svf_ic1 = flush(2.0f * v1 - d.svf_ic1);
        d.svf_ic2 = flush(2.0f * v2 - d.svf_ic2);
        const float filt = soft_clip(v2 * 1.3f);

        // AD envelope: 2 ms attack, exponential decay; fades fast once the string stops.
        if (d.amp_attack) {
            d.amp_env += kAmpAttackStep;
            if (d.amp_env >= 1.0f) {
                d.amp_env = 1.0f;
                d.amp_attack = false;
            }
        } else {
            d.amp_env = flush(d.amp_env * d.amp_decay);
        }
        if (d.amp_gate <= 0.0f) {
            d.amp_attack = false;
            d.amp_env = flush(d.amp_env * (1.0f - kGateRelease));
        }
        const float synth = filt * d.amp_env * d.amp_peak * kSynthGain * d.level_lin;

        // Feedback delay on the synth only (darkened repeats).
        d.dly_cur += 0.0005f * (d.delay_target - d.dly_cur);
        const float pos = (float)d.dly_write - d.dly_cur;
        const int i0 = (int)pos - (pos < 0.0f ? 1 : 0);
        const float fr = pos - (float)i0;
        const uint32_t a = (uint32_t)i0 & Dsp::kDlyMask;
        const uint32_t b = (a + 1u) & Dsp::kDlyMask;
        const float s0 = (float)d.dly_buf[a] * (1.0f / 32767.0f);
        const float s1 = (float)d.dly_buf[b] * (1.0f / 32767.0f);
        const float echo = s0 + fr * (s1 - s0);
        d.dly_lp = flush(d.dly_lp + 0.35f * (echo - d.dly_lp));
        const float fb = clampf(synth + kDlyFeedback * d.dly_lp, -1.0f, 1.0f);
        d.dly_buf[d.dly_write] = (int16_t)(fb * 32767.0f);
        d.dly_write = (d.dly_write + 1u) & Dsp::kDlyMask;

        const float wet = synth + d.delay_wet * echo;
        out[i] = clampf(d.dry_gain * x + d.wet_gain * wet, -4.0f, 4.0f);
    }
}

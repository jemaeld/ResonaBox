// What the harness prints for this module: synth pitch (Hz, 0 = silent) and amp.
static inline float synth_hz(const Dsp &d) { return d.note_on ? exp2f(d.pitch_l2) : 0.0f; }
static inline float synth_amp(const Dsp &d) { return d.amp; }

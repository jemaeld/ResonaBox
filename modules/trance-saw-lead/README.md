# Trance Saw Lead

Play your guitar, hear a trance saw lead. Single notes are tracked and turned into a big detuned
sawtooth lead in the style of early-2000s trance (think ATB): each picked note slides up into
pitch, the filter opens on the attack, legato notes glide, and a darkened echo follows.

## How to use it

- Use a clean signal (neck pickup works best) and play **one note at a time**; mute the strings
  you are not playing.
- The synth follows your picking: pick harder for a brighter, louder attack; let a note ring and
  it sustains like a synth until the string fades.
- Lines played higher on the neck track fastest. For low-string riffs, try **OCTAVE +1**.
- Turn **MIX** down to blend your guitar back in.

## Controls

SELECTOR turns between knobs and clicks to the next page; CUSTOMIZE changes the selected knob
(long press resets it).

| Page | Knob | What it does |
| --- | --- | --- |
| 1 | MIX | 0 % guitar only, 50 % both, 100 % synth only |
| 1 | LEVEL | Synth level, -24 to +6 dB |
| 1 | OCTAVE | Shifts the synth -2 to +1 octaves |
| 1 | DETUNE | Spread of the two outer saws (0-50 cents); more is wider and fatter |
| 2 | CUTOFF | Low-pass filter cutoff |
| 2 | RESO | Filter resonance |
| 2 | FILT ENV | How far the filter opens on each picked note |
| 2 | GLIDE | Slide time between legato notes (0 = instant) |
| 3 | SCOOP | Semitones each picked note slides up from (0 = off) |
| 3 | SCOOP MS | How fast the scoop reaches the note |
| 3 | DELAY | Echo level (synth only) |
| 3 | DLY TIME | Echo time, 50-650 ms (346 ms = dotted eighth at 130 bpm) |

## Changes

- 0.1.0: First version: YIN tracking, 3 PolyBLEP saws, scoop, glide, filter envelope, delay.

## Credits

Pitch tracker adapted from ITG Whammy DSP by ISAMU the Guitar (GPL-3.0). This module is GPL-3.0.

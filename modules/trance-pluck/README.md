# Trance Pluck

Every note you pick fires a short, resonant synth pluck in the style of late-90s trance
(think Faithless): a bright "blip" whose filter snaps open and closes, followed by a dotted
echo. Play single-note riffs and arpeggios on the guitar; the box plays them back as a synth.

## How to use it

- Use a clean signal (neck pickup works best) and play **one note at a time**; mute the strings
  you are not playing.
- Each pick fires one pluck. Hammer-ons and pull-offs fire a new pluck too; bends and vibrato
  bend the pluck that is sounding.
- The pluck waits until it hears the new note (about 30 ms) so it never plays the wrong pitch.
  Staccato, evenly picked riffs work best.
- Pick harder for a louder pluck. Mute the string and the pluck fades out quickly.
- Turn **MIX** down to blend your guitar back in.

## Controls

SELECTOR turns between knobs and clicks to the next page; CUSTOMIZE changes the selected knob
(long press resets it).

| Page | Knob | What it does |
| --- | --- | --- |
| 1 | MIX | 0 % guitar only, 50 % both, 100 % synth only |
| 1 | LEVEL | Synth level, -24 to +6 dB |
| 1 | OCTAVE | Shifts the synth -2 to +1 octaves |
| 1 | WAVE | 0 % sawtooth, 100 % square; in between blends them |
| 2 | CUTOFF | Where the filter settles after each pluck |
| 2 | RESO | Filter resonance: higher is more "squelchy" |
| 2 | FILT ENV | How far the filter snaps open on each pluck |
| 2 | FILT DEC | How fast the filter closes again |
| 3 | DECAY | Length of the pluck |
| 3 | DETUNE | Spread between the two oscillators (0-50 cents) |
| 3 | DELAY | Echo level (synth only) |
| 3 | DLY TIME | Echo time, 50-650 ms (354 ms = dotted eighth at 127 bpm) |

## Changes

- 0.1.0: First version: YIN tracking, pick-triggered pluck, saw/square blend, resonant filter envelope, delay.

## Credits

Pitch tracker adapted from ITG Whammy DSP by ISAMU the Guitar (GPL-3.0). This module is GPL-3.0.

# Repos de referencia — ISAMU the Guitar

Perfil: <https://github.com/isamutheguitar>. Los 7 repos del Resona Box están en
[`../reference/`](../reference/) como submódulos de git. Todos son GPL-3.0 y traen un Sound
Module (`dsp/`) y una Box App (`box/`) con su código fuente.

| Repo | Técnica principal | Qué aprovechar |
| --- | --- | --- |
| **Resona-ITG-Whammy** | YIN a 16 kHz con estabilización de ataque y *octave guard*; PSOLA | **Base del detector de notas** (ya usado en `trance-saw-lead`) |
| **Resona-ITG-Harmonizer** | YIN 16/48 kHz + STFT (N=2048) con formantes; escalas diatónicas | Box App con 32 presets, MIDI y editor web: plantilla de interfaz |
| **Resona-ITG-Strobo-Tuner** | YIN + demodulación I/Q para ±0.1 cent | Medir la precisión del detector |
| **Resona-ITG-Feedbacker** | YIN + FFT de 2048 puntos; banco de resonadores | Seguimiento de armónicos (flauta, resonancias) |
| **Resona-ITG-Drop** | STFT polifónico vs WSOLA de baja latencia | Ejemplo de calidad vs latencia; drop tuning con acordes |
| **Resona-ITG-Chaos-Freeze** | Freeze espectral + granular | Base para pads |
| **Resona-ITG-Aurora-Delay** | PSOLA dentro del feedback de un delay | Delay con pitch shift; delay int16 en el estado |

Todos usan MIDI CC (pedal de expresión en CC #68 y otros) en su Box App.

## Otros repos del autor

| Repo | Qué es | Para qué nos sirve |
| --- | --- | --- |
| RTL-Analyzer | App en Python que mide la latencia de ida y vuelta de un equipo de audio | Medir la latencia real de nuestros synths |
| NAM-ASR-Analyzer | Mide el aliasing en procesadores no lineales (log sine sweep) | Revisar el aliasing de osciladores y saturación |
| NAMIR | Gestor de modelos NAM e IRs (TypeScript) | Organizar NAM/IRs del Resona (y del MK-300) |

## Otros módulos interesantes en Creator Lab (sin código público revisado)

- **Guitar Synth** (LIVTRA): synth monofónico cuadrada + sierra con glide. Prueba de que el pedal genera audio propio.
- **Grand Organ** (tracer): órgano de tubos por transposición, funciona con acordes.
- **Vowel Choir**, **Tuned Ring**, **Grain Cloud** (K1); **BASS MICRO SYNTH**.

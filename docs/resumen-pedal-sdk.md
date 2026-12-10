# Resona Box y su SDK — resumen

Fuentes: página del producto, Creator Lab, respuesta de soporte de LIVTRA (10 dic 2026) y la
documentación del SDK incluida en los repos de ISAMU the Guitar (copiada en [`sdk/`](sdk/)).

## Hardware

- 48 kHz, 1 entrada y 1 salida **mono**, USB-C (audio con loopback + MIDI), audio y MIDI Bluetooth.
- Dos encoders con botón (SELECTOR y CUSTOMIZE), pantalla a color de 320×172.
- Cadena de fábrica: Gate, Comp, Resona, NAM A2 Lite, Cab (en cualquier orden). 50 presets.
- El procesador no se publica; el presupuesto de DSP se mide en el pedal.

## Dos tipos de código

| | Sound Module (algorithm pack) | Box App |
| --- | --- | --- |
| Qué hace | El procesamiento de audio; un pack = un preset completo | Toda la interfaz y la lógica del pedal |
| API | `resona/module.h` | `resona/platform.h` |
| Cuántos | Uno por preset | Uno por pedal |
| Corre en | Hilo de audio, cada bloque | Hilo de UI, ~30 fps |

Un preset es **la cadena de fábrica o un solo pack**: si queremos synth + reverb, los dos van dentro del mismo pack.

## Contrato de audio

- 48 kHz, float mono, procesado en el mismo buffer.
- Bloques de 64, 128 o 256 muestras (1.3-5.3 ms): `process()` debe aceptar de 1 a 256.
- En `process()` no se permite: heap, excepciones/RTTI, librería de C (se usa `<resona/math.h>`),
  I/O, locks, ni loops sin límite. Nunca sacar NaN/Inf.
- `reset()` borra toda la historia; misma entrada ⇒ misma salida.

## CPU y memoria

- Límite sostenido: promedio de los últimos 256 bloques ≤ 100 % del presupuesto; picos breves se permiten.
  Si se pasa, el sistema pone en bypass el efecto más caro.
- Consola USB de Creator Lab: `[DSP] budget 62.5% / 100%; peak ...` cada segundo.
- Memoria: estado en RAM rápida por defecto; buffers grandes en PSRAM mediante `memory_profile`
  (se reservan antes de `init`, nunca en `process`).

## Bloques incluidos en el SDK

Fuentes `Lfo`, `Osc`, `Noise`, `Value`; control `Scale`, `Slew`; DSP como `DelayLine`, filtros,
envelope followers; vistas `Scope`, `Spectrum`, `Meter`.

## MIDI

Las Box Apps reciben y envían eventos MIDI (USB y Bluetooth). Los repos de ISAMU usan MIDI CC
(p. ej. CC #68 para pedal de expresión): base para el controlador ESP32.

## Herramientas (`resona-lab`)

```sh
resona-lab build .        # compila + revisa símbolos prohibidos
resona-lab check .        # pruebas de estrés: finito, acotado, determinista, reset
resona-lab render .       # pasa audio -> build/render.wav
resona-lab ui-preview .   # dibuja la pantalla -> build/ui.png
resona-lab pack build .   # genera el .rpk para el pedal
```

## Respuestas a las preguntas enviadas a soporte

| # | Pregunta | Respuesta |
| --- | --- | --- |
| 1 | ¿Synth completo en C++? | Sí. |
| 2 | ¿Generar audio sin entrada? | Sí: el *Guitar Synth* oficial de LIVTRA genera ondas cuadrada y sierra. |
| 3 | ¿Pitch detection incluido? | No hay función en el SDK; se implementa (YIN, como en los repos de ISAMU). |
| 4 | ¿Polifonía? | Detección polifónica no realista con una entrada mono; sí por transposición (Grand Organ, ITG Drop). |
| 5 | ¿Buffer y latencia? | Bloques de 64/128/256; la latencia de nota depende del detector (~10-30 ms). |
| 6 | ¿Module + Box App? | Sí; la Box App controla encoders, pantalla, presets y MIDI. |
| 7 | ¿Ejemplos? | Creator Lab + repos GPL de ISAMU (ver [`referencias-isamu.md`](referencias-isamu.md)). |

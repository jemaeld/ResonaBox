# Trance Saw Lead — notas de desarrollo

## Archivos

| Archivo | Qué es |
| --- | --- |
| `src/dsp.cpp`, `src/dsp.h` | El algoritmo: detector YIN, voz (3 sierras), filtro, delay |
| `src/params.h` | Los 12 parámetros (3 páginas de 4) |
| `src/ui.cpp`, `src/ui.h` | Pantalla y encoders: plantilla estándar del SDK (una perilla por parámetro) |
| `src/main.cpp` | Pegamento con la interfaz del módulo (casi no se toca) |

## Flujo de señal

```
guitarra ─┬─ LPF 600 Hz ─ ÷3 (16 kHz) ─ YIN ─ nota (Hz)
          ├─ seguidor de nivel ─ gate (-50/-55 dB) y dinámica
          └─ detector de púa ─ retrigger (scoop + envolvente de filtro)

nota ─ glide ─ scoop ─ 3 sierras PolyBLEP (centro ± DETUNE)
     ─ SVF pasa-bajos (CUTOFF · 2^(4 oct · FILT ENV · env)) ─ soft clip
     ─ amp ─ delay con feedback (42 %, repeticiones oscurecidas) ─ MIX con la guitarra
```

- **Control rate**: cada 16 muestras (0.33 ms) se recalculan pitch, glide, scoop y coeficientes del filtro.
- **Latencia de nota**: el YIN da una estimación cada ~8.3 ms; tras un ataque espera 12.5 ms
  y los saltos grandes (> 25 %) piden dos estimaciones que coincidan. El scoop disimula esa espera.
- **Memoria**: estado de ~70 KB (delay int16 de 32768 muestras = 682 ms + buffers del YIN), en RAM rápida.

## Pruebas sin el pedal

`tools/harness` compila solo `dsp.cpp` con unas cabeceras de reemplazo y lo prueba en la PC:

```sh
cd tools/harness
make MODULE=trance-saw-lead
./run synth demo.wav            # frase de guitarra sintética (Karplus-Strong)
./run mi_guitarra.wav out.wav   # tu guitarra directa: WAV mono, 48 kHz, 16 bit
./run synth demo.wav 4=1200 8=5 # cambia parámetros: índice=valor (ver params.h)
```

Imprime la nota que detecta cada 50 ms y verifica: salida finita, bloques aleatorios de 1 a 256
muestras, determinismo después de `reset()` y estabilidad con ruido fuerte.

## Con el pedal (Creator Lab)

```sh
resona-lab build .
resona-lab check .
resona-lab render . --param 4=1200
resona-lab ui-preview . --scale 2
resona-lab pack build .
```

**Pendiente de verificar en el pedal:** que compile con el SDK real (las cabeceras de
`tools/harness/shim` solo imitan `math.h` y el tipo de parámetro), el uso de DSP en la consola
y el sonido con guitarra real.

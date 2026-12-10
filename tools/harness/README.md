# Harness de pruebas en PC

Compila solo el `dsp.cpp` de un módulo con cabeceras de reemplazo (`shim/`) y lo prueba sin el pedal.

```sh
make MODULE=trance-pluck            # o trance-saw-lead
./run synth demo.wav                # frase de guitarra sintética
./run mi_guitarra.wav out.wav       # tu guitarra: WAV mono, 48 kHz, 16 bit
./run synth demo.wav 0=50 4=800     # parámetros: índice=valor (ver params.h del módulo)
```

Imprime la nota detectada cada ~50 ms y revisa: salida finita, bloques de 1 a 256 muestras,
determinismo tras `reset()` y ruido fuerte.

Para un módulo nuevo, agrega `probes/<módulo>.h` con `synth_hz()` y `synth_amp()`.

# Trance Pluck — notas de desarrollo

Comparte el detector YIN con `trance-saw-lead` (copiado, porque cada proyecto de Creator Lab
compila solo sus propias fuentes). Si se corrige el detector en uno, hay que pasarlo al otro.

## Flujo de señal

```
guitarra ─┬─ LPF 600 Hz ─ ÷3 (16 kHz) ─ YIN ─ nota (Hz)
          ├─ seguidor de nivel ─ gate (-50/-55 dB)
          └─ detector de púa ─ "pick pendiente"

pick pendiente ─ espera la primera estimación nueva del YIN (máx. 40 ms) ─ DISPARO
DISPARO ─ fase de osciladores a cero, envolvente de filtro = 1, envolvente AD, velocidad
nota ─ 2 osciladores PolyBLEP (sierra↔cuadrada, ± DETUNE/2)
     ─ SVF pasa-bajos resonante (CUTOFF · 2^(6 oct · FILT ENV · env)) ─ soft clip
     ─ AD (2 ms de ataque, DECAY exponencial; si la cuerda se apaga, cae en ~50 ms)
     ─ delay con feedback ─ MIX con la guitarra
```

## Diferencias con el lead

- **Disparo por púa**, no por nivel: la envolvente no sigue a la guitarra, es la del synth.
- **Espera la nota nueva**: tras una púa no dispara con el tono anterior. Justo después de la
  púa, un salto grande de tono se acepta sin la segunda confirmación que pide el lead.
- **Hammer-on/pull-off**: un cambio de más de ~0.7 semitonos sin púa también dispara.

## Latencia medida (harness, frase sintética)

Unos **33 ms** de promedio (26-42 ms). Viene de cuántas muestras nuevas necesita el YIN:
ventana de 256 muestras a 16 kHz (16 ms) más el periodo más largo (hasta 12.5 ms) más el
ciclo de cálculo (8.3 ms). Acortar `kAttackHoldSamples` no cambia nada.

**Para bajarla (pendiente):** ventana adaptativa (128 muestras cuando la nota es aguda),
o calcular el YIN más seguido justo después de una púa.

## Pruebas

```sh
cd tools/harness
make MODULE=trance-pluck
./run synth demo.wav
./run mi_guitarra.wav out.wav 4=500 5=70   # CUTOFF=500, RESO=70
```

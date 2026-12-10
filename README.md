# ResonaBox

Proyecto personal de desarrollo para el pedal **LIVTRA Resona Box**: synths controlados por
guitarra y otros efectos en C++ con el SDK de Creator Lab.

## Estructura

| Carpeta | Qué hay |
| --- | --- |
| [`docs/`](docs/) | Resumen del pedal y del SDK, análisis de los repos de referencia |
| [`docs/sdk/`](docs/sdk/) | Copia de la documentación oficial del SDK (Resona platform API 1) |
| [`modules/`](modules/) | Nuestros Sound Modules (cada uno es un proyecto de Creator Lab) |
| [`tools/harness/`](tools/harness/) | Prueba los módulos en la PC sin el pedal: renderiza WAV y revisa estabilidad |
| [`reference/`](reference/) | Repos de ISAMU the Guitar como submódulos de git (código GPL de referencia) |

## Módulos

| Módulo | Estado | Descripción |
| --- | --- | --- |
| [`trance-saw-lead`](modules/trance-saw-lead/) | 0.1.0, probado en PC | Lead de sierras estilo trance/ATB: YIN, scoop, glide, filtro con envolvente, delay |
| [`trance-pluck`](modules/trance-pluck/) | 0.1.0, probado en PC | Pluck resonante estilo Faithless: cada púa dispara una nota con filtro que se cierra, delay |

Ideas siguientes: flauta (seno/triángulo + soplido + vibrato), pad (granular/freeze), lead con supersaw.

## Clonar con las referencias

```sh
git clone --recurse-submodules https://github.com/jemaeld/ResonaBox.git
```

## Licencia

GPL-3.0 (el SDK de Resona y el código de referencia de ISAMU the Guitar son GPL-3.0).

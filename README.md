# Drowzy 2Knob Comp (Drowzy JG) — v1.0.0

Compresor VST3 + Standalone, JUCE/C++17. Dos perillas (Threshold, Ratio) y un interruptor (Smooth/Hard).

## Estado de verificación
| Parte | Estado |
|---|---|
| Motor DSP | Compilado con g++ 13 (Linux) y probado, también con AddressSanitizer/UBSan |
| Plugin JUCE, interfaz, CMake, workflow | **Escritos pero NO compilados ni ejecutados** |
| Automatización y restauración en un DAW (pruebas 11 y 12) | **Sin probar** |

`docs/preview_*.png` son simulaciones hechas con los mismos recursos gráficos, no capturas del plugin.

## Compilar
**Opción A, sin instalar nada:** subir esta carpeta a un repositorio de GitHub (incluida `.github`).
En la pestaña *Actions*, al terminar `build`, descargar `Drowzy-Windows` o `Drowzy-macOS`.

**Opción B, en tu equipo.** Necesitas CMake 3.22+, Git e internet (descarga JUCE).
- Windows: Visual Studio 2022 o posterior con «Desarrollo para el escritorio con C++».
- macOS: Xcode Command Line Tools.
- Linux: además, los paquetes de desarrollo de ALSA, X11 y FreeType que indica JUCE en `docs/Linux Dependencies.md`.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```
Resultado: `build/Drowzy2KnobComp_artefacts/Release/VST3/` y `.../Standalone/`.
Solo las pruebas DSP, sin JUCE: añade `-DDROWZY_BUILD_PLUGIN=OFF`.

## Instalar
Copia **toda la carpeta** `Drowzy 2Knob Comp.vst3` a:
- Windows: `C:\Program Files\Common Files\VST3\`
- macOS: `~/Library/Audio/Plug-Ins/VST3/` (si lo descargaste de Actions y no está firmado:
  `xattr -dr com.apple.quarantine "Drowzy 2Knob Comp.vst3"`)

Después, vuelve a escanear plugins (FL Studio: *Manage plugins → Find installed plugins*; Reaper: *Preferences → VST → Re-scan*).

## Arquitectura
| Capa | Archivos |
|---|---|
| Motor DSP (sin JUCE) | `Source/DSP/CompressorEngine.h` |
| Parámetros | `Source/Parameters.*` |
| Procesador y estado | `Source/PluginProcessor.*` |
| Interfaz y componentes | `Source/UI/` |
| Recursos | `assets/` (regenerables: `python3 tools/make_assets.py`) |

## Decisiones técnicas
- **Cadena:** detector → envolvente → dB → curva estática → ganancia lineal. Latencia 0, sin lookahead, makeup ni clipping.
- **Smooth:** ventana RMS simétrica de 10 ms y *después* ataque/relajación de 20/180 ms sobre el nivel.
  La ventana es un añadido a la especificación: aplicando 20/180 ms directamente a la energía, el detector
  leía unos 2 dB por encima del RMS y la relajación en nivel duraba el doble. Contrapartida: el ataque
  total es algo más lento que 20 ms.
- **Hard:** pico con 1/80 ms sobre `|x|`. En graves produce algo de rizado (0,28 dB a 50 Hz, 4:1, en la prueba).
- **Tiempos:** son constantes de tiempo (63 % del recorrido), con `exp(-1/(tau*fs))`.
- **Estéreo:** envolventes por canal y se usa la mayor; la misma ganancia va a L y R.
- **Cambio de modo:** ambos detectores corren siempre; crossfade lineal de ganancias en 20 ms.
- **Suavizado:** rampas de 5 ms en Threshold y Ratio. JUCE entrega la automatización por bloque.
- **Ratio:** recorrido logarítmico `20^posición`.
- **Gráficos:** salen de tu imagen de referencia. Se talló la pata de la «R» (se leía «Dpowzy»).

## Pruebas automáticas
Cubren 1–10 y 13 de la especificación (a nivel de motor), además de latencia 0, ausencia de recorte,
independencia del tamaño de bloque y cero reservas de memoria al procesar.

## Lista manual antes de publicar
- [ ] El plugin carga en FL Studio y Reaper, en mono y estéreo.
- [ ] Arrastre, rueda y doble clic en ambas perillas; clic en el interruptor.
- [ ] Automatizar Threshold, Ratio y Mode: la interfaz se mueve con la automatización.
- [ ] Guardar, cerrar el DAW, reabrir: se conservan los tres valores.
- [ ] Redimensionar y revisar en pantalla HiDPI.
- [ ] Validar con [pluginval](https://github.com/Tracktion/pluginval) a nivel 8 o superior.

## Licencia
JUCE se distribuye bajo AGPLv3 o licencia comercial. Antes de vender o distribuir el plugin, revisa en juce.com cuál te corresponde.

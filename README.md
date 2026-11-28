# MasterLite - plugin VST3 de mastering para Ableton

Plugin propio (no es copia de ningun plugin comercial) hecho con JUCE.
Cadena de senal: EQ de 3 bandas -> compresor -> ancho estereo -> empuje -> limitador.
Incluye medidor de volumen (LUFS aproximado), puntos de partida por genero y boton
A/B con volumen igualado.

## 1. Instalar lo necesario (una sola vez)

1. **Visual Studio 2022 Community** (gratis): https://visualstudio.microsoft.com/
   Al instalar, marca la carga de trabajo **"Desarrollo para el escritorio con C++"**.
   Eso ya incluye CMake.
2. **Git para Windows**: https://git-scm.com/download/win
   (CMake lo usa para descargar JUCE solo).

## 2. Compilar

1. Descomprime el zip, por ejemplo en `C:\MasterLite`.
2. Abre **PowerShell** y escribe:

```
cd C:\MasterLite
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

La primera vez descarga JUCE y tarda unos minutos. Las siguientes veces es rapido.

## 3. Instalar en Ableton

1. El plugin queda en:
   `build\MasterLite_artefacts\Release\VST3\MasterLite.vst3`
   (en Windows es una carpeta; se copia completa).
2. Copiala a `C:\Program Files\Common Files\VST3\` (pide permisos de administrador).
3. En Ableton Live (version 11 o superior): **Opciones > Preferencias > Plug-ins** y activa
   **"Usar carpetas de sistema de plug-ins VST3"**, luego pulsa **Rescan**.
4. Aparece como **MasterLite** en Plug-ins. Ponlo en la pista master.

Tambien se genera un programa independiente (`Standalone\MasterLite.exe`) para probarlo
sin Ableton.

## 4. Como usarlo

1. Elige un punto de partida en el menu (Pop, Hip-Hop, Electronica, Rock...).
2. Afina a oido: EQ, compresor, ancho estereo.
3. **Empuje** sube la senal hacia el limitador (mas volumen), el **Techo** es el maximo
   que permite pasar (-1 dB es un valor seguro para streaming).
4. Con **Original (A/B)** activado escuchas tu mezcla sin procesar. Si **Igualar volumen**
   esta activo, el original se iguala en volumen al procesado, para comparar sin que el
   volumen te enganie.
5. Los numeros "Entrada" y "Salida" son el volumen aproximado en LUFS (promedio de ~3 s).
   Sirven de guia, no reemplazan un medidor certificado.

## Limites (para ser honestos)

- Los puntos de partida son ajustes fijos por genero, no un analisis con inteligencia
  artificial de tu cancion.
- El limitador mide picos de muestra (no "true peak"). Por eso se recomienda techo de -1 dB.
- El limitador agrega 2 ms de latencia; Ableton la compensa solo.
- Solo funciona en estereo.

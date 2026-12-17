# runik-fluidsynth-plugin

Plugin para [Runik](https://github.com/nextsigner/runik) con el sintetizador
[FluidSynth](https://www.fluidsynth.org) 2.6.4: toca instrumentos SoundFont (`.sf2`) y reproduce
archivos MIDI desde QML en Android. Runik lo carga en tiempo de ejecución: no va dentro de la APK.

## Compilar

Con el **mismo Qt que Runik** (6.11.1) y los kits de Android:

```sh
git pull
sh compilar.sh        # 64 y 32 bits (o: sh compilar.sh 64)
git add lib
git commit -m "Plugin compilado"
git push
```

Si no encuentra Qt o el NDK:

```sh
QT=/ruta/a/Qt/6.11.1 ANDROID_NDK_ROOT=/ruta/al/ndk sh compilar.sh
```

No hace falta instalar FluidSynth: su código está en `fluidsynth/`. Los `.so` compilados tienen que
quedar subidos en `lib/`, porque de ahí los descarga Runik.

## Probar

Abrir `https://github.com/nextsigner/runik-fluidsynth-plugin` en Runik con **Actualizar**: carga el
plugin y toca un MIDI de ejemplo (`demo/himno_alegria.mid`). Así también se **actualiza** el plugin en
el teléfono. Si ya se había usado la versión anterior, cerrar Runik y volver a abrirlo.

## Usarlo en una app

```qml
import QtQuick

Window {
    id: app
    visible: true
    property var sinte: null

    Component.onCompleted: {
        if (plugins.cargar("runik-fluidsynth-plugin")) { crear(); return }
        plugins.instalado.connect(function (nombre, ok, error) {
            if (ok) crear(); else console.log(error)
        })
        plugins.instalar("runik-fluidsynth-plugin")
    }
    function crear() {
        sinte = Qt.createQmlObject("import runik.FluidSynth; FluidSynth { }", app)
        sinte.soundFont = plugins.carpeta("runik-fluidsynth-plugin") + "/soundfonts/TimGM6mb.sf2"
        sinte.programa(16, 73)      // canal 16: flauta
        sinte.tocar(16, 72)         // DO
    }
}
```

El `import` va dentro de `createQmlObject`, después de cargar el plugin: si está arriba del archivo,
la app no abre.

### Propiedades

| Propiedad | Qué es |
|---|---|
| `soundFont` | Ruta o url `file://` del archivo `.sf2`. Se carga al asignarla. |
| `listo` | Verdadero si hay SoundFont y salida de audio. |
| `error` | El último error, en texto. |
| `volumen` | De 0 a 1 (0.6 al empezar). |
| `eco` | Reverberación, prendida al empezar. |
| `reproduciendo`, `posicion` | Estado del MIDI y avance de 0 a 1. |

### Tocar en vivo

| Función | Para qué |
|---|---|
| `tocar(canal, nota, fuerza)` | Empieza una nota. 60 = DO central, fuerza de 1 a 127 (100). |
| `soltar(canal, nota)` | La termina. |
| `callar()` | Termina todas. |
| `programa(canal, numero, banco)` | Elige el instrumento, de 0 a 127 (0 piano, 24 guitarra, 73 flauta). |
| `instrumentos()` | Lista del SoundFont: `[{banco, programa, nombre}]`. |
| `afinar(canal, semitonos)` | Sube o baja la afinación, con decimales: ±24 (±2 en los canales 0 a 15). |
| `control(canal, numero, valor)` | Control MIDI: 1 vibrato, 7 volumen, 10 paneo, 64 pedal... |

Los canales **0 a 15** son de los archivos MIDI (el 9 es batería). Para tocar en vivo, usar del
**16 al 31** (el 25 es batería): así se puede tocar encima de un MIDI.

### Archivos MIDI

`cargarMidi(archivo)`, `reproducir()`, `pausar()`, `detener()` y la señal `terminado()`.

## Licencias

- FluidSynth: LGPL 2.1 (`fluidsynth/LICENSE`). Código sin modificar; solo se agregó
  `fluidsynth/config/config.h` y se quitaron los archivos que no se usan.
- gcem: Apache 2.0 (`fluidsynth/gcem/LICENSE`).
- SoundFont TimGM6mb: GPL 2 (`soundfonts/README.md`).

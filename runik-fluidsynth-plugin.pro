# Plugin de FluidSynth para Runik (se carga en tiempo de ejecución).
# Compilar con el mismo Qt que Runik (6.11.1). Ver README.md
TEMPLATE = lib
CONFIG += plugin c++17 hide_symbols release
CONFIG -= debug debug_and_release optimize_size
QT = core qml
TARGET = runikfluidsynth

# Quien usa qmake para Android optimiza por tamaño (-Oz): para el audio conviene velocidad
QMAKE_CFLAGS_RELEASE -= -Oz -O2
QMAKE_CXXFLAGS_RELEASE -= -Oz -O2
QMAKE_CFLAGS_RELEASE += -O3
QMAKE_CXXFLAGS_RELEASE += -O3

HEADERS += src/salidaaudio.h src/fluidsynthqml.h src/plugin.h
SOURCES += src/salidaaudio.cpp src/fluidsynthqml.cpp src/plugin.cpp
OTHER_FILES += plugin.json README.md compilar.sh main.qml

# ----- FluidSynth 2.6.4 (código fuente incluido en fluidsynth/) -----
FS = $$PWD/fluidsynth
DEFINES += FLUIDSYNTH_NOT_A_DLL
INCLUDEPATH += $$FS/config $$FS/include $$FS/gcem/include $$FS/src
for(d, $$list(gentables utils sfloader rvoice synth midi drivers bindings)) {
    INCLUDEPATH += $$FS/src/$$d
    SOURCES += $$files($$FS/src/$$d/*.c)
    SOURCES += $$files($$FS/src/$$d/*.cpp)
}
QMAKE_CFLAGS += -std=gnu11
QMAKE_CFLAGS_WARN_ON = -w

android {
    LIBS += -laaudio
    # Páginas de 16k (Android 15/16), igual que Runik
    QMAKE_LFLAGS += -Wl,-z,max-page-size=16384 -Wl,-z,common-page-size=16384
}

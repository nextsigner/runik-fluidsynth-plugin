#ifndef FLUIDSYNTHQML_H
#define FLUIDSYNTHQML_H

#include <QByteArray>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <fluidsynth.h>
#include <mutex>

#include "salidaaudio.h"

// Tipo QML "FluidSynth" (import runik.FluidSynth). Ver README.md
//
// Canales 0 a 15: los usan los archivos MIDI (el 9 es la batería).
// Canales 16 a 31: libres para tocar en vivo (el 25 también es batería).
class FluidSynthQml : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString soundFont READ soundFont WRITE setSoundFont NOTIFY soundFontChanged)
    Q_PROPERTY(bool listo READ listo NOTIFY listoChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(qreal volumen READ volumen WRITE setVolumen NOTIFY volumenChanged)
    Q_PROPERTY(bool eco READ eco WRITE setEco NOTIFY ecoChanged)
    Q_PROPERTY(bool reproduciendo READ reproduciendo NOTIFY reproduciendoChanged)
    Q_PROPERTY(qreal posicion READ posicion NOTIFY posicionChanged)

public:
    explicit FluidSynthQml(QObject *parent = nullptr);
    ~FluidSynthQml() override;

    QString soundFont() const { return m_soundFont; }
    void setSoundFont(const QString &archivo);
    bool listo() const { return m_audio && m_fuente >= 0; }
    QString error() const { return m_error; }
    qreal volumen() const { return m_volumen; }
    void setVolumen(qreal v);
    bool eco() const { return m_eco; }
    void setEco(bool v);
    bool reproduciendo() const { return m_reproduciendo; }
    qreal posicion() const { return m_posicion; }

    // Tocar en vivo
    Q_INVOKABLE void tocar(int canal, int nota, int fuerza = 100);
    Q_INVOKABLE void soltar(int canal, int nota);
    Q_INVOKABLE void callar();
    Q_INVOKABLE bool programa(int canal, int numero, int banco = 0);
    Q_INVOKABLE void afinar(int canal, qreal semitonos);
    Q_INVOKABLE void control(int canal, int numero, int valor);
    Q_INVOKABLE QVariantList instrumentos() const;

    // Archivos MIDI
    Q_INVOKABLE bool cargarMidi(const QString &archivo);
    Q_INVOKABLE bool reproducir();
    Q_INVOKABLE void pausar();
    Q_INVOKABLE void detener();

    // La llama la salida de audio desde su propio hilo
    void generar(float *salida, int cuadros);

signals:
    void soundFontChanged();
    void listoChanged();
    void errorChanged();
    void volumenChanged();
    void ecoChanged();
    void reproduciendoChanged();
    void posicionChanged();
    void terminado();   // el MIDI llegó al final

private:
    static QString rutaLocal(const QString &archivo);
    bool canalValido(int canal) const;
    void setError(const QString &e);
    void setReproduciendo(bool v);
    void setPosicion(qreal v);
    void crearReproductor();
    void borrarReproductor();
    void callarMidi();
    void revisar();

    static constexpr int kCanales = 32;
    static constexpr int kCanalesMidi = 16;
    static constexpr int kRango = 24;      // semitonos que alcanza afinar()

    fluid_settings_t *m_ajustes = nullptr;
    fluid_synth_t *m_sinte = nullptr;
    fluid_player_t *m_reproductor = nullptr;
    // Se toma para crear o borrar cosas que usa el hilo del audio
    std::mutex m_candado;
    SalidaAudio m_salida;
    QTimer m_reloj;
    QString m_soundFont;
    QString m_error;
    QByteArray m_midi;
    int m_fuente = -1;
    bool m_audio = false;
    bool m_eco = true;
    bool m_reproduciendo = false;
    qreal m_volumen = 0.6;
    qreal m_posicion = 0;
};

#endif // FLUIDSYNTHQML_H

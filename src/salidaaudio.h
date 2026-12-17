#ifndef SALIDAAUDIO_H
#define SALIDAAUDIO_H

#include <atomic>

// Salida de audio estéreo en coma flotante.
// En Android usa AAudio en modo de baja latencia: el sistema pide el sonido
// desde su propio hilo llamando a "generar". En otros sistemas no hay salida.
class SalidaAudio
{
public:
    using Generar = void (*)(void *quien, float *salida, int cuadros);

    SalidaAudio(Generar generar, void *quien) : m_generar(generar), m_quien(quien) {}
    ~SalidaAudio() { cerrar(); }
    SalidaAudio(const SalidaAudio &) = delete;
    SalidaAudio &operator=(const SalidaAudio &) = delete;

    bool abrir(int frecuencia = 0);   // 0 = la propia del teléfono
    bool iniciar();
    void cerrar();
    int frecuencia() const { return m_frecuencia; }
    const char *error() const { return m_error; }
    // El sistema cortó la salida (ej.: se conectó un parlante Bluetooth): hay
    // que volver a abrirla, y nunca desde el hilo del audio.
    bool perdida() const { return m_perdida.load(); }

    // Uso interno (los llama AAudio)
    void pedir(void *flujo, float *salida, int cuadros);
    void avisarPerdida() { m_perdida.store(true); }

private:
    Generar m_generar;
    void *m_quien;
    void *m_flujo = nullptr;
    int m_frecuencia = 48000;
    int m_rafaga = 0;
    int m_cortes = 0;
    const char *m_error = "";
    std::atomic<bool> m_perdida{false};
};

#endif // SALIDAAUDIO_H

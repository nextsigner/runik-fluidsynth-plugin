#include "salidaaudio.h"

#ifdef __ANDROID__
#include <aaudio/AAudio.h>

static aaudio_data_callback_result_t alPedir(AAudioStream *flujo, void *yo, void *datos, int32_t cuadros)
{
    static_cast<SalidaAudio *>(yo)->pedir(flujo, static_cast<float *>(datos), cuadros);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

static void alFallar(AAudioStream *, void *yo, aaudio_result_t)
{
    static_cast<SalidaAudio *>(yo)->avisarPerdida();
}

void SalidaAudio::pedir(void *flujo, float *salida, int cuadros)
{
    m_generar(m_quien, salida, cuadros);
    // Si el teléfono no llega a tiempo, se agranda de a poco la reserva
    AAudioStream *f = static_cast<AAudioStream *>(flujo);
    const int cortes = AAudioStream_getXRunCount(f);
    if (cortes > m_cortes) {
        m_cortes = cortes;
        const int nuevo = AAudioStream_getBufferSizeInFrames(f) + m_rafaga;
        if (nuevo <= AAudioStream_getBufferCapacityInFrames(f))
            AAudioStream_setBufferSizeInFrames(f, nuevo);
    }
}

bool SalidaAudio::abrir(int frecuencia)
{
    cerrar();
    AAudioStreamBuilder *b = nullptr;
    aaudio_result_t r = AAudio_createStreamBuilder(&b);
    if (r != AAUDIO_OK) {
        m_error = AAudio_convertResultToText(r);
        return false;
    }
    AAudioStreamBuilder_setDirection(b, AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_FLOAT);
    AAudioStreamBuilder_setChannelCount(b, 2);
    AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setSharingMode(b, AAUDIO_SHARING_MODE_SHARED);
    if (frecuencia > 0)
        AAudioStreamBuilder_setSampleRate(b, frecuencia);
    AAudioStreamBuilder_setDataCallback(b, alPedir, this);
    AAudioStreamBuilder_setErrorCallback(b, alFallar, this);

    AAudioStream *f = nullptr;
    r = AAudioStreamBuilder_openStream(b, &f);
    AAudioStreamBuilder_delete(b);
    if (r != AAUDIO_OK || !f) {
        m_error = AAudio_convertResultToText(r);
        return false;
    }
    m_flujo = f;
    m_frecuencia = AAudioStream_getSampleRate(f);
    m_rafaga = AAudioStream_getFramesPerBurst(f);
    m_cortes = 0;
    m_perdida.store(false);
    AAudioStream_setBufferSizeInFrames(f, m_rafaga * 2);
    m_error = "";
    return true;
}

bool SalidaAudio::iniciar()
{
    if (!m_flujo)
        return false;
    const aaudio_result_t r = AAudioStream_requestStart(static_cast<AAudioStream *>(m_flujo));
    if (r != AAUDIO_OK) {
        m_error = AAudio_convertResultToText(r);
        return false;
    }
    return true;
}

void SalidaAudio::cerrar()
{
    if (!m_flujo)
        return;
    AAudioStream *f = static_cast<AAudioStream *>(m_flujo);
    m_flujo = nullptr;
    AAudioStream_requestStop(f);
    AAudioStream_close(f);   // espera a que termine el último pedido de sonido
}

#else  // fuera de Android

void SalidaAudio::pedir(void *, float *, int) {}

bool SalidaAudio::abrir(int)
{
    m_error = "este plugin solo tiene salida de audio en Android";
    return false;
}

bool SalidaAudio::iniciar() { return false; }
void SalidaAudio::cerrar() {}

#endif

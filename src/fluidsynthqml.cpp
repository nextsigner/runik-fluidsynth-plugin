#include "fluidsynthqml.h"

#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QUrl>
#include <QVariantMap>
#include <algorithm>
#include <cmath>

static void alGenerar(void *yo, float *salida, int cuadros)
{
    static_cast<FluidSynthQml *>(yo)->generar(salida, cuadros);
}

FluidSynthQml::FluidSynthQml(QObject *parent)
    : QObject(parent), m_salida(alGenerar, this)
{
    // Primero la salida, para saber a qué frecuencia trabaja el teléfono
    const bool abierta = m_salida.abrir();

    m_ajustes = new_fluid_settings();
    fluid_settings_setnum(m_ajustes, "synth.sample-rate", m_salida.frecuencia());
    fluid_settings_setint(m_ajustes, "synth.midi-channels", kCanales);
    fluid_settings_setint(m_ajustes, "synth.polyphony", 96);
    fluid_settings_setnum(m_ajustes, "synth.gain", m_volumen * 1.5);
    // El MIDI avanza con el sonido generado, y no toca los canales en vivo
    fluid_settings_setstr(m_ajustes, "player.timing-source", "sample");
    fluid_settings_setint(m_ajustes, "player.reset-synth", 0);
    m_sinte = new_fluid_synth(m_ajustes);
    if (!m_sinte) {
        setError(QStringLiteral("No se pudo crear el sintetizador"));
        return;
    }
    for (int c = 0; c < kCanales; ++c)
        fluid_synth_pitch_wheel_sens(m_sinte, c, c < kCanalesMidi ? 2 : kRango);

    m_audio = abierta && m_salida.iniciar();
    if (!m_audio)
        setError(QStringLiteral("Sin salida de audio: ") + QString::fromUtf8(m_salida.error()));

    connect(&m_reloj, &QTimer::timeout, this, &FluidSynthQml::revisar);
    m_reloj.start(200);
}

FluidSynthQml::~FluidSynthQml()
{
    m_reloj.stop();
    m_salida.cerrar();   // desde acá nadie más pide sonido
    borrarReproductor();
    if (m_sinte)
        delete_fluid_synth(m_sinte);
    if (m_ajustes)
        delete_fluid_settings(m_ajustes);
}

// ---------- Hilo del audio ----------

void FluidSynthQml::generar(float *salida, int cuadros)
{
    std::unique_lock<std::mutex> l(m_candado, std::try_to_lock);
    if (!l.owns_lock() || !m_sinte) {
        std::fill(salida, salida + cuadros * 2, 0.0f);
        return;
    }
    fluid_synth_write_float(m_sinte, cuadros, salida, 0, 2, salida, 1, 2);
    // Muchas notas juntas pueden pasarse del máximo: se redondean en vez de recortarse
    for (int i = 0; i < cuadros * 2; ++i) {
        const float a = std::fabs(salida[i]);
        if (a > 0.7f)
            salida[i] = std::copysign(0.7f + 0.3f * std::tanh((a - 0.7f) / 0.3f), salida[i]);
    }
}

// ---------- Ajustes ----------

QString FluidSynthQml::rutaLocal(const QString &archivo)
{
    if (archivo.startsWith(QLatin1String("file:")))
        return QUrl(archivo).toLocalFile();
    return archivo;
}

void FluidSynthQml::setSoundFont(const QString &archivo)
{
    if (archivo == m_soundFont)
        return;
    const bool antes = listo();
    m_soundFont = archivo;
    if (m_sinte) {
        const QByteArray ruta = QFile::encodeName(rutaLocal(archivo));
        int nueva = -1;
        {
            std::lock_guard<std::mutex> l(m_candado);
            if (m_fuente >= 0)
                fluid_synth_sfunload(m_sinte, m_fuente, 1);
            if (!ruta.isEmpty() && fluid_is_soundfont(ruta.constData()))
                nueva = fluid_synth_sfload(m_sinte, ruta.constData(), 1);
        }
        m_fuente = nueva;
        if (nueva >= 0)
            setError(m_audio ? QString() : m_error);
        else if (!archivo.isEmpty())
            setError(QStringLiteral("No se pudo cargar el SoundFont: ") + rutaLocal(archivo));
    }
    emit soundFontChanged();
    if (antes != listo())
        emit listoChanged();
}

void FluidSynthQml::setVolumen(qreal v)
{
    v = std::clamp<qreal>(v, 0, 1);
    if (qFuzzyCompare(v + 1, m_volumen + 1))
        return;
    m_volumen = v;
    if (m_sinte)
        fluid_synth_set_gain(m_sinte, float(v * 1.5));
    emit volumenChanged();
}

void FluidSynthQml::setEco(bool v)
{
    if (v == m_eco)
        return;
    m_eco = v;
    if (m_sinte)
        fluid_synth_reverb_on(m_sinte, -1, v ? 1 : 0);
    emit ecoChanged();
}

void FluidSynthQml::setError(const QString &e)
{
    if (e == m_error)
        return;
    m_error = e;
    if (!e.isEmpty())
        qWarning() << "FluidSynth:" << e;
    emit errorChanged();
}

// ---------- Tocar en vivo ----------

bool FluidSynthQml::canalValido(int canal) const
{
    return m_sinte && canal >= 0 && canal < kCanales;
}

void FluidSynthQml::tocar(int canal, int nota, int fuerza)
{
    if (canalValido(canal) && nota >= 0 && nota <= 127)
        fluid_synth_noteon(m_sinte, canal, nota, std::clamp(fuerza, 1, 127));
}

void FluidSynthQml::soltar(int canal, int nota)
{
    if (canalValido(canal) && nota >= 0 && nota <= 127)
        fluid_synth_noteoff(m_sinte, canal, nota);
}

void FluidSynthQml::callar()
{
    if (m_sinte)
        fluid_synth_all_notes_off(m_sinte, -1);
}

bool FluidSynthQml::programa(int canal, int numero, int banco)
{
    if (!canalValido(canal) || m_fuente < 0)
        return false;
    return fluid_synth_program_select(m_sinte, canal, m_fuente, banco, numero) == FLUID_OK;
}

void FluidSynthQml::afinar(int canal, qreal semitonos)
{
    if (!canalValido(canal))
        return;
    const int rango = canal < kCanalesMidi ? 2 : kRango;
    const int v = 8192 + int(std::lround(semitonos / rango * 8192));
    fluid_synth_pitch_bend(m_sinte, canal, std::clamp(v, 0, 16383));
}

void FluidSynthQml::control(int canal, int numero, int valor)
{
    if (canalValido(canal) && numero >= 0 && numero <= 127)
        fluid_synth_cc(m_sinte, canal, numero, std::clamp(valor, 0, 127));
}

QVariantList FluidSynthQml::instrumentos() const
{
    QVariantList lista;
    fluid_sfont_t *f = m_fuente >= 0 ? fluid_synth_get_sfont_by_id(m_sinte, m_fuente) : nullptr;
    if (!f)
        return lista;
    fluid_sfont_iteration_start(f);
    while (fluid_preset_t *p = fluid_sfont_iteration_next(f)) {
        lista << QVariantMap{
            {QStringLiteral("banco"), fluid_preset_get_banknum(p)},
            {QStringLiteral("programa"), fluid_preset_get_num(p)},
            {QStringLiteral("nombre"), QString::fromUtf8(fluid_preset_get_name(p))}};
    }
    return lista;
}

// ---------- Archivos MIDI ----------

void FluidSynthQml::callarMidi()
{
    for (int c = 0; c < kCanalesMidi; ++c)
        fluid_synth_all_notes_off(m_sinte, c);
}

void FluidSynthQml::borrarReproductor()
{
    if (!m_reproductor)
        return;
    std::lock_guard<std::mutex> l(m_candado);
    delete_fluid_player(m_reproductor);
    m_reproductor = nullptr;
}

void FluidSynthQml::crearReproductor()
{
    borrarReproductor();
    if (!m_sinte || m_midi.isEmpty())
        return;
    std::lock_guard<std::mutex> l(m_candado);
    // Los canales de los MIDI arrancan limpios: piano, sin controles movidos
    for (int c = 0; c < kCanalesMidi; ++c) {
        fluid_synth_all_notes_off(m_sinte, c);
        fluid_synth_cc(m_sinte, c, 121, 0);   // reiniciar controles
        fluid_synth_cc(m_sinte, c, 7, 100);   // volumen
        fluid_synth_cc(m_sinte, c, 10, 64);   // paneo al centro
        fluid_synth_bank_select(m_sinte, c, c == 9 ? 128 : 0);
        fluid_synth_program_change(m_sinte, c, 0);
        fluid_synth_pitch_wheel_sens(m_sinte, c, 2);
    }
    m_reproductor = new_fluid_player(m_sinte);
    if (m_reproductor)
        fluid_player_add_mem(m_reproductor, m_midi.constData(), size_t(m_midi.size()));
}

bool FluidSynthQml::cargarMidi(const QString &archivo)
{
    detener();
    QFile f(rutaLocal(archivo));
    if (!f.open(QIODevice::ReadOnly)) {
        setError(QStringLiteral("No se pudo abrir el MIDI: ") + f.fileName());
        return false;
    }
    const QByteArray datos = f.readAll();
    if (!datos.startsWith("MThd") && !datos.startsWith("RIFF")) {
        setError(QStringLiteral("No es un archivo MIDI: ") + f.fileName());
        return false;
    }
    m_midi = datos;
    crearReproductor();
    return m_reproductor != nullptr;
}

bool FluidSynthQml::reproducir()
{
    if (m_reproduciendo)
        return true;
    if (!listo() || m_midi.isEmpty())
        return false;
    if (!m_reproductor)
        crearReproductor();
    if (!m_reproductor)
        return false;
    {
        std::lock_guard<std::mutex> l(m_candado);
        if (fluid_player_play(m_reproductor) != FLUID_OK)
            return false;
    }
    setReproduciendo(true);
    return true;
}

void FluidSynthQml::pausar()
{
    if (!m_reproduciendo)
        return;
    {
        std::lock_guard<std::mutex> l(m_candado);
        fluid_player_stop(m_reproductor);   // recuerda por dónde iba
    }
    callarMidi();
    setReproduciendo(false);
}

void FluidSynthQml::detener()
{
    if (m_reproductor) {
        borrarReproductor();   // el próximo reproducir() empieza de cero
        callarMidi();
    }
    setReproduciendo(false);
    setPosicion(0);
}

void FluidSynthQml::setReproduciendo(bool v)
{
    if (v == m_reproduciendo)
        return;
    m_reproduciendo = v;
    emit reproduciendoChanged();
}

void FluidSynthQml::setPosicion(qreal v)
{
    if (qFuzzyCompare(v + 1, m_posicion + 1))
        return;
    m_posicion = v;
    emit posicionChanged();
}

// ---------- Cada 200 ms ----------

void FluidSynthQml::revisar()
{
    if (m_salida.perdida() || (!m_audio && m_sinte)) {
        // Cambió la salida del teléfono (Bluetooth, auriculares): se abre de nuevo
        // con la misma frecuencia, que es con la que se creó el sintetizador
        const bool antes = listo();
        m_audio = m_salida.abrir(m_salida.frecuencia()) && m_salida.iniciar();
        if (m_audio && m_fuente >= 0)
            setError(QString());
        // Si no se pudo, no se insiste 5 veces por segundo
        m_reloj.setInterval(m_audio ? 200 : 2000);
        if (antes != listo())
            emit listoChanged();
    }
    if (m_reproduciendo && m_reproductor) {
        int total, actual;
        bool fin;
        {
            std::lock_guard<std::mutex> l(m_candado);
            total = fluid_player_get_total_ticks(m_reproductor);
            actual = fluid_player_get_current_tick(m_reproductor);
            fin = fluid_player_get_status(m_reproductor) == FLUID_PLAYER_DONE;
        }
        if (total > 0)
            setPosicion(std::clamp<qreal>(qreal(actual) / total, 0, 1));
        if (fin) {
            detener();
            emit terminado();
        }
    }
}

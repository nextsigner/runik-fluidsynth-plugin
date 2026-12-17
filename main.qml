import QtQuick

// Prueba del plugin de FluidSynth. Abrir este repositorio con Runik (Actualizar)
// descarga la última versión del plugin, lo carga y toca un MIDI de ejemplo.
Window {
    id: app
    visible: true
    width: 540
    height: 960
    visibility: Qt.platform.os === 'android' ? Window.FullScreen : Window.Windowed
    title: "Plugin FluidSynth"
    color: 'black'

    readonly property string nombrePlugin: "runik-fluidsynth-plugin"
    property int fs: Math.min(width, height) * 0.065
    property var sinte: null
    property string estado: "Cargando..."

    Component.onCompleted: Qt.callLater(cargar)

    function cargar() {
        if (typeof plugins === 'undefined') {
            estado = "Esta versión de Runik no carga plugins. Hay que instalar la APK nueva."
            return
        }
        if (!plugins.cargar(nombrePlugin)) {
            estado = plugins.error
            return
        }
        try {
            sinte = Qt.createQmlObject('import runik.FluidSynth; FluidSynth { }', app, 'sinte')
        } catch (e) {
            estado = "No se pudo crear FluidSynth: " + e
            return
        }
        sinte.soundFont = Qt.resolvedUrl("soundfonts/TimGM6mb.sf2")
        if (sinte.listo && !sinte.cargarMidi(Qt.resolvedUrl("demo/himno_alegria.mid"))) {
            estado = sinte.error
            return
        }
        estado = sinte.listo ? "Plugin " + plugins.version(nombrePlugin) + " cargado" : sinte.error
    }

    component Boton: Rectangle {
        id: boton
        property string texto: ""
        signal tocado()
        width: parent ? parent.width : 100
        height: app.fs * 2.6
        radius: app.fs * 0.3
        color: zona.pressed ? 'white' : 'black'
        border.color: 'white'
        border.width: 2
        opacity: enabled ? 1 : 0.4
        Text {
            anchors.centerIn: parent
            text: boton.texto
            color: zona.pressed ? 'black' : 'white'
            font.pixelSize: app.fs
            font.bold: true
        }
        MouseArea {
            id: zona
            anchors.fill: parent
            onClicked: boton.tocado()
        }
        Accessible.role: Accessible.Button
        Accessible.name: texto
        Accessible.onPressAction: boton.tocado()
    }

    Column {
        anchors.centerIn: parent
        width: Math.min(parent.width - app.fs * 2, app.fs * 16)
        spacing: app.fs * 0.7

        Text {
            width: parent.width
            text: app.estado
            color: 'white'
            font.pixelSize: app.fs
            font.bold: true
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            Accessible.role: Accessible.StaticText
            Accessible.name: text
        }
        Rectangle {
            width: parent.width
            height: app.fs * 0.8
            color: 'black'
            border.color: 'white'
            border.width: 2
            Rectangle {
                height: parent.height
                width: parent.width * (app.sinte ? app.sinte.posicion : 0)
                color: 'white'
            }
        }
        Boton {
            enabled: app.sinte !== null && app.sinte.listo
            texto: app.sinte && app.sinte.reproduciendo ? "PAUSA" : "TOCAR MIDI"
            onTocado: app.sinte.reproduciendo ? app.sinte.pausar() : app.sinte.reproducir()
        }
        Boton {
            enabled: app.sinte !== null && app.sinte.listo
            texto: "DETENER"
            onTocado: app.sinte.detener()
        }
        Boton {
            texto: "CERRAR"
            onTocado: Qt.quit()
        }
    }

    onActiveChanged: if (!active && sinte) sinte.pausar()
}

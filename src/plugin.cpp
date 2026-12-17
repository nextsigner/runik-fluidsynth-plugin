#include "plugin.h"
#include "fluidsynthqml.h"
#include <qqml.h>

bool RunikFluidSynthPlugin::registrar()
{
    return qmlRegisterType<FluidSynthQml>("runik.FluidSynth", 1, 0, "FluidSynth") >= 0;
}

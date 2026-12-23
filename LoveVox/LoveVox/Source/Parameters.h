#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Tabla única de parámetros: de aquí salen el motor, los presets y la automatización del DAW.
// X(id, nombre, min, max, defecto, paso, unidad)
#define LV_FLOATS(X) \
  X(inGain,    "Entrada",             -24, 24,    0, 0.1f, "dB") \
  X(outGain,   "Salida",              -24, 24,    0, 0.1f, "dB") \
  X(mix,       "Mix",                   0, 100, 100, 0.1f, "%")  \
  X(amount,    "Procesamiento",         0, 100,  70, 0.1f, "%")  \
  X(hpf,       "Corte de graves",      20, 250,  80, 1,    "Hz") \
  X(eqLow,     "EQ Graves",           -12, 12,    0, 0.1f, "dB") \
  X(eqMid,     "EQ Medios",           -12, 12,    0, 0.1f, "dB") \
  X(eqMidFreq, "EQ Frecuencia media", 200, 5000,900, 1,    "Hz") \
  X(eqHigh,    "EQ Agudos",           -12, 12,    0, 0.1f, "dB") \
  X(compThr,   "Comp Umbral",         -48, 0,   -20, 0.1f, "dB") \
  X(compRatio, "Comp Ratio",            1, 12,    3, 0.1f, ":1") \
  X(compAtk,   "Comp Ataque",         0.5, 60,    8, 0.1f, "ms") \
  X(compRel,   "Comp Release",         20, 500, 120, 1,    "ms") \
  X(compGain,  "Comp Ganancia",         0, 18,    3, 0.1f, "dB") \
  X(deess,     "De-esser",              0, 100,  30, 0.1f, "%")  \
  X(satDrive,  "Saturación",            0, 100,  15, 0.1f, "%")  \
  X(presence,  "Presencia",           -12, 12,    2, 0.1f, "dB") \
  X(bright,    "Brillo",              -12, 12,    2, 0.1f, "dB") \
  X(body,      "Cuerpo vocal",        -12, 12,    0, 0.1f, "dB") \
  X(revAmt,    "Reverb Cantidad",       0, 100,  15, 0.1f, "%")  \
  X(revDecay,  "Reverb Decay",        0.2, 8,   1.4, 0.1f, "s")  \
  X(dlyAmt,    "Delay Cantidad",        0, 100,  10, 0.1f, "%")  \
  X(dlyFb,     "Delay Repeticiones",    0, 85,   25, 0.1f, "%")  \
  X(vxInt,     "Vortex Intensidad",     0, 100,  40, 0.1f, "%")  \
  X(vxMix,     "Vortex Mezcla",         0, 100,  60, 0.1f, "%")  \
  X(rfInt,     "Ráfaga Intensidad",     0, 100,  40, 0.1f, "%")  \
  X(rfMix,     "Ráfaga Mezcla",         0, 100,  50, 0.1f, "%")  \
  X(tsInt,     "777 Intensidad",        0, 100,  40, 0.1f, "%")  \
  X(tsMix,     "777 Mezcla",            0, 100,  50, 0.1f, "%")  \
  X(dmInt,     "Demon Intensidad",      0, 100,  40, 0.1f, "%")  \
  X(dmMix,     "Demon Mezcla",          0, 100,  60, 0.1f, "%")

// X(id, nombre, defecto)
#define LV_BOOLS(X) \
  X(power, "Encendido", true) X(bypass, "Bypass", false) X(vocalOn, "Procesamiento ON", true) \
  X(eqOn, "Ecualizador", true) X(compOn, "Compresor", true) X(satOn, "Saturación ON", true) \
  X(presOn, "Presencia ON", true) X(briOn, "Brillo ON", true) X(bodyOn, "Cuerpo ON", true) \
  X(ambOn, "Ambiente", true) X(revOn, "Reverb", true) X(dlyOn, "Delay", false) \
  X(vxOn, "Vortex", false) X(rfOn, "Ráfaga", false) X(tsOn, "777", false) X(dmOn, "Demon", false)

namespace lv
{
inline const juce::StringArray duckModes { "DUCKING (OFF)", "DUCKING (SUAVE)", "DUCKING (AUTO)", "DUCKING (FUERTE)" };
inline const juce::StringArray delayDivs { "1/4", "1/8 con puntillo", "1/8", "1/16" };

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    auto text = [] (const char* s) { return String (CharPointer_UTF8 (s)); };
   #define X(id, name, lo, hi, def, step, unit) \
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { #id, 1 }, text (name), \
        NormalisableRange<float> ((float) lo, (float) hi, step), (float) def, \
        AudioParameterFloatAttributes().withLabel (unit)));
    LV_FLOATS (X)
   #undef X
   #define X(id, name, def) layout.add (std::make_unique<AudioParameterBool> (ParameterID { #id, 1 }, text (name), def));
    LV_BOOLS (X)
   #undef X
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "duck", 1 }, "Ducking", duckModes, 2));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "dlyDiv", 1 }, "Delay Tiempo", delayDivs, 2));
    return layout;
}

struct Values
{
   #define X(id, ...) std::atomic<float>* id = nullptr;
    LV_FLOATS (X)
    LV_BOOLS (X)
   #undef X
    std::atomic<float>* duck = nullptr;
    std::atomic<float>* dlyDiv = nullptr;

    void attach (juce::AudioProcessorValueTreeState& s)
    {
       #define X(id, ...) id = s.getRawParameterValue (#id);
        LV_FLOATS (X)
        LV_BOOLS (X)
        X (duck) X (dlyDiv)
       #undef X
    }
};
}

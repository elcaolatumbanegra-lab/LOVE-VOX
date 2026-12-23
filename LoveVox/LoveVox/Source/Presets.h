#pragma once
#include <juce_core/juce_core.h>
#include <map>

// 20 categorías x 10 variaciones = 200 presets de fábrica.
// Cada preset = valores base de la categoría + ajustes de la variación.
namespace lv
{
inline juce::String utf8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

using Settings = std::map<juce::String, float>;
struct Preset { juce::String name, category; Settings values; bool factory = true; juce::File file; };

inline Settings parseSettings (const char* text)
{
    Settings s;
    for (auto& t : juce::StringArray::fromTokens (text, " ", ""))
        s[t.upToFirstOccurrenceOf ("=", false, false)] = t.fromFirstOccurrenceOf ("=", false, false).getFloatValue();
    return s;
}

struct Category { const char* name; const char* shortName; const char* base; };

inline const Category categories[] {
 { "Reggaetón", "Reggaetón", "amount=82 hpf=95 compThr=-23 compRatio=4 compGain=5 presence=3 bright=3 satDrive=20 revAmt=14 revDecay=1.3 dlyOn=1 dlyAmt=9 dlyDiv=2" },
 { "Dembow Dominicano", "Dembow", "amount=90 hpf=110 compThr=-26 compRatio=5 compAtk=3 compGain=7 presence=4.5 bright=2.5 satDrive=32 revAmt=9 revDecay=0.8 dlyOn=1 dlyAmt=7 dlyDiv=3" },
 { "Trap", "Trap", "amount=85 hpf=90 compThr=-24 compRatio=4.5 compGain=6 presence=2 bright=4 satDrive=25 revAmt=18 revDecay=2.2 dlyOn=1 dlyAmt=16 dlyFb=35 dlyDiv=1" },
 { "Rap", "Rap", "amount=80 hpf=80 compThr=-22 compRatio=4 compAtk=12 compGain=5 presence=3.5 body=2 satDrive=22 revAmt=7 revDecay=0.7" },
 { "Hip-Hop", "Hip-Hop", "amount=76 hpf=70 compThr=-20 compRatio=3.5 compGain=4 body=3 eqLow=1.5 bright=1 satDrive=28 revAmt=10 revDecay=1 dlyOn=1 dlyAmt=8 dlyDiv=0" },
 { "Bachata", "Bachata", "amount=65 hpf=90 compThr=-19 compRatio=2.5 compAtk=18 compGain=3 body=2 presence=1.5 bright=2 satDrive=8 revAmt=22 revDecay=1.9 dlyOn=1 dlyAmt=7 dlyDiv=2" },
 { "Afrobeat", "Afrobeat", "amount=72 hpf=85 compThr=-20 compRatio=3 compGain=4 eqMid=-1.5 presence=2 bright=3 satDrive=12 revAmt=16 revDecay=1.5 dlyOn=1 dlyAmt=13 dlyFb=30 dlyDiv=1" },
 { "Pop", "Pop", "amount=78 hpf=95 compThr=-22 compRatio=3.5 compGain=5 eqMid=-2 presence=3 bright=4.5 satDrive=10 deess=45 revAmt=19 revDecay=1.7 dlyOn=1 dlyAmt=8 dlyDiv=2" },
 { "Voces Femeninas", "Femenina", "amount=72 hpf=140 compThr=-21 compRatio=3 compGain=4 eqMid=-1.5 eqMidFreq=500 presence=2 bright=3 deess=48 revAmt=18 revDecay=1.6" },
 { "Voces Masculinas", "Masculina", "amount=74 hpf=75 compThr=-21 compRatio=3.5 compGain=4 eqMid=-2 eqMidFreq=350 body=2 presence=3 bright=1.5 satDrive=18 revAmt=12 revDecay=1.2" },
 { "Voces Graves", "Grave", "amount=76 hpf=60 compThr=-22 compRatio=4 compGain=4 eqLow=-1.5 eqMid=-3 eqMidFreq=250 body=1 presence=4 bright=3 revAmt=9 revDecay=0.9" },
 { "Voces Agudas", "Aguda", "amount=70 hpf=160 compThr=-20 compRatio=3 compGain=3 body=4 eqMid=-2 eqMidFreq=2800 presence=-1 bright=1 deess=55 revAmt=17 revDecay=1.5" },
 { "Voces Suaves", "Suave", "amount=60 hpf=85 compThr=-28 compRatio=2.2 compAtk=20 compRel=220 compGain=6 body=2 presence=1 bright=3 satDrive=5 revAmt=24 revDecay=2.4" },
 { "Voces Agresivas", "Agresiva", "amount=95 hpf=105 compThr=-27 compRatio=7 compAtk=2 compRel=70 compGain=8 eqMid=2 eqMidFreq=1600 presence=5 satDrive=55 revAmt=8 revDecay=0.8" },
 { "Voces Brillantes", "Brillante", "amount=75 hpf=115 compThr=-21 compRatio=3 compGain=4 eqHigh=3 presence=3 bright=6 body=-1 deess=58 revAmt=17 revDecay=1.6" },
 { "Voces Oscuras", "Oscura", "amount=74 hpf=65 compThr=-21 compRatio=3.5 compGain=4 eqLow=2 eqHigh=-4 presence=-1 bright=-4 body=3.5 satDrive=30 revAmt=20 revDecay=2.6" },
 { "Voces con Autotune", "Autotune", "amount=88 hpf=110 compThr=-26 compRatio=6 compAtk=2 compGain=7 eqMid=-2.5 presence=2.5 bright=5 deess=50 revAmt=22 revDecay=2 dlyOn=1 dlyAmt=14 dlyDiv=2" },
 { "Voces de Estudio", "Estudio", "amount=62 hpf=80 compThr=-18 compRatio=2.5 compAtk=15 compGain=2.5 eqMid=-1 presence=1.5 bright=2 satDrive=6 deess=35 revAmt=9 revDecay=1.1" },
 { "Voces Comerciales", "Comercial", "amount=86 hpf=100 compThr=-25 compRatio=4.5 compGain=6.5 eqMid=-2 presence=4 bright=4 body=1 satDrive=16 revAmt=11 revDecay=1.2 dlyOn=1 dlyAmt=6 dlyDiv=3" },
 { "Efectos Vocales Creativos", "FX", "amount=80 hpf=100 compThr=-24 compRatio=4 compGain=5 presence=2 bright=2 satDrive=20 revAmt=25 revDecay=3 dlyOn=1 dlyAmt=18 dlyFb=40 dlyDiv=1" },
};

struct Variation { const char* name; const char* add; const char* set; };

inline const Variation variations[] {
 { "Pro",      "", "" },
 { "Limpia",   "amount=-12 satDrive=-12 revAmt=-6 dlyAmt=-6", "duck=1" },
 { "Cálida",   "body=2.5 eqLow=1.5 bright=-2 satDrive=10", "" },
 { "Aire",     "bright=3 eqHigh=1.5 revAmt=5 deess=8", "" },
 { "Frontal",  "presence=2.5 compThr=-4 compGain=1.5 revAmt=-5", "duck=3" },
 { "Espacial", "revAmt=16 revDecay=1.4 dlyAmt=5", "revOn=1 duck=2" },
 { "Eco",      "dlyAmt=12 dlyFb=18", "dlyOn=1 dlyDiv=1" },
 { "Doble",    "revAmt=2", "tsOn=1 tsInt=45 tsMix=45" },
 { "Radio",    "hpf=90 eqMid=4 bright=-3 satDrive=18 revAmt=-6", "eqMidFreq=1500" },
 { "Intensa",  "amount=10 compThr=-6 compRatio=2 compGain=2 satDrive=22", "" },
};

// En "Efectos Creativos" cada variación es un efecto distinto.
inline const char* const creativeNames[] { "Vortex Giratorio", "Ráfaga Rítmica", "777 Ancho", "Demonio", "Catedral",
                                           "Eco Infinito", "Teléfono", "Robot Oscuro", "Caos Total", "Sueño Flotante" };
inline const char* const creativeSets[] {
 "vxOn=1 vxInt=65 vxMix=75",
 "rfOn=1 rfInt=70 rfMix=100",
 "tsOn=1 tsInt=85 tsMix=75",
 "dmOn=1 dmInt=80 dmMix=85 revAmt=20",
 "revAmt=55 revDecay=6.5 duck=1",
 "dlyAmt=42 dlyFb=72 dlyDiv=0",
 "hpf=250 eqLow=-12 eqHigh=-12 eqMid=8 eqMidFreq=1700 satDrive=55 revAmt=4 dlyOn=0",
 "dmOn=1 dmInt=35 dmMix=55 vxOn=1 vxInt=15 vxMix=80",
 "vxOn=1 vxInt=80 rfOn=1 rfMix=70 dmOn=1 dmMix=40",
 "vxOn=1 vxInt=25 vxMix=50 revAmt=45 revDecay=5 tsOn=1 tsMix=40" };

inline std::vector<Preset> factoryPresets()
{
    std::vector<Preset> out;
    for (auto& cat : categories)
    {
        const bool creative = juce::String (cat.shortName) == "FX";
        for (int i = 0; i < 10; ++i)
        {
            Preset p;
            p.category = utf8 (cat.name);
            p.name = creative ? "FX " + utf8 (creativeNames[i]) : utf8 (cat.shortName) + " " + utf8 (variations[i].name);
            p.values = parseSettings (cat.base);
            if (creative)
                for (auto& [k, val] : parseSettings (creativeSets[i])) p.values[k] = val;
            else
            {
                Settings defaults { { "satDrive", 15.f }, { "revAmt", 15.f }, { "dlyAmt", 10.f }, { "dlyFb", 25.f }, { "amount", 70.f },
                                    { "deess", 30.f }, { "bright", 2.f }, { "presence", 2.f }, { "compGain", 3.f }, { "hpf", 80.f },
                                    { "compThr", -20.f }, { "compRatio", 3.f }, { "revDecay", 1.4f } };
                for (auto& [k, val] : parseSettings (variations[i].add))
                {
                    if (! p.values.count (k)) p.values[k] = defaults.count (k) ? defaults[k] : 0.0f;
                    p.values[k] += val;
                }
                for (auto& [k, val] : parseSettings (variations[i].set)) p.values[k] = val;
            }
            // las variaciones suman sobre la base: limitar al rango del parámetro
            for (auto* id : { "amount", "satDrive", "revAmt", "dlyAmt" })
                if (p.values.count (id)) p.values[id] = juce::jlimit (0.0f, 100.0f, p.values[id]);
            out.push_back (std::move (p));
        }
    }
    return out;
}
}

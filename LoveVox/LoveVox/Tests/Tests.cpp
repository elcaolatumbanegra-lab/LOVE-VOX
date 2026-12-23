// Pruebas automáticas: audio, presets, estado y captura de la interfaz.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <iostream>
#include <set>

using namespace juce;

static int failures = 0;
static void check (bool ok, const String& what)
{
    std::cout << (ok ? "  OK    " : "  FALLA ") << what << std::endl;
    if (! ok) ++failures;
}

static AudioBuffer<float> voice (double sr, int n)
{
    AudioBuffer<float> b (2, n);
    Random r (7);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / sr;
        float s = 0;
        for (int h = 1; h <= 20; ++h) s += (float) (std::sin (MathConstants<double>::twoPi * 180.0 * h * t) / h);
        s = s * 0.18f * (std::fmod (t, 0.5) < 0.35 ? 1.0f : 0.05f) + (r.nextFloat() - 0.5f) * 0.01f;
        b.setSample (0, i, s); b.setSample (1, i, s);
    }
    return b;
}

static AudioBuffer<float> render (LoveVoxProcessor& p, const AudioBuffer<float>& in, double sr, int block)
{
    AudioBuffer<float> out (in);
    MidiBuffer midi;
    p.prepareToPlay (sr, block);
    for (int pos = 0; pos < out.getNumSamples(); pos += block)
    {
        AudioBuffer<float> part (out.getArrayOfWritePointers(), 2, pos, jmin (block, out.getNumSamples() - pos));
        p.processBlock (part, midi);
    }
    return out;
}

static bool healthy (const AudioBuffer<float>& b)
{
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > 16.0f) return false;
    return true;
}

static float difference (const AudioBuffer<float>& a, const AudioBuffer<float>& b)
{
    float d = 0;
    for (int i = 0; i < a.getNumSamples(); ++i) d = jmax (d, std::abs (a.getSample (0, i) - b.getSample (0, i)));
    return d;
}

static void set (LoveVoxProcessor& p, const char* id, float v)
{
    auto* q = p.apvts.getParameter (id);
    q->setValueNotifyingHost (q->convertTo0to1 (v));
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    const double sr = 48000;
    LoveVoxProcessor p;
    p.dataDir = File::getSpecialLocation (File::tempDirectory).getChildFile ("lovevox-test-" + Uuid().toString());
    p.rescan();
    const auto in = voice (sr, (int) sr * 2);

    std::cout << "Presets" << std::endl;
    check (p.presets.size() >= 150, String ((int) p.presets.size()) + " presets de fabrica");
    std::set<String> names, cats, sounds;
    bool idsOk = true, rangeOk = true;
    for (auto& pr : p.presets)
    {
        names.insert (pr.name); cats.insert (pr.category);
        String s;
        for (auto& [k, v] : pr.values)
        {
            s << k << v << ";";
            auto* q = p.apvts.getParameter (k);
            if (q == nullptr) { idsOk = false; continue; }
            const auto& r = q->getNormalisableRange();
            if (v < r.start - 0.001f || v > r.end + 0.001f) { rangeOk = false; std::cout << "    fuera de rango: " << pr.name << " " << k << "=" << v << std::endl; }
        }
        sounds.insert (s);
    }
    check (names.size() == p.presets.size(), "nombres unicos");
    check (sounds.size() == p.presets.size(), "ajustes distintos entre si");
    check (cats.size() == 20, "20 categorias");
    check (idsOk, "todos los presets usan parametros existentes");
    check (rangeOk, "todos los valores dentro de rango");

    int bad = 0, unchanged = 0;
    for (int i = 0; i < (int) p.presets.size(); ++i)
    {
        p.loadPreset (i);
        const auto out = render (p, in, sr, 512);
        if (! healthy (out)) { ++bad; std::cout << "    inestable: " << p.presets[(size_t) i].name << std::endl; }
        if (difference (in, out) < 0.01f) ++unchanged;
    }
    check (bad == 0, "los presets procesan sin NaN ni explosiones");
    check (unchanged == 0, "todos los presets cambian el audio");

    std::cout << "Audio" << std::endl;
    p.loadPreset (0);
    set (p, "bypass", 1); check (difference (in, render (p, in, sr, 256)) < 1.0e-5f, "bypass devuelve la senal original"); set (p, "bypass", 0);
    set (p, "power", 0);  check (difference (in, render (p, in, sr, 256)) < 1.0e-5f, "apagado devuelve la senal original");  set (p, "power", 1);
    set (p, "mix", 0);    check (difference (in, render (p, in, sr, 256)) < 1.0e-5f, "mix 0 % = senal seca");                set (p, "mix", 100);

    for (auto* module : { "vx", "rf", "ts", "dm" })
    {
        p.loadPreset (0);
        const auto a = render (p, in, sr, 512);
        set (p, (String (module) + "On").toRawUTF8(), 1);
        set (p, (String (module) + "Mix").toRawUTF8(), 100);
        const auto b = render (p, in, sr, 512);
        check (healthy (b) && difference (a, b) > 0.01f, String ("el modulo ") + module + " modifica el sonido");
    }
    for (double rate : { 44100.0, 96000.0, 192000.0 })
        for (int block : { 1, 64, 2048 })
        {
            p.loadPreset (198);
            const auto out = render (p, voice (rate, 8192), rate, block);
            check (healthy (out), "estable a " + String ((int) rate) + " Hz, bloque " + String (block));
        }

    std::cout << "Presets propios y estado" << std::endl;
    p.loadPreset (3);
    set (p, "amount", 33);
    check (p.saveUserPreset ("Prueba"), "guardar");
    const int mine = p.currentPreset;
    p.loadPreset (10); p.loadPreset (mine);
    check (std::abs (p.apvts.getRawParameterValue ("amount")->load() - 33) < 0.2f, "recargar recupera los valores");
    const auto file = p.dataDir.getChildFile ("exportado.lovevox");
    check (p.exportPreset (file), "exportar");
    check (p.importPreset (file), "importar");
    MemoryBlock state; p.getStateInformation (state);
    set (p, "amount", 80); p.setStateInformation (state.getData(), (int) state.getSize());
    check (std::abs (p.apvts.getRawParameterValue ("amount")->load() - 33) < 0.2f, "el proyecto del DAW restaura el estado");
    check (! p.deleteUserPreset (0), "no se pueden borrar los de fabrica");
    const auto before = p.presets.size();
    check (p.deleteUserPreset ((int) before - 1) && p.presets.size() == before - 1, "eliminar propio");

    if (argc > 1)
    {
        p.loadPreset (0);
        p.uiScale = 1.0f;
        std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
        render (p, in, sr, 512);
        MessageManager::getInstance()->runDispatchLoopUntil (200);
        const auto image = ed->createComponentSnapshot (ed->getLocalBounds());
        File target (File::getCurrentWorkingDirectory().getChildFile (argv[1]));
        target.deleteFile();
        FileOutputStream stream (target);
        check (PNGImageFormat().writeImageToStream (image, stream), "captura de la interfaz");

        // abrir el panel del compresor y capturarlo
        for (auto* c : ed->getChildComponent (0)->getChildren())
            if (auto* b = dynamic_cast<TextButton*> (c))
                if (b->getButtonText() == "COMPRESOR VOCAL") b->onClick();
        MessageManager::getInstance()->runDispatchLoopUntil (200);
        File second (target.getSiblingFile ("detalle.png"));
        second.deleteFile();
        FileOutputStream stream2 (second);
        check (PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), stream2), "panel de detalle");
    }
    p.dataDir.deleteRecursively();
    std::cout << (failures == 0 ? "TODO OK" : "HAY FALLOS: " + String (failures)) << std::endl;
    return failures == 0 ? 0 : 1;
}

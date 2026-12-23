#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

LoveVoxProcessor::LoveVoxProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "LOVEVOX", lv::createLayout())
{
    values.attach (apvts);
    dataDir = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("LoveVox");
    rescan();
}

bool LoveVoxProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return out == AudioChannelSet::stereo() && (in == AudioChannelSet::mono() || in == AudioChannelSet::stereo());
}

void LoveVoxProcessor::prepareToPlay (double sr, int block)
{
    engine.prepare (sr, block);
}

void LoveVoxProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0 || buffer.getNumChannels() < 2) return;
    if (getTotalNumInputChannels() == 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);

    double bpm = 120, ppq = 0; bool playing = false;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) { ppq = *q; playing = pos->getIsPlaying(); }
        }

    inPeak.store (jmax (inPeak.load(), buffer.getMagnitude (0, n)));
    engine.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n, values, bpm, ppq, playing);
    outPeak.store (jmax (outPeak.load(), buffer.getMagnitude (0, n)));

    int w = scopePos.load();
    const float* out = buffer.getReadPointer (0);
    for (int i = 0; i < n; ++i) { scope[(size_t) w].store (out[i], std::memory_order_relaxed); w = (w + 1) % scopeSize; }
    scopePos.store (w);
}

// ---------------- presets ----------------

void LoveVoxProcessor::rescan()
{
    presets = lv::factoryPresets();
    for (auto& f : dataDir.getChildFile ("Presets").findChildFiles (File::findFiles, false, "*.lovevox"))
        if (auto xml = parseXML (f))
            if (xml->hasTagName ("LOVEVOXPRESET"))
            {
                lv::Preset p;
                p.name = xml->getStringAttribute ("name", f.getFileNameWithoutExtension());
                p.category = "Mis Presets";
                p.factory = false;
                p.file = f;
                for (auto* e : xml->getChildIterator())
                    p.values[e->getStringAttribute ("id")] = (float) e->getDoubleAttribute ("value");
                presets.push_back (std::move (p));
            }
    favourites = StringArray::fromLines (dataDir.getChildFile ("favoritos.txt").loadFileAsString());
    favourites.removeEmptyStrings();
    currentPreset = -1;
    for (int i = 0; i < (int) presets.size(); ++i)
        if (presets[(size_t) i].name == currentName) currentPreset = i;
}

void LoveVoxProcessor::loadPreset (int index)
{
    if (! isPositiveAndBelow (index, (int) presets.size())) return;
    const auto& p = presets[(size_t) index];
    for (auto* base : getParameters())
        if (auto* param = dynamic_cast<RangedAudioParameter*> (base))
        {
            const auto id = param->getParameterID();
            // un preset nunca cambia encendido, bypass ni las ganancias de sesión
            if (id == "power" || id == "bypass" || id == "inGain" || id == "outGain") continue;
            const auto it = p.values.find (id);
            const float target = it != p.values.end() ? param->convertTo0to1 (it->second) : param->getDefaultValue();
            param->beginChangeGesture();
            param->setValueNotifyingHost (target);
            param->endChangeGesture();
        }
    currentPreset = index;
    currentName = p.name;
}

void LoveVoxProcessor::resetCurrent()
{
    if (currentPreset >= 0) loadPreset (currentPreset);
    else for (auto* p : getParameters()) p->setValueNotifyingHost (p->getDefaultValue());
}

std::unique_ptr<XmlElement> LoveVoxProcessor::toXml (const String& name) const
{
    auto xml = std::make_unique<XmlElement> ("LOVEVOXPRESET");
    xml->setAttribute ("name", name);
    for (auto* base : getParameters())
        if (auto* p = dynamic_cast<RangedAudioParameter*> (base))
        {
            auto* e = xml->createNewChildElement ("P");
            e->setAttribute ("id", p->getParameterID());
            e->setAttribute ("value", (double) p->convertFrom0to1 (p->getValue()));
        }
    return xml;
}

bool LoveVoxProcessor::saveUserPreset (const String& raw)
{
    const auto name = File::createLegalFileName (raw.trim());
    if (name.isEmpty()) return false;
    for (auto& p : presets)
        if (p.factory && p.name.equalsIgnoreCase (name)) return false;
    auto dir = dataDir.getChildFile ("Presets");
    if (! dir.createDirectory() || ! toXml (name)->writeTo (dir.getChildFile (name + ".lovevox"))) return false;
    currentName = name;
    rescan();
    return true;
}

bool LoveVoxProcessor::deleteUserPreset (int index)
{
    if (! isPositiveAndBelow (index, (int) presets.size()) || presets[(size_t) index].factory) return false;
    if (! presets[(size_t) index].file.deleteFile()) return false;
    rescan();
    return true;
}

bool LoveVoxProcessor::importPreset (const File& src)
{
    auto xml = parseXML (src);
    if (xml == nullptr || ! xml->hasTagName ("LOVEVOXPRESET")) return false;
    auto name = File::createLegalFileName (xml->getStringAttribute ("name", src.getFileNameWithoutExtension()));
    for (auto& p : presets)
        if (p.name.equalsIgnoreCase (name)) { name << " (importado)"; break; }
    xml->setAttribute ("name", name);
    auto dir = dataDir.getChildFile ("Presets");
    if (! dir.createDirectory() || ! xml->writeTo (dir.getChildFile (name + ".lovevox").getNonexistentSibling())) return false;
    rescan();
    for (int i = 0; i < (int) presets.size(); ++i)
        if (presets[(size_t) i].name == name) { loadPreset (i); break; }
    return true;
}

bool LoveVoxProcessor::exportPreset (const File& dest) const { return toXml (currentName)->writeTo (dest); }

void LoveVoxProcessor::toggleFavourite()
{
    if (currentPreset < 0) return;
    if (favourites.contains (currentName)) favourites.removeString (currentName);
    else favourites.add (currentName);
    dataDir.createDirectory();
    dataDir.getChildFile ("favoritos.txt").replaceWithText (favourites.joinIntoString ("\n"));
}

// ---------------- estado del proyecto del DAW ----------------

void LoveVoxProcessor::getStateInformation (MemoryBlock& dest)
{
    auto xml = toXml (currentName);
    xml->setAttribute ("scale", (double) uiScale.load());
    copyXmlToBinary (*xml, dest);
}

void LoveVoxProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName ("LOVEVOXPRESET")) return;
    for (auto* e : xml->getChildIterator())
        if (auto* p = apvts.getParameter (e->getStringAttribute ("id")))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) e->getDoubleAttribute ("value")));
    currentName = xml->getStringAttribute ("name", "Inicio");
    uiScale = (float) jlimit (0.5, 1.25, xml->getDoubleAttribute ("scale", 0.66));
    // sin reescanear: el DAW puede llamar esto fuera del hilo de interfaz
    currentPreset = -1;
    for (int i = 0; i < (int) presets.size(); ++i)
        if (presets[(size_t) i].name == currentName) currentPreset = i;
}

AudioProcessorEditor* LoveVoxProcessor::createEditor() { return new LoveVoxEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LoveVoxProcessor(); }

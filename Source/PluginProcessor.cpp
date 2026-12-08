#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    juce::StringArray chordTypeNames()
    {
        juce::StringArray s;
        for (const auto& t : chords::chordTypes()) s.add (t.name);
        return s;
    }

    juce::StringArray presetNames()
    {
        juce::StringArray s;
        for (const auto& p : chords::progressions()) s.add (p.name);
        s.add ("Custom");
        return s;
    }

    juce::StringArray keyNames()
    {
        juce::StringArray s;
        for (int i = 0; i < 12; ++i) s.add (chords::noteName (i));
        return s;
    }

}

juce::AudioProcessor::BusesProperties ChordPopProcessor::makeBuses()
{
    {
       #if JucePlugin_IsMidiEffect
        return {};
       #else
        // A silent stereo output lets hosts load us as an instrument and route
        // our MIDI output to another track (FL Studio, Cubase, Bitwig, Reaper...)
        return juce::AudioProcessor::BusesProperties()
                 .withOutput ("Output", juce::AudioChannelSet::stereo(), true);
       #endif
    }
}

ChordPopProcessor::ChordPopProcessor()
    : AudioProcessor (makeBuses()),
      apvts (*this, nullptr, "ChordPop", createLayout())
{
    // Start the custom slot with a little house starter: Am9 - Fmaj7
    for (auto& c : customSlots) c.store (-1);
    setCustom ({ { 0, chords::Min9 }, { 8, chords::Maj7 } });
}

std::vector<chords::Step> ChordPopProcessor::getCustom() const
{
    std::vector<chords::Step> r;
    for (const auto& c : customSlots)
    {
        const int v = c.load();
        if (v < 0) break;
        r.push_back ({ v / 32, v % 32 });
    }
    return r;
}

void ChordPopProcessor::setCustom (const std::vector<chords::Step>& steps)
{
    for (size_t i = 0; i < customSlots.size(); ++i)
        customSlots[i].store (i < steps.size()
                                ? ((((steps[i].offset % 12) + 12) % 12) * 32
                                    + juce::jlimit (0, (int) chords::chordTypes().size() - 1, steps[i].type))
                                : -1);
    customVersion.fetch_add (1);
}

juce::AudioProcessorValueTreeState::ParameterLayout ChordPopProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Mode",
                                                   StringArray { "Chord", "Keys", "Step" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "chordType", 1 }, "Chord Type",
                                                   chordTypeNames(), chords::Min9));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "preset", 1 }, "Progression",
                                                   presetNames(), 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Key", keyNames(), 9));
    l.add (std::make_unique<AudioParameterInt>    (ParameterID { "octave", 1 }, "Octave", -2, 2, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "inversion", 2 }, "Voicing",
                                                   StringArray { "Root", "1st Inv", "2nd Inv", "3rd Inv", "Smooth" }, 4));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "spread", 1 }, "Spread",
                                                   StringArray { "Close", "Open", "Wide" }, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "strum", 1 }, "Strum",
                                                   NormalisableRange<float> (0.0f, 150.0f, 1.0f, 0.6f), 0.0f,
                                                   AudioParameterFloatAttributes().withLabel ("ms")));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "humanize", 1 }, "Humanize",
                                                   NormalisableRange<float> (0.0f, 1.0f), 0.2f));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "bass", 1 }, "Bass Note", true));

    StringArray grooveNames;
    for (const auto& g : ChordEngine::grooves()) grooveNames.add (g.name);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "groove", 1 }, "Groove", grooveNames, 0));

    // Progression generator ("Roll") settings
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "genMood", 1 }, "Roll Mood",
                                                   StringArray { "Moody", "Uplifting", "Deep", "Surprise" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "genSpice", 1 }, "Roll Spice",
                                                   StringArray { "Plain", "Warm", "Lush" }, 1));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "genKeyLock", 1 }, "Roll Key Lock", false));
    return l;
}

ChordEngine::Settings ChordPopProcessor::currentSettings() const
{
    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    ChordEngine::Settings s;
    s.mode      = (int) get ("mode");
    s.chordType = (int) get ("chordType");
    s.preset    = (int) get ("preset");
    s.key       = (int) get ("key");
    s.octave    = (int) get ("octave");
    s.strumMs   = get ("strum");
    s.humanize  = get ("humanize");
    const int inv = (int) get ("inversion");
    s.smooth            = inv >= 4;
    s.voicing.inversion = juce::jmin (inv, 3);
    s.groove            = (int) get ("groove");
    s.voicing.spread    = (int) get ("spread");
    s.voicing.bass      = get ("bass") > 0.5f;

    s.customCount = 0;
    for (const auto& c : customSlots)
    {
        const int v = c.load();
        if (v < 0) break;
        s.custom[(size_t) s.customCount++] = { v / 32, v % 32 };
    }
    return s;
}

void ChordPopProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
}

bool ChordPopProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
   #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
   #else
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
   #endif
}

void ChordPopProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();   // we make no sound ourselves

    juce::MidiBuffer out;

    if (wasBypassed)
    {
        wasBypassed = false;
        engine.reset();
    }

    auto settings = currentSettings();
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm()) settings.bpm = *bpm;
            const auto ppq = pos->getPpqPosition();
            settings.hostPlaying = pos->getIsPlaying() && ppq.hasValue();
            if (ppq.hasValue()) settings.ppq = *ppq;
        }

    const int  preview    = previewRequest.exchange (-1);
    const bool previewOff = previewOffRequest.exchange (false);

    engine.process (midi, out, buffer.getNumSamples(), settings, preview, previewOff);
    midi.swapWith (out);
}

void ChordPopProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    buffer.clear();
    if (! wasBypassed)
    {
        // Kill our chord notes once, then let the original MIDI through untouched
        juce::MidiBuffer out;
        engine.allNotesOff (out, 0);
        out.addEvents (midi, 0, -1, 0);
        midi.swapWith (out);
        wasBypassed = true;
    }
}

//==============================================================================
// Expose the progressions as host "programs" too
int ChordPopProcessor::getNumPrograms()  { return (int) chords::progressions().size() + 1; }
int ChordPopProcessor::getCurrentProgram() { return (int) apvts.getRawParameterValue ("preset")->load(); }

void ChordPopProcessor::setCurrentProgram (int index)
{
    if (auto* p = apvts.getParameter ("preset"))
        p->setValueNotifyingHost (p->convertTo0to1 ((float) index));
}

const juce::String ChordPopProcessor::getProgramName (int index)
{
    const auto& p = chords::progressions();
    if (index == (int) p.size()) return "Custom";
    return juce::isPositiveAndBelow (index, (int) p.size()) ? juce::String (p[(size_t) index].name) : juce::String();
}

void ChordPopProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();

    juce::StringArray custom;   // "offset:type,offset:type,..."
    for (const auto& st : getCustom())
        custom.add (juce::String (st.offset) + ":" + juce::String (st.type));
    state.setProperty ("custom", custom.joinIntoString (","), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void ChordPopProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            if (tree.hasProperty ("custom"))
            {
                std::vector<chords::Step> steps;
                for (const auto& item : juce::StringArray::fromTokens (tree["custom"].toString(), ",", ""))
                    if (item.contains (":") && (int) steps.size() < chords::maxSteps)
                        steps.push_back ({ item.upToFirstOccurrenceOf (":", false, false).getIntValue(),
                                           item.fromFirstOccurrenceOf (":", false, false).getIntValue() });
                setCustom (steps);
                tree.removeProperty ("custom", nullptr);
            }
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* ChordPopProcessor::createEditor()
{
    return new ChordPopEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ChordPopProcessor();
}

#pragma once
//==============================================================================
//  ChordEngine – turns incoming notes into chords, handles strumming,
//  overlapping notes and clean note-offs. Host independent (only needs
//  juce::MidiBuffer), so it can be tested offline.
//==============================================================================
#include <juce_audio_basics/juce_audio_basics.h>
#include "Chords.h"
#include <atomic>
#include <random>

class ChordEngine
{
public:
    enum Mode { ChordMode = 0, KeysMode = 1, StepMode = 2 };

    struct Settings
    {
        int    mode       = ChordMode;
        int    chordType  = chords::Min9;
        int    preset     = 0;
        int    key        = 9;     // A
        int    octave     = 0;
        float  strumMs    = 0.0f;
        float  humanize   = 0.0f;  // 0..1
        chords::Voicing voicing;

        // The user's drag & drop progression (used when preset == customPresetIndex())
        std::array<chords::Step, chords::maxSteps> custom {};
        int customCount = 0;
    };

    static int customPresetIndex() { return (int) chords::progressions().size(); }

    // Chord preview requests from the UI (pads, Chord Lab) are packed into one int
    static int encodePreview (int offset, int type, int slot)
    {
        return ((slot + 1) << 10) | ((((offset % 12) + 12) % 12) << 5) | (type & 31);
    }

    static constexpr int padSourceBase = 128;              // virtual "keys" for UI pads
    static constexpr int numSources    = 128 + 8;

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate > 0 ? newSampleRate : 44100.0;
        reset();
    }

    void reset()
    {
        for (auto& s : sources) s = {};
        for (auto& ch : refCount) for (auto& r : ch) r = 0;
        pending.clear();
        pending.reserve (512);
        sampleClock = 0;
        stepIndex = 0;
        publishUiState();
    }

    // Emit note-offs for everything that is sounding (used on bypass / panic)
    void allNotesOff (juce::MidiBuffer& out, int samplePos)
    {
        for (int ch = 0; ch < 16; ++ch)
            for (int n = 0; n < 128; ++n)
                if (refCount[(size_t) ch][(size_t) n] > 0)
                    out.addEvent (juce::MidiMessage::noteOff (ch + 1, n), samplePos);
        reset();
    }

    //==========================================================================
    void process (const juce::MidiBuffer& in, juce::MidiBuffer& out, int numSamples,
                  const Settings& s, int previewCode, bool previewOff)
    {
        settings = s;
        const auto blockStart = sampleClock;

        if (previewOff)
            releaseSource (padSourceBase, out, 0);

        if (previewCode >= 0)
        {
            releaseSource (padSourceBase, out, 0);
            triggerPreview (previewCode, out);
        }

        for (const auto meta : in)
        {
            const auto msg = meta.getMessage();
            const int pos = juce::jlimit (0, juce::jmax (0, numSamples - 1), meta.samplePosition);
            flushPending (out, blockStart, blockStart + pos);

            if (msg.isNoteOn())
            {
                const int src = msg.getNoteNumber();
                releaseSource (src, out, pos);   // retrigger of the same key
                triggerFromKey (src, msg.getChannel(), msg.getVelocity(), out, pos);
            }
            else if (msg.isNoteOff())
            {
                releaseSource (msg.getNoteNumber(), out, pos);
            }
            else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            {
                allNotesOff (out, pos);
                out.addEvent (msg, pos);
            }
            else
            {
                out.addEvent (msg, pos);  // CCs, pitch bend, sustain... pass through
            }
        }

        flushPending (out, blockStart, blockStart + numSamples);
        sampleClock += numSamples;
        publishUiState();
    }

    //==========================================================================
    // Lock-free state for the editor
    std::atomic<int>      uiChordRoot  { -1 };   // pitch class, -1 = nothing playing
    std::atomic<int>      uiChordType  { 0 };
    std::atomic<int>      uiSlot       { -1 };   // progression slot of latest chord
    std::atomic<int>      uiChordCounter { 0 };  // increments on every new chord
    std::atomic<uint64_t> uiNotesLo { 0 }, uiNotesHi { 0 };

    // Returns the chord a progression slot would produce (for pad labels)
    static std::string slotName (const Settings& s, int slot)
    {
        const auto v = view (s);
        if (slot < 0 || slot >= v.count) return {};
        const auto& st = v.steps[slot];
        return chords::chordName (s.key + st.offset, st.type);
    }

    struct ProgView { const chords::Step* steps; int count; };

    static ProgView view (const Settings& s)
    {
        if (s.preset >= customPresetIndex())
            return { s.custom.data(), juce::jlimit (0, chords::maxSteps, s.customCount) };
        const auto& prog = chords::progressions()[(size_t) juce::jmax (0, s.preset)];
        return { prog.steps.data(), (int) prog.steps.size() };
    }

    // For tests / diagnostics
    std::vector<int> activeSources() const
    {
        std::vector<int> r;
        for (int i = 0; i < numSources; ++i) if (sources[(size_t) i].active) r.push_back (i);
        return r;
    }
    size_t numPending() const { return pending.size(); }

private:
    struct Source
    {
        bool active = false;
        int  channel = 1;
        int  numNotes = 0;
        std::array<int, chords::maxChordNotes> notes {};
    };

    struct Pending
    {
        juce::int64 due;
        int source, channel, note;
        juce::uint8 velocity;
    };

    int baseRoot (const chords::Step& st) const
    {
        return 48 + settings.key + st.offset + settings.octave * 12;
    }

    void triggerFromKey (int key, int channel, int velocity, juce::MidiBuffer& out, int pos)
    {
        int root = 0, type = settings.chordType, slot = -1;
        const auto prog = view (settings);
        const int numSlots = prog.count;

        switch (settings.mode)
        {
            case KeysMode:
            {
                int octShift = 0;
                if (! chords::whiteKeyToSlot (key, numSlots, slot, octShift))
                    return; // black keys are silent in Keys mode
                const auto& st = prog.steps[slot];
                root = baseRoot (st) + 12 * juce::jlimit (-2, 2, octShift);
                type = st.type;
                break;
            }
            case StepMode:
            {
                if (numSlots <= 0) return;
                slot = stepIndex % numSlots;
                stepIndex = (stepIndex + 1) % numSlots;
                const auto& st = prog.steps[slot];
                root = baseRoot (st) + (key - 60);
                type = st.type;
                break;
            }
            default:
                root = key + settings.octave * 12;
                break;
        }

        startChord (key, channel, root, type, slot, velocity, out, pos);
    }

    void triggerPreview (int code, juce::MidiBuffer& out)
    {
        const int slot = (code >> 10) - 1;
        const chords::Step st { (code >> 5) & 31, juce::jlimit (0, (int) chords::chordTypes().size() - 1, code & 31) };
        startChord (padSourceBase, 1, baseRoot (st), st.type, slot, 100, out, 0);
    }

    void startChord (int source, int channel, int root, int type, int slot,
                     int velocity, juce::MidiBuffer& out, int pos)
    {
        const auto notes = chords::buildChord (root, type, settings.voicing);
        auto& src = sources[(size_t) source];
        src.active   = true;
        src.channel  = juce::jlimit (1, 16, channel);
        src.numNotes = (int) notes.size();

        const double strumSamples = settings.strumMs * 0.001 * sampleRate;
        std::uniform_int_distribution<int> jitter (-30, 30);

        for (size_t i = 0; i < notes.size(); ++i)
        {
            src.notes[i] = notes[i];
            int vel = velocity;
            if (settings.humanize > 0.0f)
                vel += juce::roundToInt ((float) jitter (rng) * settings.humanize);
            const auto v = (juce::uint8) juce::jlimit (1, 127, vel);

            const auto delay = (juce::int64) std::llround (strumSamples * (double) i);
            if (delay <= 0)
                noteOn (src.channel, notes[i], v, out, pos);
            else
                pending.push_back ({ sampleClock + pos + delay, source, src.channel, notes[i], v });
        }

        uiChordRoot.store (((root % 12) + 12) % 12);
        uiChordType.store (type);
        uiSlot.store (slot);
        uiChordCounter.fetch_add (1);
    }

    void releaseSource (int source, juce::MidiBuffer& out, int pos)
    {
        auto& src = sources[(size_t) source];
        if (! src.active) return;

        for (int i = 0; i < src.numNotes; ++i)
        {
            const int note = src.notes[(size_t) i];
            auto it = std::find_if (pending.begin(), pending.end(), [&] (const Pending& p)
                                    { return p.source == source && p.note == note; });
            if (it != pending.end())
                pending.erase (it);           // strummed note never started
            else
                noteOff (src.channel, note, out, pos);
        }
        src = {};
    }

    void flushPending (juce::MidiBuffer& out, juce::int64 blockStart, juce::int64 upTo)
    {
        if (pending.empty()) return;
        std::stable_sort (pending.begin(), pending.end(),
                          [] (const Pending& a, const Pending& b) { return a.due < b.due; });

        size_t i = 0;
        for (; i < pending.size() && pending[i].due < upTo; ++i)
        {
            const auto& p = pending[i];
            noteOn (p.channel, p.note, p.velocity, out, (int) juce::jmax ((juce::int64) 0, p.due - blockStart));
        }
        pending.erase (pending.begin(), pending.begin() + (long) i);
    }

    void noteOn (int channel, int note, juce::uint8 vel, juce::MidiBuffer& out, int pos)
    {
        auto& rc = refCount[(size_t) channel - 1][(size_t) note];
        if (rc > 0)
            out.addEvent (juce::MidiMessage::noteOff (channel, note), pos); // retrigger
        out.addEvent (juce::MidiMessage::noteOn (channel, note, vel), pos);
        ++rc;
    }

    void noteOff (int channel, int note, juce::MidiBuffer& out, int pos)
    {
        auto& rc = refCount[(size_t) channel - 1][(size_t) note];
        if (rc <= 0) return;
        if (--rc == 0)
            out.addEvent (juce::MidiMessage::noteOff (channel, note), pos);
    }

    void publishUiState()
    {
        uint64_t lo = 0, hi = 0;
        bool any = false;
        for (int n = 0; n < 128; ++n)
        {
            int total = 0;
            for (int ch = 0; ch < 16; ++ch) total += refCount[(size_t) ch][(size_t) n];
            if (total > 0)
            {
                any = true;
                if (n < 64) lo |= (uint64_t) 1 << n;
                else        hi |= (uint64_t) 1 << (n - 64);
            }
        }
        for (const auto& p : pending)
        {
            any = true;
            if (p.note < 64) lo |= (uint64_t) 1 << p.note;
            else             hi |= (uint64_t) 1 << (p.note - 64);
        }
        uiNotesLo.store (lo);
        uiNotesHi.store (hi);
        if (! any) uiSlot.store (-1);
    }

    Settings settings;
    double sampleRate = 44100.0;
    juce::int64 sampleClock = 0;
    int stepIndex = 0;
    std::array<Source, numSources> sources {};
    std::array<std::array<int, 128>, 16> refCount {};
    std::vector<Pending> pending;
    std::mt19937 rng { 1234 };
};

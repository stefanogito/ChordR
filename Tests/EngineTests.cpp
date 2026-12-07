// Offline tests for the ChordPop chord engine. Run: ./ChordPopTests
#include <juce_audio_basics/juce_audio_basics.h>
#include "../Source/ChordEngine.h"
#include <iostream>
#include <map>
#include <set>

static int failures = 0;
#define CHECK(cond, msg) do { if (! (cond)) { ++failures; std::cout << "FAIL: " << msg << "\n"; } \
                              else std::cout << "ok:   " << msg << "\n"; } while (0)

struct Ev { int pos; bool on; int note; };

static std::vector<Ev> run (ChordEngine& e, const ChordEngine::Settings& s,
                            std::vector<std::pair<int, juce::MidiMessage>> in, int numSamples)
{
    juce::MidiBuffer ib, ob;
    for (auto& [pos, m] : in) ib.addEvent (m, pos);
    e.process (ib, ob, numSamples, s, -1, false);
    std::vector<Ev> r;
    for (const auto meta : ob)
    {
        auto m = meta.getMessage();
        if (m.isNoteOnOrOff())
            r.push_back ({ meta.samplePosition, m.isNoteOn(), m.getNoteNumber() });
    }
    return r;
}

static std::vector<int> ons (const std::vector<Ev>& ev)
{
    std::vector<int> n;
    for (auto& e : ev) if (e.on) n.push_back (e.note);
    std::sort (n.begin(), n.end());
    return n;
}

int main()
{
    using namespace chords;

    // --- chord building ---
    {
        Voicing v;
        auto am9 = buildChord (57, Min9, v);
        CHECK ((am9 == std::vector<int> { 57, 60, 64, 67, 71 }), "Am9 = A C E G B");
        v.inversion = 1;
        auto inv = buildChord (60, Maj, v);
        CHECK ((inv == std::vector<int> { 64, 67, 72 }), "C major 1st inversion = E G C");
        v = {}; v.bass = true;
        auto withBass = buildChord (60, Sus2, v);
        CHECK ((withBass == std::vector<int> { 48, 60, 62, 67 }), "Csus2 + bass");
        v = {}; v.spread = Open;
        auto open = buildChord (60, Maj7, v);
        CHECK ((open == std::vector<int> { 55, 60, 64, 71 }), "Cmaj7 drop-2");
        CHECK (chordName (9, Min9) == "Am9", "name Am9");
        CHECK (chordName (0, Sev4) == "C7sus4", "name C7sus4");
        for (int t = 0; t < (int) chordTypes().size(); ++t)
            for (int r = 0; r <= 127; ++r)
            {
                Voicing vv; vv.bass = true; vv.spread = Wide; vv.inversion = 3;
                for (int n : buildChord (r, t, vv))
                    if (n < 0 || n > 127) { CHECK (false, "note out of range"); return 1; }
            }
        CHECK (true, "all chords stay in MIDI range");
    }

    // --- white key mapping ---
    {
        int slot, oct;
        CHECK (whiteKeyToSlot (60, 4, slot, oct) && slot == 0 && oct == 0, "C4 -> slot 1");
        CHECK (whiteKeyToSlot (65, 4, slot, oct) && slot == 3 && oct == 0, "F4 -> slot 4");
        CHECK (whiteKeyToSlot (67, 4, slot, oct) && slot == 0 && oct == 1, "G4 -> slot 1, +1 oct");
        CHECK (whiteKeyToSlot (59, 4, slot, oct) && slot == 3 && oct == -1, "B3 -> slot 4, -1 oct");
        CHECK (! whiteKeyToSlot (61, 4, slot, oct), "C#4 ignored");
        CHECK (whiteKeyToSlot (72, 8, slot, oct) && slot == 7 && oct == 0, "C5 -> slot 8 in 8-step preset");
    }

    ChordEngine::Settings s;
    s.humanize = 0.0f;

    // --- Chord mode ---
    {
        ChordEngine e; e.prepare (48000);
        s.mode = ChordEngine::ChordMode; s.chordType = Min7; s.voicing = {};
        auto ev = run (e, s, { { 10, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, 512);
        CHECK ((ons (ev) == std::vector<int> { 62, 65, 69, 72 }), "D -> Dm7");
        ev = run (e, s, { { 5, juce::MidiMessage::noteOff (1, 62) } }, 512);
        CHECK (ev.size() == 4 && ! ev[0].on, "Dm7 fully released");
    }

    // --- Keys mode: Deep House in A ---
    {
        ChordEngine e; e.prepare (48000);
        s.mode = ChordEngine::KeysMode; s.preset = 0; s.key = 9; s.voicing = {};
        auto ev = run (e, s, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, 256);
        CHECK ((ons (ev) == std::vector<int> { 62, 65, 69, 72, 76 }), "Key D -> Dm9 (slot 2 of Deep House)");
        CHECK (e.uiSlot.load() == 1, "UI slot = 2");
        ev = run (e, s, { { 0, juce::MidiMessage::noteOn (1, 61, (juce::uint8) 100) } }, 256);
        CHECK (ons (ev).empty(), "black key silent in Keys mode");
    }

    // --- Step mode cycles ---
    {
        ChordEngine e; e.prepare (48000);
        s.mode = ChordEngine::StepMode; s.preset = 0; s.key = 9;
        std::vector<int> roots;
        for (int i = 0; i < 5; ++i)
        {
            run (e, s, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, 128);
            roots.push_back (e.uiChordRoot.load());
            run (e, s, { { 0, juce::MidiMessage::noteOff (1, 60) } }, 128);
        }
        CHECK ((roots == std::vector<int> { 9, 2, 5, 4, 9 }), "Step: Am9 Dm9 Fmaj7 Em7 Am9");
    }

    // --- Strum timing + note released before strum finished ---
    {
        ChordEngine e; e.prepare (48000);
        s.mode = ChordEngine::ChordMode; s.chordType = Maj; s.strumMs = 10.0f; s.voicing = {};
        auto ev = run (e, s, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, 600);
        CHECK (ev.size() == 2 && ev[0].pos == 0 && ev[1].pos == 480, "strum: 2 notes in first 600 samples, 10ms apart");
        ev = run (e, s, { { 10, juce::MidiMessage::noteOff (1, 60) } }, 2000);
        CHECK (ev.size() == 2 && ! ev[0].on && ! ev[1].on, "early release cancels 3rd note, offs for 2 started");
        CHECK (e.uiNotesLo.load() == 0 && e.uiNotesHi.load() == 0, "nothing left hanging");
    }

    // --- Custom progression ---
    {
        ChordEngine e; e.prepare (48000);
        ChordEngine::Settings cs;
        cs.mode = ChordEngine::KeysMode; cs.key = 0; cs.preset = ChordEngine::customPresetIndex();
        cs.custom[0] = { 0, Maj7 }; cs.custom[1] = { 5, Sus2 }; cs.customCount = 2;
        auto ev = run (e, cs, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, 128);
        CHECK ((ons (ev) == std::vector<int> { 53, 55, 60 }), "Custom: key D -> Fsus2 (slot 2)");
        CHECK (ChordEngine::slotName (cs, 0) == "Cmaj7", "Custom slot 1 name");
        run (e, cs, { { 0, juce::MidiMessage::noteOff (1, 62) } }, 128);
        cs.customCount = 0;
        ev = run (e, cs, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, 128);
        CHECK (ons (ev).empty(), "Empty custom progression plays nothing (Keys)");
        cs.mode = ChordEngine::StepMode;
        ev = run (e, cs, { { 0, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, 128);
        CHECK (ons (ev).empty(), "Empty custom progression plays nothing (Step)");
    }

    // --- Chord preview (Chord Lab / pads) ---
    {
        ChordEngine e; e.prepare (48000);
        ChordEngine::Settings ps; ps.key = 9; ps.voicing = {};
        juce::MidiBuffer ib, ob;
        e.process (ib, ob, 128, ps, ChordEngine::encodePreview (-4, Min7, -1), false); // F relative to A = -4
        std::vector<int> n; for (const auto m : ob) if (m.getMessage().isNoteOn()) n.push_back (m.getMessage().getNoteNumber());
        CHECK ((n == std::vector<int> { 65, 68, 72, 75 }), "Preview Fm7 from Chord Lab");
        juce::MidiBuffer ob2;
        e.process (ib, ob2, 128, ps, -1, true);
        CHECK (ob2.getNumEvents() == 4, "Preview released");
    }

    // --- Fuzz: random overlapping input never leaves stuck notes ---
    {
        juce::Random rnd (42);
        for (int round = 0; round < 200; ++round)
        {
            ChordEngine e; e.prepare (44100);
            ChordEngine::Settings fs;
            fs.mode = rnd.nextInt (3); fs.chordType = rnd.nextInt ((int) chordTypes().size());
            fs.preset = rnd.nextInt ((int) progressions().size()); fs.key = rnd.nextInt (12);
            fs.octave = rnd.nextInt (5) - 2; fs.strumMs = rnd.nextBool() ? 0.0f : (float) rnd.nextInt (150);
            fs.humanize = rnd.nextFloat();
            fs.voicing.inversion = rnd.nextInt (4); fs.voicing.spread = rnd.nextInt (3); fs.voicing.bass = rnd.nextBool();

            std::map<int, int> sounding; // note -> count of on minus off
            std::set<int> held;
            for (int block = 0; block < 60; ++block)
            {
                juce::MidiBuffer ib, ob;
                int evPos = 0;
                for (int k = 0; block < 50 && k < rnd.nextInt (4); ++k)
                {
                    evPos = juce::jmin (254, evPos + 1 + rnd.nextInt (60));
                    const int note = 48 + rnd.nextInt (30);
                    if (held.count (note)) { ib.addEvent (juce::MidiMessage::noteOff (1, note), evPos); held.erase (note); }
                    else                   { ib.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 90), evPos); held.insert (note); }
                }
                if (block == 50) for (int n : held) ib.addEvent (juce::MidiMessage::noteOff (1, n), 255);
                if (block == 50) held.clear();
                const int padOn = (block < 50 && block % 17 == 3)
                                    ? ChordEngine::encodePreview (rnd.nextInt (12), rnd.nextInt ((int) chordTypes().size()), rnd.nextInt (9) - 1)
                                    : -1;
                if (rnd.nextInt (3) == 0) // sometimes play the custom progression, with a random length (0..8)
                {
                    fs.preset = ChordEngine::customPresetIndex();
                    fs.customCount = rnd.nextInt (9);
                    for (auto& st : fs.custom) st = { rnd.nextInt (12), rnd.nextInt ((int) chordTypes().size()) };
                }
                fs.preset = (block == 25) ? (fs.preset + 1) % (int) progressions().size() : fs.preset; // change mid-play
                e.process (ib, ob, 256, fs, padOn, block % 17 == 9 || block == 50);
                for (const auto meta : ob)
                {
                    auto m = meta.getMessage();
                    if (m.isNoteOn()) sounding[m.getNoteNumber()] = 1;
                    else if (m.isNoteOff()) sounding[m.getNoteNumber()] = 0;
                }
            }
            if (! e.activeSources().empty() || e.numPending() > 0) { CHECK (false, "engine not idle after release, round " + std::to_string (round)); return 1; }
            for (auto& [n, c] : sounding)
                if (c != 0) { CHECK (false, "stuck note " + std::to_string (n) + " in fuzz round " + std::to_string (round) + " mode " + std::to_string (fs.mode) + " strum " + std::to_string (fs.strumMs) + " lo " + std::to_string (e.uiNotesLo.load()) + " hi " + std::to_string (e.uiNotesHi.load())); return 1; }
        }
        CHECK (true, "fuzz: 200 random sessions, no stuck notes");
    }

    std::cout << (failures == 0 ? "\nALL TESTS PASSED\n" : "\nSOME TESTS FAILED\n");
    return failures == 0 ? 0 : 1;
}

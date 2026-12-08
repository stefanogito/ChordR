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
    s.smooth = false;   // spelling tests use root position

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

    // --- Smooth voice leading ---
    {
        auto moveBetween = [] (const std::vector<int>& a, const std::vector<int>& b) { return voiceDistance (a, b); };
        Voicing rootPos;
        // Deep House in A: Am9 -> Dm9 -> Fmaj7 -> Em7
        const int roots[] = { 57, 62, 65, 64 }; const int types[] = { Min9, Min9, Maj7, Min7 };
        int smoothTotal = 0, rootTotal = 0;
        std::vector<int> prevS, prevR;
        for (int i = 0; i < 4; ++i)
        {
            auto sm = buildSmoothChord (roots[i], types[i], Close, false, prevS);
            auto rp = buildChord (roots[i], types[i], rootPos);
            // same pitch classes, just re-voiced
            std::set<int> a, b; for (int n : sm) a.insert (n % 12); for (int n : rp) b.insert (n % 12);
            if (a != b) { CHECK (false, "smooth voicing changed the chord"); return 1; }
            if (i > 0) { smoothTotal += moveBetween (sm, prevS); rootTotal += moveBetween (rp, prevR); }
            prevS = sm; prevR = rp;
        }
        CHECK (smoothTotal < rootTotal, "smooth voicing moves less (" + std::to_string (smoothTotal) + " vs " + std::to_string (rootTotal) + ")");
        auto withBass = buildSmoothChord (57, Min9, Close, true, {});
        CHECK (withBass.front() % 12 == 9 && withBass.front() < withBass[1], "bass note is the root, below the chord");
    }

    // --- Groove: tempo-synced stabs ---
    {
        ChordEngine e; e.prepare (48000);
        ChordEngine::Settings gs; gs.mode = ChordEngine::ChordMode; gs.chordType = Min; gs.smooth = false;
        gs.voicing = {}; gs.groove = 1; /* Offbeat */ gs.bpm = 120; gs.hostPlaying = true; gs.ppq = 0.0;
        // 120 bpm: a 16th = 6000 samples, one bar = 96000 samples
        juce::MidiBuffer ib, ob;
        ib.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 100), 0);
        std::vector<Ev> evs;
        for (int b = 0; b < 96000 / 1000; ++b)
        {
            gs.ppq = (double) (b * 1000) / 24000.0;
            juce::MidiBuffer o; e.process (b == 0 ? ib : juce::MidiBuffer(), o, 1000, gs, -1, false);
            for (const auto m : o)
                if (m.getMessage().isNoteOnOrOff())
                    evs.push_back ({ b * 1000 + m.samplePosition, m.getMessage().isNoteOn(), m.getMessage().getNoteNumber() });
        }
        int hits = 0; std::vector<int> hitTimes;
        for (auto& ev : evs) if (ev.on && ev.note == 57) { ++hits; hitTimes.push_back (ev.pos); }
        CHECK (hits == 4, "Offbeat groove: 4 stabs per bar (got " + std::to_string (hits) + ")");
        CHECK (hitTimes.size() == 4 && hitTimes[0] == 12000 && hitTimes[1] == 36000, "stabs land on the off-beats");
        int ons = 0, offs = 0; for (auto& ev : evs) (ev.on ? ons : offs)++;
        CHECK (ons == offs, "every stab is closed again");
    }

    // --- Generator ---
    {
        std::mt19937 rng (7);
        bool allOk = true; int minorCount = 0, startsOk = 0; const int N = 2000;
        for (int i = 0; i < N; ++i)
        {
            const int mood = i % 4, spice = (i / 4) % 3;
            auto g = generateProgression (mood, spice, rng);
            if (g.steps.empty() || (int) g.steps.size() > maxSteps) allOk = false;
            for (auto& st : g.steps)
                if (! chordFits (g.minor, st.offset, st.type)) allOk = false;     // every chord stays in key
            if (mood == Moody || mood == Deep) { if (! g.minor) allOk = false; else ++minorCount; }
            if (mood == Uplifting && g.minor) allOk = false;
            const int first = g.steps.front().offset;
            if (first == 0 || first == (g.minor ? 8 : 9)) ++startsOk;              // tonic or sixth
            const auto& keys = recommendedKeys (g.minor);
            if (std::find (keys.begin(), keys.end(), g.suggestedKey) == keys.end()) allOk = false;
            for (size_t k = 1; k < g.steps.size() && g.steps.size() == 8; ++k)
                if (k == 7 && g.steps[k].offset == g.steps[k - 1].offset) allOk = false;   // turnaround must move
            if (spice == Plain)
                for (auto& st : g.steps) if (st.type == Min9 || st.type == Maj9 || st.type == Min11) allOk = false;
        }
        CHECK (allOk, "generator: diatonic chords, right mood/key/spice, <= 8 steps (2000 rolls)");
        CHECK (startsOk == N, "generator: every progression starts on the tonic or the sixth");
        auto g = generateProgression (Moody, Lush, rng);
        std::cout << "      example roll: " << g.recipe << " in " << noteName (g.suggestedKey) << "\n";
        CHECK (romanNumeral (8, Maj7, true) == "VI" && romanNumeral (0, Min9, true) == "i" && romanNumeral (7, Dom7, false) == "V"
               && romanNumeral (0, Sus2, true) == "isus" && romanNumeral (10, Sus4, true) == "VIIsus",
               "roman numerals");
    }

    // --- Custom progression ---
    {
        ChordEngine e; e.prepare (48000);
        ChordEngine::Settings cs;
        cs.mode = ChordEngine::KeysMode; cs.key = 0; cs.smooth = false; cs.preset = ChordEngine::customPresetIndex();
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
        ChordEngine::Settings ps; ps.key = 9; ps.voicing = {}; ps.smooth = false;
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
            fs.smooth = rnd.nextBool(); fs.groove = rnd.nextInt ((int) ChordEngine::grooves().size());
            fs.bpm = 80 + rnd.nextInt (100); fs.hostPlaying = rnd.nextBool(); fs.ppq = rnd.nextFloat() * 8.0;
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

#pragma once
//==============================================================================
//  ChordPop – chord & progression definitions
//  Everything here is plain data + pure functions so it can be unit tested
//  without a host.
//==============================================================================
#include <array>
#include <string>
#include <vector>
#include <algorithm>

namespace chords
{
    constexpr int maxChordNotes = 10;
    constexpr int maxSteps = 8;      // slots per progression // 6 chord tones + bass + headroom for voicing tricks

    struct ChordType
    {
        const char* name;    // shown on the chord-type buttons
        const char* suffix;  // appended to the root note name ("m9", "sus2", ...)
        std::vector<int> intervals;
    };

    // Index order matters: it is the order of the "Chord Type" parameter.
    inline const std::vector<ChordType>& chordTypes()
    {
        static const std::vector<ChordType> types = {
            { "Major",  "",       { 0, 4, 7 } },
            { "Minor",  "m",      { 0, 3, 7 } },
            { "Sus2",   "sus2",   { 0, 2, 7 } },
            { "Sus4",   "sus4",   { 0, 5, 7 } },
            { "Power",  "5",      { 0, 7, 12 } },
            { "6",      "6",      { 0, 4, 7, 9 } },
            { "Maj7",   "maj7",   { 0, 4, 7, 11 } },
            { "Min7",   "m7",     { 0, 3, 7, 10 } },
            { "Dom7",   "7",      { 0, 4, 7, 10 } },
            { "7sus4",  "7sus4",  { 0, 5, 7, 10 } },
            { "Add9",   "add9",   { 0, 4, 7, 14 } },
            { "mAdd9",  "m(add9)",{ 0, 3, 7, 14 } },
            { "Maj9",   "maj9",   { 0, 4, 7, 11, 14 } },
            { "Min9",   "m9",     { 0, 3, 7, 10, 14 } },
            { "Dom9",   "9",      { 0, 4, 7, 10, 14 } },
            { "9sus4",  "9sus4",  { 0, 5, 7, 10, 14 } },
            { "Min11",  "m11",    { 0, 3, 7, 10, 14, 17 } },
            { "13",     "13",     { 0, 4, 7, 10, 14, 21 } },
        };
        return types;
    }

    // Named indices for readable progression tables
    enum T { Maj, Min, Sus2, Sus4, Pow, Six, Maj7, Min7, Dom7, Sev4, Add9, MAdd9,
             Maj9, Min9, Dom9, Nin4, Min11, Thir };

    struct Step { int offset; int type; };   // semitones above the key + chord type

    struct Progression
    {
        const char* name;
        const char* vibe;      // one-liner shown in the UI
        std::vector<Step> steps;
    };

    // All progressions are written relative to the tonic chosen with the "Key"
    // parameter (default A), so "Deep House" in A gives Am9 – Dm9 – Fmaj7 – Em7.
    inline const std::vector<Progression>& progressions()
    {
        static const std::vector<Progression> p = {
            { "Deep House",        "late-night minor 9ths",
              { { 0, Min9 }, { 5, Min9 }, { 8, Maj7 }, { 7, Min7 } } },
            { "Classic Piano House", "90s hands-in-the-air",
              { { 0, Maj7 }, { 9, Min9 }, { 2, Min9 }, { 7, Sev4 } } },
            { "Sus Stabs",         "garage-style suspended hits",
              { { 0, Sev4 }, { 10, Sus2 }, { 8, Sus2 }, { 5, Nin4 } } },
            { "Melodic House",     "open, dreamy, add9s",
              { { 0, MAdd9 }, { 8, Maj9 }, { 3, Add9 }, { 10, Sus2 } } },
            { "Afro House",        "warm loop, 6ths & 9ths",
              { { 0, Min9 }, { 10, Six }, { 8, Maj9 }, { 10, Sus4 } } },
            { "French Disco",      "filtered funk vibes",
              { { 0, Maj7 }, { 4, Min7 }, { 9, Min7 }, { 2, Dom9 } } },
            { "Neo Soul",          "lush ii-V-I flavours",
              { { 2, Min9 }, { 7, Thir }, { 0, Maj9 }, { 9, Min9 } } },
            { "Euphoric Trance",   "big festival anthem",
              { { 0, Min }, { 8, Add9 }, { 3, Maj }, { 10, Sus4 } } },
            { "Jackin' 8",         "8-chord journey with 5ths",
              { { 0, Min7 }, { 5, Min9 }, { 10, Dom9 }, { 3, Maj9 },
                { 8, Maj7 }, { 5, Min11 }, { 7, Sev4 }, { 7, Pow } } },
        };
        return p;
    }

    inline const char* noteName (int pitchClass)
    {
        static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        return names[((pitchClass % 12) + 12) % 12];
    }

    inline std::string chordName (int rootPitchClass, int typeIndex)
    {
        const auto& t = chordTypes();
        typeIndex = std::clamp (typeIndex, 0, (int) t.size() - 1);
        return std::string (noteName (rootPitchClass)) + t[(size_t) typeIndex].suffix;
    }

    enum Spread { Close = 0, Open = 1, Wide = 2 };

    struct Voicing
    {
        int inversion = 0;   // 0..3
        int spread    = Close;
        bool bass     = false;
    };

    // Build the actual MIDI notes for a chord. Result is sorted, unique and
    // clamped to 0..127.
    inline std::vector<int> buildChord (int rootNote, int typeIndex, const Voicing& v)
    {
        const auto& t = chordTypes();
        typeIndex = std::clamp (typeIndex, 0, (int) t.size() - 1);

        std::vector<int> notes;
        for (int iv : t[(size_t) typeIndex].intervals)
            notes.push_back (rootNote + iv);

        std::sort (notes.begin(), notes.end());

        // Inversions: lift the lowest note an octave, N times
        for (int i = 0; i < v.inversion && notes.size() > 1; ++i)
        {
            notes.front() += 12;
            std::sort (notes.begin(), notes.end());
        }

        if (v.spread == Open && notes.size() >= 3)
        {
            // drop-2: second-highest voice down an octave
            notes[notes.size() - 2] -= 12;
            std::sort (notes.begin(), notes.end());
        }
        else if (v.spread == Wide && notes.size() >= 3)
        {
            // every other voice up an octave -> big airy pads
            for (size_t i = 1; i < notes.size(); i += 2)
                notes[i] += 12;
            std::sort (notes.begin(), notes.end());
        }

        if (v.bass)
            notes.push_back (rootNote - 12);

        for (auto& n : notes)
        {
            while (n > 127) n -= 12;
            while (n < 0)   n += 12;
        }

        std::sort (notes.begin(), notes.end());
        notes.erase (std::unique (notes.begin(), notes.end()), notes.end());
        if ((int) notes.size() > maxChordNotes)
            notes.resize (maxChordNotes);
        return notes;
    }

    inline int floorDiv (int a, int b) { return (a >= 0) ? a / b : -((-a + b - 1) / b); }
    inline int floorMod (int a, int b) { return a - floorDiv (a, b) * b; }

    // "Keys" mode: white keys play the progression slots. Middle C = slot 1,
    // D = slot 2 ... and after the last slot it repeats an octave higher.
    // Returns false for black keys.
    inline bool whiteKeyToSlot (int midiNote, int numSlots, int& slot, int& octaveShift)
    {
        static const int whiteIndex[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };
        const int pc = midiNote % 12;
        if (whiteIndex[pc] < 0 || numSlots <= 0)
            return false;

        const int globalWhite = (midiNote / 12) * 7 + whiteIndex[pc];
        const int rel = globalWhite - 35;      // 35 = white-key index of middle C (60)
        slot        = floorMod (rel, numSlots);
        octaveShift = floorDiv (rel, numSlots);
        return true;
    }
}

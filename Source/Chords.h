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
#include <random>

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
    //==========================================================================
    //  Music theory helpers
    //==========================================================================
    inline const int* scaleOf (bool minor)
    {
        static const int majorScale[7] = { 0, 2, 4, 5, 7, 9, 11 };
        static const int minorScale[7] = { 0, 2, 3, 5, 7, 8, 10 };   // natural minor
        return minor ? minorScale : majorScale;
    }

    inline bool isMinorQuality (int type)
    {
        return type == Min || type == Min7 || type == MAdd9 || type == Min9 || type == Min11;
    }

    // True if every note of the chord belongs to the key (diatonic)
    inline bool chordFits (bool minor, int rootOffset, int type)
    {
        const int* sc = scaleOf (minor);
        for (int iv : chordTypes()[(size_t) type].intervals)
        {
            const int pc = ((rootOffset + iv) % 12 + 12) % 12;
            if (std::find (sc, sc + 7, pc) == sc + 7)
                return false;
        }
        return true;
    }

    // Guess whether a progression reads best in minor (i - VI - III - VII) or major
    inline bool readsAsMinor (const Step* steps, int count)
    {
        int score = 0;
        for (int i = 0; i < count; ++i)
        {
            const int o = ((steps[i].offset % 12) + 12) % 12;
            if (o == 3 || o == 8 || o == 10) ++score;
            if (o == 4 || o == 9 || o == 11) --score;
            if (o == 0) score += isMinorQuality (steps[i].type) ? 2 : -2;
        }
        return score > 0;
    }

    // Roman numeral of a chord relative to the key, e.g. "i", "VI", "bII"
    inline std::string romanNumeral (int offset, int type, bool minorReading)
    {
        static const char* up[7]  = { "I", "II", "III", "IV", "V", "VI", "VII" };
        static const char* low[7] = { "i", "ii", "iii", "iv", "v", "vi", "vii" };
        const int* sc = scaleOf (minorReading);
        const int o = ((offset % 12) + 12) % 12;
        const bool suspended = (type == Sus2 || type == Sus4 || type == Sev4 || type == Nin4 || type == Pow);
        // sus / power chords have no 3rd: use the key's own chord quality for the case
        const bool lower = suspended ? (chordFits (minorReading, o, Min) && ! chordFits (minorReading, o, Maj))
                                     : isMinorQuality (type);
        const std::string tag = suspended ? (type == Pow ? "5" : "sus") : "";

        for (int d = 0; d < 7; ++d)
            if (sc[d] == o) return std::string (lower ? low[d] : up[d]) + tag;
        for (int d = 0; d < 7; ++d)
            if (sc[d] == (o + 1) % 12) return std::string ("b") + (lower ? low[d] : up[d]) + tag;
        for (int d = 0; d < 7; ++d)
            if (sc[d] == (o + 11) % 12) return std::string ("#") + (lower ? low[d] : up[d]) + tag;
        return "?";
    }

    //==========================================================================
    //  Progression generator ("Roll")
    //  1. Key & mood: minor keys for moody/deep, major keys for uplifting,
    //     start on the tonic or the sixth chord.
    //  2. Proven electronic progressions, or a bass-first root walk that
    //     follows common chord-to-chord movements.
    //  3. Extensions (7ths, 9ths, add9, sus) that stay inside the key.
    //==========================================================================
    enum Mood  { Moody = 0, Uplifting = 1, Deep = 2, Surprise = 3 };
    enum Spice { Plain = 0, Warm = 1, Lush = 2 };

    inline const std::vector<int>& recommendedKeys (bool minor)
    {
        static const std::vector<int> minorKeys = { 9, 2, 4, 7 };   // A, D, E, G minor
        static const std::vector<int> majorKeys = { 0, 7, 5, 9 };   // C, G, F, A major
        return minor ? minorKeys : majorKeys;
    }

    struct Generated
    {
        std::vector<Step> steps;
        bool minor = true;
        int suggestedKey = 9;
        std::string recipe;   // e.g. "Moody: i - VI - III - VII"
    };

    using Weighted = std::vector<std::pair<int, int>>;   // value, weight

    inline int pickWeighted (const Weighted& items, std::mt19937& rng)
    {
        int total = 0;
        for (auto& [v, w] : items) total += w;
        if (total <= 0) return items.empty() ? 0 : items.front().first;
        int r = std::uniform_int_distribution<int> (0, total - 1) (rng);
        for (auto& [v, w] : items)
        {
            if (r < w) return v;
            r -= w;
        }
        return items.back().first;
    }

    // Choose a chord type for a scale degree that stays diatonic
    inline int pickChordType (bool minor, int rootOffset, int spice, int mood, std::mt19937& rng)
    {
        Weighted pool;
        auto add = [&] (int t, int w) { if (chordFits (minor, rootOffset, t)) pool.push_back ({ t, w }); };
        const bool minorTriad = chordFits (minor, rootOffset, Min);
        const bool majorTriad = chordFits (minor, rootOffset, Maj);

        if (minorTriad)
        {
            if (spice == Plain)      { add (Min, 8); add (Sus2, 1); add (Sus4, 1); }
            else if (spice == Warm)  { add (Min7, 6); add (MAdd9, 3); add (Min, 1); add (Sev4, 1); }
            else                     { add (Min9, 6); add (Min11, 2); add (Min7, 2); add (Nin4, 1); }
        }
        else if (majorTriad)
        {
            if (spice == Plain)      { add (Maj, 8); add (Sus2, 1); add (Sus4, 1); }
            else if (spice == Warm)  { add (Maj7, 5); add (Dom7, 5); add (Add9, 3); add (Six, 2); add (Sev4, 1); }
            else                     { add (Maj9, 5); add (Dom9, 5); add (Add9, 2); add (Nin4, 2); add (Thir, 1); }
        }

        if (mood == Deep && spice != Plain) { add (Nin4, 2); add (Sev4, 1); }   // suspended house stabs
        if (mood == Uplifting)              { add (Add9, 2); add (Sus2, 1); }   // open, bright colours

        if (pool.empty())
            return minorTriad ? Min : (majorTriad ? Maj : Sus4);
        return pickWeighted (pool, rng);
    }

    // Common chord-to-chord movements (scale degree -> next degree, weight).
    // Diminished chords (ii in minor, vii in major) are avoided.
    inline const Weighted& movesFrom (bool minor, int degree)
    {
        static const std::vector<Weighted> majorMoves = {
            { { 3, 4 }, { 4, 4 }, { 5, 4 }, { 1, 2 } },   // I
            { { 4, 5 }, { 3, 2 } },                       // ii
            { { 5, 4 }, { 3, 3 } },                       // iii
            { { 4, 4 }, { 0, 3 }, { 1, 2 }, { 5, 2 } },   // IV
            { { 0, 5 }, { 5, 3 }, { 3, 1 } },             // V
            { { 3, 4 }, { 1, 3 }, { 4, 3 }, { 2, 1 } },   // vi
            { { 0, 1 } } };                               // vii (unused)
        static const std::vector<Weighted> minorMoves = {
            { { 3, 4 }, { 5, 4 }, { 6, 4 }, { 2, 2 }, { 4, 2 } },   // i
            { { 4, 1 } },                                           // ii (unused)
            { { 5, 4 }, { 3, 3 }, { 6, 3 } },                       // III
            { { 6, 4 }, { 0, 3 }, { 4, 2 }, { 5, 2 } },             // iv
            { { 0, 4 }, { 5, 3 } },                                 // v
            { { 6, 5 }, { 3, 3 }, { 2, 3 }, { 0, 2 } },             // VI
            { { 0, 5 }, { 2, 4 }, { 5, 2 } } };                     // VII
        return (minor ? minorMoves : majorMoves)[(size_t) degree];
    }

    inline int moveWeight (bool minor, int from, int to)
    {
        for (auto& [d, w] : movesFrom (minor, from)) if (d == to) return w;
        return 0;
    }

    // "Write the bassline first": walk the roots, then build chords on them
    inline std::vector<int> bassWalk (bool minor, int length, std::mt19937& rng)
    {
        std::vector<int> degrees { std::uniform_int_distribution<int> (0, 9) (rng) < 7 ? 0 : 5 };
        for (int i = 1; i < length; ++i)
        {
            Weighted options;
            for (auto& [d, w] : movesFrom (minor, degrees.back()))
            {
                if (d == degrees.back()) continue;
                // last chord should lead back to the first one so the loop flows
                if (i == length - 1 && moveWeight (minor, d, degrees.front()) == 0) continue;
                options.push_back ({ d, w });
            }
            if (options.empty()) options = movesFrom (minor, degrees.back());
            degrees.push_back (pickWeighted (options, rng));
        }
        return degrees;
    }

    inline Generated generateProgression (int mood, int spice, std::mt19937& rng)
    {
        auto chance = [&] (int percent) { return std::uniform_int_distribution<int> (0, 99) (rng) < percent; };

        Generated g;
        bool walk = false;
        if (mood == Surprise) { g.minor = chance (55); walk = true; }
        else                  { g.minor = (mood != Uplifting); walk = chance (25); }

        static const std::vector<std::vector<int>> moodyT  = { { 0, 5, 2, 6 }, { 0, 6, 5, 6 }, { 0, 5, 3, 3 },
                                                               { 5, 6, 0, 0 }, { 0, 3, 6, 2 } };
        static const std::vector<std::vector<int>> upliftT = { { 0, 4, 5, 3 }, { 5, 3, 0, 4 }, { 0, 5, 3, 4 },
                                                               { 0, 3, 5, 4 } };
        static const std::vector<std::vector<int>> deepT   = { { 0, 3 }, { 0, 3, 6, 5 }, { 0, 6, 5, 4 },
                                                               { 0, 4, 5, 3 }, { 0, 5, 3, 3 } };

        std::vector<int> degrees;
        if (walk)
            degrees = bassWalk (g.minor, 4, rng);
        else
        {
            const auto& t = mood == Uplifting ? upliftT : (mood == Deep ? deepT : moodyT);
            degrees = t[(size_t) std::uniform_int_distribution<int> (0, (int) t.size() - 1) (rng)];

            // Variation: swap one chord for its third-related neighbour (shares two notes)
            if (degrees.size() == 4 && chance (30))
            {
                const int idx = std::uniform_int_distribution<int> (1, 3) (rng);
                int alt = (degrees[(size_t) idx] + (chance (50) ? 2 : 5)) % 7;
                const int dim = g.minor ? 1 : 6;
                if (alt != dim && alt != degrees[(size_t) idx - 1])
                    degrees[(size_t) idx] = alt;
            }
        }

        // Sometimes make it an 8-chord phrase with a turnaround at the end
        if (degrees.size() == 4 && chance (25))
        {
            auto second = degrees;
            // turnaround chords that lead back to the start: VII / v in minor, V / IV in major
            std::vector<int> turns = g.minor ? (chance (50) ? std::vector<int> { 6, 4, 5 } : std::vector<int> { 4, 6, 5 })
                                             : std::vector<int> { 4, 3, 1 };
            for (int t : turns)
                if (t != second[2] && t != second[3]) { second[3] = t; break; }
            degrees.insert (degrees.end(), second.begin(), second.end());
        }

        const int* sc = scaleOf (g.minor);
        std::string numerals;
        for (size_t i = 0; i < degrees.size(); ++i)
        {
            const int offset = sc[degrees[i]];
            const int type = pickChordType (g.minor, offset, spice, mood, rng);
            g.steps.push_back ({ offset, type });
            numerals += (i ? " - " : "") + romanNumeral (offset, type, g.minor);
        }

        const auto& keys = recommendedKeys (g.minor);
        g.suggestedKey = keys[(size_t) std::uniform_int_distribution<int> (0, (int) keys.size() - 1) (rng)];

        static const char* moodNames[] = { "Moody", "Uplifting", "Deep", "Surprise" };
        g.recipe = std::string (moodNames[std::clamp (mood, 0, 3)]) + (walk ? " (bass walk): " : ": ") + numerals;
        return g;
    }

    //==========================================================================
    //  Smooth voice leading: pick the inversion / octave closest to the
    //  previous chord so neighbouring chords share nearby notes.
    //==========================================================================
    inline int voiceDistance (const std::vector<int>& a, const std::vector<int>& b)
    {
        if (a.empty() || b.empty()) return 0;
        int d = 0;
        for (int x : a) { int m = 999; for (int y : b) m = std::min (m, std::abs (x - y)); d += m; }
        for (int y : b) { int m = 999; for (int x : a) m = std::min (m, std::abs (x - y)); d += m; }
        return d;
    }

    inline std::vector<int> buildSmoothChord (int rootNote, int typeIndex, int spread, bool bass,
                                              const std::vector<int>& previous)
    {
        const int n = (int) chordTypes()[(size_t) std::clamp (typeIndex, 0, (int) chordTypes().size() - 1)].intervals.size();
        std::vector<int> best;
        int bestCost = 1 << 30;

        for (int shift = -12; shift <= 12; shift += 12)
            for (int inv = 0; inv < n; ++inv)
            {
                Voicing v; v.inversion = inv; v.spread = spread; v.bass = false;
                auto cand = buildChord (rootNote + shift, typeIndex, v);
                if (cand.empty()) continue;
                double mean = 0; for (int x : cand) mean += x; mean /= (double) cand.size();
                const double drift = std::abs (mean - (rootNote + 6));   // stay near the chord's home register
                if (drift > 9.0) continue;
                const int cost = (previous.empty() ? 0 : voiceDistance (cand, previous) * 4) + (int) (drift * 3.0);
                if (cost < bestCost) { bestCost = cost; best = cand; }
            }

        if (best.empty())
        {
            Voicing v; v.spread = spread;
            best = buildChord (rootNote, typeIndex, v);
        }

        if (bass && ! best.empty())
        {
            int b = rootNote - 12;
            while (b >= best.front()) b -= 12;
            while (b < 0) b += 12;
            best.insert (best.begin(), b);
        }
        return best;
    }
}

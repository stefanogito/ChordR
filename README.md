# ChordPop – one finger, big chords

ChordPop is a MIDI plugin (VST3, plus AU on Mac). It turns single notes into full chords and sends them on to any instrument you like, such as a piano, a pad or a Serum patch. It makes no sound by itself.

![ChordPop UI](docs/screenshot.png)

## Modes

| Mode | What happens |
|------|-------------|
| **Chord** | Every key you press becomes the chord type you picked from the 18 types: Major, Minor, Sus2, Sus4, Power, 6, Maj7, Min7, Dom7, 7sus4, Add9, m(add9), Maj9, Min9, Dom9, 9sus4, Min11 and 13. |
| **Keys** | The white keys play the chords of the progression: middle C = chord 1, D = chord 2 and so on. After the last chord the pattern repeats an octave higher. Black keys are silent. |
| **Step** | Any key plays the *next* chord of the progression. You can tap a rhythm on one key and ChordPop walks through the progression. A higher or lower key transposes it. |

You can also **click the pads** with the mouse to audition the chords.

## Roll: generate a progression

The **ROLL** button writes a fresh progression into the Custom slot. It follows common practice for electronic music:

1. **Key and mood.** *Moody* and *Deep* use minor keys (A, D, E or G minor). *Uplifting* uses major keys (C, G, F or A major). *Surprise* picks either. Every roll starts on the tonic (i / I) or the sixth chord (VI / vi). With **Key: lock** the roll keeps your current key; with **Key: free** it picks one that suits the mood.
2. **Proven progressions.** Moody: i–VI–III–VII, i–VII–VI–VII, i–VI–iv. Uplifting: I–V–vi–IV, vi–IV–I–V. Deep: two-chord i–iv vamps and similar. Some rolls instead use a **bass walk**: the roots are written first, following common chord-to-chord moves, and the chords are built on top. Some rolls swap in a related chord or extend to 8 chords with a turnaround.
3. **Extensions.** *Plain* gives triads (and the odd sus chord). *Warm* gives 7ths and add9. *Lush* gives 9ths and 11ths. Extensions are always chosen to stay inside the key, so you get i → m9 and VII → 9 or 9sus4, never a clashing maj7.

For the voicing and rhythm side, leave **Voicing** on *Smooth* and pick a **Groove**. Each pad shows its Roman numeral (e.g. `VI`) so you can see the theory. The line in the Chord Lab shows the last roll, e.g. `Moody: i - VI - III - VII in A minor`.

## Build your own progression (drag & drop)

Choose the **Custom** preset with the `<` `>` arrows. It holds up to 8 chords and is saved with your project.

* **Chord Lab** (bottom panel): pick a root note and a chord type, then **drag** the big chord card, or any of the type chips, onto a slot. Click anything to hear it first.
* **Drop on the dashed `+` slot** to add a chord at the end. **Drop on an existing slot** to replace it.
* **Drag a slot onto another slot** to swap them, or onto `+` to move it to the end.
* **Drag a slot out** anywhere else to remove it. Right-clicking a slot also removes it.
* **Copy to Custom** (shown on any factory preset) copies that preset's chords into Custom, so you can start from "Deep House" and tweak it.
* **Clear** empties the Custom slot.

The chords are stored relative to the key, so the **Key** knob transposes your custom progression too.

## Progression presets (all transposable with the KEY knob, default A)

| Preset | Chords in A |
|---|---|
| Deep House | Am9 – Dm9 – Fmaj7 – Em7 |
| Classic Piano House | Amaj7 – F#m9 – Bm9 – E7sus4 |
| Sus Stabs | A7sus4 – Gsus2 – Fsus2 – D9sus4 |
| Melodic House | Am(add9) – Fmaj9 – Cadd9 – Gsus2 |
| Afro House | Am9 – G6 – Fmaj9 – Gsus4 |
| French Disco | Amaj7 – C#m7 – F#m7 – B9 |
| Neo Soul | Bm9 – E13 – Amaj9 – F#m9 |
| Euphoric Trance | Am – Fadd9 – C – Gsus4 |
| Jackin' 8 | Am7 – Dm9 – G9 – Cmaj9 – Fmaj7 – Dm11 – E7sus4 – E5 |
| **Custom** | whatever you drag in (see below) |

The presets also show up as host "programs".

## Knobs

* **Key**: the key of the progression
* **Octave**: shifts everything from -2 to +2 octaves
* **Voicing**: *Root*, *1st / 2nd / 3rd* inversion, or **Smooth** (default). Smooth picks the inversion and octave of each chord so it moves as little as possible from the previous one, so neighbouring chords share nearby notes.
* **Spread**: *Close* keeps the notes together, *Open* is a drop-2 voicing, and *Wide* gives big airy pads.
* **Strum**: 0 to 150 ms between the chord notes, for guitar-style rolls
* **Humanize**: random velocity variation
* **Bass note**: adds the root one octave below
* **Groove**: tempo-synced rhythm instead of holding the chord. The options are *Hold*, *Offbeat* (classic house stabs), *3-3-2*, *Syncopated*, *Split Bar* and *2-Step*. Each pattern has its own velocity accents (with Humanize on top). It follows your DAW's tempo and bar position while playing, and runs on its own clock when the transport is stopped.

## Building

### Option A: let GitHub build it (easiest, no compiler needed)

1. Create a new GitHub repository and push this folder to it.
2. The workflow in `.github/workflows/build.yml` builds Windows and macOS versions automatically.
3. Open **Actions → latest run → Artifacts** and download `ChordPop-Windows` or `ChordPop-macOS`.

### Option B: build locally

You need CMake 3.22 or newer, Git, and a C++17 compiler: Visual Studio 2022 ("Desktop development with C++") on Windows, or Xcode on Mac.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release      # optional: chord engine tests
```

JUCE is downloaded automatically. To use your own copy of JUCE, pass `-DJUCE_DIR=/path/to/JUCE`.

The plugin ends up in `build/ChordPop_artefacts/Release/VST3/ChordPop.vst3`.

### Install

* **Windows:** copy `ChordPop.vst3` to `C:\Program Files\Common Files\VST3\`
* **macOS:** copy the `.vst3` to `~/Library/Audio/Plug-Ins/VST3/` and the `.component` files to `~/Library/Audio/Plug-Ins/Components/`

Then rescan plugins in your DAW.

## Using it in your DAW

ChordPop loads as an **instrument** with MIDI output and a silent audio output, which is the most compatible way to make a MIDI plugin.

* **Bitwig:** put ChordPop on an instrument track, then put your synth *after* it in the same chain. Bitwig passes MIDI through.
* **Reaper:** put ChordPop *before* the synth in the FX chain of the same track.
* **FL Studio:** load ChordPop in a channel and open its wrapper settings (gear icon) → *MIDI* → set an **output port**, for example 1. In your synth's wrapper settings, set the same number as its **input port**.
* **Cubase / Nuendo:** create an instrument track with ChordPop. Create a MIDI track for your synth and set its *input* to "ChordPop – MIDI Out". Arm/monitor that track.
* **Studio One:** put ChordPop on an instrument track. In the synth track's input selector, pick ChordPop as the source.
* **Logic Pro (Mac):** use **ChordPop MIDI FX** from the *MIDI FX* slot of any software instrument track.
* **Ableton Live:** put ChordPop on MIDI track 1 (*MIDI From*: your keyboard, *Monitor*: In). Put your synth on MIDI track 2 and set *MIDI From* to track 1. In the **lower dropdown choose "ChordPop"** instead of "Post FX", and set *Monitor* to In. In Live's browser ChordPop is under *Plug-Ins → VST3 → ChordPop*.

## Adding factory presets in code

To ship more built-in presets, edit `Source/Chords.h` and add a line to `progressions()`:

```cpp
{ "My Progression", "short vibe text",
  { { 0, Min9 }, { 3, Maj7 }, { 10, Sus2 }, { 5, Min7 } } },
```

Each step is `{ semitones above the key, chord type }`. A progression can have up to 8 steps.

## Project layout

```
Source/Chords.h           chord types, progressions, voicing logic (pure C++)
Source/ChordEngine.h      MIDI note -> chord engine (strum, note tracking)
Source/PluginProcessor.*  plugin parameters, host glue
Source/PluginEditor.*     the UI
Tests/EngineTests.cpp     offline engine tests, including a no-stuck-notes stress test
```

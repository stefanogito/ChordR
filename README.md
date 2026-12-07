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
* **Inversion**: 0 to 3. Each step moves the lowest note up an octave, which gives smoother voice leading.
* **Spread**: *Close* keeps the notes together, *Open* is a drop-2 voicing, and *Wide* gives big airy pads.
* **Strum**: 0 to 150 ms between the chord notes, for guitar-style rolls
* **Humanize**: random velocity variation
* **Bass note**: adds the root one octave below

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
* **Ableton Live:** Live doesn't pass MIDI output from VST/AU plugins on to other devices, so ChordPop can't drive a synth there. That's a limitation of Live, not of the plugin. Use Live's built-in *Chord* MIDI effect, or build a Max for Live version.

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

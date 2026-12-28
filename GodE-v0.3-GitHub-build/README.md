# God.E 0.3 — Generative Micro Sampler

God.E is a JUCE VST3/Standalone instrument prototype for Windows and Ableton Live. It is a generative microsampling instrument, not a conventional drum machine. Its eight source slots are deliberately unassigned: each can behave as a percussive, melodic, harmonic or textural voice.

## What is new in 0.3

### 1. Scale- and harmony-aware phrase generation
- Root-note selector (12 keys) and six scale choices: Dorian, natural minor, major, Mixolydian, Lydian and minor pentatonic.
- Each source generates a melodic contour in the selected scale, with constrained note movement to favour playable phrases.
- Downbeats and phrase endings favour tonic, third, fifth, seventh and ninth chord tones.
- Per-event pitch values are stored independently, so generated melodic material can be mutated while retaining part of its identity.
- The PITCH macro controls the amount of musical transposition plus a smaller random pitch component.

### 2. Microtiming, polyrhythm and grain playback
- Every event has an independent signed timing offset, allowing both early and late hits.
- Each source can run at a different rhythmic ratio, including half-time, triplet-like, dotted and faster cycles. This creates cross-rhythms without a visible step grid.
- Fragment controls the source slice length. GRAIN controls the length of each windowed playback grain.
- Multiple overlapping voices are available, with Hann-style amplitude windows to soften grain edges.
- Reverse playback and pitch variation remain part of the sound-generation process.

### 3. Autonomous evolution and HOLD
- EVOLVE introduces gradual mutations at musical boundaries while playback runs.
- Mutations preserve a proportion of the existing event map, note contour, microtiming and source ratios.
- MUTATE requests a related variation immediately; GENERATE creates a new starting point.
- HOLD EVOLUTION stops automatic changes so the current groove can be kept while other controls are explored.
- LOCK freezes an individual source during generation and mutation.

## Main controls

- **DENSITY** — event activity.
- **CHAOS** — variation and probability.
- **GROOVE** — timing displacement and offbeat feel.
- **FRAGMENT** — source slice size.
- **PITCH** — scale-aware transposition and pitch variation.
- **EVOLVE** — autonomous mutation amount.
- **GRAIN** — windowed grain duration.
- **KEY / SCALE** — harmonic centre and pitch collection.

## Build on Windows 10/11

Requirements: Visual Studio 2022 (Desktop development with C++), CMake 3.22+, Git and an internet connection for the first configure. CMake downloads JUCE 8.0.6 automatically.

1. Extract the project, for example to `C:\Audio\GodE`.
2. Open **Developer PowerShell for VS 2022**.
3. Run:

```powershell
cd C:\Audio\GodE
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target GodE_VST3
```

4. The VST3 bundle should be produced at `build\GodE_artefacts\Release\VST3\God.E.vst3`. If it is not copied automatically, copy the bundle to `C:\Program Files\Common Files\VST3`.
5. In Ableton Live, enable VST3 system folders in Preferences → Plug-Ins and rescan.

## First use

Insert God.E on an audio track in Ableton, load WAV or AIFF files into any source slots, choose a key and scale, press GENERATE and start the host transport. Adjust the seven macros. Use MUTATE for related alternatives, LOCK to protect a source and HOLD EVOLUTION to stop autonomous changes.

## Prototype status and limitations

This is source code for an evolving prototype, not a precompiled or Windows-validated VST3. It has not been built or tested in Ableton in this environment. The melodic engine currently controls the playback pitch of loaded samples; it does not emit MIDI notes or synthesize conventional polyphonic chord voicings. Harmony is expressed through scale-aware note selection and chord-tone weighting across the independent sample sources. Grain playback uses short windowed sample voices rather than a full continuous granular-cloud engine. Sample files are not embedded in the DAW project; keep the original files available. A production release still needs Windows compilation, host testing, CPU profiling, sample-rate handling, parameter automation validation and preset/sample relinking.

God.E's design goal is controlled unpredictability: load a few unrelated sounds, discover a groove, mutate it, lock the good parts and let the rest evolve.

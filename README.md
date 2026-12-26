# Note Practice

A prototype note-reading game for the OP-XY, implemented as an Open-XY
aux-track machine. It shows notes, scores keyboard input and can forward live
note presses and releases to an instrument track. See
[prototype status](PROTOTYPE.md) for SDK and hardware limitations.

The repository contains the machine's C++ game and display code, its tests,
and a separate [browser simulator](simulator/README.md). The simulator compiles
the same machine code to WebAssembly and uses the SDK's display renderer. It
supports browser MIDI, a computer keyboard, M1–M4 and simulated encoders.

In WAIT, practice advances as you play. At a nonzero tempo, play the first note
to start the moving score; returning to WAIT stops the motion. Press an encoder
to switch parameter pages. The
controls cover tempo, accidentals, note range, intended output track, difficulty
lengths and octave. Lengths OFF uses quarter notes; levels 1–3 add whole,
half and eighth notes, favoring shorter values as the level increases. In WAIT
the note value only changes its appearance; at a tempo it sets the time until
the next note. Octave shifts the displayed notes while keeping the same 24 input
keys. Negative octaves use bass clef.

## Hardware CPU measurement

On an OP-XY running OS 1.2.1, the SDK's synth control-sweep benchmark for
commit `0c69b4660114748e376f905b8d3e9eb7c42ad299` measured **0.758%** of
the audio block budget at the heaviest setting and **0.862%** for the worst
observed block across three consecutive captures, without restarting between
them. The benchmark measures the whole voice including stock oscillator and
filter; it does not measure the game logic or graphics. These synthetic
results do not represent total project CPU usage.

## Develop

Use an Open-XY SDK 2 checkout. With the SDK
beside this repository and the SDK's preview dependencies installed:

```sh
python simulator/build.py --sdk ../open-xy --machine . --out ../previews/notepractice-001 --cxx clang++
node simulator/test.mjs ../previews/notepractice-001/sim.wasm
python simulator/serve.py --sdk ../open-xy --out ../previews/notepractice-001 --port 43222
```

Open the printed local address. Use a fresh output directory for each build.
Run the machine's host checks with:

```sh
python ../open-xy/sdk.py test --machine . --cxx clang++ --host-cxx g++
```

Follow [QA.md](QA.md) for a future device test. Keep firmware, stock content and
generated builds outside the repository. Device installation and profiling
require separate authorization. The machine is not ready for catalog submission.

# Note Practice simulator

This separate local simulator compiles the machine's `control.cpp` and
`display.cpp` into one WebAssembly module. It uses the SDK-generated display
bindings, `PreviewDisplay`, `SvgDisplay` and workbench screen renderer. The
bridge supplies a simulated aux track, M1–M4, encoder values, elapsed time and
live input events. No SDK workbench files are changed.

From the machine repository, with a compatible SDK beside it and a working
Python preview environment and LLVM:

```powershell
python simulator/build.py --sdk ../open-xy --machine . --out ../previews/notepractice-001 --cxx clang++
node simulator/test.mjs ../previews/notepractice-001/sim.wasm
python simulator/serve.py --sdk ../open-xy --out ../previews/notepractice-001 --port 43222
```

Choose a fresh output for each rebuild. The server authenticates the generated
SDK preview before serving it, and exposes only the listed assets on loopback.
Open the shown URL in Chrome or Edge and use Connect MIDI to request access.
M1 returns to the machine page; M1–M4 do not control playback. WAIT advances
on each note; at a nonzero tempo the first note starts the moving score.
The MIDI and computer-keyboard inputs pass
integer note numbers to the same control code. No synth or OP-XY routing is
simulated; native input, rendering differences and timing still need hardware
tests. A browser is responsible for granting MIDI permission.
Press an encoder to switch parameter pages. The fifth control selects OFF or
instrument track 1–8 (default 3); forwarding is available on the device but not in this simulator.
The sixth control selects difficulty 1–5 and changes the C++ note generator.
The seventh selects Lengths OFF or 1–3, changing written values and, outside
WAIT, the interval between note starts.
The eighth control transposes the written notes by -2, -1, 0 or +1 octaves;
negative settings use bass clef. The same physical F3–E5 MIDI input keys are
used throughout. No sound is routed to an instrument by this simulator.

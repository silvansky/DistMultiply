# DistMultiply

VarispeedDelay sets the development, design and UX standards. When the sibling
checkout is available, consult `../VarispeedDelay/AGENTS.md` for engineering
conventions and `../VarispeedDelay/STYLE.md` before changing controls.

## Architecture and behaviour

Read README.md for control and routing semantics. This C++20 JUCE effect targets
VST3, AU on macOS, and a custom standalone app.

- `src/PluginProcessor.*` owns the sample-by-sample multiplication, bus mapping,
  parameter smoothing, oversampling, DC blocking, parameters, and saved state.
  There is no cycle engine.
- `src/PluginEditor.*` and `src/LookAndFeel.*` retain the DistInterleave design.
- `src/Standalone.cpp` exposes hardware sidechain channels that JUCE's default
  standalone wrapper does not expose. Preserve this custom wrapper.
- `tests/ProcessorTests.cpp` verifies DSP, routing, smoothing, and state.
- `tools/AUSmoke.cpp` renders the actual AU; `tools/Screenshot.cpp` renders the UI.

Keep processing independent per channel. L/R produces dual mono with averaged
L/R dry; mono main input forces In/Sidechain. A disabled sidechain passes main
input through Gain; an enabled silent sidechain gives zero wet signal when
Sidechain Offset is zero. Report the fixed oversampling filter latency to the
host. Do not add thresholding, clipping, normalization, other latency, cycle
capture, or a tail.
Read every input before writing output because mono-main/stereo-output layouts
can alias output R with sidechain L. Avoid allocation, locks, logging, and I/O
on the audio thread. Keep results independent of host block size.

Preserve parameter IDs `mode`, `gain`, `mix`, `oversampling`, `dcBlock`,
`mainOffset`, `sidechainOffset` and the `DistMultiplyState` root.

Offsets affect only the wet product. L/R adds Main Offset to both channels.
Align dry and wet through the oversampling filters and pad lower rates to the
same latency. DC blocking follows downsampling, Mix and Gain, including dry
passthrough. At 0 Hz it is bypassed.

## UI and interaction

Keep the 780x390 design coordinates in `src/PluginEditor.cpp`. Scale the surface
and painting together at a fixed aspect ratio. Reuse `src/LookAndFeel.*`,
the 270-degree knobs and the 15 Hz status timer.

- Use flat surfaces, thin dividers, cyan section headings, green values and active
  states, and red signal warnings. Keep colours in the local palette and publish
  control state from the editor. Use `uiFont` / `monoFont` with `withPointHeight`.
- Click a value to type it, Shift-drag for fine adjustment and double-click to
  restore the parameter default. Test that the displayed text round-trips with
  its unit. Keep the requested value distinct from any effective DSP readout.
- Give each control hover help in the single-line footer. Show the standing hint
  when idle and technical details over `?`. Update live readouts on the message
  thread and repaint only when the displayed state changes.

## Build and verification

CMake 3.22+ fetches pinned JUCE. To reuse a local checkout, pass
`-DJUCE_SOURCE_DIR=/path/to/JUCE` at configure time. Keep local paths out of Git.

```sh
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel 6
ctest --test-dir build -C Release --output-on-failure
```

Extend the processor tests for DSP or routing changes. Build affected
formats for wrapper changes. On macOS `au_load_and_render` uses `tools/AUSmoke.cpp`
without installing the AU and needs access to audio component services.
For an explicit AU install, `./install-au.sh` defaults to user scope and runs `auval`.

Check disabled vs silent sidechains, mono Mode automation, offsets at Mix 0
and 100, DC bypass and equal reported latency at 1x, 2x and 4x. Inspect which
offset controls are enabled in each layout.

### Screenshots

Build the optional `tools/Screenshot.cpp` target. Inspect the 2x PNGs for
layout, disabled states and footer clipping. These commands use a single-config
build and leave the checked-in previews untouched.

```sh
cmake --build build --config Release --target DistMultiplyShot
./build/DistMultiplyShot build/stereo.png
./build/DistMultiplyShot build/mono.png mono
./build/DistMultiplyShot build/help.png stereo 756 375
```

For the macOS standalone, open and close the window without starting hardware audio.

```sh
./build/DistMultiply_Standalone_artefacts/Release/DistMultiply.app/Contents/MacOS/DistMultiply --smoke-test
```

## Development

- Keep diffs focused. Use descriptive names and explain only non-obvious constraints.
  Use short imperative commit subjects without a trailing period. Push only on request.
- Prepare storage up front. Keep audio work bounded, with no allocation, locks,
  file I/O, logging or UI calls in the callback. Publish snapshots or atomics to the UI.
- Preserve host parameter IDs, version hints, defaults and state loading. Check old
  sessions and normalised automation separately. Appending a choice preserves indices
  but can move existing values on the host's 0-1 scale.
- Use `juce::FontOptions` and ASCII string literals for JUCE text. Keep generated
  builds and local dependencies out of Git.
- Verify code in Release with zero warnings. For documentation alone, check commands,
  paths and references.

Update `README.md` when controls, routing, targets or build commands change.

Preserve `LICENSE.txt` and the DistInterleave/VarispeedDelay attribution.

## PluginKit verification

Read [PluginKit instructions](libs/PluginKit/AGENTS.md) before changing the shared
helpers. Update the gitlink only after publishing and verifying a shared revision.
Review `tests/parameters.txt` against the previous host contract before changing it.
Running `ContractTests` without arguments prints the current schema. Keep positional Shot arguments and the device-free Standalone smoke test.

Run from the root with a single-config Release build. The Python check runs CTest,
checks the required test names and exercises valid and invalid Shot commands.

```sh
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel 4
cmake --build build --config Release --target DistMultiplyShot
python3 libs/PluginKit/scripts/check.py DistMultiply contract processor standalone --size 780 390 --scenario "mono --layout 1:2:2" --scenario "help --hover 756,375" --scenario "oversampling --param oversampling=2"
```

Review `build/shots/` and report skipped AU checks (exit 77). The contract
test checks ordinary and aligned C++ new/delete on the processing thread.
On macOS it also checks malloc, calloc, realloc and free via a test-only library.
Check locks, I/O and long copies separately. Shot supports standalone
`--check-timers` on macOS and Windows. The check script verifies timer delivery. Debug tracing uses
a bounded audio queue drained by the message thread. Release omits the trace.

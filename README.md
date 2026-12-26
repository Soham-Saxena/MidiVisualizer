# MidiVisualizer

A real-time **piano-roll visualizer** for MIDI keyboards on Windows, written in C++20 with the Win32 API, Direct2D and winmm. Play a note and its key lights up while a bar rises from it, with the bar's length showing how long the note was held.

No MIDI keyboard nearby? A **typing mode** turns your computer keyboard into a two-octave piano.

> **Long-term goal:** grow this into a **gamified keyboard-learning app** that shows you which notes to play and when, and judges your timing as you follow along. See the [Roadmap](#roadmap).

## What it does

- **Live 61-key keyboard** (C2 to C7) that highlights keys as they are played and scales with the window
- **Scrolling note bars** above the keyboard: a bar grows while its note is held, then floats up once it is released
- **Two input sources** that produce the same `MidiMessage` type, so the rest of the program doesn't care which one is in use:
  - a real MIDI device, through winmm
  - the computer keyboard, with octave and semitone shifting
- **VSync-paced rendering** at the monitor's refresh rate, dropping to an idle loop while minimized
- **Customizable colors** through the `ColorOptions` struct

## Controls (typing mode)

The keys are laid out like a piano, with the black keys on the row above the white ones:

```
Upper octave     2   3       5   6   7
               Q   W   E   R   T   Y   U
               C   D   E   F   G   A   B

Lower octave     S   D       G   H   J
               Z   X   C   V   B   N   M
               C   D   E   F   G   A   B
```

| Key | Action |
|---|---|
| `↑` / `↓` | Shift up / down one octave |
| `→` / `←` | Shift up / down one semitone |

By default, `Z` plays C4 (middle C) and `Q` plays C5. Notes already held when you shift are still released correctly, because each key remembers the note it started.

## How it works

```
MidiInput (winmm callback thread) ──┐
                                    ├──> MidiMessage ──> NoteHistory ──> Renderer
TypingInput (window messages) ──────┘                                      ↑
                                                            KeyboardLayout ┘
```

Each pass of the main loop:

1. Handles any waiting window messages
2. Polls the active input source and feeds new messages to `NoteHistory`
3. Prunes notes that have scrolled out of view
4. Draws the bars and then the keyboard, with `EndDraw` waiting for VSync

**Design choices:**

- **What to draw is separate from how to draw it.** `KeyboardLayout` and `NoteHistory` know nothing about Direct2D or Windows, so the renderer can later be replaced with Direct3D 11.
- **One monotonic clock.** Messages are timestamped on arrival with `std::chrono::steady_clock`, and the renderer uses the same clock, so a bar's position depends only on time and not on the frame rate.
- **Thread-safe input.** winmm calls back on its own thread, so `MidiInput` passes messages to the main loop through a mutex-protected queue.
- **RAII for COM objects.** Direct2D resources are held in `Microsoft::WRL::ComPtr`, so there are no manual `Release()` calls.

## Files

```
MidiVisualizer/
├── App.cpp                   # Entry point: window, message handling, main loop
├── MidiInput.hpp/.cpp        # Reads a MIDI device through winmm
├── TypingInput.hpp/.cpp      # Turns computer key presses into MIDI messages
├── MidiMessage.hpp           # Timestamped MIDI message shared by both inputs
├── Note.hpp/.cpp             # A played note, plus MIDI number -> name (60 -> C4)
├── NoteHistory.hpp/.cpp      # Tracks held and released notes, prunes old ones
├── KeyboardLayout.hpp/.cpp   # Key positions and sizes, independent of the renderer
├── Renderer.hpp/.cpp         # Direct2D drawing
├── Rect.hpp, Clock.hpp       # Small shared types
└── window_test.cpp           # Early standalone window/renderer test
```

## Building

Requires **Windows** and a **MinGW-w64 g++ with C++20 support** (developed with [WinLibs](https://winlibs.com/) GCC 15.2). There is nothing else to install, since Direct2D and winmm are part of Windows.

```powershell
git clone https://github.com/Soham-Saxena/MidiVisualizer.git
cd MidiVisualizer
g++ -std=c++20 -Wall -Wextra -DUNICODE -D_UNICODE -DNOMINMAX App.cpp MidiInput.cpp Renderer.cpp KeyboardLayout.cpp Note.cpp NoteHistory.cpp TypingInput.cpp -o App.exe -lwinmm -luser32 -ld2d1 -ldwrite
```

`.vscode/tasks.json` has the same build as a VS Code task. Change its compiler path to match your machine, and run it with `App.cpp` open.

## Running

```powershell
.\App.exe
```

The input source is chosen at compile time, near the top of `App.cpp`:

```cpp
const Mode mode = Mode::Typing;   // or Mode::MIDIDevice
```

`Mode::MIDIDevice` opens the first MIDI device Windows reports, so connect your keyboard before starting the app.

## Known issues

- Switching between typing and MIDI input requires a rebuild, and there is no device picker
- Only note-on and note-off messages are used, so the sustain pedal has no effect
- Only MIDI channel 1 is shown
- Notes outside C2 to C7 are tracked but not drawn
- If the graphics device is lost (for example, after a driver reset), the app exits instead of recovering

## Roadmap

**Done**

- [x] MIDI input with timestamps taken on arrival
- [x] Note history with held and released notes, and pruning
- [x] VSync render loop with scrolling note bars
- [x] Rounded bars, with a gap around black-key bars
- [x] Typing mode
- [x] `ComPtr` for all Direct2D resources, and a configurable color table

**Next**

- [ ] Note labels with DirectWrite, starting with the C keys
- [ ] A side panel listing the notes currently being pressed
- [ ] Recover from a lost graphics device
- [ ] `src`/`include`/`tests` project layout, CMake and unit tests

**Later**

- [ ] Direct3D 11 renderer with HLSL shaders for glow and other effects
- [ ] **Learning mode:** upcoming notes to follow and play, with timing-based scoring
- [ ] Recording and MIDI export

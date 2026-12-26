# MultiverseX 2 — INFINITE GALAXIES by Hazel Bandz (VST3 + Standalone)

JUCE C++ synth. Everything OFF on load (visuals, blend, FX) — you turn on what you want.
The 29 MultiverseX engines are cut off / no blend until you activate Blend in the preset browser.
No XY morph.

## Build on GitHub (no local setup)
1. Create a new GitHub repository (any name, e.g. `MultiverseX-2`).
2. Upload **everything in this folder** to the repo — keep the `.github` folder exactly as-is
   (upload the contents, not the outer folder, so `CMakeLists.txt` sits at the repo root).
3. Open the repo's **Actions** tab → **Build VST3** → **Run workflow** (it also runs on push).
4. Wait for the green check, open the run, download the artifact:
   - `MultiverseX-2-VST3-x64` (64-bit Windows, use this one normally)
   - `MultiverseX-2-VST3-Win32` (32-bit)
5. Unzip it. Copy **`MultiverseX 2.vst3`** to `C:\Program Files\Common Files\VST3\`
6. Rescan plugins in your DAW. Or run **`MultiverseX 2.exe`** (Standalone) first to test without a DAW.

If the build fails, open the failed step / "Show errors" and send that log back.

## FL Studio note
FL Studio 11 only hosts VST2 — this builds VST3 + Standalone. For FL 11, run the Standalone,
or use a newer FL Studio / another host for the VST3. A VST2 build needs the old Steinberg
VST2 SDK, which Steinberg no longer distributes.

## Windows 7/8 note
JUCE 7.0.12 + static MSVC runtime + Win7 API target (`_WIN32_WINNT=0x0601`), built on a current
Windows runner. Not yet tested on a real Windows 7/8 machine — if it fails to load there, send the error.

## What's inside
- **Synth**: 2 oscillators (29 engines A/B) + wavetable osc, sub/noise, detune/unison,
  resonant filter, amp + filter ADSR (draggable), LFO/vibrato, drive.
- **FX rack**: 8 slots (drive, bitcrusher, auto filter, chorus, flanger, phaser, ping-pong
  delay, reverb, tremolo, auto pan, compressor, stutter gate, ring mod, tape, limiter),
  wet/dry + A/B morph. FX OFF on load.
- **Preset browser**: 36 instrument-type categories (Piano, Keys, Leads, Bells, Bass, Pads…),
  millions per category. 262,179 exact embedded presets first in each type folder, then seeded
  generator presets continuing the numbering. Search, Prev/Next, Random, Dice in type,
  Go to #, ±400 paging, Favorites, origin label per preset.
- **Dice + Undo/Redo** on the main interface and Trinity tab; dice randomizes sound design
  staying true to the current instrument type.
- **TRINITY tab**: sound design only (no one-shot) — filter/ADSR/vibrato, 947-preset banks,
  UNIVERSE generator 280 sources × Character 10 × Motion 7 × Space 5 × Articulation 4
  = 392,000 patches with seed + RANDOMIZE.
- **VISUALS browser** (like the instrument browser): popular categories only (Cymatics,
  Water Ripples, Fire, Elements, Space, Galaxies, Stars, Light Speed, Thunder, Electric,
  Plasma, VJ Loops, Bars and Waves, Galaxy, 2D Legacy, Aurora, Nebula, Black Hole,
  Kaleidoscope, Matrix, Fireworks), dice per category, endless seeded visual list,
  category + endless randomizers, Duo (2 visuals), 4-Layer randomize. Entire interface is
  the visual, master ON/OFF, OFF on load. Each visual reacts to music its own way.
- **OPTIONS tab**: MultiverseX deep visual customization — 4 stackable layers, per-layer
  type/on-off, Colour 1/2/3 + rainbow, Variant/Speed/Intensity/Size/Density/Opacity/
  Audio React/Panel opacity, render quality Full–Potato, frame rate, custom image/GIF/SVG
  theme for the whole interface (visuals off + theme on = your theme instead), 23 factory
  skins, Randomize Skin, Save/Load `.mvxskin`, Set as Default, interface size 45% default,
  zoom 30–200%, resize corner.
- **Sampler / One-Shots**: load WAV, sample folders, synth<>sample blend.

Settings/skins/media are remembered in `Documents\Hazel Bandz\MultiverseX 2\`.

Original code by Hazel Bandz. No third-party samples, presets, artwork or branding.

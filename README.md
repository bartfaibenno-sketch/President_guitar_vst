# PRESIDENT Modern Metal Suite (VST3)

A Windows-oriented JUCE/C++ guitar amp-effect plugin project for REAPER. It is an original, adjustable modern high-gain tone design inspired by broad contemporary metal production characteristics; it is not an official PRESIDENT product and does not copy their recordings or proprietary signal chain.

## What it does
- High-gain soft-clipping preamp with adjustable drive and tight boost
- Input gate with adjustable threshold
- Bass / mids / treble / presence shaping
- Optional simplified cabinet-style filtering
- Voicings: DARK HEAVEN, DOOM LOOP, ANGEL WINGS
- Tuning voicings: Standard/Drop D, Drop C, Drop B, Drop A, Drop G/7-string
- Saves parameter state in REAPER projects

## Important sound limitation
This first version uses algorithmic amp saturation and broad cabinet filters. It does **not** contain a captured speaker impulse response (IR), a detailed circuit model, or a neural amp capture. For a more realistic finished sound, load a third-party guitar cabinet IR in a separate convolution plugin after this plugin (or replace the cabinet stage in source with JUCE Convolution). Use only IRs you have rights to use.

## Requirements
- Windows 10/11, 64-bit
- Visual Studio 2022 with **Desktop development with C++**
- CMake 3.22+
- Internet access for the first configure/build: CMake downloads JUCE 8.0.6 from its official Git repository
- REAPER 64-bit

## Build the VST3
1. Install Visual Studio 2022 and select the C++ desktop workload.
2. Install CMake (or use the CMake bundled with Visual Studio).
3. Extract this folder.
4. Open **x64 Native Tools Command Prompt for VS 2022**.
5. `cd` to this folder.
6. Run:
   ```bat
   cmake -S . -B build -A x64
   cmake --build build --config Release
   ```
7. CMake/JUCE's `COPY_PLUGIN_AFTER_BUILD` attempts to copy the VST3 to the standard user VST3 folder. The built plugin will also be under:
   `build\PresidentModernMetalSuite_artefacts\Release\VST3\`

If the automatic copy does not work, copy the complete `PRESIDENT Modern Metal Suite.vst3` folder to:
`%LOCALAPPDATA%\Programs\Common\VST3`
or another folder REAPER scans for VST3 plugins.

## Use in REAPER
1. Open REAPER → Options → Preferences → Plug-ins → VST.
2. Add the folder containing the `.vst3` bundle if needed, then click Re-scan.
3. Insert `PRESIDENT Modern Metal Suite` on a mono or stereo guitar track.
4. Use a high-impedance instrument input / DI signal. Do not feed a speaker output into an audio interface input.
5. For best results, place a cabinet IR loader after this plugin and start with its own cab simulation OFF to avoid double-cab filtering.

## Starting points
- DARK HEAVEN: Drop A / Drop B modern tight rhythm: Input 0 dB, Gate -55 dB, Boost 5 dB, Drive 7, Bass +1, Mids +1.5, Treble -1, Presence 0, Master -7 dB.
- DOOM LOOP: darker, thicker: Drive 7.8, Bass +2.5, Mids +0.5, Treble -2, Presence -1.5.
- ANGEL WINGS: more open upper mids: Drive 5.8, Bass -1, Mids +2.5, Treble +0.5, Presence +1.5.

## Controls
Input, Noise Gate, Tight Boost, Amp Drive, Bass, Mids, Treble, Presence, Master, Output, Cabinet Simulation, Tuning, Voicing.

## Notes
- Tuning selection changes the low-frequency voicing/cutoff, it does not detect tuning or transpose notes.
- Start with low input and master levels. Match output loudness when comparing settings.
- For real guitar tracking, double-track rhythm parts and pan takes left/right; the plugin itself does not create stereo double-tracking.
- Source is provided under the JUCE-compatible project structure. JUCE is fetched at build time under its own open-source license; review JUCE licensing for your distribution use.


## Build automatically on GitHub (no local CMake work)
This project includes `.github/workflows/windows-vst3.yml`. GitHub's Windows build runner runs CMake and creates the VST3 artifact for you.

1. Create a free GitHub account if you do not already have one.
2. Create a **new empty repository** on GitHub.
3. Upload the contents of this project ZIP to the repository (keep the `.github/workflows/windows-vst3.yml` file and its folders).
4. Open the repository's **Actions** tab. If GitHub asks, enable Actions.
5. Select **Build Windows VST3** and click **Run workflow** (or wait for the first push build).
6. When the run finishes with a green check, open that run and download the artifact named `PRESIDENT-Modern-Metal-Suite-Windows-VST3`.
7. Extract the downloaded artifact. Copy the complete `PRESIDENT Modern Metal Suite.vst3` folder into `%LOCALAPPDATA%\\Programs\\Common\\VST3` (create the folder if needed), or another VST3 folder scanned by REAPER.
8. In REAPER, open Preferences → Plug-ins → VST and click Re-scan.

You do not need to install CMake or Visual Studio on your own PC for this route. GitHub performs the build remotely. You will need to upload the project to GitHub and download the resulting artifact. GitHub's free usage limits and interface may change.

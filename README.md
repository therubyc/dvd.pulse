# dvd.pulse2 · 0.2.0
Stereo VST3 rhythmic processor. The new ID keeps dvd.pulse 0.1 sessions intact. Use a separate instance of dvd.pulse2. Patches are not interchangeable.

## Install
Download the artifacts from Actions. On macOS unpack plugins.zip and copy the complete dvd.pulse2.vst3 bundle to ~/Library/Audio/Plug-Ins/VST3/. The universal build is ad-hoc signed, without notarization. On Windows extract the whole dvd.pulse2.vst3 folder to C:\Program Files\Common Files\VST3. Rescan in the host.

## Play
Start the transport with sustained stereo input. The arrows replace the current patch. Save edits in the host first.
- Bent Glass links M1 to level, cutoff and send. Try taking the cutoff amount to zero, then negative. M2 moves the filter independently.
- Dub Receiver uses twelve short gates with long echo tails. Soft Orbit uses seven linked curve steps with tape-like delay drift. Broken Relay blends spikes and rolls. Trance Wire is a straight gate. Init has no connections.
- Drag an M tab onto one of the first eight knobs to assign +50% (Alt for negative). Drag a signed number vertically to change it, right-click to clear. The orange marks show the current total after all eight sources. Mix and Trim stay global.
- Drag Length, Rate, Phase, Swing and Smooth vertically. Phase is a fraction of the cycle. Swing delays alternate steps. T means triplet. Time is in quarter notes before stereo spread. Changing Time bends pitch.
- Draw levels in the graph. Use the number below a step to select it without drawing. Choose a shape and drag Width or Bend vertically. Curve joins the next step, reaching it early at reduced width. Apply Shape to All copies shape, width and bend within the active length. Shift slows vertical edits.
- Free-runs when stopped. No limiter. Lower Trim if needed.

## Build
JUCE 8.0.6, CMake 3.22+, C++17. See .github/workflows/mac-plugins.yml for both platforms. Run Check for DSP regression tests.

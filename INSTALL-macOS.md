# Install CREATURE on macOS

The packaged build contains both Apple Silicon and Intel code.

1. Quit Ableton Live.
2. Copy `VST3/CREATURE.vst3` to:
   `~/Library/Audio/Plug-Ins/VST3/`
3. Copy `Components/CREATURE.component` to:
   `~/Library/Audio/Plug-Ins/Components/`
4. Start Ableton Live.
5. Open **Settings → Plug-Ins**, enable VST3 and/or Audio Units, then rescan.
6. Add CREATURE after a recorded vocal clip like any other audio effect.

The effect is non-destructive. The audio clip remains dry until Ableton renders,
freezes, flattens or exports the track.

If macOS blocks an unsigned development build, remove quarantine from these two
exact installed bundles in Terminal:

```sh
xattr -dr com.apple.quarantine "$HOME/Library/Audio/Plug-Ins/VST3/CREATURE.vst3"
xattr -dr com.apple.quarantine "$HOME/Library/Audio/Plug-Ins/Components/CREATURE.component"
```

Then restart Ableton and rescan plug-ins.


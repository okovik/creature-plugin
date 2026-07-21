# CREATURE 0.1 — product and DSP specification

## Promise

**Feed it a human voice. Get a controllable synthetic organism.**

CREATURE is a conventional non-destructive insert effect. Recording, clip
management and exporting remain the DAW's responsibility.

This is not a shimmer reverb. The recognisable phonemes of the performer drive
a synthetic carrier; pitch, perceived body size and spectral material can then
move independently.

## Signal path

1. Analyse input pitch while holding the previous reliable note through gaps.
2. Generate a pitched carrier from saw, pulse, sub and noise components.
3. Analyse the vocal with a logarithmic filter bank and envelope followers.
4. Apply those envelopes to the carrier filter bank.
5. Shift the envelope-to-band mapping for formant transformation.
6. Restore high-passed consonants through `AIR`.
7. Excite narrow resonators through `GLASS`.
8. Saturate, level, and mix with the original.

## Controls in the prototype

| Control | Function |
|---|---|
| Creature | Dry/wet morph |
| Descent | Carrier pitch relative to tracked vocal |
| Formant | Spectral-envelope displacement |
| Bands | Resolution: coarse robot to articulate liquid |
| Attack / Release | How closely the carrier follows phonemes |
| Air | Original consonant and breath restoration |
| Glass | High-Q metallic resonance after resynthesis |
| Stereo | Opposing carrier micro-detune |
| Output | Post-effect gain |

## Next milestones

1. Render and tune against several clean user vocal phrases.
2. Add external sidechain carrier and 808-safe input conditioning.
3. Add four independently tuned carrier voices (`CHOIR`).
4. Replace fixed resonators with tuned/inharmonic `GLASS` modes.
5. Add modulation matrix and macro morph field: Human / Metal / Glass / Beast.
6. Design the custom interface, factory presets and macOS distribution pipeline.

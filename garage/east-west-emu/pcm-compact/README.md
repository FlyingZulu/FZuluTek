# Zulu PCM Compact — v1 (Garage, EAST/WEST)

Public audition/portage candidate, 2026-12-16. Source: Bribri catalogue
`Bruit-Bruit-Catalogue-Turbo-PCM.html`, revision 3. Input SHA-256
`3a6269647ded77a269e0971fc87bf20107f2ecbd4fbf455654ad1cb812f97fc9`.

## Content
All 58 playable mono WAV assets, preserving source IDs (including w0–w19).
19 reference-only entries are listed separately in manifest.json; no surrogate audio.
One 256-frame signed PCM16 cycle and one 100 ms / 16 kHz mono grain per playable asset.
Cycles are derived estimates, not guaranteed original single-cycle waveforms:
43 periodic candidates, 15 derived textures. The grain is a selected excerpt,
not the full original; 8-bit companding (mu=255), signed magnitude quantization
-127..127 with lookup decoding, short edge fades. No claim of lossless quality.
The catalogue is read, not executed. Source files remain unchanged.
Metadata and source provenance are preserved in manifest.json.

### Footprint
Wave data 123008 bytes (= 120.125 KiB): 29696 waveform, 92800 grain,
512 decoding lookup. Original mono PCM payload 4779490 bytes.
C struct index and code are additional; host object section report in tests.txt.
Target flash/RAM placement and headroom not measured; const arrays require
target linker verification. No .fwsc or firmware integration.

## C API
`zpcm_find(id)` is the authoritative lookup; the index follows the catalogue
order, not the legacy numeric w0..w19 ordering. Map legacy preset references by ID.
`zpcm_cycle_at(index, phase)` returns signed PCM16 (phase wraps 256).
`zpcm_grain_at(index, frame)` decodes random access to a signed PCM16 sample;
grain playback at 16 kHz source rate; invalid/out-of-bounds returns zero.
Reader engines maintain their own phase, pitch, grain state, interpolation and
envelopes; share read-only bank. Wave playback must select appropriate
interpolation/anti-aliasing; no new oscillator DSP or character change asserted.

## Reproduce / test
Python 3 + numpy + scipy, input HTML as first argument:
```
python build_bank.py "/path/to/Bruit-Bruit-Catalogue-Turbo-PCM.html" .
gcc -std=c99 -Wall -Wextra -Werror -pedantic -fsanitize=undefined -O2 zulu_pcm.c test_zulu_pcm.c -o test
./test
```
All 58 distinct cycle and grain hashes verified, index/legacy IDs, wrapping,
bounds and non-silence pass. No listening validation or FM1 real-time test.
Use the C arrays in shared common module; keep original PCM-bank ID mapping
and distinguish oscillator from grain view. Always preserve original WAV
on Bribri, especially for multisampled or long sounds.

## Licensing / distribution
Flying Zulu authorized public publication on 2026-12-16. The 58 assets include
25 marked CC0 1.0, 4 CC BY 4.0, 9 created for the project and 20 WestPcm
project references. The public WestPcm.java source contains original procedural
generation matching the Garage catalogue names and order. The exact historical
byte-generation path was not independently reconstructed. Release is authorized
by the project owner. This is not a blanket relicensing of third-party audio.
Per-source author, licence URL, source and transformation credits are in
manifest.json; preserve attribution for CC BY material. Private source links
have been replaced by provenance notes. The 19 unmaterialized references
(including Caustic) are metadata only, no audio included.
## Next steps
Linker map / SRAM/flash budgets, independent read states, anti-aliasing,
granular quality/listening, actual concurrent audio CPU on EAST and WEST,
BIM/OSC Tools/Brain integration. Keep full library in Bribri, no silent
substitution in presets; version/quality changes explicit.

# VPT044 — Video review: Mail, sound cues, sprite scale, arrival

## Evidence: DSi video recorded 29 November 2026

A ~52 s video shows the source Pokémon **SPEAPI (Silver → Emerald)** blocked
with `Remove Mail in the original game`, followed by a Y press returning
`No verified repair for this entry`. The latter is misleading: the user
tried `Repair for Transfer`, but this blocker is **Mail with a separately
stored message**, not a legalizable PID or structure error.

The video later shows a successful Bulbasaur transfer: the converted sprite
appears during the Ball reopening, changes apparent dimensions as it traverses
the bottom-screen cable, reaches the GBA, then a redundant `ALMOST THERE!`
sequence delays the `Transfer Complete!` screen by about 1–2 seconds.
The overall console proportions and ball transformation should be preserved.

## Changes

- **Safe Mail handling / honest feedback:** a Mail message is not a generic
  held item, so it is not silently deleted or moved to the Bag. Review now
  clearly tells the player to remove/store the letter *inside the original
  Gen II game*, save, then try again. Y no longer shows the unhelpful generic
  `No verified repair` message for Mail. The verified legalize/copy workflow
  for other eligible Pokémon remains unchanged.
- **Consistent destination sprite scale:** Gen III sprite uses the same
  lower-screen 64×86 nominal bounding box on opening/reveal, cable travel, and
  GBA arrival. Opening uses a progressive mask over fixed-scale artwork,
  rather than changing its width/height or vertically squashing it. Top screen
  stays 24×24 from reveal through arrival.
- **No post-arrival wait:** after the last Pokémon reaches the GBA at frame
  430, only 12 frames (0.2 s) of arrival hold remain. The old
  90-frame final stage is removed; once the previously verified transaction
  is complete, the UI switches straight to `Transfer Complete!`.
  Multi-Pokémon transfers still display each entry at full timing.
- **Original discreet transfer sounds:** one-shot 8-bit PCM chimes are
  synthesized on the DSi with a fixed 2×2048-byte allocation and no samples
  or audio files. Five events follow the animation: departure, capture, sealed
  conversion, reveal, arrival. Skipping plays one confirmation sound only
  after verified saving. Sound generation is platform-only; the transfer
  journal and save I/O remain single-threaded, unchanged.

## Licensing and attribution

No audio is sampled from Pokémon games; the short sounds are mathematical
waveforms generated locally. No music playback. Private ROMs still depend on
the upstream PCCS license: do not publish/distribute the PCCS-linked
`.nds` until permissions are clear.

## Tests

The portable host tests check the exact cue order and retained transaction
checks. CI runs staged conversions, FAT/journal recovery, PKHeX legality
audits and DS source builds. The end-to-end sound synthesizer needs one
private DevkitPro build and physical DSi audio confirmation.

Use disposable backup saves, not originals:

1. Recreate **Silver → Emerald** with a Pokémon holding Mail. Verify that the
   game refuses it without changing either save and explains that the letter
   must be handled in Silver; no false `Repair` claim.
2. Check non-Mail legalizable Pokémon: real `Repair for Transfer` option still
   offers a detailed approved preview and does not bypass legality rules.
3. Transfer an eligible Pokémon with sound on. Listen for gentle departure,
   capture, transformation, reveal and arrival tones. Silence is acceptable
   only when the hardware volume is off.
4. Watch the new Gen III artwork come out of the open Ball: no squeezing or
   sudden resizing when it travels to and enters the GBA.
5. At arrival, the success screen follows after ~0.2 s without an extra
   `ALMOST THERE` segment. `Continue (A)` archives/returns Home.
6. Confirm original removed from source and validated destination arrival,
   including a longer multi-Pokémon batch, on duplicate saves.
7. Force a failed transaction using disposable files; never show success or
   bypass the existing guarded recovery.

## Private VPT044 DSi build

Run in Git Bash on the owner's Windows DevkitPro installation:

```bash
cd /g/GITHUB/PKTOOLTRANSPORTER/PKTool
git fetch origin "+refs/heads/dev/vpt044-repair-ux-sound-arrival:refs/heads/dev/vpt044-repair-ux-sound-arrival"
git switch dev/vpt044-repair-ux-sound-arrival
test "$(git branch --show-current)" = "dev/vpt044-repair-ux-sound-arrival" || exit 1
export DEVKITPRO=/c/devkitPro
export DEVKITARM=$DEVKITPRO/devkitARM
export PATH="$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH"
export VPT_SPRITES_FETCHER=curl
bash experiments/pccs/build_private_candidate.sh \
  /g/GITHUB/PKTOOLTRANSPORTER/VPT044-Polish-DSi.nds
```

The script refuses to overwrite an existing file. Use a new filename for
rebuilds. This is an experimental **private** candidate, not a verified
hardware release.

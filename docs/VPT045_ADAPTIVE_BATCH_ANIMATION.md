# VPT045 — Adaptive Transport Animation

## Product goal

Make a single Pokémon transfer feel like a polished official Nintendo DS app,
while making a whole Gen I/II box → Gen III transfer convenient and predictable.
The player does not choose a speed. The PKTool automatically selects the
presentation from the number of Pokémon chosen.

The existing source/destination console sprites, the already-open special
Transfer Ball, the original/new generation sprites, the ball-sealed conversion
and the final `Transfer Complete!` / `Continue (A)` are preserved.

## Adaptive on-screen duration (60 FPS target)

| Count | Approach | Animation time |
| --- | --- | --- |
| 1 | Full original cinematic | 442 frames ≈ 7.4 s |
| 2–5 | Full first, very quick middle, 1.4 s final spotlight | 8.8–10.0 s |
| 6–19 | Full first, 0.83 s per middle, 2 s final spotlight | 12.7–23.5 s |
| 20–30 | Full first, 0.92 s per middle, 2 s final spotlight | 25.9–35.0 s |

These durations exclude unpredictable I/O stalls: some SD operations are
synchronous and are visually represented by the glowing sealed Ball. Do not
make promises about precise wall-clock timing during storage errors or on a
slow/failing SD card.

One original cinematic sequence (442 frames) always plays for the first
Pokémon. The remaining Pokémon use the same sprite states and Ball
open/capture/close/transform/reveal/arrive timeline mapped onto a shorter
duration (24/50/55 frames). The LAST Pokémon is longer (85 or 120 frames),
so its GBA arrival and final chime feel intentional.

The status reads `N / TOTAL arrived`: this counts VISUAL arrivals at the
GBA, not file-system commits. The progress bar shows gradual visual progress
across the lot. `A / START: Skip` still works.

## Data safety

**Unchanged from VPT044:** the complete reviewed batch is persisted once
while the FIRST Pokémon is inside the sealed Ball. The journal, verified
destination-first write, original backups, after-write readback, conflicted
save checks and crash recovery continue unchanged. No Pokémon is revealed
after a failed first commit. There is NO per-Pokémon re-write for each
accelerated animation segment.

The app sends exactly the original five sound cues for the cinematic
intro. Each fast middle arrival plays a quieter `QuickArrive` synthesized
tone, and the final Pokémon plays the one-shot completion chime on arrival.
Skipping plays the completion cue only after safe verification.

There is no additional filesystem I/O, separate audio file, new heap
allocation, or concurrency requirement to calculate the timeline.

## Automated tests

`experiments/pccs/test_transport_visual.cpp` checks durations and EVERY
frame for 1–30 Pokémon: index/order, monotonic visible arrival count,
complete keyframe traversal, final arrival, and preserved first cinematic.

`experiments/pccs/test_transporter_ui.cpp` additionally checks that a
two-Pokémon batch keeps the journal absent before the first capture,
persists both saves once during the first sealed Ball, finishes in ~8.8 s,
emits the full cinematic sound sequence followed by the final chime, and
archives on `Continue (A)`. Existing Mail protection, source/destination
integrity, rescue and PKHeX legality tests remain.

## Private DSi build — Git Bash

```bash
cd /g/GITHUB/PKTOOLTRANSPORTER/PKTool

git fetch origin "+refs/heads/dev/vpt045-adaptive-batch-animation:refs/heads/dev/vpt045-adaptive-batch-animation"
git switch dev/vpt045-adaptive-batch-animation
test "$(git branch --show-current)" = "dev/vpt045-adaptive-batch-animation" || exit 1

export DEVKITPRO=/c/devkitPro
export DEVKITARM=$DEVKITPRO/devkitARM
export PATH="$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH"
export VPT_SPRITES_FETCHER=curl

bash experiments/pccs/build_private_candidate.sh \
  /g/GITHUB/PKTOOLTRANSPORTER/VPT045-Adaptive-DSi.nds
```

The private builder refuses to overwrite an existing file. It builds
COMMITTED source only. PCCS-linked output must stay private pending a
licensing/redistribution decision. Public CI is not a substitute for this
test candidate.

## Hardware checklist

- Transfer one Pokémon: verify the original ~7.4 s full Ball transformation,
  cues, and direct completion on reaching the GBA.
- Transfer 2/5 Pokémon: verify first normal and additional quick animations,
  original converted sprites, appropriate arrival counter and last spotlight.
- Transfer 10/20/30 Pokémon: verify adaptive box timing, minimal repetitive
  audio, no blank frames, correct last-Pokémon arrival and direct success.
- Confirm BOTH original source and new Gen III saves: exact source removals,
  same-number destination additions, and no lost or duplicated Pokémon.
- Press A/START at multiple checkpoints: it may skip visual frames, not journal
  creation or verification.
- Resume interrupted transactions using disposable copies of saves. Never
  show `Transfer Complete!` when verification fails.

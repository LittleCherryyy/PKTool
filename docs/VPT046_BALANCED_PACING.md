# VPT046 — Balanced Transfer Pacing

## Observation from physical DSi feedback

VPT045 works, but the FIRST animation is much longer than the others. The
source confirmed that this was **not exclusively SD write time**: the first
batch Pokémon was deliberately allocated 442 frames (7.37s), and 2–5-item
batches could allocate only 24 frames (0.4s) for each middle Pokémon.

## Adjusted timings (animation only at 60 FPS)

| Pokémon in transfer | First | Middle Pokémon | Last | Total |
| --- | --- | --- | --- | --- |
| 1 | 442 frames, original solo cinematic | — | — | ~7.4 s |
| 2 | 260 frames (~4.3s) | — | 105 frames (~1.75s) | ~6.1 s |
| 5 | 260 frames | 78 frames each (~1.3s) | 105 frames | ~10.0 s |
| 10 | 260 frames | 84 frames each (~1.4s) | 120 frames (~2s) | ~17.5 s |
| 20 | 260 frames | 90 frames each (~1.5s) | 120 frames | ~33.3 s |
| 30 | 260 frames | 90 frames each (~1.5s) | 120 frames | ~48.3 s |

Times are **additional to unpredictable physical SD read/write stalls**.
Nothing assumes that a save is finished before it is verified. Single
Pokémon cinematics are deliberately unchanged.

## Crucial state-machine change

VPT045 saved when `elapsed >= 265` because the elapsed first-animation
frames corresponded exactly to visual phase frames. VPT046 uses a scaled
first-batch timeline, so the correct condition is **visual phase >= 265**.
That is still well inside the closed special Transfer Ball (visual phase
250–299). Saves remain transactional, synchronous, committed **once for the
entire accepted batch**, with preflight validation, backups, destination-first
writes, post-write verification, and failure recovery. No converted artwork
is shown before verification.

The five original sound cues now use phase **threshold crossings** rather
than strict equality, because accelerated timelines can jump over individual
visual keyframes. This preserves capture, transformation, reveal and arrival
sounds without extra I/O or repetitive sounds.

## Arrival readability

A naïve linear remapping of 442 frames into 78 frames left just ~2 frames
for the Pokémon at the GBA. VPT046 reserves **12 frames (0.2s)** for each
intermediate GBA arrival and **18 frames (0.3s)** for the final spotlight.
All five departure / outbound / transform / inbound / arrival stages are
still displayed; the bottom-screen arrival counter increments only at the
GBA, not while files are written.

A/START continues to skip visuals without skipping save verification.

## Tests and private build

The visual regression tests validate, for 1–30 Pokémon, exact lengths,
monotonic order, all five stages per Pokémon, an adequately visible arrival
hold, and that the first transaction checkpoint lands while the Ball is
fully closed. The integrated journal test verifies unchanged original save
files before that checkpoint and a verified, single write afterwards. CI
cross-compiles `ds/app/transporter_ui.cpp` under the real ARM9 integer ABI,
preventing the template-type build error fixed in VPT045 from returning.

Private DSi ROM command (Git Bash):

```bash
cd /g/GITHUB/PKTOOLTRANSPORTER/PKTool
git fetch origin "+refs/heads/dev/vpt046-balanced-transfer-pacing:refs/remotes/origin/dev/vpt046-balanced-transfer-pacing"
git switch dev/vpt046-balanced-transfer-pacing || git switch --no-track -c dev/vpt046-balanced-transfer-pacing origin/dev/vpt046-balanced-transfer-pacing
git merge --ff-only origin/dev/vpt046-balanced-transfer-pacing

export DEVKITPRO=/c/devkitPro
export DEVKITARM=$DEVKITPRO/devkitARM
export PATH="$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH"
export VPT_SPRITES_FETCHER=curl

bash experiments/pccs/build_private_candidate.sh \
  /g/GITHUB/PKTOOLTRANSPORTER/VPT046-Balanced-DSi.nds
```

The build script refuses to overwrite an existing output. The PCCS-linked
binary is a PRIVATE hardware test candidate, not an artifact that CI may
distribute pending appropriate license review.

Use duplicate GB/GBC/GBA saves. Confirm 1, 2, 5 and 30 Pokémon; review
especially closed-Ball save timing and long-batch legibility, original
converted sprites, exactly one batch save and a correct `Continue (A)`
archive/return.

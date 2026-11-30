# VPT047 — Faster, safer one-tap transfers

The DSi usability objective is to **start with one A press after the full
PCCS-reviewed READY screen**. There is no double-START arming prompt. This
does not skip candidate review, legality checks, original save comparison,
durable journal writes, verified GBA destination replacement, original
backups, recovery or the final `Continue (A)` archive requirement.

## One-tap player flow

1. Select a GB/GBC save, one Pokémon or an entire box, and the destination.
2. Review the selected Pokémon and destination slots; all applicable Pokémon
   must be READY after the PCCS legality review.
3. Press **A once** on READY to start the cinematic. START no longer moves.
4. **B** may cancel the cinematic **before** the first journal write; no save
   is changed and the player returns to the READY screen. Once writing begins,
   the transaction cannot be interrupted or cancelled.
5. **A** during the animation skips visual frames, never save creation,
   original backups, destination-first writing or readback verification.
6. On `Transfer Complete!`, press **A** to archive the transaction and
   return Home.

A failed/stale save remains blocked. The changed `transportConfirm_` state
is set by the single explicit A action and still checked in
`commitTransporter()`.

## Safe performance optimization

Before VPT047, `ReviewedTransfer::persist()` read both original saves twice,
before **and** after journal encoding, while the application also performed
a preflight readback when starting the commit. One redundant full-save
readback has been removed **inside persist**; the crucial comparison of
both exact images still occurs immediately before creating `active.vpt.new`.
No required post-write verification, journal durability step, recovery state
or source/destination readback is removed.

The visual transfer timing was also reduced modestly without flattening the
experience into a blink. All animations use the same original-to-new art and
closed Ball keyframes. Playback is a *visual clock*, independent of the
actual verified filesystem work, and stays on a sealed Ball when SD writes
take longer.

## Automatic pacing (60 FPS target, animation only)

| Count | Approx. total |
| --- | --- |
| 1 | 6.5 s |
| 2 | 5.2 s |
| 5 | 8.7 s |
| 10 | 15.2 s |
| 20 | 27.0 s |
| 30 | 39.0 s |

For a batch, the first Pokémon lasts ~3.6 s, intermediate Pokémon around
1.15–1.22 s each, and the final Pokémon ~1.6–1.75 s. Every intermediate
retains a distinct GBA arrival hold. The entire batch is still written and
verified *only once*, while the first special Ball is fully sealed.

Times are estimates, not guarantees. If the SD card is slow, the animation
remains on the Ball transformation and continues only after actual save
verification. A slow card or bad filesystem cannot be bypassed by fast mode.

## Verification

- `test_transport_visual.cpp`: duration and state transitions for
  **all 1–30 Pokémon counts**, monotone arrival counters, closed Ball
  checkpoint, all five visible link stages and >=12-frame holds for batch
  arrivals.
- `test_transporter_ui.cpp`: START does not commit; one A starts; B cancels
  before writing without modifying saves; A skips only the cinematic;
  repaired Pokémon, mixed blocked lists, ready-only subsets, Bank and GB/GBA
  destination combinations continue to require verified reviews; stale
  original saves cannot be committed.
- Existing `test_transfer_journal.cpp`: interrupted writes, stale saves,
  tampered journal, destination-first recovery and idempotence.
- GitHub CI compiles Nintendo DS sources with the ARM9 integer ABI and
  runs PCCS host integration. Hardware timing, FAT behavior and the audio
  still require a private DevkitPro DSi candidate.

## Private DSi build

```bash
cd /g/GITHUB/PKTOOLTRANSPORTER/PKTool

git fetch origin "+refs/heads/dev/vpt047-fast-safe-one-tap:refs/remotes/origin/dev/vpt047-fast-safe-one-tap"
git switch dev/vpt047-fast-safe-one-tap || git switch --no-track -c dev/vpt047-fast-safe-one-tap origin/dev/vpt047-fast-safe-one-tap
git merge --ff-only origin/dev/vpt047-fast-safe-one-tap

export DEVKITPRO=/c/devkitPro
export DEVKITARM=$DEVKITPRO/devkitARM
export PATH="$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH"
export VPT_SPRITES_FETCHER=curl

bash experiments/pccs/build_private_candidate.sh \
  /g/GITHUB/PKTOOLTRANSPORTER/VPT047-OneTap-DSi.nds
```

The script refuses to overwrite an existing .nds. Private ROMs still depend
on the PCCS external license; do not distribute without permission.
Use disposable copies of your Gen I/II and Gen III saves for DSi validation.

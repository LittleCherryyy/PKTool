# VPT043 — Ball Transformation Timing (private DSi)

## Goal
The player sees the original Pokémon enter an **already-open** special Transfer
Ball, the Ball close around it, a sustained transformation effect, and the
destination-generation sprite emerge **only after the save/journal transaction
has actually completed and both images have passed exact verification**.

This implements the 29 November 2026 DSi video feedback: preserve the console
sizes and placement from VPT042, but make the capture/reveal readable on the
lower screen instead of rushing through the 30-frame former transformation.

## Exact visual schedule (60 DS frames/second)

| Phase | Frames, per Pokémon | Approximate time |
| --- | --- | --- |
| Original sprite and already-open Ball | 0–94 | 1.58 s |
| Original sprite travels into Ball | 95–209 | 1.92 s |
| Ball closes around original | 210–249 | 0.67 s |
| Sealed Ball / energy effects | 250–299 | 0.83 s plus actual I/O |
| Reopening of the Ball | 300–336 | 0.62 s |
| New-generation sprite emerges | 337–359 | 0.38 s |
| New sprite travels to GBA | 360–429 | 1.17 s |
| New sprite held at destination | 430–479 | 0.83 s |

One complete Pokémon animation lasts approximately **8 seconds**, up from
4 seconds in VPT042. The small final hold is 90 frames. A/START can skip
the remaining cinema but **never** skips required saving or verification.

### Commit checkpoint

At frame **265**, when the Ball is fully sealed, the app runs the same
ReviewedTransfer journal and destination-first transfer/recovery routine
from VPT042, using the existing safe single-threaded ProgressSink. During
synchronous FAT operations the closed Ball stays onscreen; every safe I/O
chunk can refresh a red/white sealed Ball with energy rings and visual pulses.
This is not concurrent writing. Individual filesystem calls may hold one
frame until they return.

Before the journal is written, the original sprite is condensed into an
**800-byte read-only silhouette buffer**. The closed Ball's glowing circular
window displays this actual Pokémon silhouette through the effect. Progress
frames draw the tiny buffer and software primitives without reopening sprites
or save files while storage writes are underway.

The `commitTransporter()` return value now explicitly signals verified
completion, rather than inferring success from the presence of a journal.
For multi-Pokémon transfers, the **entire reviewed batch is saved atomically at
the first sealed-Ball checkpoint**; later individual animations are visual
presentations of that same successfully committed batch, not separate writes.

If the actual transaction fails, immediately stop the animation and display
an actionable error or guarded recovery screen. The new sprite must not be
revealed and the final success screen must not be shown.

The success screen remains `Transfer Complete!` with `Continue (A)`, which
archives the verified journal before returning Home.

## Safety/regression tests

- `test_transport_visual.cpp` checks every timeline transition and all
  opening/closing boundaries, including a completely closed Ball at commit.
- `test_transporter_ui.cpp` asserts that original saves are unchanged before
  frame 265; exactly at the checkpoint they are committed and inspected; the
  destination artwork only appears after verified completion, and the entire
  cinematic finishes with the existing success and archive flow.
- Existing interruption/recovery, destination-first journal, FAT simulation,
  PKHeX legality, and old-UI/preload tests remain enabled.
- The private ELF gate checks VPT043 identity and visible message markers, and
  rejects the old `Writing journal...` overlay.

## Build on the owner's CerejaBook (Git Bash)

```bash
cd /g/GITHUB/PKTOOLTRANSPORTER/PKTool

git fetch origin "+refs/heads/dev/vpt043-ball-transformation-timing:refs/heads/dev/vpt043-ball-transformation-timing"
git switch dev/vpt043-ball-transformation-timing
test "$(git branch --show-current)" = "dev/vpt043-ball-transformation-timing" || exit 1

export DEVKITPRO=/c/devkitPro
export DEVKITARM=$DEVKITPRO/devkitARM
export PATH="$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH"
export VPT_SPRITES_FETCHER=curl

bash experiments/pccs/build_private_candidate.sh \
  /g/GITHUB/PKTOOLTRANSPORTER/VPT043-Ball-Timing-DSi.nds
```

The private build script refuses to overwrite an existing ROM. Choose an
unused filename when rerunning it. This is a PCCS-linked **private test
candidate**; neither CI nor a public release may publish it while PCCS
redistribution/licensing remains unresolved.

## DSi acceptance test

Use disposable backups of GB/GBC and GBA saves. Validate one Pokémon, a batch
of ten, and the A/START skip path. Watch the lower screen closely: the Ball
must already be open, the original must disappear before the cap closes, the
energy effect must coincide with persistence, and the new sprite must emerge
only after verification. Check source removal, destination arrival, and final
Continue (A) return to Home. An intentional broken-save scenario must refuse
success and must not bypass recovery.

# VPT041 — Seamless Transporter Completion (private DSi test)

## Principle

The PKTool Transporter should feel like a finished Pokémon application, not a
debugging or save-maintenance utility. Internal transaction details stay hidden
during ordinary transfers. Player-facing transitions are limited to the link
animation, verified completion, and **Continue (A)**.

## User flow

1. Select original save, Pokémon, destination, and destination slots.
2. Review/approve the transfer and run the link-cable animation.
3. When the animation ends naturally **or** the player skips with A/START,
   commit in the *same update frame*. Do not create a pending UI frame or draw
   a `Writing journal...` overlay.
4. Only after both saves have been persisted and inspected as complete, show
   `Transfer Complete!`, the transferred Pokémon and `Continue`.
5. A/touch on Continue archives the immutable transaction and returns Home.
   B/X/START do not accidentally acknowledge/archive the transfer.

Safety invariant: journal creation, write ordering, readback verification,
original sidecars, archive, post-crash recovery and conflicting-file locks are
still mandatory. A transfer must never be reported as complete if validation
fails. Recovery UI presents actionable, player-friendly instructions and
preserves the technical state internally.

## Preserved from VPT040

- No long blank/white initial frame beyond the necessary platform start.
- Home startup catalog and bounded save/image preload.
- Current Unova menus from the very first source save.
- Existing selection, conversion, validation and repair logic unchanged.

## Verification

The host UI test `experiments/pccs/test_transporter_ui.cpp` checks both:
- A-pressed animation skip transitions directly to verified completion in
  the same App::update call.
- Natural animation timeout transitions directly to verified completion.

The private build gate additionally rejects ELF images containing
`Writing journal...` or the old archive instruction, while requiring a
VPT041 identity and the new success text.

### Private DSi build (Git Bash)

```bash
cd /g/GITHUB/PKTOOLTRANSPORTER/PKTool
git fetch origin dev/vpt041-seamless-completion
git switch dev/vpt041-seamless-completion 2>/dev/null || \
  git switch -c dev/vpt041-seamless-completion --track origin/dev/vpt041-seamless-completion
git pull --ff-only origin dev/vpt041-seamless-completion

export DEVKITPRO=/c/devkitPro
export DEVKITARM=$DEVKITPRO/devkitARM
export PATH="$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH"
export VPT_SPRITES_FETCHER=curl

bash experiments/pccs/build_private_candidate.sh \
  /g/GITHUB/PKTOOLTRANSPORTER/VPT041-Seamless-DSi.nds
```

The script deliberately refuses to overwrite an existing output. Use a
fresh file name or safely rename the previous file. Builds package only
committed source and remain private pending PCCS license clarification.

### Hardware acceptance checklist

- Boot on DSi with no VPT040 preload/UI regression.
- Select Crystal → Ruby, Gold → Sapphire and a batch → Emerald.
- Let one transfer animation finish naturally: the *next* screen must be
  `Transfer Complete!`, never `Writing journal...`.
- Skip one transfer with A: the same direct completion behavior.
- Confirm Pokémon removed from origin and added to destination.
- A on completion returns Home; no unintended extra confirmation.
- B/X/START on completed screen do not archive or leave it.
- Restart during a safely recoverable journal state (disposable test saves)
  and confirm the recovery guard remains functional.

No real-hardware validation is implied by a source commit or the public CI.

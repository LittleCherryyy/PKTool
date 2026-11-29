# VPT042 — Dynamic Transfer Ball (private DSi build)

## Player-facing goal

The Transporter should play like a polished Nintendo DS Pokémon application,
with no journal, directory, save verification or file-operation screens.
The final card remains **Transfer Complete! / Continue (A)**, and is rendered
only after both save images have been durably written and checked.

## Animation design

- The origin and destination consoles remain in their established game-specific
  visual editions (DMG / purple GBC, purple GBA / GBA SP).
- One continuous cable passes through the new *special Transfer Ball*.
- Original-generation artwork travels out of its source game, enters the Ball,
  and the upper and lower shells close around it.
- The Ball flashes, then opens with the destination-generation artwork,
  which travels along the second cable half.
- Both screens use the same visual centre and consistent relative sprite sizes.
- After the cinematic concludes, a special Ball heartbeat occupies the screen
  while journal preparation, destination-first writes, source writes, verification
  and recovery finish. No intermediate technical progress UI appears.

## ARM9 constraints and safety

The DS's UI and FAT writes share one thread. There is **no separate writer**.
The preexisting transaction stays synchronous. The optional `ProgressSink`
runs only after individual journal/write or verification I/O chunks, and does
not scan input, open files, touch a save, start another thread or change the
journal state machine. During a long individual filesystem call the currently
displayed frame remains visible, then animation resumes at the next safe
heartbeat. This avoids lying about true parallel animation.

A private DSi build passes `Config::transferFrame` from the platform layer.
The heartbeat renders a primitive-only animation, without sprites/NitroFS
reads, and performs one VBlank/VRAM presentation. Desktop hosts can omit
the callback, with identical transaction results.

The completion screen still requires a verified `StartupState::Completed`,
and `Continue (A)` still archives the transaction before returning to Home.
On failure the user sees safe actionable guidance; no fabricated success.
An interrupted session retains its original recovery protection.

## Build and verification

Private build from branch `dev/vpt042-dynamic-transfer`:
```bash
cd /g/GITHUB/PKTOOLTRANSPORTER/PKTool
git fetch origin "+refs/heads/dev/vpt042-dynamic-transfer:refs/heads/dev/vpt042-dynamic-transfer"
git switch dev/vpt042-dynamic-transfer
export DEVKITPRO=/c/devkitPro
export DEVKITARM=$DEVKITPRO/devkitARM
export PATH="$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH"
export VPT_SPRITES_FETCHER=curl
bash experiments/pccs/build_private_candidate.sh \
  /g/GITHUB/PKTOOLTRANSPORTER/VPT042-Dynamic-DSi.nds
```

Never overwrite a previous `.nds`; the private script refuses existing
destinations. The PCCS-linked build must remain private pending license review.
Public CI builds a base app and tests sources; **it is not a substitute for the
private PCCS-linked Transporter `.nds`**.

Test on disposable copies of Crystal → Ruby and Gold → Emerald saves:

1. Confirm initial scan, cache, and Unova menus are still correct (VPT040).
2. Watch the entire cable animation: the old sprite enters an opening ball,
   which closes, flashes, and opens with the destination-game sprite.
3. Test short and batch transfers. The special Ball keeps pulsing through the
   hidden save work. Final confirmation should be instantaneous after writing.
4. Press A to skip and verify it also uses the animated hold, then confirms.
5. Confirm source Pokémon removed and destination Pokémon added; continue with
   A returns to Home with no journal overlay.
6. Test error/restart scenarios on *disposable copies* only. A changed save
   cannot yield a false success, and crash recovery retains the archive guard.

Synthetic host tests include heartbeat rendering during a write, exact
journal/recovery tests, conversion tests and prior UI regression checks.
Real DSi timing and animation smoothness still require hardware acceptance.

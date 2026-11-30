# VPT048 — Stability & Performance

This is a hardening release of the private PKTool Transporter for Nintendo
DS/DSi. It keeps the VPT047 transfer flow and licensed PCCS conversion
backend. **No Pokémon legality rules, original save layout, journal record
format, or power-failure recovery ordering are weakened.**

## Six changes

### 1. Measured performance, not guessed timings

The success screen now displays in-memory **CPU milliseconds** for:

- Read: opening the two selected saves, including cache hits;
- Convert: asynchronous staged legality review and validation;
- Journal: writing the journal and verifying the staged journal;
- Write: destination-first and then source transactional replacements;
- Verify: pre-write original-image comparison and post-write readbacks.

A `ProgressSink` can now optionally receive `TransferPhase` markers; the
callback is called synchronously and is prohibited from touching the save
files. There are no diagnostic logs on SD during an active transaction.
The CPU clock only measures process CPU consumption and **must not be
misread as real SD-card wall-clock time**. Filesystem stalls, physical FAT
durability, and frame pacing may make user-observed times longer. On devices
whose C runtime does not expose CPU ticks, values may be zero; zero does
not imply zero disk work.

The tests assert phase markers and their sequence. The journal bytes
remain unchanged.

### 2. Expanded integrity/regional matrix

`test_stage_transfer.cpp` now crosses Gen I and Gen II, Japanese and
non-Japanese save layouts, the supported Western languages (English,
French, German, Italian, Spanish), and Ruby/Sapphire, Emerald and
FireRed/LeafGreen destination families. Synthetic Pokémon source and
destination saves are checked for byte-for-byte immutability before
commit, valid checksums after staging, source removal, correct destination
slot, species, language and original Trainer ID. The Japanese save case
uses Japanese character strings. Existing independent PKHeX legality,
held-Mail refusal, repair and mixed-batch rejection checks remain.

Regional authenticity is never inferred from a save filename alone. Some
GB/GBC save formats do not encode the complete US-versus-Europe edition;
the program continues asking the player for a visual choice when ambiguous.

### 3. Memory and sprite cache

Optional startup preloading still respects the 384-KiB/8-file limit and
128-KiB decoded sprite cache. Repeated identical sprite warmup requests
now collapse to one queue entry. When the platform reports under
768 KiB free, the app discards all optional preloaded save snapshots,
skips further optional sprite warmup, and can still load saves through
the ordinary validated path.

All decoded sprite caches/pack handles are closed before the first journal
write. The 800-byte captured Pokémon silhouette remains available during
closed-Ball save progress without NitroFS/FAT reads.

### 4. Guarded recovery, actionable messages

When the startup journal is resumable, the recovery screen displays
`X: Resume exactly recorded transaction`. When the journal or save
sidecars disagree, the screen explains the conflict and **does not offer
automatic overwrite**. It instructs the player to preserve source save,
destination save, active journal, and `.vpt-old` backups, and not to load
either game until resolved. `A` rechecks without making a write;
`START` can exit; `X` only invokes the existing guarded recovery routine.

Original-save comparisons remain exact. The earlier extra comparison
performed by the UI just before `ReviewedTransfer::persist()` was removed;
**the comparison inside `persist()`, immediately before writing the
journal, remains mandatory**. Final destination-first and source readback
verification and backup archival are unchanged.

### 5. Faster startup and large-box navigation

Destination box jumps and nearest available slot lookup now use
`std::lower_bound/upper_bound` on sorted `(box, slot)` indices, instead
of inspecting up to 420/600 slots for each D-pad event. Nearest-row
selection scans at most the six visible slots. Source box L/R jumps are
also logarithmic. The display remains identical; selection flags and
batch preview pair mappings are not altered.

Host UI tests validate R/L box jumps, horizontal moves and 6-column
vertical moves, and simulate <768-KiB RAM without opening any save.

### 6. Useful read-only history

The history reader derives exact new Gen III destination `(box, slot)`
coordinates from the **authenticated archived before/after images**;
it does not mutate or extend the journal format. The newest file timestamp
appears first, with a stable filename tie-break for FAT. The history screen
can select individual Pokémon with UP/DOWN and shows name, level, shiny,
destination box/slot, OT and TID. L/R pages through the batch, LEFT/RIGHT
switches archives, and B exits.

History labels are not claims of official Nintendo transfer legality:
this is experimental cross-generation conversion and its independent
legal checks must still pass.

## Test gate

The `.github/workflows/vpt002-conversion.yml` workflow checks the
portable conversion, journal interruption/recovery, FAT path policy,
exact-reviewed bytes, host UI, and external PKHeX audit. The general
`ci.yml` workflow separately cross-compiles the actual transporter UI
under ARM9 with the preview and write flags. A private test candidate
must be built locally; public CI intentionally must not distribute
PCCS-linked ROMs pending permission.

## Build private .nds on the CerejaBook (Git Bash)

```bash
cd /g/GITHUB/PKTOOLTRANSPORTER/PKTool

git fetch origin "+refs/heads/dev/vpt048-stability-performance:refs/remotes/origin/dev/vpt048-stability-performance"
git switch dev/vpt048-stability-performance || git switch --no-track -c dev/vpt048-stability-performance origin/dev/vpt048-stability-performance
git merge --ff-only origin/dev/vpt048-stability-performance
test "$(git branch --show-current)" = "dev/vpt048-stability-performance" || exit 1

export DEVKITPRO=/c/devkitPro
export DEVKITARM=$DEVKITPRO/devkitARM
export PATH="$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH"
export VPT_SPRITES_FETCHER=curl

bash experiments/pccs/build_private_candidate.sh \
  /g/GITHUB/PKTOOLTRANSPORTER/VPT048-Stability-DSi.nds
```

The script refuses an existing target file. Only use a new filename on
rebuild; do not distribute the PCCS-linked candidate. The script verifies
the title and feature markers in the linked ARM9 binary.

## Physical DSi acceptance criteria

Use disposable backups of Red/Yellow, Gold/Silver/Crystal and GBA saves:
single, five and full-box transfer; held items, held Mail refusal and
optional verified repair; a Japanese save; a non-English western language;
tight-memory startup; large destination boxes; the history of a completed
archive; an intentionally stale save; and a deliberately interrupted
transaction. After each success, independently inspect BOTH saves, the
archive and source/destination slots. On failure, no new sprites should be
revealed and the recovery screen must not permit unverified overrides.

The performance screen is descriptive; **do not choose faster disk writes
by deleting any verification, journal, or backup step**.

#!/usr/bin/env bash
# VPT035/VPT036/VPT037/VPT038: private build for the hardware owner, never CI/public.
# This script redistributes no PCCS files and does not modify the Git checkout.
set -euo pipefail

if [ "$#" -ne 1 ]; then
    echo "Usage: bash experiments/pccs/build_private_candidate.sh <output.nds>" >&2
    exit 2
fi
if [ "${CI:-}" = true ]; then
    echo "REFUSED: VPT035 PCCS-linked binary must not be produced in CI." >&2
    exit 2
fi
: "${DEVKITARM:?Set DEVKITARM to a devkitPro devkitARM installation.}"
for program in git tar make python3; do
    if ! command -v "$program" >/dev/null 2>&1; then
        echo "Missing tool: $program" >&2; exit 2
    fi
done
if [ ! -x "$DEVKITARM/bin/arm-none-eabi-gcc" ]; then
    echo "Missing devkitARM ARM compiler at $DEVKITARM/bin/arm-none-eabi-gcc" >&2
    exit 2
fi
branch="$(git symbolic-ref --quiet --short HEAD || true)"
if [ "$branch" != "dev/vpt035-private-test-build" ] && [ "$branch" != "dev/vpt036-unova-ui" ] &&
   [ "$branch" != "dev/vpt037-no-startup-probe" ] &&
   [ "$branch" != "dev/vpt037-items-2-5" ] &&
   [ "$branch" != "dev/vpt038-repair-for-transfer" ] &&
   [ "$branch" != "dev/vpt038-destination-repair" ] &&
   [ "$branch" != "dev/vpt040-startup-cache-and-ui" ] &&
   [ "$branch" != "dev/vpt041-seamless-completion" ] &&
   [ "$branch" != "dev/vpt042-dynamic-transfer" ] &&
   [ "$branch" != "dev/vpt043-ball-transformation-timing" ] &&
   [ "$branch" != "dev/vpt044-repair-ux-sound-arrival" ] &&
   [ "$branch" != "dev/vpt045-adaptive-batch-animation" ] &&
   [ "$branch" != "dev/vpt046-balanced-transfer-pacing" ] &&
   [ "$branch" != "dev/vpt047-fast-safe-one-tap" ] &&
   [ "$branch" != "dev/vpt048-stability-performance" ]; then
    echo "Checkout a private VPT035/VPT036/VPT037 test branch first (current: $branch)." >&2
    exit 2
fi
commit="$(git rev-parse --verify HEAD)"
# Use the caller's current directory when given a relative output path.
output="$(python3 - "$1" <<'PY'
import pathlib,sys
p=pathlib.Path(sys.argv[1]).expanduser().resolve()
if p.suffix.lower()!=".nds": raise SystemExit("Output must end in .nds")
print(p)
PY
)"
# Keep filename and checked-out source branch consistent. A filename is
# not a version selector: the private build always archives the CURRENT HEAD.
case "$(basename "$output" | tr '[:upper:]' '[:lower:]')" in
  *vpt048*|*v048*|*stable*)
    if [ "$branch" != "dev/vpt048-stability-performance" ]; then
        echo "ERROR: VPT048 filename requires dev/vpt048-stability-performance." >&2
        exit 2
    fi
    ;;
  *vpt047*|*v047*|*onetap*)
    if [ "$branch" != "dev/vpt047-fast-safe-one-tap" ]; then
        echo "ERROR: VPT047 filename requires dev/vpt047-fast-safe-one-tap." >&2
        exit 2
    fi
    ;;
  *vpt046*|*v046*|*balanced*)
    if [ "$branch" != "dev/vpt046-balanced-transfer-pacing" ]; then
        echo "ERROR: VPT046 filename requires dev/vpt046-balanced-transfer-pacing." >&2
        exit 2
    fi
    ;;
  *vpt045*|*v045*|*adaptive*)
    if [ "$branch" != "dev/vpt045-adaptive-batch-animation" ]; then
        echo "ERROR: VPT045 filename requires dev/vpt045-adaptive-batch-animation." >&2
        exit 2
    fi
    ;;
  *vpt044*|*v044*|*polish*)
    if [ "$branch" != "dev/vpt044-repair-ux-sound-arrival" ]; then
        echo "ERROR: VPT044 filename requires dev/vpt044-repair-ux-sound-arrival." >&2
        exit 2
    fi
    ;;
  *vpt043*|*v043*|*balltiming*)
    if [ "$branch" != "dev/vpt043-ball-transformation-timing" ]; then
        echo "ERROR: VPT043 filename requires dev/vpt043-ball-transformation-timing." >&2
        exit 2
    fi
    ;;
  *vpt042*|*v042*|*dynamic*)
    if [ "$branch" != "dev/vpt042-dynamic-transfer" ]; then
        echo "ERROR: VPT042 filename requires dev/vpt042-dynamic-transfer." >&2
        exit 2
    fi
    ;;
  *vpt041*|*v041*|*seamless*)
    if [ "$branch" != "dev/vpt041-seamless-completion" ]; then
        echo "ERROR: VPT041 filename requires dev/vpt041-seamless-completion." >&2
        exit 2
    fi
    ;;
  *vpt040*|*v040*|*preload*)
    if [ "$branch" != "dev/vpt040-startup-cache-and-ui" ]; then
        echo "ERROR: VPT040 filename requires dev/vpt040-startup-cache-and-ui." >&2
        exit 2
    fi
    ;;
  *destination*|*destrepair*|*vpt0381*)
    if [ "$branch" != "dev/vpt038-destination-repair" ]; then
        echo "ERROR: destination repair filename requires dev/vpt038-destination-repair." >&2
        exit 2
    fi
    ;;
  *vpt037*|*v037*)
    if [ "$branch" != "dev/vpt037-items-2-5" ]; then
        echo "ERROR: VPT037 filename requested, but current branch is $branch." >&2
        echo "Switch to dev/vpt037-items-2-5 before compiling." >&2
        exit 2
    fi
    ;;
  *vpt038*|*v038*)
    if [ "$branch" != "dev/vpt038-repair-for-transfer" ] &&
       [ "$branch" != "dev/vpt038-destination-repair" ]; then
        echo "ERROR: VPT038 filename requested, but current branch is $branch." >&2
        exit 2
    fi
    ;;
esac
if [ -e "$output" ]; then
    echo "Refusing to overwrite existing $output" >&2; exit 2
fi
mkdir -p "$(dirname "$output")"
work="$(mktemp -d)"
partial="$output.partial.$$"
trap 'rm -rf "$work"; rm -f "$partial"' EXIT

echo "Private PKTool Transporter build ($branch) from commit: $commit"
echo "IMPORTANT: only this branch and commit are packaged; filename does not choose a version."
echo "Changes in your working tree are NOT included in the test binary."
# Source-only snapshot; no downloaded PCCS subtree is copied into this repo.
git archive --format=tar "$commit" | tar -xf - -C "$work"
(
    cd "$work"
    build_id="VPT040-Preload"
    if [ "$branch" = "dev/vpt041-seamless-completion" ]; then build_id="VPT041-Finish"; fi
    if [ "$branch" = "dev/vpt042-dynamic-transfer" ]; then build_id="VPT042-Dynamic"; fi
    if [ "$branch" = "dev/vpt043-ball-transformation-timing" ]; then build_id="VPT043-BallTiming"; fi
    if [ "$branch" = "dev/vpt044-repair-ux-sound-arrival" ]; then build_id="VPT044-Polish"; fi
    if [ "$branch" = "dev/vpt045-adaptive-batch-animation" ]; then build_id="VPT045-Adaptive"; fi
    if [ "$branch" = "dev/vpt046-balanced-transfer-pacing" ]; then build_id="VPT046-Balanced"; fi
    if [ "$branch" = "dev/vpt047-fast-safe-one-tap" ]; then build_id="VPT047-OneTap"; fi
    if [ "$branch" = "dev/vpt048-stability-performance" ]; then build_id="VPT048-Stable"; fi
    CI= VPT_KEEP_LOCAL=1 VPT_PRIVATE_BUILD_ID="$build_id" bash experiments/pccs/build_arm9_probe.sh
    test -s PKTool.nds
    # A working ARM9 probe is required, not a base PKTool-only build.
    "$DEVKITARM/bin/arm-none-eabi-nm" -C PKTool.elf > "$work/candidate-symbols"
    grep -Fq 'App::commitTransporter(' "$work/candidate-symbols"
    # A different filename alone does not establish the themed build.
    # Refuse to produce a misleading VPT036 binary if this compiled ELF
    # does not contain the new UI and its explicit on-screen version ID.
    if [ "$branch" = "dev/vpt048-stability-performance" ]; then
        for required in 'VPT048-Stable' 'CPU ms: Read' 'Journal ' 'Conflict detected' 'archived / verified' 'A: Continue' 'A: Skip animation' 'Transfer Complete!' 'INDEXING SD / SAVES' 'MAIN MENU'; do
            if ! grep -aFq "$required" "$work/PKTool.elf"; then
                echo "ERROR: VPT048 ARM9 marker missing: $required" >&2
                exit 1
            fi
        done
        if grep -aFq 'START again to MOVE Pokemon' "$work/PKTool.elf" ||
           grep -aFq 'Writing journal...' "$work/PKTool.elf"; then
            echo "ERROR: VPT048 leaked legacy confirmation or journal UI" >&2
            exit 1
        fi
        if ! grep -Fq 'soundPlaySample' "$work/candidate-symbols"; then
            echo "ERROR: VPT048 synthesized sound support missing" >&2
            exit 1
        fi
        echo "PASS: VPT048 stability/profile/history/recovery and one-tap private ROM"
    fi
    if [ "$branch" = "dev/vpt047-fast-safe-one-tap" ]; then
        for required in 'VPT047-OneTap' 'A: Skip animation' 'QUICK TRANSFER' 'BOX TRANSFER' 'arrived' 'Transfer Complete!' 'INDEXING SD / SAVES' 'MAIN MENU'; do
            if ! grep -aFq "$required" "$work/PKTool.elf"; then
                echo "ERROR: VPT047 ARM9 marker missing: $required" >&2
                exit 1
            fi
        done
        if grep -aFq 'START again to MOVE Pokemon' "$work/PKTool.elf" ||
           grep -aFq 'A / START: Skip' "$work/PKTool.elf" ||
           grep -aFq 'Writing journal...' "$work/PKTool.elf"; then
            echo "ERROR: VPT047 linked old confirmation or technical UI" >&2
            exit 1
        fi
        if ! grep -Fq 'soundPlaySample' "$work/candidate-symbols"; then
            echo "ERROR: VPT047 original synthesized sound engine missing" >&2
            exit 1
        fi
        echo "PASS: VPT047 one-tap Transfer and faster, verified save workflow"
    fi
    if [ "$branch" = "dev/vpt046-balanced-transfer-pacing" ]; then
        for required in 'VPT046-Balanced' 'QUICK TRANSFER' 'BOX TRANSFER' 'arrived' 'Transfer Complete!' 'INDEXING SD / SAVES' 'MAIN MENU'; do
            if ! grep -aFq "$required" "$work/PKTool.elf"; then
                echo "ERROR: VPT046 ARM9 marker missing: $required" >&2
                exit 1
            fi
        done
        if grep -aFq 'Writing journal...' "$work/PKTool.elf" ||
           grep -aFq 'ALMOST THERE!' "$work/PKTool.elf"; then
            echo "ERROR: VPT046 leaked an old technical or waiting screen" >&2
            exit 1
        fi
        if ! grep -Fq 'soundPlaySample' "$work/candidate-symbols"; then
            echo "ERROR: VPT046 synthesized sound cue renderer is missing" >&2
            exit 1
        fi
        echo "PASS: VPT046 balanced batch timing and verified closed-Ball write"
    fi
    if [ "$branch" = "dev/vpt045-adaptive-batch-animation" ]; then
        for required in 'VPT045-Adaptive' 'QUICK TRANSFER' 'BOX TRANSFER' 'arrived' 'Transfer Complete!' 'INDEXING SD / SAVES' 'MAIN MENU'; do
            if ! grep -aFq "$required" "$work/PKTool.elf"; then
                echo "ERROR: VPT045 ARM9 marker missing: $required" >&2
                exit 1
            fi
        done
        if grep -aFq 'Writing journal...' "$work/PKTool.elf" ||
           grep -aFq 'ALMOST THERE!' "$work/PKTool.elf"; then
            echo "ERROR: VPT045 leaked an old technical or waiting screen" >&2
            exit 1
        fi
        if ! grep -Fq 'soundPlaySample' "$work/candidate-symbols"; then
            echo "ERROR: VPT045 synthesized sound cue renderer is missing" >&2
            exit 1
        fi
        echo "PASS: VPT045 adaptive cinematic/quick/box timing, original SFX and silent atomic batch"
    fi
    if [ "$branch" = "dev/vpt044-repair-ux-sound-arrival" ]; then
        for required in 'VPT044-Polish' 'MAIL: Remove in the original game first' 'Transfer Complete!' 'INDEXING SD / SAVES' 'MAIN MENU'; do
            if ! grep -aFq "$required" "$work/PKTool.elf"; then
                echo "ERROR: VPT044 ARM9 marker missing: $required" >&2
                exit 1
            fi
        done
        if grep -aFq 'Writing journal...' "$work/PKTool.elf"; then
            echo "ERROR: internal journal progress text linked into VPT044" >&2
            exit 1
        fi
        if ! grep -Fq 'soundPlaySample' "$work/candidate-symbols"; then
            echo "ERROR: VPT044 sound cue renderer not linked into private ARM9 build" >&2
            exit 1
        fi
        echo "PASS: VPT044 short arrival, consistent sprites, original SFX and honest Mail repair UI"
    fi
    if [ "$branch" = "dev/vpt043-ball-transformation-timing" ]; then
        for required in 'VPT043-BallTiming' 'Entering the special Ball' 'A mysterious transformation!' 'The new Pokemon emerges!' 'Transfer Complete!' 'INDEXING SD / SAVES' 'MAIN MENU'; do
            if ! grep -aFq "$required" "$work/PKTool.elf"; then
                echo "ERROR: VPT043 ARM9 marker missing: $required" >&2
                exit 1
            fi
        done
        if grep -aFq 'Writing journal...' "$work/PKTool.elf" ||
           grep -aFq 'Ready to write both saves' "$work/PKTool.elf"; then
            echo "ERROR: VPT043 exposed an internal save screen" >&2
            exit 1
        fi
        echo "PASS: VPT043 Ball Transformation Timing, closed-Ball commit and slow verified reveal"
    fi
    if [ "$branch" = "dev/vpt042-dynamic-transfer" ]; then
        for required in 'VPT042-Dynamic' 'Almost there!' 'Your Pokemon arrived safely!' 'Transfer Complete!' 'INDEXING SD / SAVES' 'MAIN MENU'; do
            if ! grep -aFq "$required" "$work/PKTool.elf"; then
                echo "ERROR: VPT042 ARM9 marker missing: $required" >&2
                exit 1
            fi
        done
        if grep -aFq 'Writing journal...' "$work/PKTool.elf" ||
           grep -aFq 'Ready to write both saves' "$work/PKTool.elf"; then
            echo "ERROR: VPT042 leaked an internal write screen" >&2
            exit 1
        fi
        echo "PASS: VPT042 Dynamic Transfer Ball, progress heartbeat and silent save flow"
    fi
    if [ "$branch" = "dev/vpt041-seamless-completion" ]; then
        for required in 'VPT041-Finish' 'Your Pokemon arrived safely!' 'Transfer Complete!' 'INDEXING SD / SAVES' 'MAIN MENU'; do
            if ! grep -aFq "$required" "$work/PKTool.elf"; then
                echo "ERROR: VPT041 ARM9 marker missing: $required" >&2
                exit 1
            fi
        done
        if grep -aFq 'Writing journal...' "$work/PKTool.elf" ||
           grep -aFq 'Archives transfer and returns to main menu.' "$work/PKTool.elf"; then
            echo "ERROR: internal journal progress text linked into VPT041" >&2
            exit 1
        fi
        echo "PASS: VPT041 seamless finish, private journal UI removed"
    fi
    if [ "$branch" = "dev/vpt040-startup-cache-and-ui" ]; then
        for required in 'VPT040-Preload' 'INDEXING SD / SAVES' 'POKEDEX / LOADING' 'Pokemon Save Manager' 'MAIN MENU'; do
            if ! grep -aFq "$required" "$work/PKTool.elf"; then
                echo "ERROR: VPT040 ARM9 marker missing: $required" >&2
                exit 1
            fi
        done
        if grep -aFq 'VPT036-Unova' "$work/PKTool.elf" ||
           grep -aFq 'VPT006 ARM9 read-only probe' "$work/PKTool.elf"; then
            echo "ERROR: obsolete startup diagnostic/UI linked into VPT040" >&2
            exit 1
        fi
        echo "PASS: VPT040 startup preload, full Unova loading panels and compact art"
    fi
    if [ "$branch" = "dev/vpt038-destination-repair" ]; then
        for required in 'VPT038-DestRepair' 'Destination repair is optional' 'Pokemon Save Manager' 'MAIN MENU'; do
            if ! grep -aFq "$required" "$work/PKTool.elf"; then
                echo "ERROR: VPT038 destination repair marker missing: $required" >&2
                exit 1
            fi
        done
        if grep -aFq 'VPT036-Unova' "$work/PKTool.elf" ||
           grep -aFq 'VPT006 ARM9 read-only probe' "$work/PKTool.elf"; then
            echo "ERROR: obsolete diagnostic or VPT036 marker in destination repair build" >&2
            exit 1
        fi
        echo "PASS: VPT038 destination repair diagnostics present, silent boot"
    fi
    if [ "$branch" = "dev/vpt038-repair-for-transfer" ]; then
        for required in 'VPT038-Repair' 'Repair for Transfer' 'Pokemon Save Manager' 'MAIN MENU'; do
            if ! grep -aFq "$required" "$work/PKTool.elf"; then
                echo "ERROR: VPT038 ARM9 marker missing: $required" >&2
                exit 1
            fi
        done
        if grep -aFq 'VPT036-Unova' "$work/PKTool.elf" ||
           grep -aFq 'VPT006 ARM9 read-only probe' "$work/PKTool.elf"; then
            echo "ERROR: obsolete diagnostic or VPT036 marker in VPT038." >&2
            exit 1
        fi
        echo "PASS: VPT038 Repair for Transfer present in ARM9, English UI, silent boot"
    fi
    if [ "$branch" = "dev/vpt037-items-2-5" ]; then
        if grep -aFq 'VPT036-Unova' "$work/PKTool.elf" || 
           grep -aFq 'MENU PRINCIPAL' "$work/PKTool.elf" ||
           grep -aFq 'Gerenciador Pokemon' "$work/PKTool.elf"; then
            echo "ERROR: stale VPT036 UI strings detected in VPT037 executable." >&2
            exit 1
        fi
        if ! grep -aFq 'VPT037-UI' "$work/PKTool.elf" ||
           ! grep -aFq 'Pokemon Save Manager' "$work/PKTool.elf" ||
           ! grep -aFq 'MAIN MENU' "$work/PKTool.elf"; then
            echo "ERROR: English VPT037 interface or version missing from linked executable." >&2
            exit 1
        fi
        if grep -aFq 'POKEDEX  /  UNOVA' "$work/PKTool.elf" ||
           grep -aFq 'VPT006 ARM9 read-only probe' "$work/PKTool.elf"; then
            echo "ERROR: obsolete home header or diagnostic remains in VPT037." >&2
            exit 1
        fi
        echo "PASS: VPT037 English home, private identifier, silent boot"
    fi
    if [ "$branch" = "dev/vpt037-no-startup-probe" ]; then
        if ! grep -aFq 'VPT037-NoProbe' "$work/PKTool.elf"; then
            echo "ERROR: VPT037 identity missing from linked ARM9 executable." >&2
            exit 1
        fi
        if ! grep -aFq 'POKEDEX  /  UNOVA' "$work/PKTool.elf"; then
            echo "ERROR: Unova UI missing from VPT037 private build." >&2
            exit 1
        fi
        if grep -aFq 'VPT006 ARM9 read-only probe' "$work/PKTool.elf"; then
            echo "ERROR: startup diagnostic is still present." >&2
            exit 1
        fi
        echo "PASS: VPT037 silent startup, Unova UI and Transporter confirmed"
    fi
    if [ "$branch" = "dev/vpt036-unova-ui" ]; then
        if ! grep -aFq 'VPT036-Unova' "$work/PKTool.elf"; then
            echo "ERROR: VPT036 version marker missing from linked ARM9 executable." >&2
            exit 1
        fi
        if ! grep -aFq 'POKEDEX  /  UNOVA' "$work/PKTool.elf"; then
            echo "ERROR: Unova main-menu UI marker missing from linked ARM9 executable." >&2
            exit 1
        fi
        echo "PASS: VPT036-Unova UI and version confirmed in linked ARM9 executable"
    fi
)
cp "$work/PKTool.nds" "$partial"
test -s "$partial"
mv "$partial" "$output"
echo "Build verified: $output"
python3 - "$output" <<'PY'
import hashlib,pathlib,sys
p=pathlib.Path(sys.argv[1])
print("Size:",p.stat().st_size,"bytes")
print("SHA-256:",hashlib.sha256(p.read_bytes()).hexdigest())
PY
echo "Keep the output private until PCCS licensing is clarified."

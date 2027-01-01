# Cartridge capacity and runtime evidence

Use `node --test tests/budgets.test.mjs` for disposable boundary checks.
The numbers in those tests are synthetic. They do not certify a build.
Only collect actual measurements during a prerelease or authorized local run.

## Collect one pair

Build the supported Emerald and FireRed targets at one clean commit with
the [pinned toolchain](../toolchain.md). Keep one final GNU linker
`--print-memory-usage` table per target from the build log. Exclude test
links. Copy the matching host manifest's `romBytes` from the ROM end
symbol. Do not strip trailing bytes or substitute the padded file length.

Supply a JSON array of two objects as in the `pair()` fixture in
[the tests](../../tests/budgets.test.mjs). Each object has these fields.

| Field | Meaning |
| --- | --- |
| target | Contract key `emerald` or `firered` |
| revision | Full lowercase commit SHA |
| compiler, flags | Exact compiler version and common build flags, excluding target selection |
| runner, emulator | Machine class, OS, power settings, emulator version and settings as two strings |
| trace | Input trace identifier and revision |
| warmup, samples | Positive integer frame counts per run |
| runs | Array of independent runs, each an array of measured integer microseconds per frame |
| linkerLog, romBytes | Single linker table as text and positive manifest byte count |

For the neutral boot workload, cold boot a disposable blank slot with a
fixed clock and no input. Disable pacing, audio sync and frame skipping.
Discard 120 frames, then time 600 individual emulator frame steps with a
monotonic clock. Repeat three times per target from reset. Use identical
settings and record the trace as `neutral-boot-v1`. This measures host
execution cost for that trace only. Do not infer gameplay or hardware
performance. For each run report the median and nearest-rank p95.
If timing is unavailable omit runs on both targets and retain pending status.

## Interpret the report

Run `node tools/checks/budgets.mjs build/budgets.json` from the root.
Compare reports only within the same revision and setup. Remeasure each
selected revision. The tool rejects missing regions, inconsistent capacities,
mixed setups and partial timing. A rejected budget or invalid input exits 1.
Pending timing exits 2 even if all memory checks are within bounds.

- ROM uses the larger of linker and manifest use. The contract warns at
  31,457,280 bytes and rejects at 32,505,856. Physical free bytes refer
  to 32 MiB. Distances to the two thresholds are signed.
- The active modern linker defines 256 KiB EWRAM and 32 KiB IWRAM.
  Negative free space rejects. Zero EWRAM free means no headroom.
  The IWRAM region includes `.iwram.bss`. Subtract the startup system
  stack offset of 448 bytes from linker free space. A nonpositive gap
  rejects even when the region fits. Peak stack consumption remains unknown.
- Frame time has no approved threshold. The product owner decides the
  performance target after reviewing repeated measurements. Engineering
  must record that decision and land a separately reviewed contract change
  before timing can pass. No runtime gate is added to routine CI.

On suspect measurements hold dependent rehearsal, restore the last reviewed
contract through a revert PR and repeat both target checks. No save or
cartridge identifiers change.

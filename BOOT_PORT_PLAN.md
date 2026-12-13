# GX6605s loader recreation — boot-critical port plan & overnight session notes

_Written for: you (project owner), as a working roadmap to continue the recreation._
_Session: autonomous, no live-board testing (loader NOT flashed; box keeps the working `84b47edf`)._

## TL;DR
- The goal: recreate the native **GX6605s-generic (`gen`)** loader from our 2013 `gxloader_20130821` source, instruction-close.
- Diaphora (authoritative, run gen-vs-ours) result: **113–139 of gen's 871 functions match ours (~13–16%)**; the rest diverge. BUT diaphora **underrates** here because csky has **no Hex-Rays decompiler** (proof: `memset` is byte-identical yet scored 0.72). My objdump cross-check finds ~250 with *some* match. True overlap is higher than 16%, but it's still a **large hand-port** of version-drifted + gx6605s-specific + gen-only functions.
- It is **not** from-scratch: the whole loader *structure* exists in our source (arch_init, bootmenu, flash, partition, decompress, commands all present).

## State preserved (nothing lost)
- Source snapshot: `~/snapshots/gxloader_working_YYYYMMDD_HHMM.tgz` on the build box (192.168.1.61).
- `git` initialized in `~/gxloader/gxloader_20130821`; baseline commit = the working arch_init-fixed loader.
- Working loader `84b47edf` (boots to banner + flash + partition table, hangs at `gx_show_logo`) is still flashed on the box and still buildable from the baseline commit.
- Config currently enabled toward gen: `FULLFUNCTION=y, OTA=y, NANDFLASH=y` (adds `command_*`, OTA, NAND drivers; ours grew 201→280 funcs). **Note:** config-match alone did NOT raise the gen match rate — the gap is source-version drift, not config.

## Toolchain / comparison facts
- Toolchain is identical to gen (memset, strcmp byte-identical). Instruction-exact recreation IS achievable.
- Both diaphora exports are processor **mcore64** (consistent) — `gen.sqlite` and `ours.sqlite` in `C:\GXDownloader\boot_file\`.
- **Comparison tool:** `C:\GXDownloader\boot_file\cmp.py` — `py -3.10 cmp.py <ours_funcname> ...` prints ours-vs-gen clean assembly side by side (uses the sqlites + `worklist.json`). This is the per-function diff workhorse.
- Full worklist: `C:\GXDownloader\boot_file\worklist.json` (matched[] with ratios + heuristics, unmatched[]).

## DONE this session (safe, verified-by-build, cannot regress working boot)
- **`run_kernel`: added `icache_flush()`** before the kernel jump (was `dcache_flush` only). gen + redline both flush I-cache; stale I-cache after loading kernel code would crash the kernel. New `icache_flush()` in `board/gx3201/gx3201_api.c` uses `movi r7,0x31; sync; mtcr r7,cr17` (INV counterpart of our working dcache `0x32` CLR). **VERIFY the 0x31 CFR value on HW** — it only runs at kernel handoff (the box never reaches it today), so it can't break the current working boot, but confirm when you test kernel boot. Committed.

## Boot-critical path status (from diaphora + my spot-checks)
Ratios are depressed (no decompiler); "divergence type" is my manual read where I checked.

| function | diaphora | divergence type (verified where noted) | HW-risk | action |
|---|---|---|---|---|
| entry | UNMATCHED | memset(bss)+init calls; gen calls a different init set | low | pair manually, align init sequence |
| loader_init | UNMATCHED | call order differs (we saw this vs redline too) | low | pair manually, align callee order |
| heap_init / qm_malloc_init | 0.63 / 0.99 | near-identical | none | likely trivial |
| uart_init / rtc_init | UNMATCHED | — | MED (MMIO) | pair + diff |
| **arch_init** | 0.50 | **OURS HACK: gx_setup_pll_full_controller gated OUT** (my fix to stop the DDR-clock crash). gen's arch_init sets gx6605s clocks correctly. | **HIGH** | **the real fix for the `gx_show_logo` hang** — port gen's clock/video setup; needs HW test |
| gx_setup_pll_full_controller | UNMATCHED | gx3201 generic; disables denali_phy DDR clock + switches clk source w/o lock poll → crash on gx6605s | **HIGH** | replace w/ gen's gx6605s version (video/HDMI clocks) |
| gx_setup_pll_mini_controller | 0.72 | stage1 clock; we fixed `apb_clk` here (UART baud) | **HIGH** | diff vs gen, keep apb_clk fix |
| gx6605s_pll_set | 0.32 | reimplemented | **HIGH** | diff + port |
| gx6605s_dto | 0.73 | **gen reimplemented**: takes cached/uncached base-select arg, base 0x30A000+0x24+idx<<2; ours uses precomputed 0xC2809<<2 | **HIGH** | port gen's form |
| gx_setup_sdram_controller / Databahn_* | UNMATCHED | DDR2 port (gx6605s values from Redline bin) | **HIGH** | diff vs gen DDR init |
| gxflash_init | 0.71 | static ops-ptr vs gen's driver-registration list | MED | port if chasing exact |
| **gxflash_getsize** | 0.88 | **near-identical** — only flash_ops struct offset differs (gen `ld (r7,0x28)`, ours `0x2C`) | low* | match flash_ops struct layout |
| gxflash_readdata | 0.71 | — | MED | diff |
| partition_init | UNMATCHED | ours does own flash I/O + CRC rescan; gen = pure in-RAM parser w/ 45-byte entries | MED | big refactor to match gen |
| partition_get/read/printf | 0.67/0.67/0.31 | entry layout differs (offset 16 vs 20, 33 vs 45-byte entries), v2/v4 tables | MED | port table format |
| memsize_parse / create_cmdline | UNMATCHED | string parsing; pure logic | **low (safe)** | **good safe-port candidates** |
| gx_show_logo / gx3201_show_jpeg | UNMATCHED | video/VPU/JPEG/scaler | **HIGH (video)** | port with clock setup; HW test |
| platform_show_logo | 1.00 | identical | none | done |
| vpu_svpu_hdmi_init | 0.64 | video/HDMI init | **HIGH** | port |
| bootmenu | 0.72 | boot menu/timeout | low | diff |
| command_boot / doboot_kernel | 0.52 / — | boot dispatch; doboot simpler in ours | low | align |
| run_kernel | 0.56 | ✅ icache added; gen also uses static cmdline buf + fn-ptr cache calls | low | optional instruction-exact polish |
| decompress / decompress_method / crc32 | 0.70/0.54/0.63 | crc32: gen **generates** CRC table (malloc+compute) vs our static table; pure logic | **low (safe)** | safe-port candidates |

\* "low" HW-risk = pure logic or struct layout; still verify the struct offset doesn't break flash reads.

## The real blocker to a *booting* loader
The box currently hangs at **`gx_show_logo`** because my `arch_init` hack gated out `gx_setup_pll_full_controller` (which crashed by disabling the denali_phy DDR clock). The correct fix is to **port gen's arch_init + video/clock setup** (which handles gx6605s clocks properly) — this is both the boot-unblock AND the HDMI goal. It is HIGH HW-risk and **must be tested on the board**, so I did not attempt it blind tonight.

## Recommended execution order (supervised, with HW testing)
1. **Safe pure-logic ports first** (no HW risk, build-verify only): `memsize_parse`, `create_cmdline`, `crc32`, `decompress`/`decompress_method`, string helpers. Climbs match% with zero board risk. Use `cmp.py` to diff, edit C, rebuild, re-diff.
2. **Partition layout** (`partition_init/get/read/printf`): port gen's entry format (45-byte entries, v2/v4). Medium risk (reads flash) — test that it still parses the box's table.
3. **arch_init + gx6605s clock/video** (the blocker): port gen's `gx_setup_pll_full_controller` equivalent + `gx6605s_dto`/`pll_set`. HIGH risk — flash + watch serial each iteration; keep CH341A recovery ready. Success = past `gx_show_logo` + HDMI output.
4. **Flash driver exactness** (`gxflash_*`, `sflash_*`, struct offsets) if pursuing 100% instruction-exact.

## Per-function workflow (how to port one)
```
py -3.10 C:\GXDownloader\boot_file\cmp.py <func>      # see ours vs gen assembly
# edit the C in ~/gxloader/gxloader_20130821 on the build box
ssh yee@192.168.1.61 'cd ~/gxloader/gxloader_20130821 && export PATH=$HOME/gxtools_cskyelf/csky-elf/bin:$PATH && rm -f <obj>.o && make'
# re-export ours.sqlite (idat headless) OR objdump the function and eyeball vs gen
# only flash when you have the board + serial + recovery
```
To refresh `ours.sqlite` after edits (for cmp.py): re-run the headless diaphora export (`run_export.py` + `idat` as used this session; command in `ours_exp.log` context).

## Open items / cautions
- `cmp.py` only shows gen-matched functions; UNMATCHED ones need manual gen pairing (find gen's function by its strings/call-graph, then objdump both). Many boot functions are UNMATCHED due to the no-decompiler diaphora handicap, not true absence.
- gen's cache/clock functions use a **runtime-populated function-pointer table** (0x93F607xx) — can't resolve targets statically; trace at runtime or infer from the init code that fills the table.
- Don't trust diaphora ratios as effort estimates — spot-check each with `cmp.py` (memset "0.72" was identical; run_kernel "0.56" was a real diff).

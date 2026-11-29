# Open work

What is unfinished, untested on a console, or known to be wrong, in one place. Update it in the
same commit as the change that adds or settles an item ([`workflow.md`](workflow.md#the-loop-for-a-change)).

## Known problems

| Problem | Evidence | Next step |
| --- | --- | --- |
| Frame Generation (`frame_generation`, off; `PSGOPHER_FRAMEGEN_MODE`, `_QUALITY`; `ps5/framegen` from Crux2 v1.0.24, `psgopher_framegen` in `interface.cpp`): the module passes Crux2's 337 checks on lavapipe (`ps5/tests/framegen/run-framegen-tests.sh`); PSGopher's wiring (the copies of the last two new pictures, the barriers between Granite's work and the module's, the made picture handed to the presentation) has not run anywhere: no host test drives parallel-rdp's presentation. New pictures are told by a new VI origin, so a game that draws into one framebuffer is never made pictures for; the quick menu and the overlay call `render_frame` too. Its GPU cost at 4x and 8x on the console is not known | this change | the boot log's `video: frame generation works on WxH ...` and `... the game shows a new picture every 2 VI(s); 1 made between each two` lines in a 30 a second game; smoother movement, no flicker or black pictures; `video: frame generation made N pictures between the game's M` when the game closes; GPU Timing's `gpu:` lines for its cost |
| The CPU side fills a VI: 17-20 ms of a 20 ms PAL VI (RSP 7-9 ms, VR4300 and the rest about 9 ms), so NTSC games (16.7 ms) fall short at any factor | boot logs 2026-11-26 (8x now at 100% in a PAL game with Per pixel: [`handover.md`](handover.md#the-8x-fix-2026-11-26-measured-on-the-console)) | the RSP interpreter first, each change through `run-lockstep.sh` ([`perf/interpreter-optimisation-plan.md`](perf/interpreter-optimisation-plan.md)) |
| The front end's remaining defects | [`../frontend-audit/BUGS.md`](../frontend-audit/BUGS.md) (FE-001 to FE-004 and FE-031 fixed, see `CHANGELOG.md`) | in the order of [`../frontend-audit/ROADMAP.md`](../frontend-audit/ROADMAP.md), FE-005 next |
| The USB search uses its whole budget (60,000 entries) at every start | boot logs 2026-11-25 (5.7-34.7 s before the share is searched) | measure which folders take it; skip known non-game folders or search places in parallel |
| The first search of a large share is slow (1,424 ROMs: 55.6 s, headers read over SMB) | boot log 2026-11-25 | later starts read `library.tsv`; measure again before changing anything |
| The boot log does not name the game's ID when it starts | boot log 2026-11-25 | log the header's game code with `starting Gopher64` (needed for [`compatibility.md`](compatibility.md)) |

## Not yet run on a console

| What | Since | How it will show |
| --- | --- | --- |
| RSP Recompiler (`rsp_parallel = recompiler`, off; ParaLLEl-RSP in Parallel's worker, `vendor/parallel-rsp` + `ps5/patches/parallel-rsp/ps5.patch`, glue `psgopher_rsp_jit.cpp`): checked against Gopher64's interpreter in the lockstep harness (the RSP unit test, `PSGOPHER_RSP_JIT_VERIFY=1` task by task, the trace build `PSGOPHER_RSP_TRACE=1` + `PSGOPHER_RSP_JIT_TRACE_TASK=n` instruction by instruction); not run on a console: its code memory (`ps5_exec_allocate`, 32 MiB blocks near the title's code), GNU Lightning on the console and its speed there are unproven. Known differences: vector stores reaching DMEM's last 16 bytes, three undefined opcodes, a task's length counted as one cycle an instruction (Gopher64 pairs scalar and vector ones) | this change | the boot log's `rsp: recompiler` line; `video: RSP in parallel: ... the worker X ms` against Parallel's in the same scene; pictures and sound as with Original; no crash at a game's first task |
| RSP Parallel (`rsp_parallel`, off; `rsp_parallel.rs`, `rdp.rs` `worker_list`/`run_rdp_words`, `interface.cpp` `rdp_process_words`, `rdp_check_rdram_worker`, `rdp_submit_pending`): host-tested in the lockstep harness on `NQ2E` (two probes) and another game from boot (outputs compared with `LOCKSTEP_OUTPUTS`, repeatable run to run, Original still matching the original interpreter); not run on a console, nor with parallel-rdp's real RDRAM tracking (the harness has none), nor with a game that yields a graphics task (its yield waits for the task instead). The boot log's `a VI: RSP` milliseconds count Gopher64's bursts only, not the worker's | this change | the boot log's `rsp: parallel` line and `threads: the RSP's worker`; the speed in a heavy scene against Original (Compare Thread Layouts' way: the same probe); pictures and sound as with Original |
| Thread Layout (`thread_layout`, off; `thread_layout.c`): processor 0 for the emulation thread from its first VI (1 empty), 2-3 for RADV's recording thread (`ps5_title_thread_named`, Crux2's Mesa patch 0002), 4-12 for the rest. Not run on a console; its gain is not measured. A thread the emulation thread starts after its first VI shares processor 0 | this change | the boot log's `threads:` lines at a game's start; the `a VI: CPU` milliseconds with it on and off in the same scene (`NQ2E` probe 2 at 150 MHz: 24-27 ms) |
| Pak per port (`pak_1`..`pak_4`, `PSGOPHER_PAKS`, read in `pif.rs` init) and the quick menu's Swap pak (`psgopher_pak_swap`, taken at player 1's next controller poll as Gopher64's pak hotkey): host-tested (rows, file, variable, the menu's call); not run on a console | this change | Port 1 · Pak at Rumble Pak: the game's rumble option and the DualSense rumbling; Swap pak: the `P1 RumblePak selected` message |
| Idle Thread Skip (`idle_thread = skip`, off by default): `osYieldThread` loops skipped to the next event while libultra's run queue is empty (`cpu_instructions.rs` `check_idle_yield_loop`). Checked in the lockstep harness on `NQ2E` only (frames and sound identical, 5.6 times less host time at 468.75 MHz). On the owner's console (`7a48230`, `NQ2E`): CPU waiting 80-92% at 468.75 MHz where it was 0%, so the loop is skipped; but the game still ran at 71-97% speed with 14-24 ms of host work a VI, twice the 125 MHz run's at the same game frame rate (RSP about 6 ms against 3). The harness' demo (no input) shows no such growth (4% more instructions at 468.75 than at 125 MHz); a save state from play is needed to find it | this change | the boot log's `video: emulated time:` line: CPU waiting near 0% with Run and most of the frame with Skip at a high clock; a steady frame rate at 468.75 MHz where Run stutters |
| 64DD (ported from ares into the patch: `src/device/dd.rs`, `dd/disk.rs`): no real IPL or disk has been run anywhere; 27 tests with synthetic images, a synthetic IPL booted through the real PIF ROM, cartridge games unchanged in lockstep. Seek and buffer timings are ares' approximations; the RTC is not kept between runs; no disk swap; no cartridge-with-disk start in the front end | this change | the boot log's `64dd: IPL ..., disk ...` line at the start; the IPL's screen, then the disk's game; `64dd: ... writes kept in ...` and the `.ddw` growing after the game saves |
| Romhack patches (`romhack.cpp`): listing, base finding and applying on start, host-tested only | this change | `romhack: ... applied to ...` at the start; `romhack: ... is not listed: ...` for a patch with no base |
| Game Folders (BENCH > Console): the chooser, and a search of only the chosen folders, `/data/psgopher/roms` and the shares; host-tested only. Made after a report of 2026-11-27 (no games found on a USB drive; its log ended before the search reported, so that cause is not known) | this change | the boot log's `library: N game(s) found in X s` after a folder on the USB drive is chosen and the chooser closed; RACK lists that folder's games, and only the chosen places' |
| Keep GPU Memory (`keep_gpu_memory`, on by default): a freed GPU block of 16 MiB or more (the 8x upscaled picture's, 75 MiB at 640x480 interlaced) kept for the next of its size instead of given back to the kernel, whose allocations stalled ~3.4 s at picture-mode switches | this change | the boot log: `gpu memory: keep_gpu_memory on: ...` at a game's start; with it on, the minute's `gpu memory: last 60 s: ...` line shows blocks reused and few or none allocated, and no `stall:` at "GPU memory allocation" after each mode has been seen once; with it off, about 60 blocks allocated and given back a second in 640x480 interlaced at 8x and `gpu memory: vkAllocateMemory of 75.0 MiB took N ms` lines for the slow ones |
| The picture options (BENCH > Video: Final Filter with the Sharp Bilinear shader, Downsampling, VI Bilinear, VI Anti-Aliasing, Dither Filter, Divot Filter, Gamma Dither, Deinterlacing, Native-Resolution Texture Rectangles, Crop Overscan) and their new defaults (the owner's): host-checked only (the shader compiles and validates, its math against a CPU reference, the environment variables and rows by tests); not drawn on a console | this change | the boot log's `video: picture:` line at a game's start; the picture at 1x, 4x and 8x with each Final Filter; an interlaced game with Bob and Blend; Downsampling 1/2 at 8x (`video: the picture is ...` shows the size handed to the display); Crop Overscan with the letterbox crop on |
| The picture's sharpness options (BENCH > Video: Final Filter's Bicubic and Lanczos, Post Anti-Aliasing: FXAA, Sharpening: CAS Low/Medium/High; off by default): host-tested only (the SPIR-V compiles and validates; each shader drawn on lavapipe matches a CPU reference: Catmull-Rom and Lanczos enlarging and shrinking, CAS at 0, 0.5 and 1 with a letterbox rectangle, FXAA preset 29 on a staircase; rows and variables by tests). The extra passes, layers and barriers in `interface.cpp` (`psg_post`) have not run on RADV or a console, nor with HDR10 | this change | the boot log's `video: post anti-aliasing ..., sharpening ...` line; the picture with each choice at 1x, 4x and 8x (8x without Downsampling for the shrinking kernels), with HDR10 on and off, with a letterbox (4:3); GPU Timing's `gpu:` lines (`final filter`, `fxaa`, `screen`, `hdr`) for their cost |
| The Expansion Pak row (Auto, On, Off) and `ps5/gamedata/expansion-pak.tsv`: Auto's choice, the per-game override, the log line, the panel's facts and the notice are host-tested with a stand-in config; no console has run it, and whether the 4 listed incompatible cartridges misbehave with 8 MB in Gopher64 is unknown (only one of them is confirmed by two sources, `docs/dev/expansion-pak.md`) | this change | the boot log's `settings: expansion pak ...` line; HOME's Expansion Pak and N64 Memory facts; a required game started with the row Off asks first |
| A game's own settings (a game's page, `/data/psgopher/config/games/<key>.ini`, applied through Gopher64's config and put back; `restore.txt` for a game that did not end): host-tested with a stand-in config, not run on a console. Not yet per game: the profiles, the Game Boy files, the refresh rate, HDR10 | this change | the boot log's `settings: per-game for <key>: ...` and `settings: the global settings are back`; BENCH's markers; the game started with its resolution while another has the global one; a game closed with the console's button and the next start's `settings: a game did not end` line |
| The copy of a share's ROM into the play cache through the write broker (`write_helper`, on by default; OGBox's helper ran on the owner's console in OGBox, PSGopher's use has not yet) | this change | the boot log: `storage: copies through the helper (...)` (or `storage: not through the helper: <why>`) and `library: ... copied from the share (N KiB, by the helper)`; the loader on 9021 free at the first copy (the elevation helper uses it at the start); the file's owner and mode after the broker made it (the title unlinks it at the next copy); a bigger ROM's copy time with the setting on and off (`write_helper = off` in `psgopher.ini`) |
| The cover fixes (pool size, upload checks, RACK, after a game) | `93a4309` (no crash in one session) | covers in HOME after RACK and after a game; no SIGABRT; `about:` lines |
| The two-controller tap | `93a4309` | hold the touch pad with a second controller connected: no quick menu |
| A failed listing keeping the list | `3e13b39` | a share that times out: the list keeps its games (the share woke at once in the run since) |
| Shader compiles on 4 threads; the driver's own thread (at once is removed: it froze at scene changes) | `2ab7c1d` (ran: no change at 8x) | the `video:` line's shading share and speed at 8x with each |
| Per pixel's picture (speed measured: 100% at 8x), with supersampling and after a save state; Original's picture with its shaders made again | `8bc81c2` | the picture at 8x; BENCH → Video → Upscaled memory |
| The freeze watchdog (`stall:` lines) at a game's scene changes; whether the emulation thread's CPU time is readable from another thread | this commit | `stall:` / `stall over:` lines in the boot log |
| The write helper for copied games (`write-broker.elf` on port 9021 at the first copy) | this commit | `storage: copies through the helper` and `copied from the share (N KiB, by the helper)` |
| The updater (no release exists yet: a developer build reports itself as one) | this commit | BENCH > Console > Check for Updates; `update:` lines |
| Probe pictures (the scanout read back at a save) | this commit | `probes: picture WxH written in N ms`; the picker's thumbnails |
| The sandbox helper asked again for four seconds | this commit | `N connection attempt(s) to the payload loader` on a cold start |
| The board's Benchmark (△ on a probe) | `64422ca` | the board's notice; `benchmark window` lines with `state`, `upscale` |
| The core's profiling build (`PSGOPHER_PGO=generate`) | `2423b54` | `pgo:` lines after each game; `.profraw` files in `/data/psgopher/pgo` |
| The configurable hotkeys and their new actions, the quick menu tap switch | `892ab0a` (the `hotkeys:` line has run) | each action in a game with the activator held; `hotkeys:` line at a game's start |
| Binding a profile's input by pressing it, the Transfer Pak's file picker, port controller assignment | `892ab0a` | Profiles and Controllers in BENCH, then a game |
| Cheats applied to a game | `33c8907` | a cheat on, the game started from the board |
| The stats overlay | `33c8907` | the quick menu's Stats overlay in a game (the `video:` and `rdp:` lines have run) |
| The quick menu's reset, and loading a probe from it | `d7010d1` | the quick menu in a game (resume, eject, taking a probe and starting from one on the board have run) |
| 119.88 Hz, variable refresh, HDR10 (off by default) | before the front end | BENCH settings, the boot log's `display:` line |
| The console probe (`probe.txt`) and the benchmark mode (`benchmark.txt`) | the first builds | `probe:` and `bench:` lines ([`performance.md`](performance.md)) |
| parallel-rdp's conformance suites on RADV | — | needs the tool built as a test title ([`compatibility.md`](compatibility.md)) |

## Unfinished

- What Gopher64's desktop GUI sets with file pickers or editors has no place in the front end yet: the
  Transfer Pak's Game Boy ROM and save, input profiles, RetroAchievements and netplay. They stay in
  `config.json` and `retroachievements.json` as Gopher64 keeps them (netplay and RetroAchievements
  also need Tokio's I/O driver: [`architecture.md`](architecture.md) D4, D10).
- The benchmark baseline and the per-game compatibility record ([`performance.md`](performance.md),
  [`compatibility.md`](compatibility.md)).
- Release packaging: notices for every Rust crate and C library linked (OGBox's `rust-licences.py`
  approach), the ZIP and `SHA256SUMS`. Nothing is released; no release without the owner asking.
- The VR4300's recompiler (`PSGOPHER_CPU_JIT=on`, `src/device/cpu_jit.rs`; not in BENCH): exact
  against Gopher64's interpreter, COUNT included, but 7 to 11% slower on the PC (`NQ2E` probe 2, 600
  VIs): a block is entered every 3.7 instructions (each branch, line end and handler that leaves a
  branch state returns to the loop), and that cancels the native code's gain (62% of the
  instructions). Next: superblocks across forward branches and blocks linked without the loop
  (Salsa64's way), with the instruction cache's line check kept at each line crossing; then, as a
  separate mode, Salsa64's timing without cache stalls.
- A host-side benchmark of the core (emulated cycles a second on the PC for a ROM) to compare builds
  without a console.

## Decisions on record

- **RSP stores at the end of DMEM** (upstream behaviour, found by the audit): aligned `ssv`/`slv`/`sdv`
  at 0xFFF/0xFFD/0xFF9 onwards write past DMEM into IMEM instead of wrapping
  (`rsp_su_instructions.rs:1001-1065`). A correctness matter, kept apart from performance work.
- **Interpreters only** (the owner, 2026-11-25): Gopher64's VR4300 and RSP interpreters are a fixed
  requirement; no recompiler or JIT in any form, nor as a roadmap item ([`workflow.md`](workflow.md)
  rule 9). The performance priorities, in order: the 1x-to-2x drop; parallel-rdp's GPU work
  (depth-blending); CPU/GPU synchronisation; the RSP interpreter; the VR4300 interpreter; the
  console's scheduling, memory and compiler options; PGO, benchmarked.
- Covers come from libretro-thumbnails on GitHub, not thumbnails.libretro.com (404 for every N64 name,
  2026-11-25). Descriptions are Wikipedia's summaries, credited on the panel (CC BY-SA).
- The core's network code is blocking `std::net` with rustls; Tokio's sockets and reqwest are not used
  on the console (D4, D18).
- `CLAUDE.md` stays local (gitignored); the agent guidance that is shared is
  [`workflow.md`](workflow.md).

# Open work

What is unfinished, untested on a console, or known to be wrong, in one place. Update it in the
same commit as the change that adds or settles an item ([`workflow.md`](workflow.md#the-loop-for-a-change)).

## Known problems

| Problem | Evidence | Next step |
| --- | --- | --- |
| CPU Recompiler and Fast Recompiler (`cpu_recompiler = exact / fast`, off; `src/device/cpu_jit.rs`, `cpu_jit_fast.rs`): checked in the lockstep harness (Recompiler against Gopher64's interpreter, Fast against its own interpreted mode). Both ran on the console (the owner, 2026-11-29; Fast: `NQ2E` at 60 pictures a second at 187.5 and 250 MHz, the CPU 2-9 ms a VI); Recompiler's speed there against Original is not measured. On the PC the Recompiler is ~9% slower than the interpreter; Fast costs ~17% less an instruction but runs a game as at a higher clock (more instructions a VI), so its gain shows at a clock lowered to the same game speed. Fast does not see the RDP's writes to RDRAM (code is not drawn) nor code written by the RSP's worker before its DMA's check | this change | the boot log's `cpu: recompiler` / `cpu: fast recompiler` line; `a VI: CPU` milliseconds against Original in the same scene; for Fast, the game's speed at a lower clock; no crash at a game's first frames |
| Frame Generation (`frame_generation`, off; `PSGOPHER_FRAMEGEN_MODE`, `_METHOD` (MihawkGen, the default; Optical Flow), `_QUALITY`; `ps5/framegen` from Crux2, `psgopher_framegen` in `interface.cpp`): works on the console (boot logs 2026-11-29: 2,777 pictures made of 2,786 with Optical Flow; MihawkGen reported smooth and clean by the owner, and ran with the rest of v0.0.3's settings). Optical Flow tears things moving in front of others (the harness's renderer on an `NSME` probe); MihawkGen does not. New pictures are told by a new VI origin, so a game that draws into one framebuffer is never made pictures for. MihawkGen's GPU cost at 8x is not measured in milliseconds | v0.0.3 | GPU Timing's `gpu:` lines with it on and off in the same scene |
| The CPU side fills a VI: 17-20 ms of a 20 ms PAL VI (RSP 7-9 ms, VR4300 and the rest about 9 ms), so NTSC games (16.7 ms) fall short at any factor | boot logs 2026-11-26 (8x now at 100% in a PAL game with Per pixel: [`handover.md`](handover.md#the-8x-fix-2026-11-26-measured-on-the-console)) | the RSP interpreter first, each change through `run-lockstep.sh` ([`perf/interpreter-optimisation-plan.md`](perf/interpreter-optimisation-plan.md)) |
| The front end's remaining defects | [`../frontend-audit/BUGS.md`](../frontend-audit/BUGS.md) (FE-001 to FE-004 and FE-031 fixed, see `CHANGELOG.md`) | in the order of [`../frontend-audit/ROADMAP.md`](../frontend-audit/ROADMAP.md), FE-005 next |
| The USB search uses its whole budget (60,000 entries) at every start | boot logs 2026-11-25 (5.7-34.7 s before the share is searched) | measure which folders take it; skip known non-game folders or search places in parallel |
| The first search of a large share is slow (1,424 ROMs: 55.6 s, headers read over SMB) | boot log 2026-11-25 | later starts read `library.tsv`; measure again before changing anything |
| The boot log does not name the game's ID when it starts | boot log 2026-11-25 | log the header's game code with `starting Gopher64` (needed for [`compatibility.md`](compatibility.md)) |

## Not yet run on a console

| What | Since | How it will show |
| --- | --- | --- |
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
| Save Types and Auto Pak: MiSTer Database (`save_types`, `auto_pak`, off; `psgopher_romdb.rs`, `gamedata/mister-n64.tsv`): the lookup is tested on the PC (MD5, the rules' order, the shipped file); no game saved with it on a console. The game page looks up by ID and revision only; a ROM with an MD5 rule of its own gets that one when it starts | 2026-11-30 | a game the database lists as EEPROM 16 Kbit (`NK4E`) saving and loading; the game page's SAVE MEMORY |
| RDP Timing: Detailed (`rdp_timing = detailed`, off; `psg_det_*` in `interface.cpp`): fitted to four 320x240 RGBA16 rectangle measurements; depth, fill, copy, texture loads, syncs and the command delivery are not measured; no VI contention or RDRAM row costs. PC: `NQ2E` 393 of 395 frames in 600 VIs, the RDP 83% of a VI where Accurate gives 49% | 2026-11-30 | the frame rate of a heavy scene against Accurate; the boot log's `rdp: timing detailed` |
| Ignore TLB Exceptions (`ignore_tlb`, off): no romhack that needs it is known here | 2026-11-30 | a romhack that stopped with a TLB exception running past it |
| The GameShark button and Swap pak for players 2-4 (quick menu): host-tested (the menu's calls, the cheats' unit tests) | 2026-11-30 | a cheat with 88/89 codes; another player's pak message |
| The CPU Recompiler's inline links and both recompilers' native MULT/DIV and FPU code; the RSP Recompiler's per-run count; the Fast Recompiler's write gate: exact in the lockstep harness, not measured on a console | 2026-11-30 | `a VI: CPU` milliseconds with CPU Recompiler against Original in the same scene |
| The pins of 2026-12-28 (Gopher64 `b8f9a70ad218`, libsmb2, libnfs, Dear ImGui, the driver's patches 0023 to 0025, Rust 1.103): host tests, the interface's pictures, the frame generation tests, and the lockstep harness with its own ROM and the RSP unit test; no game run through the harness (its ROMs and probes were not at hand), nothing on a console | 2026-12-28 | a game at 8x, its sound, a share's list, updates and covers (TLS: ring, rustls' new default does not build for the PS5) |
| The RSP Recompiler's way out of a loop that polls DMEM: the harness's ROM only; a loop split over two of its code blocks is not seen | 2026-12-25 | a game that stopped with RSP: Recompiler going on |
| Firmware 14.00 to 14.42 (the helpers' start-up code; random load addresses): the helpers' code run on the PC for 30 versions; the same start-up code ran on a 12.40 console in an OGBox test build; no firmware 14 console has run it, in any title. kstuff-ng's issue 142 (14.23, its v1.06): a console that powers off when homebrew starts, not explained | 2026-12-28 | the boot log's `loaded at:`, `sandbox: elevation ok`, fast writes in use |
| The driver's patches 0027 to 0029 (from Cemu-PS5; run on the console in OGBox 1.1.7): the poll's fault shown and gone on the PC; not run with PSGopher. `RADV_PS5_SUBMIT_THREAD=0` submits in place as before | 2026-12-28 | a heavy game at 8x: frame rate, no new stutter or fault; `driver thread started: RADV submit` |

## Unfinished

- What Gopher64's desktop GUI sets with file pickers or editors has no place in the front end yet: the
  Transfer Pak's Game Boy ROM and save, input profiles, RetroAchievements and netplay. They stay in
  `config.json` and `retroachievements.json` as Gopher64 keeps them (netplay and RetroAchievements
  also need Tokio's I/O driver: [`architecture.md`](architecture.md) D4, D10).
- The benchmark baseline and the per-game compatibility record ([`performance.md`](performance.md),
  [`compatibility.md`](compatibility.md)).
- Release packaging: notices for every Rust crate and C library linked (OGBox's `rust-licences.py`
  approach), the ZIP and `SHA256SUMS`. Nothing is released; no release without the owner asking.
- The VR4300's recompilers: Recompiler is exact but ~9% slower than the interpreter on the PC (each
  line's instruction-cache check, and its handlers' calls); Fast is ~17% cheaper an instruction but
  inexact by design. Next for Fast: superblocks across forward branches (Salsa64's), native MULT/DIV
  and FPU arithmetic, a return-address stack for jr; for both, a console measurement.
- RACK as a bookcase (done 2026-11-30, `Frontend::rack`, the mockups in [`mockups/rack/`](mockups/rack/)): left
  to do, the spine's colour from the cover's main hue when one is cached (today the game's own hue; FE-003: no
  cover is asked for to draw a spine), and the panel's box over the game's own probe picture. Its frame time
  with about 200 spines on screen is not measured on a console.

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

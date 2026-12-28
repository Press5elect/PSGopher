# PSGopher changelog

Every change, the newest version first. Games are named by cartridge ID only.

## Unreleased

## v0.0.4 (2026-12-28)

- Fixed: a fault in the graphics driver's waits for the GPU (found in Cemu-PS5, also fixed in OGBox): with one
  thread submitting while another looked how far the GPU was, "finished" could jump far ahead and stay there;
  no wait waited after that, and memory the GPU still read was given away (flicker, broken geometry, a crash).
- Added: firmware 14.20 to 14.42. The two helpers (the console's file system and USB drives; fast writes) ended
  at once on a firmware newer than 14.10. Not run on such a console yet. The boot log says where the title was loaded: at random from
  firmware 14 on.
- Changed: a long wait for the GPU ends sooner after the GPU is done (it slept a millisecond at a time), and
  work is handed to the GPU by a thread of the driver's own, so the emulation thread is not held for it.
- Changed: every source moved to its newest revision (2026-12-28): Gopher64 `b8f9a70ad218`, with a short gap
  between two pieces of a game's sound fading out instead of clicking, its fixes to
  the RSP (vector stores at DMEM's end wrap; an RSP halted during a DMA stays halted; a loop that polls
  memory no longer hangs), to the tracking of what the GPU writes, and its refusal of a save state made
  with the other memory size (the Expansion Pak on or off); libsmb2, libnfs (connections that time out,
  long folders, guest shares, NFSv4), Dear ImGui, Rust nightly 1.103.
- Changed: the graphics driver has the new patches of Crux2 v1.0.25 to v1.0.29: a destroyed buffer's memory is freed
  before a new one is taken, and waited for when there is none left; memory from the top of the pool on
  request, and choices made while a game runs (neither used here).
- Fixed: the RSP Recompiler never left a loop in which the RSP waits for a value the CPU writes to DMEM (the
  game stopped): the task goes on in Gopher64's interpreter after 6,144 rounds. Its SLV, SHV, SFV, SWV and
  STV wrote past DMEM's end into the RSP's program memory: they wrap, as Gopher64's do.
- Changed: **RACK is a bookcase**: wooden shelves filled with the games' box spines (the box's colour by
  region, the game's colour at the top and on its badge, its name down the spine), a card before each
  letter in A-Z order, the chosen spine pulled out; a filter leaves only its games on the shelves, and
  up and down go to the nearest spine on the next shelf.
- Fixed: a game in a `.zip` or `.7z` had no cheats (its page said the header could not be read), and no
  game ID, save memory or lockout chip on its page: the game list now reads the ROM's header from inside
  the archive, only the part it needs (a `.zip`'s directory and the entry's start, a `.7z`'s headers and
  the start of its stream: about 200 KB of an 11 MB `.7z` over a share). Such a game's own settings,
  kept by its file's name until now, move to its header's key the first time it is read.
- Added: **Save Types** (BENCH > Emulation, and per game; Gopher64 by default) and **Auto Pak** (BENCH >
  Controllers; Gopher64 by default): MiSTer Database takes a game's save memory, and a Rumble Pak for a
  game with no Controller Pak, from MiSTer's N64 ROM database (by the ROM's MD5, or its ID and revision);
  Gopher64 knows 44 IDs and gives every other game a 4 Kbit EEPROM and SRAM, so games such as `NK4E`,
  `NX7E` (16 Kbit EEPROM) and `NPHE` (Flash) could not save. The game page shows the facts the game gets.
- Added: **RDP Timing: Detailed** (off): PSGopher's model of the RDP's memory traffic (colour and depth
  reads and writes per 8-pixel span, the start of each span, the syncs), its constants fitted to Thar0's
  measurements of the console (four 320x240 tests within 1%; Accurate counted half the time of a fill
  that reads the picture).
- Added: **Ignore TLB Exceptions** (BENCH > Emulation, per game; off): a load or a store the TLB does not
  map is skipped instead of raising the exception, for romhacks made on emulators that do so.
- Added: the quick menu's **GameShark button** (the cheats' 88 and 89 codes written once a press) and
  **Swap pak** for any player (◄ ►). A cheat with a code type Gopher64 does not know, or a malformed
  line, is refused with a line in the boot log instead of ending the title; a button code no longer
  leaves its condition to the line after it.
- Changed: the CPU Recompiler goes from one compiled line to the next without leaving the code (the
  checks jit_next made, inline), and both recompilers run MULT, DIV and their unsigned and 64-bit forms
  and the FPU's ADD, SUB, MUL, DIV, SQRT, ABS, MOV and NEG as native code (the handler when an input is a
  NaN). The lockstep harness: no divergence from the interpreter in `NQ2E`'s two probes and a game from
  boot; the Fast Recompiler identical to its interpreted mode. On the PC the Recompiler was 11% faster
  than the interpreter in one probe and level in the other (it was 9% slower); the console's figure is
  not known yet.
- Changed: the Fast Recompiler's write tracking costs a locked add only for a page code was compiled
  from; the RSP Recompiler adds a task's count once each straight run of instructions (the same task
  lengths, about 30% less host time in its compiled code).

## v0.0.3 (2026-11-29)

- Added: **Frame Generation Method** (BENCH > Video): **MihawkGen** (Mihawk's trained network, by way of
  Crux2; the default) or Optical Flow (AMD FSR 3's, as before). On a probe of `NSME` with much movement,
  each picture made from the one before and the one after and compared with the real one: MihawkGen
  38.5 dB (22.9 where it moved), Optical Flow 37.4 (21.8), the two mixed 36.8 (19.3); Optical Flow tore
  things moving in front of others (the double images and fragments seen on the console), MihawkGen
  did not. Measured with the lockstep harness's new renderer (`LOCKSTEP_RENDER=1`: parallel-rdp on the
  PC, the game's own pictures from a savestate) and `computefx_test --eval`.
- Changed: Frame Generation shimmers much less: where the two pictures barely differ around a pixel
  and the motion found there is two pixels at most, the pixel is the two mixed where it is, not
  fetched from where the flow's false motion in dither and fine texture puts it (a still textured
  picture with dither noise: 47.3 to 56.2 dB against the two mixed in place, 0.136% to 0.028% of
  values off by more than 4; the moving scenes of the module's test as before, two slightly better).
- Fixed: Frame Generation made nothing on the console (the boot log: `frame generation failed (an
  image view is missing): off`): parallel-rdp's Granite makes no image view for a sampled or storage
  image when the driver has `VK_EXT_descriptor_heap`, as the console's RADV does; the frame
  generation's three images now have views of their own. Its descriptor sets are also asked again
  from a pool four times the size if the first cannot give them, and a failure says why.
- Added: **Frame Generation** (BENCH > Video; off by default) and **Frame Generation Quality**
  (Performance, Balanced, Best): Crux2's frame generation (`ps5/framegen`, from Crux2 v1.0.24:
  AMD FidelityFX SDK 2.3.0's optical flow with Crux2's camera, refine, verdict and composite passes,
  and Crux2's pacer). A game that draws 30 or 20 pictures a second shows each for two or three VIs;
  the repeats are replaced by pictures made between the last two new ones (a new picture: a new VI
  origin). A game at 60 is left as it is; while pictures are made, everything is shown one VI later.
  Crux2's 337 module checks pass on the PC (lavapipe, `ps5/tests/framegen`).
- Changed: Gopher64's pin moved to `a3b1b7402b60` (upstream's game patch, translations); PSGopher's
  patch unchanged.
- Added: **CPU** (BENCH > Emulation, and per game): Original (Gopher64's interpreter, the default),
  **Recompiler** or **Fast Recompiler**. Recompiler (`src/device/cpu_jit.rs`) turns each 32-byte line
  into native code (integer instructions, the loads' and stores' data-cache hits, the FPU's loads and
  stores, branches with their delay slot) entered at any instruction and chained to the next; the
  rest runs through Gopher64's handlers. It gives the interpreter's results cycle for cycle (the
  lockstep harness: `NQ2E`'s two probes, three games from boot, COUNT included), but on the PC it is
  still about 9% slower than the interpreter: the instruction cache has to be looked at on every line.
  Fast Recompiler (`src/device/cpu_jit_fast.rs`) does not emulate the instruction cache (Salsa64's
  way): instructions come from RDRAM, blocks of up to 64 run across lines and jump straight into the
  next (a function's return through a one-entry cache), and a block is checked again when its 4 KB
  page of RDRAM is written. Not Gopher64's timing: a game runs as at a higher clock (`NQ2E`'s probe:
  491 pictures in 600 VIs where Original draws 396). On the PC it costs about 17% less host time an
  instruction than Original's interpreter, and is identical, state for state, to the same mode
  interpreted (`PSGOPHER_CPU_JIT=fastinterp`, the lockstep harness's trace comparison).
- Added: **RSP Recompiler** (BENCH > Emulation > RSP: Original, the default; Parallel; Recompiler):
  Parallel's worker runs each task in ParaLLEl-RSP's recompiled code (upstream ParaLLEl-RSP with GNU
  Lightning, `ps5/tools/fetch-parallel-rsp.sh` and `ps5/patches/parallel-rsp/ps5.patch`). Its DMAs follow
  Gopher64's rules (an 8-byte-aligned address and skip: ParaLLEl-RSP's own differed, found task by
  task), its code is in the console's executable memory (`ps5platform/exec.h`). Checked against
  Gopher64's interpreter: the RSP unit test runs every instruction kind through both (291 kinds, 1.9
  million executions; the same results but for vector stores that reach DMEM's last 16 bytes, which
  Gopher64 writes on into IMEM and ParaLLEl-RSP wraps, and three undefined opcodes), and in the harness
  every task of `NQ2E`'s two probes and of another game from boot ran through both and left the same
  RSP, DMEM, RDRAM and command lists (over 4,500 tasks).
- Changed: RSP Parallel ends a task at its own end again: a task was collected at the last task's
  length, so a shorter one ended late and a game drew fewer frames (301 against 396 in 600 VIs of
  `NQ2E`'s probe); it is now collected at three quarters of the shortest of the last four, and the
  frames are Original's (396, 395).
- Added: **RSP** (BENCH > Emulation, and per game): Original (Gopher64's, the default: the RSP in
  bursts between the VR4300's events, on the emulation thread) or Parallel: each RSP task runs whole
  on a second core while the VR4300 goes on, its DMAs at once, the RDP command lists it starts copied
  and drawn on the emulation thread when the task is collected, the task's end at its start plus its
  RSP and DMA time. A run is the same every time; it is not Gopher64's timing, so a game can play
  differently. In the lockstep harness, emulation took 26% less host time in `NQ2E`'s heaviest probe
  (10.9 to 8.0 ms a VI), 14% in another, 8% in another game from boot, with the frames and sound
  alike (the same number of frame changes within 1%, the same loudness); a task that waits on the
  VR4300 is finished in Gopher64's bursts. Under Thread Layout its worker has processor 4 (5 empty).
- Added: **Compare Thread Layouts** on a probe (the board's probe list, R1): the probe runs six times
  with the speed limiter off, Thread Layout Shared and Cores of Their Own in turn, with the game's
  own settings, and the board shows each layout's speed (each run's `benchmark window` line in the
  boot log). `layout both` in `benchmark.txt` does the same for benchmark mode.
- Added: **Thread Layout** (BENCH > Video, off): Cores of Their Own keeps the emulation thread (the
  VR4300, the RSP and parallel-rdp's command processing) on a core of its own with the core's second
  hardware thread empty, the graphics driver's recording thread on another core and the title's
  other threads on the rest, as Crux2 does. PSGopher pinned no thread, so the emulation thread could
  share its core with the driver's recording thread, which spins for work between batches (Crux2's
  finding: a Zen 2 core running two threads splits its queues between them).
- Added: **Pak** for each port (BENCH > Controllers, and per game): Auto (Gopher64's: a Controller Pak,
  the Transfer Pak when one is plugged in), Controller Pak, Rumble Pak or None, and **Swap pak** in the
  quick menu for player 1 (Controller Pak, Rumble Pak, Transfer Pak, as Gopher64's hotkey does, with its
  message). Gopher64 changes paks only with its hotkey (the Hotkey Activator and B), so with Hotkeys off
  no game could have a Rumble Pak (reported with the Expansion Pak on; the two are unrelated).
- Added: **Idle Thread** (BENCH > Emulation, and per game): Run (as before) or Skip. A cartridge whose
  idle thread only calls libultra's `osYieldThread` in a loop (`NQ2E`'s at `0x80000520`) is not an idle
  loop Gopher64 skips, so every turn is a full thread switch: at 468.75 MHz about 17,800 a frame, 3.9
  million instructions a frame where 0.7 million do the game's work, more than the console's CPU can
  run in 16.7 ms, so the game stuttered at the highest clocks. Skip sends the time to the next event
  when that loop's run queue is empty, as Gopher64 does for an ordinary idle loop. In the lockstep
  harness `NQ2E` ran 5.6 times faster at 468.75 MHz (2.3 times at 93.75 MHz) with the same frames and
  the same sound, buffer for buffer; with Run the core still matches the original exactly.

## v0.0.2 (2026-11-28)

- Added: **RDP Timing** (BENCH > Emulation, and per game): Accurate (Gopher64's model of the RDP's
  drawing time: heavy scenes slow down as on an N64) or Instant (drawing takes no emulated time, as in
  most emulators). A 96 MB romhack ran at 15-17 fps at 468.75 MHz with the console mostly idle.
- Added: **VI Timing** (BENCH > Emulation, and per game): Accurate, or Compatible: a video field shorter
  than any television's (under 400 half-lines) lasts 1/60 s (1/50 PAL), as in Mupen64Plus. A 96 MB
  romhack sets V_SYNC 0x834 (53 half-lines after the register's 10 bits): each field was 1.68 ms of
  emulated time, about 593 a second, shown at 60 a second, so the emulated N64, its sound too, ran at
  about a tenth of real time while the log said 100%. With Compatible it reaches 30 fps with full sound
  at the N64's own 93.75 MHz in the lockstep harness; normal games' traces are identical with it on or
  off. The emulated-time line now measures against each field's own length.
- Added: **CPU Timing** (BENCH > Emulation, and per game): Accurate (the emulated CPU waits for memory
  as an N64's does: cache fills, uncached RDRAM, its cartridge reads) or Fast (those waits left out, as
  in most emulators; instructions keep their cost). The same romhack's CPU was busy about 95% of its
  emulated time while the console spent about 2 ms a frame on it: its time went to these waits.
- Added: the boot log's `video: emulated time:` line every 10 s: how much of the emulated N64's time
  the CPU spent waiting and the RSP, the RDP (its timing model) and cartridge DMA were busy, so a game
  that runs below its frame rate at full speed shows what it waits for.
- Added: **Start With a Patch** on a game's page (Triangle): choose a `.bps`, `.ips` or `.ups` on the
  console, a USB drive or a network share, and the game starts with it; the pairing is kept
  (`config/patches.cfg`), so the hack is listed with that game from the next search.
- Added: a BPS or UPS patch whose ROM is inside a No-Intro-named `.zip` or `.7z` is listed and played
  (its base found by the CRC32 the patch names, through No-Intro's list: `gamedata/nointro-crc.tsv`).
- Fixed: a 64DD disk inside a `.zip` or `.7z` starts (it ended with "Could not read ROM file"): the
  archive's first N64 entry is looked at by its size, and a disk image is written to the play cache
  and started with `--disk`; a ROM in an archive is started as before.
- Fixed: the 64DD's IPL files (No-Intro's `[BIOS] ...` names, or a header ID of NDDJ, NDDE or
  NDXJ) are no longer listed as games: BENCH > Emulation > 64DD IPL chooses one.
- Changed: a variant libretro has no cover for (a kiosk demo, a hotel system's, a beta, a re-release,
  a revision) shows the same game's retail cover.

- Added: BENCH > Video (and a game's page): **Final Filter** has **Bicubic** (Catmull-Rom) and
  **Lanczos** (3 lobes, held to the nearest texels' range so hard edges get no halos), both widening
  their kernel when the picture is larger than the screen; new rows **Post Anti-Aliasing** (Off, FXAA:
  NVIDIA FXAA 3.11, quality preset 29, BSD 3-clause) and **Sharpening** (Off, Low, Medium, High: AMD
  FidelityFX CAS, MIT, sharpness 0, 0.5 and 1), each a full-screen pass at the screen's resolution,
  FXAA before CAS, CAS before HDR10's PQ. All new choices are off by default: the picture is unchanged
  unless they are chosen. GPU Timing logs them (`final filter`, `fxaa`, `screen`, `hdr`). The shaders'
  math is host-tested against CPU references on lavapipe; not run on a console.
- Added: **Game Folders** (BENCH > Console): choose the folders searched for cartridges, on the
  console, its extended storage or a USB drive. With any chosen, a search covers only them,
  `/data/psgopher/roms` and the network shares, not all of `/data` and every drive; with none, the
  search is as before. A `.7z` in a chosen folder is listed whatever the folder's name. Kept in
  `/data/psgopher/config/folders.cfg`. Host-tested (the search and the chooser's pictures); not run
  on a console.
- Added: **64DD disks**. Gopher64 has no 64DD; PSGopher adds one to it, ported from ares (ISC):
  the drive's registers, sector buffers, sequencer, real-time clock and interrupt, the IPL at
  0x06000000, `.ndd`, MAME raw and `.d64` disk images, disk writes kept beside the saves
  (`64DD-<ID>-<hash>.ddw`; the image itself is never written), and save states with the disk. Disks
  are listed with the cartridges and start from the 64DD's IPL, which you supply: a 4 MB dump
  (ID NDDJ, NDDE or NDXJ) in `/data/psgopher/data/64dd` (BENCH > Emulation > 64DD IPL shows the one
  found). The Expansion Pak is always on with a disk. Tested on a PC with a synthetic IPL and
  synthetic disks (27 tests), and cartridge games checked unchanged by the lockstep harness; no real
  IPL or disk, and not run on a console. A cartridge with a disk inserted is not offered by the
  front end yet.
- Added: **romhack patches**. A `.bps`, `.ips` or `.ups` file is listed as a cartridge of its own
  when its base ROM is found: the ROM with the same name in its folder (for BPS and UPS only if
  its size and CRC32 fit), else for BPS and UPS any listed ROM of the right size and CRC32, else for
  IPS the only ROM in its folder. The patch is applied when the game starts (the result goes to
  `cache/play`); `.v64` and `.n64` bases are matched in either order. A patch beside a base of the
  same name is listed as "<name> (patched)". Patches that fit no ROM are left out, with the reason
  in the boot log. Host-tested (with sanitizers and a fuzzer); not run on a console.
- Added: **ROMs past 64 MB**, up to the cartridge space's 252 MB (large romhacks pass 100 MB).
  Gopher64 already read the whole space; a romhack's patch file may now be up to 256 MiB (it was
  64 MiB), and the ROM is held in memory once while the game runs instead of twice (Gopher64 kept
  its loaded copy beside the cartridge's). A test reads a 252 MB ROM to its last word and builds a
  100 MiB romhack. Not run on a console.
- Fixed (a second review): Gopher64's own fixes to a few ROMs no longer change their cheats' key
  (their cheats were listed but not applied after the ROM was held once); a 64DD disk's probes are
  listed on the board (by the disk's ID); a romhack has per-game settings of its own (its key adds
  the hack's checksum) while its Expansion Pak status stays its base game's; a patch is read only as
  far as its header when the list is made (a 100 MB hack no longer builds its whole ROM in memory
  then); a read error on a share is tried again at the next search; library.tsv stays in the form
  v0.0.1 reads (the patches' bases are in library-bases.tsv), so rolling back keeps the list; a
  64DD file is checked by its size before it is read; a chosen folder that is gone keeps no games;
  benchmark.txt and autostart.txt can name a share's ROM or a romhack; the 64DD IPL row shows the IPL
  Gopher64 will use, and the title makes its folder.
- Added: **Overclock Speed** (BENCH > Emulation, and a game's page): the emulated CPU's clock when
  Overclock N64 CPU is on: 125 MHz (Gopher64's, the default), 150, 187.5 (twice the N64's), 250 or
  281.25 MHz (three times), 375 or 468.75 MHz (five times: for the heaviest romhacks; one ran at
  about 10 fps at 281.25 MHz with the console idle most of each frame). The RSP and RDP are timed in
  the CPU's cycles, so they speed up with it. A faster clock costs more of the console's processing; the boot log's
  `settings:` line names the clock. Not run on a console.
- Fixed: 64DD disk images named like ROMs (`.n64`, as some sets name them) are recognised by their
  size and the absence of a cartridge header, and start as disks (they ended with "Could not read
  ROM file"); other titles' folders in `/data/homebrew` are not searched (an Xbox emulator's patch
  files were taken for romhacks); a large drive is searched N64-named folders first, then shallow
  before deep, and the log says how much its budget left out; at most 20 "not listed" lines a search.
- Changed: covers and descriptions are looked up by the cartridge's game ID and revision (its
  No-Intro name, from the No-Intro database Gopher64 carries: `gamedata/nointro-ids.tsv`, made by
  `ps5/tools/make-nointro-ids.py` at build), not by the ROM file's name: a ROM named anything gets
  its own cover, revisions their own. Romhacks, disks, `.zip`/`.7z` files and IDs No-Intro does not
  list still go by the file's name.
- Added: **a region filter** in RACK (R3): All regions, USA, Europe (PAL), Japan, Other regions, by
  the header's destination letter (by the file name's tags for a `.zip` or `.7z`); it combines with
  OPTIONS' filter.
- Added: **the 64DD IPL can be chosen** (BENCH > Emulation > 64DD IPL, ✕): any 4 MB file on the
  console or a USB drive; ◄ clears it, and with none the first known IPL in `data/64dd` is used.
- Changed: libnfs moved to `7306d5f9b8d3` (absolute symlinks on an NFS export followed from its root).
- Fixed: a change to Game Folders or the shares made while a search was running was dropped: the
  search now runs again when that one ends.
- Fixed: a chosen game folder on a USB drive that is unplugged no longer keeps its games in the
  list (they could not start).
- Fixed: L1/R1 no longer leaves a file or folder picker open behind another view.
- Removed: BENCH's PC Only section (Fullscreen, Keyboard Bindings, Theme/ROM Folder/Recent ROMs,
  Netplay/RetroAchievements: notes about Gopher64 on a PC), and the rows that do nothing on the
  console: Emulate UNFLoader (its link needs a network driver the console's runtime does not have)
  and Use DirectInput (a PC's raw joystick). A profile saved with DirectInput on now reads the
  controller as a gamepad, as the bindings made on the console expect.
- Fixed: a ROM whose header uses the homebrew save-type field with a value it does not define, or
  whose game ID is not text (seen in romhacks and homebrew), no longer refuses to start: the game
  ID's save type is used, as for a ROM without that header.
- Changed: Gopher64's pin moved to `240ccf441ddb` (Rust 1.100.1, crate updates, among them sevenz-rust2 0.27;
  controller profiles can be deleted in Gopher64's own interface; parallel-rdp at `c2d02a6c1407`).
  The patch's buffered config write was made again in Gopher64's new `Config::save`.

## v0.0.1 (2026-11-27)

The first release: a very early build. The title, the sandbox exit, network shares, USB drives,
covers, descriptions and games at full speed at 8x have run on a console; the rest is listed below
as each part was made.

- Fixed: a crash in BENCH or a game's page when one of its sections had no rows (the first upload of
  this release read the row before the first). Such a section is left out, and the boot log names it
  once (`bench: section ... has no rows`).

### Front end

- Added: the title's pictures on the console's home screen: PSGopher, the Gopher64 logo, by Press5elect and its GitHub address (`ps5/tools/make-title-art.py`; the gopher is Gopher64's icon, GPL-3.0). Not yet seen on a console.
- Added: a one-time warning at the first start that this is a very early build.
- Fixed: the cartridge seated in the board's slot is drawn as the strip's: the grey shell and its label, not a black shell with the cover stretched over it.
- Added: the Expansion Pak row (BENCH > Emulation, and a game's page) is **Auto (Default)**, On or Off, in place of Gopher64's "Disable Expansion Pak". `ps5/gamedata/expansion-pak.tsv` lists the cartridges that need the Expansion Pak (3 games, 9 codes), use it for more (133 codes) and misbehave with it (4 cartridges), from Nintendo's accessories page, Wikipedia, Project64's database and Mupen64Plus's, each entry with its sources (`docs/dev/expansion-pak.md`). Auto turns the Expansion Pak on except for a game that misbehaves with it; a game's own choice wins; the boot log says `settings: expansion pak <on|off> (<status>; <source>)`. HOME's panel and the game's page show Expansion Pak (Required, Enhanced, Must be off, Not used) and the N64's memory (8 MB or 4 MB); starting a game that needs the Expansion Pak with it set to Off asks first. A psgopher.ini or a game's file from before reads Gopher64's old switch as the new row. Host-tested; not run on a console.
- Added: updates from inside the title (BENCH > Console > Check for Updates): the newest release's notes, its download checked against its SHA-256, installed with a backup of the files it replaces and put back after an interrupted install (from OGBox). The check also runs once at the title's start, as OGBox's does (BENCH > Console > Check for Updates at Start, on by default; nothing is downloaded without asking). The offer shows the notes of every newer release under the rows, with Download Update (a progress bar with size and speed, Cancel Download), Install Update (asked first: the title closes when it is done), Skip This Version, and Roll Back to the version kept from before the last update. Untested on a console.
- Added: copied games are written to the console's storage by a helper (write-broker.elf, from OGBox), which keeps its speed past the first gigabyte; the title writes them itself if the helper can't (BENCH > Console > Fast Writes (Helper), on by default).
- Changed: BENCH's words follow Gopher64's and the sibling titles' rules: Gopher64's own labels
  wherever it has the setting (Resolution, SSAA downscaling, VSync, Apply CRT shader, Overclock N64
  CPU (may cause bugs), Enable Rewind, Emulate UNFLoader, Emulate VRU, the
  N64's inputs, Deadzone Percentage, Use DirectInput), written descriptions in one style, Title Case,
  the standard choice marked "(Default)"; `ps5/tools/settings-words.py check` keeps them so
  (`docs/dev/settings-words.md`).
- Added: each probe keeps a picture of the moment it was taken, shown in the probe picker.
- Fixed: Circle (back on the console) now does what a PS5 user expects: in the library it goes back to
  HOME, and on HOME it asks "Close PSGopher?" (Cross closes the title the clean way, Circle stays).
  The pickers, BENCH and the dialogs already went back one level with Circle; no new buttons. The
  hints say so (Circle: Home / Close).
- Added: the library's letter navigation as in Crux2: L2 / R2 go to the previous / next letter (hold to
  keep going), also across '#' (titles that start with a digit), R2 at the last letter goes to its
  last cartridge, and the letter is shown large for a moment after a jump.
- Added: the front end is the Live Board (`ps5/art/live-board.html`, the design chosen): HOME, the
  live mainboard with the chosen cartridge sliding into its slot and its signals running, the panel
  (Gopher64's facts of the cartridge, play time, probes drawn from the save states' own bytes), the
  cartridge strip; RACK, every cartridge on shelves with letters, sorts and filters (Internal, USB,
  Network among them); BENCH, the board's parts as the settings, each drawn to its part. The board
  is the design's canvas rendered at 4000x2500 (`ps5/tools/make-board-art.mjs`) and drawn through
  the design's own 3D transform; the faces are the design's (Bricolage Grotesque, JetBrains Mono).
  A game can be powered on from a probe. It replaced the first game list and its settings page.
- Added: the in-game quick menu, the Live Board's LIVE panel: a touch pad tap pauses the game and
  shows Resume, Take a memory probe and Load a probe (save states in slots 1-5, with their times),
  Press reset and Eject cartridge (back to the board), with the live frame rate, the emulation
  thread's CPU time a frame, the present's wait and the audio queue. Drawn with Dear ImGui over the
  game's frame by parallel-rdp's own device (`ps5/host/quickmenu.cpp`; the overlay in
  `ps5.patch`); touch pad + a button stays Gopher64's hotkey.
- Added: covers and descriptions. Each cartridge's label is its box art from libretro's thumbnails
  (the libretro-thumbnails N64 set, read from its GitHub repository over HTTPS: thumbnails.libretro.com
  answered 404 for every N64 name when this was written), on the strip, the rack's panel and the
  cartridge in the slot; the panel shows three lines of the game's Wikipedia summary (found as
  OGBox finds one). Both are fetched as they are shown, on a thread of their own, and kept in
  `/data/psgopher/cache/covers` (none found: asked again after 30 days). The fetches are rustls over
  a blocking socket in the core (Tokio's sockets are refused on the console), with webpki-roots'
  certificates. Untested on a console.
- Added: the region's flag: on each cartridge of the strip and in the panel's REGION fact (from the
  header's country code).
- Added: cheats: HOME's △ opens Gopher64's cheats of the chosen game (its own cheat database, by
  its CRC key), each on or off with its option; they apply from the next start of the game.
- Added: the stats overlay (as Crux2's): the quick menu's "Stats overlay" shows the VIs a second,
  speed, the game's own frame rate, CPU and present time a frame, the RDRAM syncs, the audio queue
  and a frame-time graph over the game (kept in `psgopher.ini`, `stats = on`). The `video:` line in
  the log every 10 s says the same, and the log says which RDRAM path parallel-rdp took.
- Fixed: the quick menu moved two places for one press (the pad's state was made again each frame,
  so a press was seen twice).
- Added: the library: every N64 ROM on the console's `/data`, USB drives, extended storage and
  network shares, kept between starts and searched again in the background; a game ends back on the board.
- Added: settings kept as they change: Gopher64's own in its `config.json` (through
  Gopher64's `Config`), PSGopher's refresh and HDR10 in `psgopher.ini`. No text file to edit.
- Added: network shares (SMB and NFS) through Crux2's ps5vfs and OGBox's share list, added and
  edited on BENCH with an on-screen keyboard and a search for SMB servers.
- Added: USB drives and the whole of `/data`: the title leaves its sandbox at the start, as OGBox
  and Crux2 (the bundled `sandbox-elevator.elf` through the payload loader, port 9021);
  BENCH, This console turns it off.

### Console fixes (from the first console logs, 2026-11-25)

- Fixed (Gopher64, in `ps5.patch`): no game started: Tokio's whole runtime is refused by the console
  (`Operation not supported`, errno 45) and Gopher64 panicked. PSGopher builds it with the scheduler
  and timers only when that happens (all Gopher64 uses on the console), logs which of kqueue and an
  AF_UNIX socket pair was refused, and keeps the USB cartridge's TCP link off without it.
- Fixed: Rust read the console's `stat`, `dirent` and `kevent` with FreeBSD 12's layouts (its std's
  libc is 12's; the console's is 11's), so every folder looked like no folder ("File exists" at
  Gopher64's start) and Tokio's poller got the wrong event size (likely its "Operation not
  supported"). Rust's calls of `stat`, `fstat`, `readdir` and `kevent` now go through converters
  (`ps5/host/rust_abi.c`), checked against the SDK's structures at compile time and against Rust's
  libc's own offsets by a host test.
- Changed: a panic is written to the boot log with its message, place and thread.
- Added: the crash report (Crux2's): a fault writes its signal, registers and stack into the boot
  log before the console closes the title. A `video:` line says when a game's first frame is shown,
  then its frames every 10 s.
- Added: the boot log, `psgopher-boot.log` in the title folder (the run before kept), as OGBox and
  Crux2; it has Gopher64's own messages and panics, which went nowhere before (Rust writes to
  descriptor 2, which klog's capture cannot move). A game that does not start says why on the board.

### Console fixes (from the second console logs, 2026-11-25)

- Fixed: the title stopped (SIGABRT in ImGui's `GetTexID`) after several hundred covers had been
  loaded: ImGui's descriptor pool held 16 pictures against a cover cache of 48, and a failed
  upload handed ImGui a null texture (audit FE-001). The pool now holds every cover the cache keeps
  plus the board, the logo and the font atlas's pages; every step of an upload is checked and a
  failure frees what it made and is logged (`menu: a picture ... could not be uploaded`, FE-031).
- Fixed: RACK asked for and uploaded a cover for every spine on its shelves, which never draw one
  (FE-003); the cover cache no longer grows past its size.
- Fixed: covers did not come back after a game (FE-002): they are asked for again from the cache
  folder in the next menu.
- Fixed: with two controllers, holding the touch pad opened the quick menu (FE-004): each
  controller's tap is its own. A host test covers one and two controllers.
- Fixed: a 2 KiB `[BIOS]` PIF file on a share was listed as a game and failed to start: raw files
  smaller than a ROM's header and boot code (4 KiB) are not listed.
- Fixed: descriptions taken from the wrong article ("2048" found another game's, the PIF file a
  general article): an article is used only when its title is the cartridge's name (No-Intro's
  "Name, The" turned round first). The first descriptions are deleted once and asked for again.
- Changed: the `video:` line gives parallel-rdp's share of the CPU time (`CPU x ms (RDP y)`), so a
  log says whether the emulated CPU and RSP or the RDP's command processing takes a slow game's time.
  Underruns are counted from the game's first audio on (before it the queue is empty by design).

### Picture and per-game settings (2026-11-26)

- Added: BENCH > Video has the picture's options: **Final Filter** (Sharp Bilinear, Bilinear, Nearest),
  **Downsampling** (Off, 1/2, 1/4, 1/8), **VI Bilinear** (Auto, On, Off), **VI Anti-Aliasing**,
  **Dither Filter**, **Divot Filter**, **Gamma Dither**, **Deinterlacing** (Bob, Blend),
  **Native-Resolution Texture Rectangles** and **Crop Overscan** (None, 8, 16 pixels). Read once a game;
  `video: picture:` in the boot log says what the game has. Downsampling scales the upscaled picture
  down by that many halvings and is independent of the upscale (never below the original size);
  SSAA downscaling keeps its meaning, all the way down, and wins when it is on. Sharp Bilinear is a
  fragment shader (`ps5/shaders/psgopher_sharp.frag`): each texel's centre is shown flat and the
  colors blend only across one output pixel at its edge (equal to Nearest at a whole-number scale).
  Not yet run on a console.
- Changed defaults (the owner's, 2026-11-26): the final blit was Nearest, it is now Sharp Bilinear;
  the video interface's bilinear scaling was always on, it is now Auto (off at 4x and 8x); Gamma Dither
  was on, it is now off; texture rectangles were drawn at the N64's resolution, they are now drawn
  upscaled (Native-Resolution Texture Rectangles off); interlaced pictures were woven and blended
  with the last frame (Bob only with SSAA downscaling), they are now Bob (Deinterlacing: Blend gives the
  old way back); with Bob nothing is blended with the last frame any more. VI anti-aliasing, the dither
  filter and the divot filter stay on; Crop Overscan None.
- Added: a game's page (△ on a cartridge on HOME): Cheats, and BENCH's Video, Screen & Sound, Emulation
  and Controllers rows, each starting at Use Global Setting, can be set for one game. They are kept in
  `/data/psgopher/config/games/<key>.ini` (the key: the header's game code with its destination and the
  revision byte, `NXXE-00`; a ROM with no header facts, a `.zip` or `.7z`, by its file's name, and the
  boot log says so), applied when the game starts over the global settings and put back when it ends
  (Gopher64's config keeps the globals in `restore.txt` meanwhile, so a game that never ended is put
  right at the next start). The boot log has `settings: per-game for <key>: ...` or `settings: no
  per-game settings for <key>`. BENCH marks (◆) the rows the chosen game has set. Benchmarks and
  `autostart.txt` run on the global settings. The library list keeps each ROM's revision byte (list
  version 4; an older list is read as it was and its keys read the header when asked).

### From the siblings (2026-11-26)

- Changed: the emulation is faster where a game's work is heaviest. The VR4300 interpreter does
  about a fifth less work per instruction (instruction fetch within a cache line, cached RAM loads
  and stores, cache-line fills, FPU dispatch) and the RSP interpreter is 1.25-1.75 times as fast
  (a straight-line loop, SIMD loads and stores); both still interpreters, their results identical to
  Gopher64's in the lockstep harness: a game's menu that ran at 68% runs at 100% and 60 fps at 8x.
  Threaded RDP (the RDP's command processing on a thread of its own)
  was tried and taken out again: on the console it made the commands about 20 times costlier on the
  emulation thread (40-52% in a game's menu, against 100% at 60 fps without it).
- Fixed: lines across the picture in games that draw their backgrounds as strips: Native-Resolution
  Texture Rectangles is On again by default (upscaled, the strips' edges did not meet), and
  Deinterlacing is Blend again by default; a settings file from the build that changed them takes
  the defaults again once. Triangle on HOME is labelled "Details & Cheats" (it opens the game's page).
- Fixed: the 3.4 s stalls are gone on the console (Keep GPU Memory: 6,700 picture blocks reused
  against 32 allocations in an hour's minute lines, none slow).
- Added: large graphics memory blocks are kept for reuse (BENCH > Video > Keep GPU Memory, on by default).
  At 8x a 640x480 interlaced picture is a 75 MiB block that was taken from the console and given back every
  frame, and the console's kernel now and then took ~3.4 s to give one (the freezes at picture-mode
  switches); with the setting on, a freed block of 16 MiB or more waits for the next of its size (at most
  4 of a size, 768 MiB in all, given back when the game ends). `gpu memory:` lines in the boot log: what
  the setting does at a game's start, any allocation over 100 ms, and a minute's count of large blocks
  allocated, reused and given back. Not yet run on a console.
- Fixed: the write helper was looked for at `/app0/write-broker.elf`, which is gone once the title has
  left its sandbox: it is looked for in the title folder.
- Added: the RDP's frame step split into its parts for the freeze watchdog (the command ring, the
  idle lock, flush, the VI scanout, the program and command buffer, the HDR layers, the render pass,
  the overlay, GPU memory allocation), and `video: the picture is WxH ...` at each change of the
  picture the game outputs.
- Added: short hiccups counted in the boot log: each `video:` line says how many VIs took over 50 ms, the longest, and where the emulation thread was during them; the freeze watchdog no longer depends on Slow Moments.
- Added: a freeze is named in the boot log. When a game goes 250 ms without a frame, `stall:` says
  where the emulation thread is (RSP, the RDP's commands or frame, a GPU wait, a submit, an RDRAM
  sync, the present, the audio queue, cartridge reads, save data, save states...), and `stall over:`
  how long it lasted and where its time went, in 20 ms samples (BENCH > Video > Slow Moments).
- Fixed: the sandbox helper is asked again, every quarter of a second for four seconds, when the
  payload loader does not answer at once (a cold start from the console's home screen), instead of
  leaving the title in its sandbox without USB drives (from Crux2). The helper's root reference
  counts were already kept right (from OGBox, as Crux2).

### From the console log of 2026-11-26 (`5f8bd8e`)

- Changed: 8x supersampled runs at 96-100% in an NTSC game; what is left is the interpreters (the
  CPU side 13-18 ms of a 16.7 ms VI).
- Removed: "At once" from Shader compiles (`shader_compile = now`, read as one thread from now on).
  It made the game wait for each new shading pipeline, and a game that changes scenes froze for
  seconds at each change (about 3.5 s in one 10 s line, the emulation thread off the CPU). Earlier
  it had measured no gain. Parallel-rdp draws with its general shader until the state's own is
  compiled in the background, so the game never waits.
- Changed: Gopher64's pin moved to `e6459908ef21` (its per-game ROM patches in a file of their own,
  their codes updated) and Dear ImGui's to master after 1.93.1.

### 8x: the memory layout experiment, the waits measured, the lockstep harness (2026-11-26)

- Changed: the 1x-to-2x question is settled by a console log: from one probe, 1x, 2x and 4x hold
  full speed in a PAL game and only 8x falls (71-83%). Depth-blending a pass costs about 20 times
  its 4x cost at 8x (not 4 times), as does every pass that touches the upscaled RDRAM.
- Changed: 8x at full speed. The upscaled RDRAM keeps each pixel's samples side by side ("Upscaled
  memory" in BENCH's video stage, `rdp_layout`, Per pixel by default), so an 8x8 tile reads 256
  contiguous bytes at 8x where it read 64 addresses 8 MB apart. On the console, in the same PAL game
  from one probe at 8x: depth-blending a pass 0.13 ms (was 2.0-2.7 ms), extract-vram 0.09 ms a VI
  (was 0.68), parallel-rdp on the CPU 1.5-1.9 ms a VI (was 7-10), 100% speed for over three minutes
  with no audio underruns (was 71-83%). Original (parallel-rdp's own layout) stays as a choice. A
  padded stride between the copies was tried as well: about twice as fast as Original, with stalls of
  its own; it is not offered. Eleven of parallel-rdp's compiled shaders are made again
  (`ps5/tools/make-rdp-shaders.py`); with Original they compute the same addresses as before (784
  specialisations compared on the PC).
- Changed: Gopher64's pin moved to `680769b7e548` (upstream's FPU comparison fix: subnormals and
  signed zeros compared as the VR4300 does, and per-game ROM fixes).
- Added: the benchmark window reports the time in the driver's submits and parallel-rdp's time off
  the CPU; RSP bursts are a VI's, not the window's total.
- Fixed: audio underruns are not counted while the quick menu holds the game.
- Added: the lockstep harness (`ps5/tests/run-lockstep.sh`): the original Gopher64 at the pin and
  the working tree run side by side on the PC (VR4300, RSP, RDRAM compared every VI and RSP burst;
  1.49 million single RSP instructions compared), the first difference named. Required before any
  interpreter change.

### The performance programme: a trustworthy benchmark (2026-11-26)

- Added: the benchmark from the board: HOME, □ Probes, △ on a probe runs it at 1x, 2x, 4x and 8x
  (twice, 10 s of the game each) and shows each factor's speed; no file or restart.
- Added: slow moments (BENCH, Video, on by default): a game below 95% for 3 s has its next 600 VIs
  measured into the boot log (`benchmark window slow moment:`), without stopping it.
- Fixed: a benchmark run in seconds could be ended early by an earlier run's timer.

- Added: the audit's Phase A documents (`docs/dev/perf/`).
- Changed: benchmark mode measures a window counted in VIs (`warmup_vis`, `measure_vis`) after which
  the game ends itself, so every upscale factor covers the same emulated VIs; `repeat` interleaves
  the sweep; `cache cold|warm`. Each run's summary splits a VI on one clock into work, present wait
  and the limiter, and the work into the RSP (less what it waited for), parallel-rdp (commands, GPU
  fence waits, syncs, the frame), RDRAM waits and the VR4300 with the rest, with frame-time
  percentiles and underruns. GPU timing tags native and upscaled work apart and times the upscale's
  Pre and Post steps. Nothing in the emulation itself changed.

### Interpreters only; the same scene at each upscale (2026-11-25)

- Decided (the owner's): Gopher64's VR4300 and RSP interpreters are a fixed requirement; no
  recompiler or JIT in any form. CPU-side work optimises the interpreters, measured on the console
  and tested against the original.
- Added: benchmark mode runs one probe at several upscale factors in turn (`state <slot>`,
  `upscale 1 2 4 8` in `benchmark.txt`) and ends each run with a `benchmark summary:` line. The
  logs' 1x-to-2x drop compared different scenes (2x only in a game's heavy opening, where 1x was 77%
  too); this measures it on one.

### From the eighth console log (2026-11-25)

- Measured: neither 32-wide waves nor parallel-rdp's 8/16-bit arithmetic changes the depth-blend
  pass (1.21 ms a pass at 8x either way); they stay off. The emulation thread alone takes ~21.5 ms
  a VI in that game at these settings (the RSP's interpreter 9 ms).
- Added: profile-guided builds of the core (Crux2's method): `PSGOPHER_PGO=generate` makes a
  profiling build whose counts the title writes to `/data/psgopher/pgo` after each game;
  `ps5/tools/merge-profiles.sh` makes `ps5/pgo/core.profdata`, which builds then use.

### From the seventh console log (2026-11-25)

- Measured: at 8x the GPU spends 15-16 ms a frame in parallel-rdp's depth-blending pass (of ~18 ms),
  the shading 1-1.5 ms: that pass is what slows a demanding game at 8x.
- Added: two switches for that pass (BENCH's video stage, off by default, measured with GPU timing):
  compute waves 32 wide (`wave32`, RADV_PERFTEST=cswave32; RADV's default is 64) and parallel-rdp's
  8/16-bit arithmetic (`small_types`; it turns it off on RADV from PC measurements).
- Fixed: `psgopher.ini` keys with digits were not read (the parser took letters and _ only).

### From the sixth console log (2026-11-25)

- Added: GPU timing (BENCH's video stage, `gpu_timing`, off by default): parallel-rdp's own GPU
  timestamps, each stage's time a frame in the boot log every 10 s (`gpu:` lines). The log showed
  the emulation thread waiting 8-13 ms a VI for the GPU at 8x in one game; this says which stage.

### Settings, hotkeys, BENCH and the cartridges (the owner's requests, 2026-11-25)

- Added: every Gopher64 setting is in BENCH: vsync; each port's controller (which DualSense), input
  profile and Transfer Pak with its Game Boy ROM and save (a file picker over the console and USB
  drives); the input profiles themselves (each N64 button's DualSense control, bound by pressing
  it, the Hotkey Activator, the deadzone, DirectInput; new and deleted profiles). What has no place
  on the console (fullscreen, keyboard bindings, Gopher64's own window's theme and folders,
  netplay, RetroAchievements) is listed under PC only with the reason.
- Added: the hotkeys can be configured: all on or off, each action's N64 button or none, the
  activator rebound; Gopher64's keyboard-only functions become hotkey actions (reset, pause, frame
  advance, volume, next and previous save slot, its frame rate, crop the letterbox). The quick
  menu's touch pad tap can be off (kept on while nothing else leaves a game). In `psgopher.ini`
  (`hotkeys`, `hotkey_<action>`, `quickmenu_tap`); the core reads them before each game.
- Changed: BENCH is sections (L2/R2) of labelled rows with a line saying what the chosen one does,
  in place of cards around the board that ▲▼ crossed in no clear order.
- Changed: the home strip's cartridges are drawn as N64 cartridges (the owner's reference photo):
  the grey shell with its arched top, raised centre panel, grooves and steps, the label in its
  recess.

### From the fifth console log (2026-11-25)

- Measured: shading with the general pipeline is 0% at 8x, and at 2x parallel-rdp takes 1.7 ms of
  20 ms a VI: the emulation itself (Gopher64's interpreters of the N64's CPU and RSP) takes the
  time in that game. The `video:` line now splits the CPU time into the RSP's and parallel-rdp's,
  and each game's start logs the settings that cost speed (upscale, overclock, rewind, expansion pak).
- Changed: the core is built whole-program optimised (the `psgopher` profile: release with fat LTO
  and one codegen unit; the title is 45 MB, was 53 MB).
- Changed: Gopher64's pin moved to `4b824cb8f629` (upstream's touch overlay fix).

### From the fourth console log (2026-11-25)

- Fixed: a cartridge got the description of a later game of the same name: an article whose title
  or description gives a year outside the N64's (1995-2004) is not taken; the earlier ones are
  asked again.
- Added: how parallel-rdp makes its shading pipelines (BENCH's video stage, `shader_compile`): until
  a state's specialised pipeline is compiled, its pixels are shaded by the slower general one, and
  Gopher64 compiles them on one background thread; four threads, or each compiled when first
  needed, are the choices (one thread stays the default). The `video:` line gives the share of
  shading done with the general pipeline and the compiles (done, time each, waiting). One game ran
  at 64% at 8x and 93-100% at 1x; this says whether the general pipeline is why.
- Added: the driver's own recording thread (BENCH, `driver_thread`; Crux2's `RADV_THREADED_RECORDING`),
  off by default.
- Changed: `fetch-gopher64.sh` exports the parallel-rdp submodule's changes as
  `ps5/patches/gopher64/parallel-rdp.patch` (`ps5.patch` leaves the submodule out).

### Console fixes (from the third console log, 2026-11-25)

- Fixed: a share whose listing failed (the NAS answered `SMB2_STATUS_IO_TIMEOUT` after the USB
  search) emptied the library and lost every cartridge's header facts, which were then read again
  over the network. A share's listing is asked twice, and a place that cannot be listed keeps the
  last list's games. A host test covers one and two failures.
- Added (Crux2's): network shares are woken at the title's start: a little of a cartridge on each
  is read on a thread of its own, so a NAS's disks are turning before the library lists it
  (`vfs: share ... woken` in the boot log).
- Added: the sound buffer, BENCH's AV out (`audio_buffer` in `psgopher.ini`): how much sound
  Gopher64 keeps queued, 33 ms (2 VIs, Gopher64's own) to 133 ms; 67 ms by default, about Crux2's
  (PCSX2's 50 ms buffer and 20 ms output latency). More room means fewer gaps near full speed and
  more delay; below full speed no buffer is enough (Crux2 also stretches the sound in time).
- Fixed: a description was missed when the article's title had the cartridge's words in another
  order; descriptions are asked of Wikipedia every 1.5 s at most (it answered 429 at one lookup
  every half second), and the earlier ones are asked again.
- Changed: the `video:` line splits parallel-rdp's time into drawing commands, SyncFull's GPU
  submissions and the frame's render (`RDP y: draw a, sync b, frame c`).

### Platform and build

- Changed: Gopher64's pin moved to `5cf32936c8b4` (master of 2026-11-25: a Transfer Pak clock fix).
- Added: Gopher64 (`439e6c11f69d`, master of 2026-11-24) builds for the PS5 as a static library,
  with Rust's standard library rebuilt for the console's target (`ps5/rust/x86_64-sie-ps5.json`)
  and parallel-rdp, volk and rcheevos through the payload SDK's clang (fork `88d6e41`).
- Added: `ps5/sdl3`, the 88 SDL3/SDL3_ttf functions Gopher64 calls, on the PS5: the display through
  RADV's `VK_KHR_display`, up to four DualSense controllers, a 48 kHz audio stream with a
  windowed-sinc resampler, timers and event watches, text through stb_truetype. Host tests.
- Added: the title `PPSA99280` (provisional ID): klog, the splash, folders under `/data/psgopher`,
  the ROM from `autostart.txt` or `roms/`, the shell exit. Links through PS5_Vulkan's RADV recipe
  (RADV at PS5 Mesa `1ba9874`); every import resolves to a module a title loads.
- Added: 119.88 Hz, variable refresh and HDR10 output, through Crux2's RADV, chosen in
  `/data/psgopher/config/psgopher.ini` (`display`, `hdr`); off by default until tested on a console.
- Changed: RADV is Crux2's (PS5 Mesa `1ba9874` with Crux2's 17 driver patches, Mesa main 27.0-devel
  among them), built by Crux2's script; the build refuses PS5_Vulkan's plain archive.
- Added: the console probe (`probe.txt`) and the benchmark mode (`benchmark.txt`).
- Changed: the console icon is Gopher64's gopher logo on PSGopher's dark ground (`ps5/sce_sys/icon0.png`,
  made from Gopher64's `data/icon/gopher64.png`).
- Changed (Gopher64, in `ps5.patch`): `config.json` and the cheats file are written through a
  buffer: a `write()` costs about 3.3 ms on the console (PS5_PayloadSDK's PROBE.md).
- Changed (Gopher64, in `ps5.patch`): `psgopher_setting_get/set`, Gopher64's settings by name for
  the front end; HDR10 goes off as a game ends.
- Added: `NOTICE` (the OGBox and Crux2 attributions kept, every other author), shipped as
  `NOTICE.txt`; BENCH, This console, About.

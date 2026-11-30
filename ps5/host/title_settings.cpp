/*
 * PSGopher - the title's own settings (title_settings.h).
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Additional term (GPL-3.0 section 7(b)): keep the attribution "PSGopher by Press5elect"; see NOTICE.
 */
#include "title_settings.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <sys/stat.h>
#include <unistd.h>

extern "C" void say(const char *format, ...) __attribute__((format(printf, 1, 2)));

namespace psgopher {

const char kTitleSettingsFile[] = "/data/psgopher/config/psgopher.ini";
/* final_filter's words in the file and PSGOPHER_FINAL_FILTER (interface.cpp reads them), by TitleSettings::finalFilter */
static const char *const kFinalFilterWords[5] = { "sharp", "bilinear", "nearest", "bicubic", "lanczos" };

const HotkeyAction kHotkeyActions[15] = {
	{ "save", "Save State" },         { "load", "Load State" },         { "exit", "Leave Game" },
	{ "ff", "Fast Forward" },         { "rewind", "Rewind" },           { "pak", "Change Pak" },
	{ "reset", "Reset" },             { "pause", "Pause" },             { "advance", "Frame Advance" },
	{ "voldown", "Volume Down" },     { "volup", "Volume Up" },         { "fps", "Show Frame Rate" },
	{ "crop", "Crop Letterbox" },     { "slotnext", "Next Save Slot" }, { "slotprev", "Previous Save Slot" },
};

const char *const kN64Inputs[19] = { "D Right", "D Left", "D Down", "D Up", "Start", "Z", "B", "A", "C Right", "C Left",
	                                 "C Down", "C Up", "R", "L", "Control Stick Right", "Control Stick Left", "Control Stick Down", "Control Stick Up",
	                                 "Hotkey Activator" };

void TitleSettings::load()
{
	const std::string path = file.empty() ? kTitleSettingsFile : file;
	FILE *f = fopen(path.c_str(), "r");
	if (!f) {
		save();
		return;
	}
	pictureDefaults = 0; /* (a file from before picture_defaults: see below) */
	char line[1024];
	while (fgets(line, sizeof(line), f)) {
		/* a path (dd_ipl) may hold spaces: the rest of its line, trimmed */
		if (!strncmp(line, "dd_ipl", 6)) {
			const char *eq = strchr(line, '=');
			std::string path = eq ? eq + 1 : "";
			while (!path.empty() && strchr(" \t\r\n", path.front()))
				path.erase(0, 1);
			while (!path.empty() && strchr(" \t\r\n", path.back()))
				path.pop_back();
			ddIpl = path;
			continue;
		}
		char key[64] = {}, value[128] = {};
		if (line[0] == '#' || sscanf(line, " %63[a-z_0-9] = %127s", key, value) != 2)
			continue;
		if (!strcmp(key, "display"))
			display = (!strcmp(value, "120") || !strcmp(value, "vrr")) ? value : "60";
		else if (!strcmp(key, "hdr"))
			hdr = !strcmp(value, "on");
		else if (!strcmp(key, "hdr_white"))
			hdrWhite = std::clamp(atoi(value), 80, 400);
		else if (!strcmp(key, "hdr_peak"))
			hdrPeak = std::clamp(atoi(value), 0, 4000);
		else if (!strcmp(key, "stats"))
			stats = !strcmp(value, "on");
		else if (!strcmp(key, "expansion_pak")) {
			expansionPak = !strcmp(value, "on") ? 1 : !strcmp(value, "off") ? 2 : 0;
			expansionPakRead = true;
		}
		else if (!strcmp(key, "audio_buffer"))
			audioBuffer = std::clamp(atoi(value), 2, 8) / 2 * 2;
		else if (!strcmp(key, "shader_compile"))
			/* "now" (compiled when first needed) is no longer offered: the game waited for each compile and
			   froze at scene changes (console, 2026-11-26); it is read as "1" */
			shaderCompile = !strcmp(value, "4") ? "4" : "1";
		else if (!strcmp(key, "thread_layout"))
			threadLayout = !strcmp(value, "on");
		else if (!strcmp(key, "driver_thread"))
			driverThread = !strcmp(value, "on");
		else if (!strcmp(key, "gpu_timing"))
			gpuTiming = !strcmp(value, "on");
		else if (!strcmp(key, "slow_capture"))
			slowCapture = strcmp(value, "off") != 0;
		else if (!strcmp(key, "wave32"))
			wave32 = !strcmp(value, "on");
		else if (!strcmp(key, "small_types"))
			smallTypes = !strcmp(value, "on");
		else if (!strcmp(key, "keep_gpu_memory"))
			keepGpuMemory = strcmp(value, "off") != 0;
		else if (!strcmp(key, "rdp_layout"))
			rdpLayout = !strcmp(value, "0") ? 0 : 2;
		else if (!strcmp(key, "rdp_threaded"))
			rdpThreaded = false; /* taken out: on the console it made the RDP's commands about 20 times costlier
			                        on the emulation thread (40-52% against 100% single-threaded, 2026-11-27) */
		else if (!strcmp(key, "final_filter"))
			finalFilter = !strcmp(value, "bilinear") ? 1 : !strcmp(value, "nearest") ? 2 : !strcmp(value, "bicubic") ? 3 : !strcmp(value, "lanczos") ? 4 : 0;
		else if (!strcmp(key, "post_aa"))
			postAa = !strcmp(value, "fxaa") ? 1 : 0;
		else if (!strcmp(key, "frame_generation"))
			frameGen = !strcmp(value, "on") ? 1 : 0;
		else if (!strcmp(key, "frame_generation_method"))
			frameGenMethod = !strcmp(value, "flow") ? 1 : 0;
		else if (!strcmp(key, "frame_generation_quality"))
			frameGenQuality = !strcmp(value, "performance") ? 0 : !strcmp(value, "best") ? 2 : 1;
		else if (!strcmp(key, "sharpening"))
			sharpening = !strcmp(value, "low") ? 1 : !strcmp(value, "medium") ? 2 : !strcmp(value, "high") ? 3 : 0;
		else if (!strcmp(key, "vi_bilinear"))
			viBilinear = !strcmp(value, "on") ? 1 : !strcmp(value, "off") ? 2 : 0;
		else if (!strcmp(key, "vi_aa"))
			viAa = strcmp(value, "off") != 0;
		else if (!strcmp(key, "dither_filter"))
			ditherFilter = strcmp(value, "off") != 0;
		else if (!strcmp(key, "divot_filter"))
			divotFilter = strcmp(value, "off") != 0;
		else if (!strcmp(key, "gamma_dither"))
			gammaDither = !strcmp(value, "on");
		else if (!strcmp(key, "picture_defaults"))
			pictureDefaults = atoi(value);
		else if (!strcmp(key, "native_texrect"))
			nativeTexRect = strcmp(value, "off") != 0;
		else if (!strcmp(key, "crop_overscan"))
			cropOverscan = atoi(value) >= 16 ? 16 : atoi(value) >= 8 ? 8 : 0;
		else if (!strcmp(key, "downsample"))
			downsample = std::clamp(atoi(value), 0, 3);
		else if (!strcmp(key, "vi_timing"))
			viTiming = !strcmp(value, "compatible") ? 1 : 0;
		else if (!strncmp(key, "pak_", 4) && key[4] >= '1' && key[4] <= '4' && !key[5])
			pak[key[4] - '1'] = !strcmp(value, "controller") ? 1 : !strcmp(value, "rumble") ? 2 : !strcmp(value, "none") ? 3 : 0;
		else if (!strcmp(key, "rsp_parallel"))
			rspParallel = !strcmp(value, "recompiler") ? 2 : !strcmp(value, "parallel") ? 1 : 0;
		else if (!strcmp(key, "cpu_recompiler"))
			cpuRecompiler = !strcmp(value, "fast") ? 2 : (!strcmp(value, "exact") || !strcmp(value, "on")) ? 1 : 0;
		else if (!strcmp(key, "idle_thread"))
			idleThread = !strcmp(value, "skip") ? 1 : 0;
		else if (!strcmp(key, "save_types"))
			saveTypes = !strcmp(value, "mister") ? 1 : 0;
		else if (!strcmp(key, "auto_pak"))
			autoPak = !strcmp(value, "mister") ? 1 : 0;
		else if (!strcmp(key, "ignore_tlb"))
			ignoreTlb = !strcmp(value, "on") ? 1 : 0;
		else if (!strcmp(key, "cpu_timing"))
			cpuTiming = !strcmp(value, "fast") ? 1 : 0;
		else if (!strcmp(key, "rdp_timing"))
			rdpTiming = !strcmp(value, "instant") ? 1 : !strcmp(value, "detailed") ? 2 : 0;
		else if (!strcmp(key, "overclock_speed"))
			overclockSpeed = std::clamp(atoi(value), 0, 6);
		else if (!strcmp(key, "deinterlace"))
			deinterlace = !strcmp(value, "bob") ? 0 : 1;
		else if (!strcmp(key, "hotkeys"))
			hotkeys = strcmp(value, "off") != 0;
		else if (!strcmp(key, "quickmenu_tap"))
			quickmenuTap = strcmp(value, "off") != 0;
		else if (!strcmp(key, "update_check"))
			updateCheck = strcmp(value, "off") != 0;
		else if (!strcmp(key, "early_warning_seen"))
			earlyWarningSeen = !strcmp(value, "on");
		else if (!strcmp(key, "write_helper"))
			writeHelper = strcmp(value, "off") != 0;
		else if (!strncmp(key, "hotkey_", 7))
			for (size_t i = 0; i < hotkey.size(); i++)
				if (!strcmp(key + 7, kHotkeyActions[i].key)) {
					char *end = nullptr;
					const long v = strtol(value, &end, 10);
					hotkey[i] = end == value ? -1 : std::clamp((int)v, -1, 17); /* ("off" and the like: none) */
				}
	}
	fclose(f);
	/* One test build (64d2321) saved native_texrect = off and deinterlace = bob as its defaults: the
	   upscaled texture rectangles drew lines between the strips games draw backgrounds with (the
	   console, 2026-11-26). A file from before picture_defaults 2 takes the defaults again, once. */
	if (pictureDefaults < 2) {
		nativeTexRect = true;
		deinterlace = 1;
		pictureDefaults = 2;
		save();
	}
	setenv("PSGOPHER_WRITE_HELPER", writeHelper ? "1" : "0", 1); /* (read by the share copy: write_broker.cpp) */
}

bool TitleSettings::save() const
{
	/* the share copy reads it when a game is started from the list, which is after the list's edit saves */
	setenv("PSGOPHER_WRITE_HELPER", writeHelper ? "1" : "0", 1);
	char text[16384];
	snprintf(text, sizeof(text),
		"# PSGopher's own settings (Gopher64's are in config.json). The game list's Settings write\n"
		"# this file; editing it over FTP works too.\n"
		"#\n"
		"# display: 60   59.94 Hz, the N64's own rate (PAL games' 50 Hz alternate one and two refreshes)\n"
		"#          120  119.88 Hz\n"
		"#          vrr  119.88 Hz with variable refresh: each frame shown when it is ready (NTSC and PAL\n"
		"#               alike), on a TV that has it; otherwise as 120\n"
		"# (read when the title starts: the display is opened once)\n"
		"display = %s\n"
		"\n"
		"# hdr: on sends HDR10 when the console's own output is HDR (its settings, and the TV); otherwise SDR\n"
		"hdr = %s\n"
		"# hdr_white: the nits white is shown at (80 to 400; 203 is HDR's reference)\n"
		"hdr_white = %d\n"
		"# hdr_peak: the nits the brightest parts of the picture are raised to (0 off; up to 4000)\n"
		"hdr_peak = %d\n"
		"\n"
		"# stats: on shows the stats overlay in a game (VIs, speed, CPU, waits, audio, frame times)\n"
		"stats = %s\n"
		"\n"
		"# expansion_pak: the N64's Expansion Pak (8 MB instead of 4): auto leaves it on, except for a game that\n"
		"# misbehaves with it (ps5/gamedata/expansion-pak.tsv); on and off force it. A game's own setting wins\n"
		"expansion_pak = %s\n"
		"\n"
		"# audio_buffer: the sound Gopher64 keeps queued, in VIs (a 60th of a second each): 2 is\n"
		"# Gopher64's own (the least delay), 4 about Crux2's, 6 and 8 for more room (more delay)\n"
		"audio_buffer = %d\n"
		"\n"
		"# shader_compile: parallel-rdp's shading pipelines for each state, until compiled drawn with\n"
		"# the slower general one: 1 one background thread (Gopher64's), 4 four\n"
		"shader_compile = %s\n"
		"# driver_thread: on records and submits the graphics commands on a thread of their own (Crux2's)\n"
		"driver_thread = %s\n"
		"# gpu_timing: on writes the GPU's time in each of parallel-rdp's stages to the boot log (gpu: lines)\n"
		"gpu_timing = %s\n"
		"# slow_capture: on measures a slow moment in a game (below 95%% for 3 s) into the boot log\n"
		"slow_capture = %s\n"
		"# wave32: on runs the GPU's compute shaders 32 wide (RADV's default is 64); small_types: on lets\n"
		"# parallel-rdp use 8 and 16-bit arithmetic (it turns that off on RADV). Measured with gpu_timing\n"
		"wave32 = %s\n"
		"small_types = %s\n"
		"# rdp_layout: how the upscaled copy of RDRAM is laid out: 2 a pixel's samples together (the default),\n"
		"# 0 parallel-rdp's own (a copy of RDRAM per sample, 8 MiB apart)\n"
		"rdp_layout = %d\n"
		"# keep_gpu_memory: on keeps the GPU's large memory blocks (the upscaled picture's) for reuse instead of\n"
		"# giving each back and asking the console for it again (which stalled games for seconds); off gives them back\n"
		"keep_gpu_memory = %s\n"
		"\n"
		"# The picture (BENCH, Video). final_filter: how the picture is scaled to the screen: sharp (crisp texels, a\n"
		"# one-pixel blend at their edges), bilinear, nearest, bicubic (Catmull-Rom) or lanczos (3 lobes); the CRT\n"
		"# shader, when on, takes the filter's place\n"
		"final_filter = %s\n"
		"# vi_bilinear: the N64's video interface's own smoothing when it scales: auto (off from 4x up), on, off\n"
		"vi_bilinear = %s\n"
		"# vi_aa, dither_filter, divot_filter: the video interface's anti-aliasing and two filters: on or off;\n"
		"# gamma_dither: its noise on the gamma curve (the N64's, a game's own choice): on or off\n"
		"vi_aa = %s\n"
		"dither_filter = %s\n"
		"divot_filter = %s\n"
		"gamma_dither = %s\n"
		"# native_texrect: on draws texture rectangles at the N64's resolution (the renderer's own way; off draws them upscaled)\n"
		"native_texrect = %s\n"
		"# crop_overscan: pixels cropped at each edge of the N64's picture: 0, 8 or 16\n"
		"crop_overscan = %d\n"
		"# downsample: steps the upscaled picture is scaled down by (0 off, 1 half, 2 a quarter, 3 an eighth; never below\n"
		"# the N64's resolution). SSAA downscaling (Gopher64's) takes it all the way whatever this says\n"
		"downsample = %d\n"
		"# deinterlace: bob shows each field on its own; blend merges each with the one before\n"
		"deinterlace = %s\n"
		"# picture_defaults: which defaults of the picture rows this file has taken (not a setting)\n"
		"picture_defaults = %d\n"
		"\n"
		"# hotkeys: Gopher64's, its Hotkey Activator (the touch pad by default) held and a button: on or off;\n"
		"# hotkey_<action>: the N64 button by Gopher64's input number (0 D Right, 1 D Left, 2 D Down, 3 D Up,\n"
		"# 4 Start, 5 Z, 6 B, 7 A, 8 C Right, 9 C Left, 10 C Down, 11 C Up, 12 R, 13 L), -1 none\n"
		"hotkeys = %s\n"
		"# quickmenu_tap: a touch pad tap opens the quick menu (on whenever nothing else leaves a game)\n"
		"quickmenu_tap = %s\n"
		"\n"
		"# write_helper: on has the write broker (write-broker.elf, a payload of its own) write a ROM copied from\n"
		"# a share into the play cache: the console holds back the title's own writes after about 1.3 GiB; the\n"
		"# broker's it doesn't. Off, or when it fails: the title writes the copy itself\n"
		"write_helper = %s\n"
		"\n"
		"# update_check: on asks GitHub whether a newer release is out each time the title starts (nothing is\n"
		"# downloaded without asking: BENCH, Console, Check for Updates)\n"
		"update_check = %s\n"
		"\n"
		"# early_warning_seen: on once the early-build warning at the first start was accepted (not a setting: delete the\n"
		"# line, or the file, to see it again)\n"
		"early_warning_seen = %s\n",
		display.c_str(), hdr ? "on" : "off", hdrWhite, hdrPeak, stats ? "on" : "off", expansionPak == 1 ? "on" : expansionPak == 2 ? "off" : "auto", audioBuffer,
		shaderCompile.c_str(), driverThread ? "on" : "off", gpuTiming ? "on" : "off", slowCapture ? "on" : "off", wave32 ? "on" : "off", smallTypes ? "on" : "off", rdpLayout, keepGpuMemory ? "on" : "off",
		kFinalFilterWords[std::clamp(finalFilter, 0, 4)], viBilinear == 1 ? "on" : viBilinear == 2 ? "off" : "auto",
		viAa ? "on" : "off", ditherFilter ? "on" : "off", divotFilter ? "on" : "off", gammaDither ? "on" : "off", nativeTexRect ? "on" : "off",
		cropOverscan, downsample, deinterlace == 1 ? "blend" : "bob", pictureDefaults, hotkeys ? "on" : "off", quickmenuTap ? "on" : "off", writeHelper ? "on" : "off", updateCheck ? "on" : "off", earlyWarningSeen ? "on" : "off");
	{
		std::string lines;
		for (size_t i = 0; i < hotkey.size(); i++)
			lines += std::string("hotkey_") + kHotkeyActions[i].key + " = " + std::to_string(hotkey[i]) + "\n";
		const size_t used = strlen(text);
		snprintf(text + used, sizeof(text) - used, "%s", lines.c_str());
	}
	{
		const size_t used = strlen(text);
		snprintf(text + used, sizeof(text) - used,
		         "\n# overclock_speed: the N64 CPU's clock when Overclock N64 CPU (Gopher64's switch, in its config.json) is on:\n"
		         "# 0 125 MHz (Gopher64's), 1 150 MHz, 2 187.5 MHz (twice the N64's), 3 250 MHz, 4 281.25 MHz (three times), 5 375 MHz, 6 468.75 MHz (five times)\n"
		         "overclock_speed = %d\n"
		         "# dd_ipl: the 64DD IPL (the drive's BIOS, a 4 MB dump) a disk starts with; empty: the first known IPL in\n"
		         "# /data/psgopher/data/64dd\n"
		         "dd_ipl = %s\n"
		         "# rdp_timing: accurate (the RDP takes the time Gopher64's model gives its drawing; heavy scenes lag as on an\n"
		         "# N64), instant (drawing takes no emulated time, as in most emulators) or detailed (PSGopher's model of the\n"
		         "# RDP's memory traffic, fitted to measurements of the hardware: slower drawing than accurate's)\n"
		         "rdp_timing = %s\n"
		         "# cpu_timing: accurate (the CPU waits for memory as an N64's does: cache fills, uncached memory, cartridge\n"
		         "# reads) or fast (those waits left out, as in most emulators)\n"
		         "cpu_timing = %s\n"
		         "# vi_timing: accurate (a picture's field lasts what the video registers give it) or compatible (a field\n"
		         "# shorter than any television's lasts 1/60 s, as in Mupen64Plus: romhacks made on it set such fields)\n"
		         "vi_timing = %s\n"
		         "# idle_thread: run (an idle thread that only gives the CPU back to libultra, in a loop, is run as it is) or\n"
		         "# skip (while no other thread can run, the time goes straight to the next event, as for an idle loop)\n"
		         "idle_thread = %s\n"
		         "# save_types: gopher64 (Gopher64's list of the games' save memory; any other game has a 4 Kbit EEPROM and SRAM) or\n"
		         "# mister (MiSTer's N64 ROM database, gamedata/mister-n64.tsv, where it names the save memory)\n"
		         "save_types = %s\n"
		         "# auto_pak: gopher64 (the pak_N setting auto is a Controller Pak) or mister (a Rumble Pak for a cartridge MiSTer's\n"
		         "# database lists with a Rumble Pak and no Controller Pak)\n"
		         "auto_pak = %s\n"
		         "# ignore_tlb: off (a load or a store whose address the TLB does not map raises the N64's exception) or on (it\n"
		         "# is skipped, as some emulators do; some romhacks rely on it)\n"
		         "ignore_tlb = %s\n",
		         overclockSpeed, ddIpl.c_str(), rdpTiming == 1 ? "instant" : rdpTiming == 2 ? "detailed" : "accurate", cpuTiming ? "fast" : "accurate", viTiming ? "compatible" : "accurate",
		         idleThread ? "skip" : "run", saveTypes ? "mister" : "gopher64", autoPak ? "mister" : "gopher64",
		         ignoreTlb ? "on" : "off");
	}
	{
		static const char *const kPakWords[] = { "auto", "controller", "rumble", "none" };
		const size_t used = strlen(text);
		snprintf(text + used, sizeof(text) - used,
		         "# pak_1 .. pak_4: the pak in each port's controller at the start: auto (Gopher64's: a Controller Pak, a Transfer\n"
		         "# Pak with a Game Boy ROM), controller, rumble or none; the quick menu's Swap Pak changes player 1's\n"
		         "pak_1 = %s\npak_2 = %s\npak_3 = %s\npak_4 = %s\n"
		         "# thread_layout: on keeps the emulation thread on a core of its own (its second hardware thread empty), the\n"
		         "# graphics driver's recording thread on another, and the rest on the others (Crux2's layout)\n"
		         "thread_layout = %s\n"
		         "# rsp_parallel: original (Gopher64's: the RSP in bursts between the VR4300's events, on the emulation thread)\n"
		         "# or parallel (each RSP task on a second core while the VR4300 goes on; its timing is not Gopher64's) or\n"
		         "# recompiler (parallel, each task in ParaLLEl-RSP's recompiled code)\n"
		         "rsp_parallel = %s\n"
		         "# cpu_recompiler: off (Gopher64's VR4300 interpreter), exact (PSGopher's recompiler: the interpreter's results,\n"
		         "# cycle for cycle) or fast (the instruction cache not emulated, its time not counted: not Gopher64's timing)\n"
		         "cpu_recompiler = %s\n",
		         kPakWords[std::clamp(pak[0], 0, 3)], kPakWords[std::clamp(pak[1], 0, 3)], kPakWords[std::clamp(pak[2], 0, 3)],
		         kPakWords[std::clamp(pak[3], 0, 3)], threadLayout ? "on" : "off",
		         rspParallel == 2 ? "recompiler" : rspParallel ? "parallel" : "original", cpuRecompiler == 2 ? "fast" : cpuRecompiler ? "exact" : "off");
	}
	{
		static const char *const kSharpeningWords[] = { "off", "low", "medium", "high" };
		const size_t used = strlen(text);
		snprintf(text + used, sizeof(text) - used,
		         "\n# post_aa: anti-aliasing at the screen's resolution, after the final filter: off or fxaa (NVIDIA FXAA 3.11)\n"
		         "post_aa = %s\n"
		         "# sharpening: AMD FidelityFX CAS at the screen's resolution, after post_aa: off, low, medium or high\n"
		         "sharpening = %s\n"
		         "# frame_generation: off or on (Crux2's: pictures made between a 30 or 20 a second game's own, by AMD FSR 3's\n"
		         "# optical flow and Crux2's passes; everything is shown a VI later while it makes them)\n"
		         "frame_generation = %s\n"
		         "# frame_generation_method: mihawkgen (Mihawk's trained network) or flow (AMD FSR 3's optical flow)\n"
		         "frame_generation_method = %s\n"
		         "# frame_generation_quality: performance, balanced or best (the optical flow's: the size the motion is searched at)\n"
		         "frame_generation_quality = %s\n",
		         postAa == 1 ? "fxaa" : "off", kSharpeningWords[std::clamp(sharpening, 0, 3)], frameGen ? "on" : "off",
		         frameGenMethod == 1 ? "flow" : "mihawkgen", frameGenQuality == 0 ? "performance" : frameGenQuality == 2 ? "best" : "balanced");
	}
	/* one write of a small file, beside it first */
	const std::string path = file.empty() ? kTitleSettingsFile : file;
	const std::string temporary = path + ".new";
	FILE *f = fopen(temporary.c_str(), "w");
	if (!f)
		return false;
	const size_t n = strlen(text);
	const bool ok = fwrite(text, 1, n, f) == n;
	fclose(f);
	if (!ok || rename(temporary.c_str(), path.c_str()) != 0) {
		unlink(temporary.c_str());
		return false;
	}
	chmod(path.c_str(), 0666);
	return true;
}

/* The settings a game can have of its own, by their BENCH rows' keys (one table: the rows, the per-game file and its
 * application all go through it) */
namespace {
struct Field {
	const char *key;
	int64_t (*get)(const TitleSettings &);
	void (*set)(TitleSettings &, int64_t);
};
const Field kFields[] = {
	{ "expansion_pak", [](const TitleSettings &t) -> int64_t { return t.expansionPak; }, [](TitleSettings &t, int64_t v) { t.expansionPak = (int)std::clamp<int64_t>(v, 0, 2); } },
	{ "shader_compile", [](const TitleSettings &t) -> int64_t { return atoi(t.shaderCompile.c_str()); },
	  [](TitleSettings &t, int64_t v) { t.shaderCompile = v == 4 ? "4" : "1"; } },
	{ "driver_thread", [](const TitleSettings &t) -> int64_t { return t.driverThread; }, [](TitleSettings &t, int64_t v) { t.driverThread = v != 0; } },
	{ "wave32", [](const TitleSettings &t) -> int64_t { return t.wave32; }, [](TitleSettings &t, int64_t v) { t.wave32 = v != 0; } },
	{ "small_types", [](const TitleSettings &t) -> int64_t { return t.smallTypes; }, [](TitleSettings &t, int64_t v) { t.smallTypes = v != 0; } },
	{ "rdp_layout", [](const TitleSettings &t) -> int64_t { return t.rdpLayout; }, [](TitleSettings &t, int64_t v) { t.rdpLayout = v == 0 ? 0 : 2; } },
	{ "keep_gpu_memory", [](const TitleSettings &t) -> int64_t { return t.keepGpuMemory; }, [](TitleSettings &t, int64_t v) { t.keepGpuMemory = v != 0; } },
	{ "audio_buffer", [](const TitleSettings &t) -> int64_t { return t.audioBuffer; },
	  [](TitleSettings &t, int64_t v) { t.audioBuffer = (int)std::clamp<int64_t>(v, 2, 8) / 2 * 2; } },
	{ "final_filter", [](const TitleSettings &t) -> int64_t { return t.finalFilter; }, [](TitleSettings &t, int64_t v) { t.finalFilter = (int)std::clamp<int64_t>(v, 0, 4); } },
	{ "post_aa", [](const TitleSettings &t) -> int64_t { return t.postAa; }, [](TitleSettings &t, int64_t v) { t.postAa = v == 1 ? 1 : 0; } },
	{ "frame_generation", [](const TitleSettings &t) -> int64_t { return t.frameGen; }, [](TitleSettings &t, int64_t v) { t.frameGen = v ? 1 : 0; } },
	{ "frame_generation_method", [](const TitleSettings &t) -> int64_t { return t.frameGenMethod; },
	  [](TitleSettings &t, int64_t v) { t.frameGenMethod = v == 1 ? 1 : 0; } },
	{ "frame_generation_quality", [](const TitleSettings &t) -> int64_t { return t.frameGenQuality; },
	  [](TitleSettings &t, int64_t v) { t.frameGenQuality = (int)std::clamp<int64_t>(v, 0, 2); } },
	{ "sharpening", [](const TitleSettings &t) -> int64_t { return t.sharpening; }, [](TitleSettings &t, int64_t v) { t.sharpening = (int)std::clamp<int64_t>(v, 0, 3); } },
	{ "vi_bilinear", [](const TitleSettings &t) -> int64_t { return t.viBilinear; }, [](TitleSettings &t, int64_t v) { t.viBilinear = (int)std::clamp<int64_t>(v, 0, 2); } },
	{ "vi_aa", [](const TitleSettings &t) -> int64_t { return t.viAa; }, [](TitleSettings &t, int64_t v) { t.viAa = v != 0; } },
	{ "dither_filter", [](const TitleSettings &t) -> int64_t { return t.ditherFilter; }, [](TitleSettings &t, int64_t v) { t.ditherFilter = v != 0; } },
	{ "divot_filter", [](const TitleSettings &t) -> int64_t { return t.divotFilter; }, [](TitleSettings &t, int64_t v) { t.divotFilter = v != 0; } },
	{ "gamma_dither", [](const TitleSettings &t) -> int64_t { return t.gammaDither; }, [](TitleSettings &t, int64_t v) { t.gammaDither = v != 0; } },
	{ "native_texrect", [](const TitleSettings &t) -> int64_t { return t.nativeTexRect; }, [](TitleSettings &t, int64_t v) { t.nativeTexRect = v != 0; } },
	{ "crop_overscan", [](const TitleSettings &t) -> int64_t { return t.cropOverscan; },
	  [](TitleSettings &t, int64_t v) { t.cropOverscan = v >= 16 ? 16 : v >= 8 ? 8 : 0; } },
	{ "downsample", [](const TitleSettings &t) -> int64_t { return t.downsample; }, [](TitleSettings &t, int64_t v) { t.downsample = (int)std::clamp<int64_t>(v, 0, 3); } },
	{ "vi_timing", [](const TitleSettings &t) -> int64_t { return t.viTiming; }, [](TitleSettings &t, int64_t v) { t.viTiming = v ? 1 : 0; } },
	{ "cpu_timing", [](const TitleSettings &t) -> int64_t { return t.cpuTiming; }, [](TitleSettings &t, int64_t v) { t.cpuTiming = v ? 1 : 0; } },
	{ "cpu_recompiler", [](const TitleSettings &t) -> int64_t { return t.cpuRecompiler; }, [](TitleSettings &t, int64_t v) { t.cpuRecompiler = (int)std::clamp<int64_t>(v, 0, 2); } },
	{ "idle_thread", [](const TitleSettings &t) -> int64_t { return t.idleThread; }, [](TitleSettings &t, int64_t v) { t.idleThread = v ? 1 : 0; } },
	{ "save_types", [](const TitleSettings &t) -> int64_t { return t.saveTypes; }, [](TitleSettings &t, int64_t v) { t.saveTypes = v ? 1 : 0; } },
	{ "auto_pak", [](const TitleSettings &t) -> int64_t { return t.autoPak; }, [](TitleSettings &t, int64_t v) { t.autoPak = v ? 1 : 0; } },
	{ "ignore_tlb", [](const TitleSettings &t) -> int64_t { return t.ignoreTlb; }, [](TitleSettings &t, int64_t v) { t.ignoreTlb = v ? 1 : 0; } },
	{ "rsp_parallel", [](const TitleSettings &t) -> int64_t { return t.rspParallel; },
	  [](TitleSettings &t, int64_t v) { t.rspParallel = (int)std::clamp<int64_t>(v, 0, 2); } },
	{ "pak_1", [](const TitleSettings &t) -> int64_t { return t.pak[0]; }, [](TitleSettings &t, int64_t v) { t.pak[0] = (int)std::clamp<int64_t>(v, 0, 3); } },
	{ "pak_2", [](const TitleSettings &t) -> int64_t { return t.pak[1]; }, [](TitleSettings &t, int64_t v) { t.pak[1] = (int)std::clamp<int64_t>(v, 0, 3); } },
	{ "pak_3", [](const TitleSettings &t) -> int64_t { return t.pak[2]; }, [](TitleSettings &t, int64_t v) { t.pak[2] = (int)std::clamp<int64_t>(v, 0, 3); } },
	{ "pak_4", [](const TitleSettings &t) -> int64_t { return t.pak[3]; }, [](TitleSettings &t, int64_t v) { t.pak[3] = (int)std::clamp<int64_t>(v, 0, 3); } },
	{ "rdp_timing", [](const TitleSettings &t) -> int64_t { return t.rdpTiming; }, [](TitleSettings &t, int64_t v) { t.rdpTiming = (int)std::clamp<int64_t>(v, 0, 2); } },
	{ "overclock_speed", [](const TitleSettings &t) -> int64_t { return t.overclockSpeed; },
	  [](TitleSettings &t, int64_t v) { t.overclockSpeed = (int)std::clamp<int64_t>(v, 0, 6); } },
	{ "deinterlace", [](const TitleSettings &t) -> int64_t { return t.deinterlace; }, [](TitleSettings &t, int64_t v) { t.deinterlace = v == 1 ? 1 : 0; } },
};
const Field *fieldOf(const std::string &key)
{
	for (const Field &f : kFields)
		if (key == f.key)
			return &f;
	return nullptr;
}
} // namespace

bool TitleSettings::isField(const std::string &key) { return fieldOf(key) != nullptr; }
int64_t TitleSettings::value(const std::string &key) const
{
	const Field *f = fieldOf(key);
	return f ? f->get(*this) : -1;
}
bool TitleSettings::assign(const std::string &key, int64_t v)
{
	const Field *f = fieldOf(key);
	if (f)
		f->set(*this, v);
	return f != nullptr;
}

void TitleSettings::applyDisplay(const std::string &titleDir) const
{
	/* Crux2's RADV (patches 0015/0016) reads the title's param.json, which declares 119.88 Hz: at
	 * 60 Hz it is given none (/dev/null, as OGBox does) and PS5_VIDEOOUT_59HZ; at 120 Hz and with
	 * variable refresh the title folder's copy, which outside the sandbox is no longer at /app0 */
	const std::string declared = titleDir + "/sce_sys/param.json";
	struct stat st;
	const bool there = stat(declared.c_str(), &st) == 0;
	if (display == "60") {
		setenv("PS5_VIDEOOUT_59HZ", "1", 1);
		setenv("PS5_VIDEOOUT_PARAM_JSON", "/dev/null", 1);
		say("display: 59.94 Hz (%s: display = 60)", kTitleSettingsFile);
		return;
	}
	if (there)
		setenv("PS5_VIDEOOUT_PARAM_JSON", declared.c_str(), 1);
	if (display == "vrr")
		setenv("PS5_VIDEOOUT_VRR", "1", 1);
	say("display: 119.88 Hz%s asked for; the driver reads the declaration from %s", display == "vrr" ? " with variable refresh" : "",
		there ? declared.c_str() : "/app0 (the title folder has no sce_sys/param.json)");
}

void TitleSettings::applyHdr() const
{
	/* (the audio buffer goes with it: the same moment, before each game) */
	setenv("PSGOPHER_AUDIO_VIS", std::to_string(audioBuffer).c_str(), 1);
	say("audio: %d VIs of sound kept queued (psgopher.ini: audio_buffer)", audioBuffer);
	/* parallel-rdp's shading pipelines and the driver's thread: read when the game's device starts */
	unsetenv("PARALLEL_RDP_FORCE_SYNC_SHADER");
	setenv("PSGOPHER_RDP_COMPILE_THREADS", shaderCompile.c_str(), 1);
	if (wave32)
		setenv("RADV_PERFTEST", "cswave32", 1);
	else
		unsetenv("RADV_PERFTEST");
	if (smallTypes)
		setenv("PARALLEL_RDP_SMALL_TYPES", "1", 1);
	else
		unsetenv("PARALLEL_RDP_SMALL_TYPES");
	/* the upscaled RDRAM's layout: read when the game's renderer makes its buffers (rdp_init logs it) */
	setenv("PSGOPHER_RDP_LAYOUT", rdpLayout == 0 ? "0" : "2", 1);
	/* parallel-rdp's command processing: read when the game's video starts (src/ui/video.rs; rdp_init logs which) */
	setenv("PSGOPHER_RDP_THREADED", "0", 1); /* (the threaded path stays in the core, unused) */
	/* read when the game's device starts (vulkan/memory_allocator.cpp logs what it does) */
	setenv("PSGOPHER_KEEP_GPU_MEMORY", keepGpuMemory ? "1" : "0", 1);
	/* the picture: read when the game's renderer starts (rdp_init logs them) */
	setenv("PSGOPHER_FINAL_FILTER", kFinalFilterWords[std::clamp(finalFilter, 0, 4)], 1);
	setenv("PSGOPHER_POST_AA", postAa == 1 ? "fxaa" : "off", 1);
	setenv("PSGOPHER_FRAMEGEN_MODE", frameGen ? "on" : "off", 1);
	setenv("PSGOPHER_FRAMEGEN_METHOD", frameGenMethod == 1 ? "flow" : "mihawkgen", 1);
	setenv("PSGOPHER_FRAMEGEN_QUALITY", frameGenQuality == 0 ? "performance" : frameGenQuality == 2 ? "best" : "balanced", 1);
	{
		static const char *const kSharpeningWords[] = { "off", "low", "medium", "high" };
		setenv("PSGOPHER_SHARPENING", kSharpeningWords[std::clamp(sharpening, 0, 3)], 1);
	}
	setenv("PSGOPHER_VI_BILINEAR", viBilinear == 1 ? "on" : viBilinear == 2 ? "off" : "auto", 1);
	setenv("PSGOPHER_VI_AA", viAa ? "1" : "0", 1);
	setenv("PSGOPHER_DITHER_FILTER", ditherFilter ? "1" : "0", 1);
	setenv("PSGOPHER_DIVOT_FILTER", divotFilter ? "1" : "0", 1);
	setenv("PSGOPHER_GAMMA_DITHER", gammaDither ? "1" : "0", 1);
	setenv("PSGOPHER_NATIVE_TEXRECT", nativeTexRect ? "1" : "0", 1);
	setenv("PSGOPHER_CROP_OVERSCAN", std::to_string(cropOverscan).c_str(), 1);
	setenv("PSGOPHER_DOWNSAMPLE", std::to_string(downsample).c_str(), 1);
	/* the CPU's clock with Overclock on: read when the game's CPU starts (cpu.rs) */
	static const char *const kOverclockHz[] = { "125000000", "150000000", "187500000", "250000000", "281250000", "375000000", "468750000" };
	setenv("PSGOPHER_OVERCLOCK_HZ", kOverclockHz[std::clamp(overclockSpeed, 0, 6)], 1);
	/* the 64DD IPL chosen in BENCH: read when a disk starts (lib.rs) */
	setenv("PSGOPHER_DD_IPL", ddIpl.c_str(), 1);
	/* the RDP's timing: read when the game's renderer starts (rdp_init logs it) */
	setenv("PSGOPHER_RDP_TIMING", rdpTiming == 1 ? "instant" : rdpTiming == 2 ? "detailed" : "accurate", 1);
	/* the CPU's memory stalls: read when the game's CPU starts (cpu.rs) */
	setenv("PSGOPHER_CPU_TIMING", cpuTiming ? "fast" : "accurate", 1);
	/* the VI's field length: read when the game's VI starts (vi.rs) */
	setenv("PSGOPHER_VI_TIMING", viTiming ? "compatible" : "accurate", 1);
	/* an idle thread's yield loop: read when the game's CPU starts (cpu.rs) */
	setenv("PSGOPHER_IDLE_YIELD", idleThread ? "skip" : "run", 1);
	/* MiSTer's N64 ROM database for the save memory and Auto's pak: read when the game's saves and PIF start
	 * (psgopher_romdb.rs; PSGOPHER_ROMDB, the file's path, is set once the title folder is known: menu.cpp) */
	setenv("PSGOPHER_ROMDB_SAVES", saveTypes ? "1" : "0", 1);
	setenv("PSGOPHER_ROMDB_PAKS", autoPak ? "1" : "0", 1);
	/* TLB misses of loads and stores: read when the game's CPU starts (cpu.rs, tlb.rs) */
	setenv("PSGOPHER_IGNORE_TLB", ignoreTlb ? "1" : "0", 1);
	/* the RSP's tasks: read when the game's RSP starts (rsp_parallel.rs) */
	setenv("PSGOPHER_RSP_PARALLEL", rspParallel == 2 ? "recompiler" : rspParallel ? "on" : "off", 1);
	say("rsp: %s", rspParallel == 2 ? "recompiler (each task on a second core, in ParaLLEl-RSP's recompiled code)"
	               : rspParallel   ? "parallel (each task on a second core while the VR4300 goes on)"
	                               : "original (Gopher64's bursts on the emulation thread)");
	/* the VR4300: read when the game's CPU starts (cpu_jit.rs) */
	setenv("PSGOPHER_CPU_JIT", cpuRecompiler == 2 ? "fast" : cpuRecompiler ? "on" : "off", 1);
	say("cpu: %s", cpuRecompiler == 2 ? "fast recompiler (no instruction cache: blocks from RDRAM, chained; not Gopher64's timing)"
	               : cpuRecompiler    ? "recompiler (the interpreter's results, cycle for cycle)"
	                                  : "original (Gopher64's interpreter)");
	/* each port's pak at the start: read when the PIF starts (pif.rs) */
	{
		static const char *const kPakWords[] = { "auto", "controller", "rumble", "none" };
		std::string paks;
		for (int i = 0; i < 4; i++)
			paks += std::string(i ? "," : "") + kPakWords[std::clamp(pak[i], 0, 3)];
		setenv("PSGOPHER_PAKS", paks.c_str(), 1);
	}
	setenv("PSGOPHER_DEINTERLACE", deinterlace == 1 ? "blend" : "bob", 1);
	say("rdp: compute waves %d wide, 8/16-bit arithmetic %s%s", wave32 ? 32 : 64, smallTypes ? "on" : "off (parallel-rdp's choice on RADV)",
	    gpuTiming ? ", GPU timing on" : "");
	setenv("PSGOPHER_SLOW_CAPTURE", slowCapture ? "1" : "0", 1);
	if (gpuTiming)
		setenv("PARALLEL_RDP_BENCH", "2", 1);
	else
		unsetenv("PARALLEL_RDP_BENCH");
	setenv("PSGOPHER_THREAD_LAYOUT", threadLayout ? "on" : "off", 1);
	if (driverThread)
		setenv("RADV_THREADED_RECORDING", "1", 1);
	else
		unsetenv("RADV_THREADED_RECORDING");
	/* the hotkeys, and the quick menu's tap (on when nothing else would leave the game) */
	{
		std::string table = std::string("on=") + (hotkeys ? "1" : "0");
		for (size_t i = 0; i < hotkey.size(); i++)
			table += std::string(",") + kHotkeyActions[i].key + "=" + std::to_string(hotkey[i]);
		setenv("PSGOPHER_HOTKEYS", table.c_str(), 1);
		const bool tap = canLeaveGame() ? quickmenuTap : true;
		setenv("PSGOPHER_QUICKMENU_TAP", tap ? "1" : "0", 1);
		say("hotkeys: %s; the quick menu's tap %s%s", hotkeys ? "on" : "off", tap ? "on" : "off",
		    tap && !quickmenuTap ? " (kept on: nothing else leaves the game)" : "");
	}
	say("rdp: shading pipelines %s; the driver %s", shaderCompile == "4" ? "compiled by four background threads" : "compiled by one background thread (Gopher64's)",
	    driverThread ? "records on a thread of its own" : "records on the emulation thread");
	if (!hdr) {
		unsetenv("PSGOPHER_HDR");
		return;
	}
	setenv("PSGOPHER_HDR", "1", 1);
	setenv("PSGOPHER_HDR_WHITE", std::to_string(hdrWhite).c_str(), 1);
	setenv("PSGOPHER_HDR_PEAK", std::to_string(hdrPeak).c_str(), 1);
	say("display: HDR10 asked for: white %d nits, highlights %d nits", hdrWhite, hdrPeak);
}

} // namespace psgopher

/*
 * PSGopher - where the title's threads run while a game plays (Crux2's thread layout,
 * ps5/frontend/ps5_thread_layout.cpp there): the emulation thread (the VR4300, the RSP and
 * parallel-rdp's command processing, all on one thread) on processor 0 with processor 1, the
 * other hardware thread of its core, left empty; the graphics driver's recording thread on core 1
 * (processors 2 and 3); every other thread of the title on processors 4 to 12. A Zen 2 core running
 * two threads splits its queues between them, and the driver's recording thread spins for work
 * between batches (Crux2's finding), so sharing a core with it leaves the emulation thread half a
 * core. With the RSP in parallel (rsp_parallel.rs) its worker gets processor 4 (5 left empty), and the
 * rest is 6 to 12. BENCH > Video > Thread Layout (thread_layout in psgopher.ini), off by default.
 *
 * Threads inherit their creator's processors (FreeBSD's cpusets): the title is kept to 4-12 before
 * the game starts, so the threads the emulation thread starts while the game sets up (parallel-rdp's,
 * the driver's) get 4-12; the emulation thread takes processor 0 at its first VI, and a thread it
 * starts after that shares processor 0 with it.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Additional term (GPL-3.0 section 7(b)): keep the attribution "PSGopher by Press5elect"; see NOTICE.
 */
#include <errno.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/cpuset.h>

void say(const char *format, ...) __attribute__((format(printf, 1, 2)));

/* a title's logical processors (0 to 12; 2n and 2n+1 are one core's two threads) */
#define TITLE_MASK 0x1FFFull
#define EMULATION_MASK 0x1ull
#define DRIVER_MASK 0xCull
#define RSP_MASK 0x10ull
#define REST_MASK (TITLE_MASK & ~0x3Full)

static atomic_bool layout_on;
static atomic_int layout_generation; /* one more at each game's start: the RSP's worker places itself again */

/* the set at the size the console's kernel keeps (one of sizeof(cpuset_t) can be refused with
 * ERANGE; the first 64 bits hold every processor there is): 0, or the error (Crux2's) */
static int set_affinity(cpuwhich_t which, uint64_t mask)
{
   cpuset_t set;
   CPU_ZERO(&set);
   for (int c = 0; c < 64; c++)
      if ((mask >> c) & 1u)
         CPU_SET(c, &set);
   int error = ERANGE;
   const size_t sizes[] = { 8, 16, sizeof(set) };
   for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
      error = cpuset_setaffinity(CPU_LEVEL_WHICH, which, -1, sizes[i], &set) == 0 ? 0 : errno;
      if (error != ERANGE)
         break;
   }
   return error;
}

static void pin_calling_thread(uint64_t mask, const char *what)
{
   const int error = set_affinity(CPU_WHICH_TID, mask & TITLE_MASK);
   if (error)
      say("threads: %s could not be kept to processors 0x%llx (errno %d)", what, (unsigned long long)mask, error);
   else
      say("threads: %s on processors 0x%llx", what, (unsigned long long)mask);
}

/* before the game starts (main.cpp): every thread of the title to 4-12, or back to all of them */
void psgopher_layout_begin(bool on)
{
   atomic_fetch_add(&layout_generation, 1);
   atomic_store(&layout_on, on);
   if (!on)
      return;
   const int error = set_affinity(CPU_WHICH_PID, REST_MASK);
   if (error)
      say("threads: the title could not be kept to processors 0x%llx (errno %d): no thread layout", (unsigned long long)REST_MASK, error);
   else
      say("threads: layout on: the emulation thread on processor 0 from its first VI (1 left empty), the driver's recording thread on 2-3, "
          "the RSP's worker on 4 (5 left empty), the rest on 6-12");
   if (error)
      atomic_store(&layout_on, false);
}

/* after the game (main.cpp): every thread may run on any processor again */
void psgopher_layout_end(void)
{
   if (!atomic_exchange(&layout_on, false))
      return;
   const int error = set_affinity(CPU_WHICH_PID, TITLE_MASK);
   if (error)
      say("threads: the title could not be given every processor again (errno %d)", error);
}

/* the emulation thread at its first VI (bench.c psgopher_stall_vi) */
void psgopher_layout_emulation_thread(void)
{
   if (atomic_load(&layout_on))
      pin_calling_thread(EMULATION_MASK, "the emulation thread");
}

/* from the graphics driver's recording thread as it starts (threaded recording; RADV names this
 * function weakly, Crux2's Mesa patch 0002) */
void ps5_title_thread_named(const char *name)
{
   say("driver thread started: %s", name ? name : "(unnamed)");
   if (atomic_load(&layout_on) && name && strcmp(name, "RADV recorder") == 0)
      pin_calling_thread(DRIVER_MASK, "the driver's recording thread");
   /* (started by the first submission, on the emulation thread's processor when that is after its first VI) */
   if (atomic_load(&layout_on) && name && strcmp(name, "RADV submit") == 0)
      pin_calling_thread(REST_MASK, "the driver's submitting thread");
}

/* the RSP's worker before each task (Gopher64's rsp_parallel.rs, with the RSP in parallel): the
 * worker lives across games, the layout is each game's, so it places itself once a game */
void psgopher_layout_rsp_thread(void)
{
   static int placed = -1; /* (the worker's own: one thread calls this) */
   const int generation = atomic_load(&layout_generation);
   if (generation == placed)
      return;
   placed = generation;
   if (atomic_load(&layout_on))
      pin_calling_thread(RSP_MASK, "the RSP's worker");
   else if (set_affinity(CPU_WHICH_TID, TITLE_MASK) == 0)
      say("threads: the RSP's worker on any processor");
}

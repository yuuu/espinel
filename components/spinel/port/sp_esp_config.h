/* Included first in every runtime source and the generated program
   (-include): the sizes and switches Spinel takes from the build. */
#ifndef SP_ESP_CONFIG_H
#define SP_ESP_CONFIG_H

/* no SIGSEGV handler for fiber stack overflow: there are no guard pages */
#define SP_NO_SIGNALS 1

/* The runtime's static tables, sized for a 64-bit host (about 1.6 MB of
   .bss there), shrunk to fit the ESP32-S3's internal DRAM. Each has a
   fallback past its bound: the root stack grows an overflow segment on the
   heap, a full remembered or pinned set falls back to a full collection,
   and the allocation statistics and string-shape samples are diagnostics
   that drop what does not fit. */
#define SP_GC_STACK_MAX      2048   /* GC root stack:   8 KB (64 K entries) */
#define SP_GC_REMEMBERED_MAX 1024   /* remembered set:  4 KB (64 K entries) */
#define SP_GC_PINNED_MAX     512    /* pinned objects:  2 KB (16 K entries) */
#define SP_ALLOC_STATS       16     /* allocation profiler slots (8192) */
#define SP_STR_SHAPE_MAX     64     /* string-shape samples (8192) */
#define SP_DYN_SYMS_MAX      256    /* symbols interned at run time (8192) */
#define SP_MAX_WORKERS       1      /* scheduler run queues: 64 B (256: 16 KB) */

/* begin/rescue/ensure frames and catch entries held at once: about 200
   bytes of .bss a level (a jmp_buf and a few words in each stack). At
   Spinel's 1024 they take about 200 KB, and a program with Wi-Fi and TLS
   overflowed DRAM; 64 was Spinel's own bound before. Deeper nesting raises
   SystemStackError. */
#define SP_EXC_STACK_MAX   64     /* rescue frames (1024); both stacks about 13 KB */
#define SP_CATCH_STACK_MAX 64     /* catch entries (1024) */

/* The GC's mark stack starts at 64 K entries (256 KB), more than the
   largest free block, so its malloc failed at every collection and marking
   fell back to recursion on the task stack, which a long linked list
   overflows. It grows by realloc from here. */
#define SP_GC_MARK_STACK_MAX 1024   /* initial GC mark stack: 4 KB (64 K entries) */

/* With the slab allocator off (mmap fails), every class keeps the objects
   a sweep frees on a free list of its own, up to this many each. At
   Spinel's million, dead objects stayed shaped for their class for good:
   memory GC.start freed never came back to the heap. A short list keeps
   the reuse and gives the rest back. */
#define SP_POOL_DEFAULT_MAX 64L     /* per-class free list (1048576) */

/* SecureRandom and Random.urandom read getentropy rather than
   /dev/urandom, which ESP-IDF does not have. ESP-IDF's getentropy is
   getrandom over esp_fill_random, the chip's random number generator: a
   true random source while Wi-Fi or Bluetooth runs, or while the
   bootloader's entropy source is on, otherwise a pseudo-random generator
   (ESP-IDF's "Random Number Generation"). Kernel#rand is seeded from
   esp_random by each VM (vm/vm_entry.c). */
#define SP_HAVE_GETENTROPY 1

#endif

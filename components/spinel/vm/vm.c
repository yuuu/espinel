/* One Ruby VM's own side, compiled once for each.

   Each Ruby program (the entry point and every tasks/<name>.rb beside it)
   is linked with its own copy of Spinel's runtime into one relocatable
   object, whose symbols are then all made local but ESPINEL_VM_RUN
   (main/CMakeLists.txt). Spinel keeps its state in globals; with a copy
   each, two programs run on two FreeRTOS tasks at once, on two cores,
   without sharing a byte of it: each has its own heap of objects and its
   own collector. The packages' C, linked once, reaches this VM's copies
   through the espinel_vm this fills in (espinel_vm.h).

   In this file, in the same object, what the C library keeps for the
   whole process is taken over for this VM: exit and atexit, and malloc
   and its kin. The runtime's references to these names bind to the
   definitions here. Beside them: the GC's budget, the stack check, and
   ESPINEL_VM_RUN, the entry.

   ESPINEL_VM_RUN prepares the VM (the GC's budget, Kernel#rand's seed,
   the stack check), runs the program, and returns its exit status, whether
   it returned or called exit. Then its objects are freed: its roots are
   dropped and the collector runs until it has swept the old generation
   too. What the globals and constants hold, and the runtime's own tables,
   stay. Spinel's state is not reset, so a VM runs once a boot. */
#include <setjmp.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "sdkconfig.h"
#include "esp_heap_caps.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "espinel_vm.h"

#ifndef ESPINEL_VM_RUN
#error "ESPINEL_VM_RUN names this VM's entry (main/CMakeLists.txt)"
#endif

/* the Ruby program's main, renamed (main/CMakeLists.txt) */
int spinel_main(int argc, char **argv);
/* Kernel#rand's seed (Spinel's lib/sp_random.c) */
void sp_krand_srand(uint64_t seed);
/* Spinel's collector (lib/sp_gc.h, lib/sp_alloc.c) */
extern size_t sp_gc_bytes, sp_gc_threshold, sp_gc_threshold_init;
extern int sp_gc_nroots;
extern unsigned long long sp_gc_stat_collections, sp_gc_stat_fulls;
extern void (*sp_gc_obj_retune_hook)(size_t before);
void sp_gc_retune_object(size_t before);
void sp_gc_collect(void);
/* the byte count of a :binstr return (lib/sp_alloc.h) */
extern int sp_ffi_bin_len;
/* raises SystemStackError (Spinel's fault handler's hook) */
extern void (*sp_stack_overflow_raise_fn)(void);

/* ---- exit and atexit ----

   The C library keeps them for the whole process:

   - atexit: Spinel registers END blocks, at_exit handlers and its own
     reports with it. Kept per VM, a VM's exit runs its own handlers, not
     every VM's.
   - exit, _exit: ESP-IDF's _exit is abort(), a panic and a reboot. Here
     exit runs this VM's handlers, flushes, and returns from
     ESPINEL_VM_RUN as if the program had returned the status; _exit
     (exit!, and the stack check's last resort) does the same without the
     handlers. */

#define VM_ATEXIT_MAX 32

static void (*exit_handlers[VM_ATEXIT_MAX])(void);
static int exit_handler_count;

/* the task the program runs on, while it runs (NULL otherwise): exit
   returns to vm_exit_jump only from there */
static TaskHandle_t vm_task;
/* set by ESPINEL_VM_RUN before the program starts; exit and _exit longjmp
   to it with the status in vm_exit_status */
static jmp_buf vm_exit_jump;
static int vm_exit_status;

int atexit(void (*fn)(void)) {
  if (exit_handler_count == VM_ATEXIT_MAX) return -1;
  exit_handlers[exit_handler_count++] = fn;
  return 0;
}

/* runs the handlers atexit took, the last first */
static void vm_run_exit_handlers(void) {
  while (exit_handler_count > 0) exit_handlers[--exit_handler_count]();
}

void _exit(int status) {
  fflush(stdout);
  fflush(stderr);
  if (vm_task && xTaskGetCurrentTaskHandle() == vm_task) {
    vm_exit_status = status;
    longjmp(vm_exit_jump, 1);
  }
  /* another task in this VM's code: nothing to return to */
  abort();
}

void exit(int status) {
  vm_run_exit_handlers();
  _exit(status);
}

/* ---- malloc, calloc and realloc ----

   Every VM draws on the one heap, and each collector sees only its own
   objects. A VM's allocation can fail while another VM's garbage holds the
   room: Spinel then collects this VM's objects once (for an object; any
   other allocation, it does not) and ends the program (sp_oom_die). Here a
   failure asks every VM, this one too, to collect at its next allocation
   (espinel_task_pressure, vms.c), and tries again for a while before it
   fails. */

/* what the C library's malloc and realloc are (ESP-IDF's heap) */
void *heap_caps_malloc_default(size_t size);
void *heap_caps_realloc_default(void *ptr, size_t size);

/* how long a failed allocation is tried again, while the other VMs
   collect, before it fails */
#define VM_ALLOC_RETRY_MS      1000
#define VM_ALLOC_RETRY_STEP_MS 10

static void *alloc_again(void *ptr, size_t n) {
  espinel_task_pressure();
  for (int waited = 0; waited < VM_ALLOC_RETRY_MS; waited += VM_ALLOC_RETRY_STEP_MS) {
    vTaskDelay(pdMS_TO_TICKS(VM_ALLOC_RETRY_STEP_MS) ? pdMS_TO_TICKS(VM_ALLOC_RETRY_STEP_MS) : 1);
    void *p = ptr ? heap_caps_realloc_default(ptr, n) : heap_caps_malloc_default(n);
    if (p) return p;
  }
  return NULL;
}

void *malloc(size_t n) {
  void *p = heap_caps_malloc_default(n);
  return p || n == 0 ? p : alloc_again(NULL, n);
}

void *realloc(void *ptr, size_t n) {
  if (!ptr) return malloc(n);
  void *p = heap_caps_realloc_default(ptr, n);
  return p || n == 0 ? p : alloc_again(ptr, n);
}

void *calloc(size_t count, size_t size) {
  size_t n;
  if (__builtin_mul_overflow(count, size, &n)) return NULL;
  void *p = malloc(n);
  if (p) memset(p, 0, n);
  return p;
}

/* ---- the GC's object budget, sized to the heap there is ----

   After each collection Spinel aims the next one at twice what is live,
   or twice what was there when the sweep freed little, with the initial
   threshold (256 KB) as a floor and no ceiling. Both outgrow the ESP32-S3's
   internal RAM, so allocation reached the end of the heap before the next
   collection and the program died out of memory. gc_init() lowers the
   floor and wraps the retune in a cap: the next collection comes before
   the heap's free space, less a reserve, is three quarters used.

   Strings count here too: with SP_ONE_STRING a String is an object, its
   bytes inline, and the string heap's own budget is never consulted.

   Every VM has its own collector and draws on the same heap, so the room
   is shared out among the VMs running.

   It runs from the VM's task before spinel_main, after Spinel's
   constructors have installed the retune hook it wraps. */

#define GC_FLOOR   (32 * 1024)  /* collect after this much at least */
#define GC_RESERVE (32 * 1024)  /* never budgeted: payloads, drivers */
#define GC_SHARE   75           /* percent of the rest */

static void gc_retune(size_t before) {
  sp_gc_retune_object(before);
  size_t free_now = heap_caps_get_free_size(MALLOC_CAP_8BIT);
  unsigned vms = espinel_task_running();
  size_t room = free_now > GC_RESERVE ? (free_now - GC_RESERVE) / 100 * GC_SHARE / (vms ? vms : 1) : 0;
  size_t cap = sp_gc_bytes + room;
  if (sp_gc_threshold > cap) sp_gc_threshold = cap;
}

static void gc_init(void) {
  sp_gc_threshold = sp_gc_threshold_init = GC_FLOOR;
  sp_gc_obj_retune_hook = gc_retune;
}

/* Frees what the ended program's objects hold. A minor collection leaves
   the old generation; a full one comes every few (adaptively, up to 128),
   so the collector runs until one has been full. */
static void free_objects(void) {
  sp_gc_nroots = 0;
  unsigned long long fulls = sp_gc_stat_fulls;
  for (int i = 0; i < 130 && sp_gc_stat_fulls == fulls; i++) sp_gc_collect();
}

/* ---- SystemStackError on the Ruby task's stack ----

   Spinel catches a C stack overflow with a SIGSEGV handler on a guard
   page; here there are neither signals nor guard pages (SP_NO_SIGNALS),
   and FreeRTOS checks its stack canary only at a context switch, so a deep
   recursion ran past the 32 KB stack into the heap without a word and
   crashed later somewhere else. With CONFIG_ESPINEL_STACK_CHECK the
   generated C is compiled with -finstrument-functions
   (main/CMakeLists.txt), so every Ruby method's C function calls
   __cyg_profile_func_enter first; once the frame is within
   STACK_MARGIN of the stack's end, it raises SystemStackError through the
   hook Spinel's fault handler uses, which longjmps to the nearest rescue.
   With none armed it reports the error and exits, as Spinel's handler
   does.

   The margin is what the runtime's own C may still use below the last
   Ruby frame, uninstrumented: sp_sprintf alone puts a 4 KB buffer on the
   stack. */

#define STACK_MARGIN (6 * 1024)

static uintptr_t stack_limit;   /* 0: not armed */

__attribute__((no_instrument_function)) static void stack_check_init(void) {
  stack_limit = (uintptr_t)pxTaskGetStackStart(NULL) + STACK_MARGIN;
}

/* the address below which a Ruby method raises SystemStackError; 0 when
   the check is off (packages/memory) */
__attribute__((no_instrument_function)) static uintptr_t stack_limit_get(void) { return stack_limit; }

__attribute__((no_instrument_function)) void __cyg_profile_func_enter(void *fn, void *site) {
  (void)fn;
  (void)site;
  if (!stack_limit || (uintptr_t)__builtin_frame_address(0) >= stack_limit) return;
  if (sp_stack_overflow_raise_fn) sp_stack_overflow_raise_fn();   /* returns only if nothing rescues */
  stack_limit = 0;
  fflush(stdout);
  fputs("stack level too deep (SystemStackError)\n", stderr);
  _exit(1);
}

__attribute__((no_instrument_function)) void __cyg_profile_func_exit(void *fn, void *site) {
  (void)fn;
  (void)site;
}

/* ---- the entry ---- */

int ESPINEL_VM_RUN(espinel_vm *vm, const char *name, unsigned stack_size) {
  char *argv[] = { (char *)name, NULL };
  int rc;
  /* the others share the room out among one more (before this VM shows
     its threshold, which has no need to come down) */
  espinel_task_pressure();
  *vm = (espinel_vm){
    .ffi_bin_len = &sp_ffi_bin_len,
    .gc_bytes = &sp_gc_bytes,
    .gc_threshold = &sp_gc_threshold,
    .gc_collections = &sp_gc_stat_collections,
    .gc_fulls = &sp_gc_stat_fulls,
    .stack_limit = stack_limit_get,
    .stack_size = stack_size,
  };
  gc_init();
  sp_krand_srand(((uint64_t)esp_random() << 32) | esp_random());
#if CONFIG_ESPINEL_STACK_CHECK
  stack_check_init();
#endif
  vm_task = xTaskGetCurrentTaskHandle();
  if (setjmp(vm_exit_jump) == 0) {
    rc = spinel_main(1, argv);
    /* a C program's return from main runs the handlers too */
    vm_run_exit_handlers();
  } else {
    rc = vm_exit_status;
  }
  vm_task = NULL;
  fflush(stdout);
  fflush(stderr);
  free_objects();
  return rc;
}

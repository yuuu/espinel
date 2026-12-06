/* The entry of one Ruby VM, compiled once for each.

   Each Ruby program (the entry point and every tasks/<name>.rb beside it)
   is linked with its own copy of Spinel's runtime into one relocatable
   object, whose symbols are then all made local but ESPINEL_VM_RUN
   (main/CMakeLists.txt). Spinel keeps its state in globals; with a copy
   each, two programs run on two FreeRTOS tasks at once, on two cores,
   without sharing a byte of it: each has its own heap of objects and its
   own collector. The packages' C, linked once, reaches this VM's copies
   through the espinel_vm this fills in (packages/task/espinel_task.h).

   Beside this file, in the same object, what the C library keeps for the
   whole process is taken over for this VM: exit and atexit (vm_exit.c),
   and malloc and its kin (vm_alloc.c).

   ESPINEL_VM_RUN prepares the VM (the GC's budget, Kernel#rand's seed,
   the stack check), runs the program, and returns its exit status, whether
   it returned or called exit. Then its objects are freed: its roots are
   dropped and the collector runs until it has swept the old generation
   too. What the globals and constants hold, and the runtime's own tables,
   stay. Spinel's state is not reset, so a VM runs once a boot. */
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include "sdkconfig.h"
#include "esp_random.h"
#include "espinel_task.h"
#include "vm.h"

#ifndef ESPINEL_VM_RUN
#error "ESPINEL_VM_RUN names this VM's entry (main/CMakeLists.txt)"
#endif

/* the Ruby program's main, renamed (main/CMakeLists.txt) */
int spinel_main(int argc, char **argv);
/* the GC's budget for this heap (components/spinel/port/sp_esp_gc.c) */
void sp_esp_gc_init(void);
/* SystemStackError near the end of this task's stack (stack_check.c) */
void sp_esp_stack_check_init(void);
uintptr_t sp_esp_stack_limit(void);
/* Kernel#rand's seed (Spinel's lib/sp_random.c) */
void sp_krand_srand(uint64_t seed);
/* Spinel's collector (lib/sp_gc.h, lib/sp_alloc.c) */
extern size_t sp_gc_bytes, sp_gc_threshold;
extern int sp_gc_nroots;
extern unsigned long long sp_gc_stat_collections, sp_gc_stat_fulls;
/* the byte count of a :binstr return (lib/sp_alloc.h) */
extern int sp_ffi_bin_len;
void sp_gc_collect(void);

/* Frees what the ended program's objects hold. A minor collection leaves
   the old generation; a full one comes every few (adaptively, up to 128),
   so the collector runs until one has been full. */
static void free_objects(void) {
  sp_gc_nroots = 0;
  unsigned long long fulls = sp_gc_stat_fulls;
  for (int i = 0; i < 130 && sp_gc_stat_fulls == fulls; i++) sp_gc_collect();
}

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
    .stack_limit = sp_esp_stack_limit,
    .stack_size = stack_size,
  };
  sp_esp_gc_init();
  sp_krand_srand(((uint64_t)esp_random() << 32) | esp_random());
#if CONFIG_ESPINEL_STACK_CHECK
  sp_esp_stack_check_init();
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

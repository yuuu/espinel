/* exit and atexit, one VM's.

   The C library keeps them for the whole process; the runtime's references
   to these names bind to the definitions here, in the same object
   (main/CMakeLists.txt):

   - atexit: Spinel registers END blocks, at_exit handlers and its own
     reports with it. Kept per VM, a VM's exit runs its own handlers, not
     every VM's.
   - exit, _exit: ESP-IDF's _exit is abort(), a panic and a reboot. Here
     exit runs this VM's handlers, flushes, and returns from
     ESPINEL_VM_RUN (vm_entry.c) as if the program had returned the
     status; _exit (exit!, and the stack check's last resort) does the same
     without the handlers. */
#include <stdio.h>
#include <stdlib.h>
#include "vm.h"

#define VM_ATEXIT_MAX 32

static void (*exit_handlers[VM_ATEXIT_MAX])(void);
static int exit_handler_count;

TaskHandle_t vm_task;
jmp_buf vm_exit_jump;
int vm_exit_status;

int atexit(void (*fn)(void)) {
  if (exit_handler_count == VM_ATEXIT_MAX) return -1;
  exit_handlers[exit_handler_count++] = fn;
  return 0;
}

void vm_run_exit_handlers(void) {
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

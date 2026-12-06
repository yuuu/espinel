/* What the files of one Ruby VM (vm_entry.c, vm_exit.c, vm_alloc.c) share.

   They are compiled once for each VM and linked into its object with its
   copy of Spinel's runtime, whose symbols are all made local but the
   VM's entry (main/CMakeLists.txt): what is declared here is each VM's
   own, and no two VMs see the other's. */
#pragma once

#include <setjmp.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* ---- vm_exit.c ---- */

/* the task the program runs on, while it runs (NULL otherwise): exit
   returns to vm_exit_jump only from there */
extern TaskHandle_t vm_task;
/* set by ESPINEL_VM_RUN (vm_entry.c) before the program starts; exit and
   _exit longjmp to it with the status in vm_exit_status */
extern jmp_buf vm_exit_jump;
extern int vm_exit_status;

/* runs the handlers atexit took, the last first */
void vm_run_exit_handlers(void);

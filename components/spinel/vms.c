/* The Ruby VMs: the table of them, the FreeRTOS tasks they run on, and
   what the C linked once for the whole firmware (the port, the packages'
   C) reaches the calling program's VM through (espinel_vm.h).

   Linked once: main.c starts the main program through it, and task.rb
   (packages/task) starts the others and waits for them. Each VM's own
   side, compiled into its object, is in vm/. */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sdkconfig.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "espinel_vm.h"

/* a block of espinel_vm_local */
typedef struct vm_local {
  struct vm_local *next;
  const void *key;
  void (*fini)(void *block);
  max_align_t data[];
} vm_local;

typedef struct {
  TaskHandle_t task;
  espinel_vm vm;            /* filled in by the VM as it starts (vm/vm_entry.c) */
  vm_local *locals;         /* only the VM's own task touches them */
  SemaphoreHandle_t done;   /* given when the VM has returned */
  unsigned stack_size;
  int state;
  int status;
} vm_slot;

static vm_slot *slots;
static unsigned running;
static portMUX_TYPE slots_lock = portMUX_INITIALIZER_UNLOCKED;

static int valid(int id) { return id >= 0 && id < espinel_vm_def_count; }

int espinel_task_init(void) {
  slots = calloc((size_t)espinel_vm_def_count, sizeof *slots);
  if (!slots) return -1;
  for (int i = 0; i < espinel_vm_def_count; i++)
    if (!(slots[i].done = xSemaphoreCreateBinary())) return -1;
  return 0;
}

unsigned espinel_task_running(void) { return running; }

/* how many VMs the firmware carries */
int espinel_task_count(void) { return espinel_vm_def_count; }

/* VM id's name ("main", or the task's file name), "" for no such VM */
const char *espinel_task_name(int id) { return valid(id) ? espinel_vm_defs[id].name : ""; }

/* the VM called name, or -1 */
int espinel_task_find(const char *name) {
  for (int i = 0; i < espinel_vm_def_count; i++)
    if (strcmp(espinel_vm_defs[i].name, name) == 0) return i;
  return -1;
}

/* the VM running on the calling task, or -1 */
int espinel_task_self(void) {
  TaskHandle_t me = xTaskGetCurrentTaskHandle();
  for (int i = 0; i < espinel_vm_def_count; i++)
    if (slots[i].task == me && slots[i].state == ESPINEL_TASK_RUNNING) return i;
  return -1;
}

const espinel_vm *espinel_vm_current(void) {
  int id = espinel_task_self();
  return id < 0 ? NULL : &slots[id].vm;
}

void espinel_ffi_bin_len(int len) {
  const espinel_vm *vm = espinel_vm_current();
  if (vm && vm->ffi_bin_len) *vm->ffi_bin_len = len;
}

void *espinel_vm_local(const void *key, size_t size, void (*fini)(void *block)) {
  int id = espinel_task_self();
  if (id < 0) return NULL;
  for (vm_local *l = slots[id].locals; l; l = l->next)
    if (l->key == key) return l->data;
  vm_local *l = calloc(1, sizeof *l + size);
  if (!l) return NULL;
  l->key = key;
  l->fini = fini;
  l->next = slots[id].locals;
  slots[id].locals = l;
  return l->data;
}

/* ESPINEL_TASK_IDLE (never started), _RUNNING or _FINISHED; -1 for no
   such VM */
int espinel_task_state(int id) { return valid(id) ? slots[id].state : -1; }

/* the exit status of a finished VM */
int espinel_task_status(int id) { return valid(id) ? slots[id].status : -1; }

void espinel_task_pressure(void) {
  for (int i = 0; i < espinel_vm_def_count; i++) {
    size_t *t = slots[i].vm.gc_threshold;
    if (t && slots[i].state == ESPINEL_TASK_RUNNING) *t = 0;
  }
}

/* the lines `rake test:qemu` looks for (tools/qemu_test.rb) around the main
   program, with CONFIG_ESPINEL_TEST_MARKERS. Each starts a line of its own:
   the newline before the end marker is not the program's. */
#define ESPINEL_TEST_BEGIN "=== espinel test begin ==="
#define ESPINEL_TEST_END   "=== espinel test end, status"

static void vm_task(void *arg) {
  int id = (int)(intptr_t)arg;
  const espinel_vm_def *def = &espinel_vm_defs[id];
  vm_slot *s = &slots[id];
  /* set here, before any Ruby runs: on two cores the task can be running
     before xTaskCreatePinnedToCore has returned to its creator */
  s->task = xTaskGetCurrentTaskHandle();
#if CONFIG_ESPINEL_TEST_MARKERS
  if (id == 0) {
    printf("\n" ESPINEL_TEST_BEGIN "\n");
    fflush(stdout);
  }
#endif
  int rc = def->run(&s->vm, def->name, s->stack_size);
#if CONFIG_ESPINEL_TEST_MARKERS
  if (id == 0) printf("\n" ESPINEL_TEST_END " %d\n", rc);
#endif
  /* what the packages kept for the program */
  while (s->locals) {
    vm_local *next = s->locals->next;
    if (s->locals->fini) s->locals->fini(s->locals->data);
    free(s->locals);
    s->locals = next;
  }
  /* the main VM's line as it always was; the others' carry their name */
  printf("%s%s%sspinel_main returned %d (stack left %u bytes, free heap %u bytes)\n", id ? "[" : "",
         id ? def->name : "", id ? "] " : "", rc, (unsigned)uxTaskGetStackHighWaterMark(NULL),
         (unsigned)heap_caps_get_free_size(MALLOC_CAP_DEFAULT));
  fflush(stdout);
  taskENTER_CRITICAL(&slots_lock);
  s->status = rc;
  s->state = ESPINEL_TASK_FINISHED;
  s->task = NULL;
  s->vm = (espinel_vm){ 0 };
  running--;
  taskEXIT_CRITICAL(&slots_lock);
  xSemaphoreGive(s->done);
  vTaskDelete(NULL);
}

int espinel_task_start(int id, int core, int priority, int stack_size) {
  if (!valid(id)) return -1;
  if (core < -1 || core >= portNUM_PROCESSORS) return -3;
  if (priority < 1) priority = 1;
  if (priority >= configMAX_PRIORITIES) priority = configMAX_PRIORITIES - 1;
  vm_slot *s = &slots[id];
  taskENTER_CRITICAL(&slots_lock);
  int was = s->state;
  if (was == ESPINEL_TASK_IDLE) {
    s->state = ESPINEL_TASK_RUNNING;
    running++;
  }
  taskEXIT_CRITICAL(&slots_lock);
  if (was != ESPINEL_TASK_IDLE) return -2;
  s->stack_size = (unsigned)stack_size;
  BaseType_t ok = xTaskCreatePinnedToCore(vm_task, espinel_vm_defs[id].name, (uint32_t)stack_size, (void *)(intptr_t)id,
                                          (UBaseType_t)priority, NULL, core < 0 ? tskNO_AFFINITY : (BaseType_t)core);
  if (ok != pdPASS) {
    taskENTER_CRITICAL(&slots_lock);
    s->state = ESPINEL_TASK_IDLE;
    running--;
    taskEXIT_CRITICAL(&slots_lock);
    return -4;
  }
  return 0;
}

/* Waits for VM id to finish, timeout_ms at most (-1: forever). Answers 1
   when it has finished, 0 when the time ran out, -1 when it never
   started, -2 when it is the calling VM itself. */
int espinel_task_wait(int id, int timeout_ms) {
  if (!valid(id)) return -1;
  vm_slot *s = &slots[id];
  if (s->state == ESPINEL_TASK_IDLE) return -1;
  if (s->state == ESPINEL_TASK_FINISHED) return 1;
  if (s->task == xTaskGetCurrentTaskHandle()) return -2;
  TickType_t ticks = timeout_ms < 0 ? portMAX_DELAY : pdMS_TO_TICKS(timeout_ms);
  if (xSemaphoreTake(s->done, ticks) != pdTRUE) return 0;
  xSemaphoreGive(s->done);   /* for every other waiter */
  return 1;
}

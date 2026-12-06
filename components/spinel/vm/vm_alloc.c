/* malloc, calloc and realloc, one VM's.

   Every VM draws on the one heap, and each collector sees only its own
   objects. A VM's allocation can fail while another VM's garbage holds the
   room: Spinel then collects this VM's objects once (for an object; any
   other allocation, it does not) and ends the program (sp_oom_die). Here a
   failure asks every VM, this one too, to collect at its next allocation
   (espinel_task_pressure, vms.c), and tries again for a while before it
   fails.

   The runtime's references to these names bind to the definitions here,
   in the same object (main/CMakeLists.txt). */
#include <stddef.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "espinel_vm.h"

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

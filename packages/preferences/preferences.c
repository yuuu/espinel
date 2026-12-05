/* The C half of preferences.rb: strings kept in ESP-IDF's NVS (the flash's "nvs"
   partition), which outlive a reset and a power cut. Each call opens the
   namespace, does its one thing and closes it again, so nothing is held
   between calls and two VMs can use it at once. */
#include <string.h>
#include "nvs.h"
#include "nvs_flash.h"
#include "espinel_task.h"

#define VALUE_MAX 1024 /* the longest value get_str answers, with its NUL */

/* What a program keeps between calls (espinel_vm_local): two VMs may read
   at once, so neither the value nor the status can be a static */
typedef struct {
  esp_err_t status; /* the last get_str's, for espinel_prefs_status */
  char value[VALUE_MAX];
} prefs_local;

static int local_key;

static prefs_local *local(void) { return espinel_vm_local(&local_key, sizeof(prefs_local), NULL); }

int espinel_prefs_init(void) {
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    err = nvs_flash_erase();
    if (err == ESP_OK) err = nvs_flash_init();
  }
  return err;
}

/* What the last espinel_prefs_get_str found: ESP_OK, ESP_ERR_NVS_NOT_FOUND or
   another error. Read it right after the call, from the same VM. */
int espinel_prefs_status(void) {
  prefs_local *l = local();
  return l ? l->status : ESP_ERR_NO_MEM;
}

int espinel_prefs_not_found(void) { return ESP_ERR_NVS_NOT_FOUND; }

/* The value of key in namespace ns, "" when there is none or on an error
   (espinel_prefs_status tells which) */
const char *espinel_prefs_get_str(const char *ns, const char *key) {
  prefs_local *l = local();
  if (!l) return "";
  char *buf = l->value;
  buf[0] = '\0';
  nvs_handle_t h;
  esp_err_t err = nvs_open(ns, NVS_READONLY, &h);
  if (err == ESP_OK) {
    size_t len = VALUE_MAX;
    err = nvs_get_str(h, key, buf, &len);
    nvs_close(h);
  }
  if (err != ESP_OK) buf[0] = '\0';
  l->status = err;
  return buf;
}

int espinel_prefs_set_str(const char *ns, const char *key, const char *value) {
  if (strlen(value) >= VALUE_MAX) return ESP_ERR_NVS_VALUE_TOO_LONG;
  nvs_handle_t h;
  esp_err_t err = nvs_open(ns, NVS_READWRITE, &h);
  if (err != ESP_OK) return err;
  err = nvs_set_str(h, key, value);
  if (err == ESP_OK) err = nvs_commit(h);
  nvs_close(h);
  return err;
}

/* ESP_OK also when there was no such key */
int espinel_prefs_erase(const char *ns, const char *key) {
  nvs_handle_t h;
  esp_err_t err = nvs_open(ns, NVS_READWRITE, &h);
  if (err == ESP_ERR_NVS_NOT_FOUND) return ESP_OK; /* the namespace was never written */
  if (err != ESP_OK) return err;
  err = nvs_erase_key(h, key);
  if (err == ESP_ERR_NVS_NOT_FOUND) err = ESP_OK;
  if (err == ESP_OK) err = nvs_commit(h);
  nvs_close(h);
  return err;
}

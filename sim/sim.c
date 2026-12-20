/* The simulator's core: the clock, the trace, the inputs and the board's
   pins. A program built by `rake sim` (tools/sim.rb) is Spinel's host
   build of it, linked with this and the packages' simulated C instead of
   their ESP-IDF C. The board is a Seeed Studio XIAO ESP32S3.

   Settings come from the environment, as the program's own command line
   is ARGV:
     ESPINEL_SIM_TRACE         where the trace goes: unset or "stderr",
                               "-" (stdout, in order with the program's
                               output), "off", or a file
     ESPINEL_SIM_INPUTS        a file of "<seconds> <pin> <low|high>" lines:
                               the levels driven onto input pins
     ESPINEL_SIM_VIRTUAL_TIME  "1": time passes only when the program
                               sleeps, at once (past 100 reads of pins
                               with no sleep between, each adds 1 us, so
                               a busy-wait sees the inputs)
     ESPINEL_SIM_TIME          stop the program after this many seconds
   and ESPINEL_SIM_EPOCH, the time Machine.reset passes on to the program
   it starts again.

   With virtual time, nanosleep and the monotonic clocks of clock_gettime
   are this file's too, so Kernel#sleep and Process.clock_gettime keep to
   the same clock. A 32-bit program's are __nanosleep64 and
   __clock_gettime64: built with -D_TIME_BITS=64, as Spinel builds the
   program, glibc's headers give this file's definitions those names. */
#define _GNU_SOURCE
#include "sim.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#define NS_PER_SEC     1000000000LL
#define POLL_NS        1000LL
#define POLL_FREE      100 /* reads without a sleep before a poll adds POLL_NS */
#define SIM_GPIO_COUNT 49

typedef struct {
  int64_t at;
  int pin, level, line;
} sim_input;

typedef struct {
  int mode, pull, out;
  int driven, in; /* an input's level, once ESPINEL_SIM_INPUTS sets it */
} sim_pin;

static FILE *trace_out;
static int virtual_time;
static int64_t time_limit = -1;
static int64_t epoch, vclock, real_start;
static int polls;
static char **saved_argv;
static sim_input *inputs;
static size_t input_count, input_next;
static sim_pin pins[SIM_GPIO_COUNT];

static void die(const char *fmt, ...) __attribute__((format(printf, 1, 2), noreturn));
static void die(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  fputs("espinel sim: ", stderr);
  vfprintf(stderr, fmt, ap);
  fputc('\n', stderr);
  va_end(ap);
  exit(2);
}

/* The C library's clock_gettime, which this file's takes the place of. A
   32-bit program has a 64-bit time_t (Spinel builds it, and this file,
   with -D_TIME_BITS=64), whose call is clock_gettime64. */
static int real_clock_gettime(clockid_t id, struct timespec *ts) {
#if defined(SYS_clock_gettime64) && __SIZEOF_POINTER__ == 4
  if (sizeof ts->tv_sec == 8) return (int)syscall(SYS_clock_gettime64, id, ts);
#endif
  return (int)syscall(SYS_clock_gettime, id, ts);
}

/* The host's monotonic clock */
static int64_t real_now(void) {
  struct timespec ts;
  real_clock_gettime(CLOCK_MONOTONIC, &ts);
  return (int64_t)ts.tv_sec * NS_PER_SEC + ts.tv_nsec;
}

int64_t sim_now(void) { return virtual_time ? vclock : epoch + real_now() - real_start; }

/* ---- the trace ---- */

/* The XIAO ESP32S3's name of a pin, for the trace */
static const char *pin_label(int pin) {
  static const char *const labels[SIM_GPIO_COUNT] = {
    [1] = "D0",  [2] = "D1",  [3] = "D2", [4] = "D3", [5] = "D4",  [6] = "D5",
    [43] = "D6", [44] = "D7", [7] = "D8", [8] = "D9", [9] = "D10", [21] = "LED",
  };
  return pin >= 0 && pin < SIM_GPIO_COUNT ? labels[pin] : NULL;
}

static void trace_at(int64_t at, const char *fmt, va_list ap) {
  if (!trace_out) return;
  /* what the program printed comes first when both go to a terminal */
  if (trace_out != stdout) fflush(stdout);
  fprintf(trace_out, "[sim %10.6f] ", (double)at / NS_PER_SEC);
  vfprintf(trace_out, fmt, ap);
  fputc('\n', trace_out);
  fflush(trace_out);
}

void sim_trace(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  trace_at(sim_now(), fmt, ap);
  va_end(ap);
}

static void trace_time(int64_t at, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void trace_time(int64_t at, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  trace_at(at, fmt, ap);
  va_end(ap);
}

static const char *pin_name(int pin, char *buf, size_t size) {
  const char *label = pin_label(pin);
  if (label) snprintf(buf, size, "GPIO%d (%s)", pin, label);
  else snprintf(buf, size, "GPIO%d", pin);
  return buf;
}

/* ---- the inputs ---- */

static void apply_input(const sim_input *in, int quiet) {
  sim_pin *p = &pins[in->pin];
  p->driven = 1;
  p->in = in->level;
  if (quiet) return;
  char name[32];
  trace_time(in->at, "%s <- %s (input)", pin_name(in->pin, name, sizeof name), in->level ? "HIGH" : "LOW");
}

/* Applies the inputs due by `at` */
static void apply_inputs(int64_t at) {
  while (input_next < input_count && inputs[input_next].at <= at) apply_input(&inputs[input_next++], 0);
}

static int parse_pin(const char *s) {
  char *end;
  long n;
  if (!strcasecmp(s, "LED")) return 21;
  if ((s[0] == 'D' || s[0] == 'd') && isdigit((unsigned char)s[1])) {
    static const int d[] = { 1, 2, 3, 4, 5, 6, 43, 44, 7, 8, 9 };
    n = strtol(s + 1, &end, 10);
    return *end == '\0' && n >= 0 && n <= 10 ? d[n] : -1;
  }
  if (!strncasecmp(s, "GPIO", 4)) s += 4;
  if (!isdigit((unsigned char)s[0])) return -1;
  n = strtol(s, &end, 10);
  return *end == '\0' && sim_gpio_valid((int)n) ? (int)n : -1;
}

static int parse_level(const char *s) {
  if (!strcasecmp(s, "low") || !strcmp(s, "0")) return 0;
  if (!strcasecmp(s, "high") || !strcmp(s, "1")) return 1;
  return -1;
}

static int by_time(const void *a, const void *b) {
  const sim_input *x = a, *y = b;
  if (x->at != y->at) return x->at < y->at ? -1 : 1;
  return x->line - y->line; /* the file's order at one time */
}

static void load_inputs(const char *path) {
  FILE *f = fopen(path, "r");
  if (!f) die("cannot read the inputs %s: %s", path, strerror(errno));
  char line[256];
  size_t cap = 0;
  int lineno = 0;
  while (fgets(line, sizeof line, f)) {
    lineno++;
    char *hash = strchr(line, '#');
    if (hash) *hash = '\0';
    char at[64], pin[64], level[64], extra[2];
    int n = sscanf(line, "%63s %63s %63s %1s", at, pin, level, extra);
    if (n <= 0) continue;
    char *end;
    double seconds = strtod(at, &end);
    sim_input in = { (int64_t)(seconds * NS_PER_SEC + 0.5), parse_pin(pin), parse_level(level), lineno };
    if (n != 3 || *end != '\0' || !(seconds >= 0) || in.pin < 0 || in.level < 0)
      die("%s:%d: expected \"<seconds> <pin> <low|high>\" (a pin is D0-D10, LED, GPIO<n> or <n>)", path, lineno);
    if (input_count == cap) {
      cap = cap ? cap * 2 : 16;
      inputs = realloc(inputs, cap * sizeof *inputs);
      if (!inputs) die("out of memory");
    }
    inputs[input_count++] = in;
  }
  fclose(f);
  qsort(inputs, input_count, sizeof *inputs, by_time);
}

/* ---- time ---- */

static void stop_at_limit(void) __attribute__((noreturn));
static void stop_at_limit(void) {
  apply_inputs(time_limit);
  trace_time(time_limit, "stopped at the time limit");
  exit(0);
}

static void check_limit(void) {
  if (time_limit >= 0 && sim_now() > time_limit) stop_at_limit();
}

/* Moves the clock to `at`: at once with virtual time, else by waiting.
   -1 with errno EINTR when a signal cut the wait short. */
static int advance_to(int64_t at) {
  if (virtual_time) {
    if (at > vclock) vclock = at;
    return 0;
  }
  int64_t real = real_start + (at - epoch);
  struct timespec ts = { (time_t)(real / NS_PER_SEC), (long)(real % NS_PER_SEC) };
  int err = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, NULL);
  if (err == 0) return 0;
  errno = err;
  return -1;
}

/* Waits until `at`, applying the inputs due meanwhile at their times */
static int wait_until(int64_t at) {
  polls = 0;
  int limited = time_limit >= 0 && at > time_limit;
  if (limited) at = time_limit;
  while (input_next < input_count && inputs[input_next].at <= at) {
    if (advance_to(inputs[input_next].at) < 0) return -1;
    apply_input(&inputs[input_next++], 0);
  }
  if (advance_to(at) < 0) return -1;
  if (limited) stop_at_limit();
  return 0;
}

/* Spinel's default SIGINT/SIGTERM handler records the signal here when it
   cannot raise at once (a package's call is not one of the runtime's
   blocking calls); weak, so the object links without it */
extern volatile int sp_sig_default_pending[2] __attribute__((weak));

void sim_sleep(int64_t ns) {
  int64_t at = sim_now() + (ns > 0 ? ns : 0);
  while (wait_until(at) < 0) {
    /* return for the program's next safe point to raise Interrupt; any
       other signal (a trap's) sleeps on, as Machine.sleep does on a board */
    if (sp_sig_default_pending && (sp_sig_default_pending[0] | sp_sig_default_pending[1])) return;
  }
}

int nanosleep(const struct timespec *req, struct timespec *rem) {
  if (req->tv_nsec < 0 || req->tv_nsec >= NS_PER_SEC || req->tv_sec < 0) {
    errno = EINVAL;
    return -1;
  }
  int64_t ns = (int64_t)req->tv_sec * NS_PER_SEC + req->tv_nsec;
  /* Kernel#sleep sleeps again for what its clock says is left, which can
     round down to 0 ns: a real nanosleep takes some time anyway */
  if (virtual_time && ns == 0) ns = 1;
  int64_t at = sim_now() + ns;
  if (wait_until(at) == 0) return 0;
  if (rem) {
    int64_t left = at - sim_now();
    if (left < 0) left = 0;
    rem->tv_sec = (time_t)(left / NS_PER_SEC);
    rem->tv_nsec = (long)(left % NS_PER_SEC);
  }
  return -1;
}

int clock_gettime(clockid_t id, struct timespec *ts) {
  if (virtual_time &&
      (id == CLOCK_MONOTONIC || id == CLOCK_MONOTONIC_RAW || id == CLOCK_MONOTONIC_COARSE || id == CLOCK_BOOTTIME)) {
    ts->tv_sec = (time_t)(vclock / NS_PER_SEC);
    ts->tv_nsec = (long)(vclock % NS_PER_SEC);
    return 0;
  }
  return real_clock_gettime(id, ts);
}

/* ---- reset ---- */

void sim_reset(void) {
  sim_trace("reset");
  fflush(stdout);
  fflush(stderr);
  char buf[32];
  snprintf(buf, sizeof buf, "%lld", (long long)sim_now());
  setenv("ESPINEL_SIM_EPOCH", buf, 1);
  execv("/proc/self/exe", saved_argv);
  die("Machine.reset could not start the program again: %s", strerror(errno));
}

/* ---- the pins ---- */

/* The ESP32-S3 has GPIO0-21 and GPIO26-48 */
int sim_gpio_valid(int pin) { return (pin >= 0 && pin <= 21) || (pin >= 26 && pin <= 48); }

int sim_gpio_setup(int pin, int mode, int pull) {
  check_limit();
  if (!sim_gpio_valid(pin)) return ESP_ERR_INVALID_ARG;
  if (mode != SIM_GPIO_MODE_INPUT && mode != SIM_GPIO_MODE_OUTPUT && mode != SIM_GPIO_MODE_INPUT_OUTPUT)
    return ESP_ERR_INVALID_ARG;
  if (pull != SIM_GPIO_PULL_UP && pull != SIM_GPIO_PULL_DOWN && pull != SIM_GPIO_FLOATING) return ESP_ERR_INVALID_ARG;
  apply_inputs(sim_now());
  sim_pin *p = &pins[pin];
  p->mode = mode;
  p->pull = pull;
  p->out = 0; /* gpio_reset_pin leaves the output low */
  static const char *const modes[] = { "", "IN", "OUT", "IN_OUT" };
  char name[32];
  sim_trace("%s setup %s%s", pin_name(pin, name, sizeof name), modes[mode],
            pull == SIM_GPIO_PULL_UP         ? " PULL_UP"
                : pull == SIM_GPIO_PULL_DOWN ? " PULL_DOWN"
                                             : "");
  return ESP_OK;
}

int sim_gpio_write(int pin, int level) {
  check_limit();
  if (!sim_gpio_valid(pin)) return ESP_ERR_INVALID_ARG;
  apply_inputs(sim_now());
  pins[pin].out = level != 0;
  char name[32];
  sim_trace("%s -> %s", pin_name(pin, name, sizeof name), level ? "HIGH" : "LOW");
  return ESP_OK;
}

/* What gpio_get_level answers: 0 for a pin whose input is off (not set
   up, or an output only); a driven input's level; else an IN_OUT pin's
   own output, or its pull (a floating pin reads 0). */
int sim_gpio_read(int pin) {
  if (virtual_time && ++polls > POLL_FREE) vclock += POLL_NS;
  check_limit();
  if (!sim_gpio_valid(pin)) return 0;
  apply_inputs(sim_now());
  const sim_pin *p = &pins[pin];
  if (p->mode != SIM_GPIO_MODE_INPUT && p->mode != SIM_GPIO_MODE_INPUT_OUTPUT) return 0;
  if (p->driven) return p->in;
  if (p->mode == SIM_GPIO_MODE_INPUT_OUTPUT) return p->out;
  return p->pull == SIM_GPIO_PULL_UP;
}

/* ---- start ---- */

static int64_t parse_seconds(const char *name, const char *s) {
  char *end;
  double v = strtod(s, &end);
  if (*end != '\0' || !(v >= 0)) die("%s must be a number of seconds, not \"%s\"", name, s);
  return (int64_t)(v * NS_PER_SEC + 0.5);
}

__attribute__((constructor)) static void sim_init(int argc, char **argv) {
  (void)argc;
  saved_argv = argv;
  const char *e = getenv("ESPINEL_SIM_EPOCH");
  epoch = e && *e ? strtoll(e, NULL, 10) : 0;
  vclock = epoch;
  real_start = real_now();
  virtual_time = (e = getenv("ESPINEL_SIM_VIRTUAL_TIME")) && *e && strcmp(e, "0") != 0;
  if ((e = getenv("ESPINEL_SIM_TIME")) && *e) time_limit = parse_seconds("ESPINEL_SIM_TIME", e);

  e = getenv("ESPINEL_SIM_TRACE");
  if (!e || !*e || !strcmp(e, "stderr")) trace_out = stderr;
  else if (!strcmp(e, "-") || !strcmp(e, "stdout")) trace_out = stdout;
  else if (!strcmp(e, "off")) trace_out = NULL;
  else if (!(trace_out = fopen(e, epoch ? "a" : "w"))) die("cannot write the trace %s: %s", e, strerror(errno));

  if ((e = getenv("ESPINEL_SIM_INPUTS")) && *e) load_inputs(e);
  /* after a reset, the levels driven so far hold, and are not traced again */
  while (input_next < input_count && inputs[input_next].at <= epoch) apply_input(&inputs[input_next++], 1);
  if (time_limit >= 0 && epoch >= time_limit) stop_at_limit();
}

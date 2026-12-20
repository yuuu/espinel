/* The simulator's core (sim.c), shared by the packages' simulated C
   (sim/<pkg>_sim.c): the clock, the trace and the board's pins. A program
   built by `rake sim` links these in place of the packages' ESP-IDF C. */
#ifndef ESPINEL_SIM_H
#define ESPINEL_SIM_H

#include <stdint.h>

/* esp_err_t values the simulated calls answer, as esp_err.h has them */
#define ESP_OK              0
#define ESP_ERR_INVALID_ARG 0x102

/* gpio_mode_t and gpio_pull_mode_t, as ESP-IDF defines them */
#define SIM_GPIO_MODE_INPUT        1
#define SIM_GPIO_MODE_OUTPUT       2
#define SIM_GPIO_MODE_INPUT_OUTPUT 3
#define SIM_GPIO_PULL_UP           0
#define SIM_GPIO_PULL_DOWN         1
#define SIM_GPIO_FLOATING          3

/* The simulation's time in nanoseconds: from the first boot, across
   Machine.reset. Virtual (ESPINEL_SIM_VIRTUAL_TIME) or the wall clock's. */
int64_t sim_now(void);

/* Waits ns of the simulation's time, applying the inputs due meanwhile;
   stops the program at the time limit. */
void sim_sleep(int64_t ns);

/* Writes one line to the trace: "[sim <seconds>] <text>". */
void sim_trace(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/* Restarts the program as the chip's reset does; does not return. */
void sim_reset(void) __attribute__((noreturn));

/* The board's pins (sim.c keeps them, as the inputs drive them) */
int sim_gpio_valid(int pin);
int sim_gpio_setup(int pin, int mode, int pull);
int sim_gpio_write(int pin, int level);
int sim_gpio_read(int pin);

#endif

/* packages/gpio/gpio.c on the simulator: ESP-IDF's mode and pull values,
   and the board's pins that sim.c keeps (written levels are traced, read
   levels come from ESPINEL_SIM_INPUTS or the pin's pull). */
#include "sim.h"

int espinel_gpio_mode_input(void) { return SIM_GPIO_MODE_INPUT; }
int espinel_gpio_mode_output(void) { return SIM_GPIO_MODE_OUTPUT; }
int espinel_gpio_mode_input_output(void) { return SIM_GPIO_MODE_INPUT_OUTPUT; }

int espinel_gpio_pull_none(void) { return SIM_GPIO_FLOATING; }
int espinel_gpio_pull_up(void) { return SIM_GPIO_PULL_UP; }
int espinel_gpio_pull_down(void) { return SIM_GPIO_PULL_DOWN; }

int espinel_gpio_setup(int pin, int mode, int pull) { return sim_gpio_setup(pin, mode, pull); }
int espinel_gpio_write(int pin, int level) { return sim_gpio_write(pin, level); }
int espinel_gpio_read(int pin) { return sim_gpio_read(pin); }

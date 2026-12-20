/* packages/machine/machine.c on the simulator: Machine.sleep waits on the
   simulation's clock (virtual or the wall clock's), and Machine.reset
   starts the program again, as the chip's reset does. */
#include "sim.h"

void espinel_machine_sleep(double seconds) { sim_sleep((int64_t)(seconds * 1e9 + 0.5)); }

void espinel_machine_reset(void) { sim_reset(); }

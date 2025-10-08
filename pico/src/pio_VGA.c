#ifndef PIO_VGA_C
#define PIO_VGA_C

#include "hardware.h"


typedef struct __attribute__((aligned(16))) {
    u32 visible;
    u32 front_porch;
    u32 sync_pulse;
    u32 back_porch;
} sync_times_t;

typedef sync_times_t HSync_times_t;     // NOTE: Time in count of pixel times.
typedef sync_times_t VSync_times_t;     // NOTE: Time in count line times.


#define CYCLES_FOR_PIO_LOOP 3
#define OFFST 1


HSync_times_t HSync_time = {
    .visible     = 1 | ((640 - 4) << OFFST),
    .front_porch = 1 | (( 16 - 3) << OFFST),
    .sync_pulse  = 0 | (( 96 - 3) << OFFST),
    .back_porch  = 1 | (( 48 - 6) << OFFST),
};

VSync_times_t VSync_time = {
    .visible     = 1 | ((480 * 800 - 4) << OFFST),
    .front_porch = 1 | (( 10 * 800 - 3) << OFFST),
    .sync_pulse  = 0 | ((  2 * 800 - 3) << OFFST),
    .back_porch  = 1 | (( 33 * 800 - 6) << OFFST),
};


void load_VGA(HSync_times_t *HSync, VSync_times_t *VSync, pio_hw_t *pio) {
    u32 line = VSync->visible + VSync->front_porch + VSync->sync_pulse + VSync->back_porch;
}


#endif

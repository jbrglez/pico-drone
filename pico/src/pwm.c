#ifndef PWM_C
#define PWM_C

#include "hardware.h"



internal void pwm_init(void) {
    hw_set_bits(&resets_hw->reset, RESET_PWM);
    hw_clear_bits(&resets_hw->reset, RESET_PWM);
    while(!(resets_hw->reset_done & RESET_PWM));
}


// internal void pwm_slice_init(u8 slice_num) {
internal void pwm_slice_init() {
    u8 slice_num = 2;

    pwm_hw->slice[slice_num].csr = 0;

    pwm_hw->slice[slice_num].ctr = 0;
    pwm_hw->slice[slice_num].cc  =  1000 << 16;
    pwm_hw->slice[slice_num].top = 20000;
    pwm_hw->slice[slice_num].div = (151 << 4);
    pwm_hw->slice[slice_num].csr = PWM_CSR_DIVMODE_DIV;
}

internal void pwm_pin_init(u8 gpio) {
    io_bank0_hw->io[gpio].ctrl = GPIO_FUNC_PWM;
    pads_bank0_hw->io[gpio] = PADS_BANK0_IO_DRIVE_2MA | PADS_BANK0_IO_SCHMITT;
}

// internal void start_pwm_slice(u8 slice_num) {
internal void start_pwm_slice() {
    u8 slice_num = 2;
    pwm_hw->en = 1 << slice_num;
}


#endif

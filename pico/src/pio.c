#ifndef PIO_PROGS_C
#define PIO_PROGS_C

#include "hardware.h"
#include "config.h"

#include "pio_VGA.c"
#include "pio_encoding.h"


internal void pio_sm_disable(pio_hw_t *pio, u8 sm_num) {
    hw_clear_bits(&pio->ctrl, (1<<sm_num));
}


// NOTE: Is this too many parameters for one function? FIX IT?
internal void config_and_load_pio_program(pio_program_t *program, pio_hw_t *pio, u8 sm_num,
                      u8 out_base, u8 out_count, u8 set_base, u8 set_count,
                      u8 side_set_base, u8 in_base,
                      u16 clkdiv_int, u8 clkdiv_frac) {
    for (i32 i = 0; i < program->settings.length; i++) {
        pio->instr_mem[program->settings.origin + i] = program->instructions_hex[i].hex;
    }

    pio->sm[sm_num].pinctrl =
        (out_base << 0)  | (out_count << 20) |      // OUT
        (set_base << 5)  | (set_count << 26) |      // SET
        (side_set_base << 10) | (program->settings.side_set << 29) |     // SIDE_SET
        (in_base  << 15);                 // IN

    pio->sm[sm_num].clkdiv = (clkdiv_int << 16) | (clkdiv_frac << 8);

    pio->sm[sm_num].execctrl =
        (program->settings.side_set_opt << 30) |        // NOTE: Check if this is correct.
        (program->settings.side_set_pindirs << 29) |
        (program->settings.wrap << 12) |
        (program->settings.wrap_target << 7);
}


internal void load_pio_program(pio_program_t *program, pio_hw_t *pio) {
    for (i32 i = 0; i < program->settings.length; i++) {
        pio->instr_mem[program->settings.origin + i] = program->instructions_hex[i].hex;
    }
}


internal void load_pio_program_move_origin(pio_program_t *program, pio_hw_t *pio, u8 new_origin) {
    program->settings.origin = new_origin;
    i8 move = new_origin - program->settings.origin;
    program->settings.origin += move;
    // program->settings.wrap_target += move;
    // program->settings.wrap += move;

    for (i32 i = 0; i < program->settings.length; i++) {
        u16 instruction = program->instructions_hex[i].hex;
        if ((program->instructions_hex[i].hex >> 13) == 0) {
            pio->instr_mem[program->settings.origin + i] = program->instructions_hex[i].hex + move; 
        }
        else {
            pio->instr_mem[program->settings.origin + i] = program->instructions_hex[i].hex;
        }
    }
}


internal void pio_program_SM_config(pio_program_t *program, pio_hw_t *pio, u8 sm_num,
                      u8 out_base, u8 out_count, u8 set_base, u8 set_count,
                      u8 side_set_base, u8 in_base,
                      u16 clkdiv_int, u8 clkdiv_frac) {
    pio->sm[sm_num].pinctrl =
        (out_base << 0)  | (out_count << 20) |      // OUT
        (set_base << 5)  | (set_count << 26) |      // SET
        (side_set_base << 10) | (program->settings.side_set << 29) |     // SIDE_SET
        (in_base  << 15);                 // IN

    pio->sm[sm_num].clkdiv = (clkdiv_int << 16) | (clkdiv_frac << 8);

    pio->sm[sm_num].execctrl =
        (program->settings.side_set_opt << 30) |        // NOTE: Check if this is correct.
        (program->settings.side_set_pindirs << 29) |
        (1 << 17) |
        ((program->settings.origin + program->settings.wrap) << 12) |
        ((program->settings.origin + program->settings.wrap_target) << 7);

        pio->sm[sm_num].instr = program->settings.origin;   // jmp origin

}


internal void init_reset_PIO(void) {
    hw_set_bits(&resets_hw->reset, RESET_PIO0);
    hw_clear_bits(&resets_hw->reset, RESET_PIO0);
    while (!(resets_hw->reset_done & RESET_PIO0));
}


internal void pio_mask_begin_sm_exec(pio_hw_t *pio, u8 sm_num) {
    hw_set_bits(&pio->ctrl, (sm_num<<8) | (sm_num<<4) | (sm_num<<0));
}


internal void init_pio_out_pin(pio_hw_t *pio, u8 sm_num, u8 n) {
    hw_write_masked(&pads_bank0_hw->io[n], PADS_BANK0_IO_INPUT_ENABLE | PADS_BANK0_IO_DRIVE_8MA,
                    PADS_BANK0_IO_OUTPUT_DISABLE | PADS_BANK0_IO_INPUT_ENABLE | PADS_BANK0_IO_DRIVE_BITS);
    io_bank0_hw->io[n].ctrl = (pio == pio0_hw) ? GPIO_FUNC_PIO0 : GPIO_FUNC_PIO1;

    u32 saved_execctrl = pio->sm[sm_num].execctrl;
    u32 saved_pinctrl  = pio->sm[sm_num].pinctrl;

    hw_clear_bits(&pio->sm[sm_num].execctrl, (1<<17));
    pio->sm[sm_num].pinctrl = (1<<26) | (n<<5);

    // pio->sm[sm_num].instr = 0xE081;
    pio->sm[sm_num].instr = 0xE09F;

    pio->sm[sm_num].execctrl = saved_execctrl;
    pio->sm[sm_num].pinctrl  = saved_pinctrl;
}


internal void init_pio_in_pin(pio_hw_t *pio, u8 sm_num, u8 n) {
    hw_write_masked(&pads_bank0_hw->io[n], (1<<6), (1<<7) | (1<<6));
    io_bank0_hw->io[n].ctrl = (pio == pio0_hw) ? GPIO_FUNC_PIO0 : GPIO_FUNC_PIO1;

    u32 saved_execctrl = pio->sm[sm_num].execctrl;
    u32 saved_pinctrl  = pio->sm[sm_num].pinctrl;

    hw_clear_bits(&pio->sm[sm_num].execctrl, (1<<17));
    pio->sm[sm_num].pinctrl = (1<<26) | (n<<5);

    pio->sm[sm_num].instr = 0xE080;

    pio->sm[sm_num].execctrl = saved_execctrl;
    pio->sm[sm_num].pinctrl  = saved_pinctrl;
}


internal void pio_dma_configure_ch(i32 ch) {
    dma_hw->ch[ch].transfer_count = 640 * 480 / 8;
    dma_hw->ch[ch].read_addr = (u32)pixels_GLOB;
    frame_count_GLOB++;
}



internal void put_pio_XY(pio_hw_t *pio, u8 sm_num, u32 x_val, u32 y_val) {
    u32 save_shiftctrl = pio->sm[sm_num].shiftctrl;
    u32 save_enabled = pio->ctrl & (1<<sm_num);

    pio_sm_disable(pio, sm_num);
    hw_xor_bits(&pio->sm[sm_num].shiftctrl, (1u<<30));
    hw_xor_bits(&pio->sm[sm_num].shiftctrl, (1u<<30));
    pio->sm[sm_num].shiftctrl = (1 << 19) | (1 << 18);

    pio->txf[sm_num] = x_val;
    pio->sm[sm_num].instr = encode_pull(0, 0, 1).hex;
    pio->sm[sm_num].instr = encode_mov(0, pio_x, 0, pio_osr).hex;

    pio->txf[sm_num] = y_val;
    pio->sm[sm_num].instr = encode_pull(0, 0, 1).hex;
    pio->sm[sm_num].instr = encode_mov(0, pio_y, 0, pio_osr).hex;

    hw_xor_bits(&pio->sm[sm_num].shiftctrl, (1u<<30));

    pio->sm[sm_num].shiftctrl = save_shiftctrl;
    hw_write_masked(&pio->ctrl, save_enabled, (1<<sm_num));
}


internal void check_pio_XY(pio_hw_t *pio, u8 sm_num, u32 *x, u32 *y) {
    u32 save_shiftctrl = pio->sm[sm_num].shiftctrl;
    u32 save_enabled = pio->ctrl & (1<<sm_num);

    pio_sm_disable(pio, sm_num);
    hw_xor_bits(&pio->sm[sm_num].shiftctrl, (1u<<30));
    hw_xor_bits(&pio->sm[sm_num].shiftctrl, (1u<<30));
    pio->sm[sm_num].shiftctrl = (1 << 19) | (1 << 18);

    pio->sm[sm_num].instr = encode_mov(0, pio_isr, 0, pio_x).hex;
    pio->sm[sm_num].instr = encode_push(0, 0, 0).hex;
    *x = pio->rxf[sm_num];

    pio->sm[sm_num].instr = encode_mov(0, pio_isr, 0, pio_y).hex;
    pio->sm[sm_num].instr = encode_push(0, 0, 0).hex;
    *y = pio->rxf[sm_num];


    hw_xor_bits(&pio->sm[sm_num].shiftctrl, (1u<<30));

    pio->sm[sm_num].shiftctrl = save_shiftctrl;
    hw_write_masked(&pio->ctrl, save_enabled, (1<<sm_num));
}


internal void init_VGA_program(pio_hw_t *pio, u8 sm_num_VSync, u8 sm_num_HSync, u8 sm_num_VGA_RGB) {

    #define PIO_SHIFTCTRL_FJOIN_TX      (1u << 30u)
    #define PIO_SHIFTCTRL_PULL_THRESH   (1u << 25)
    #define PIO_SHIFTCTRL_OUT_SHIFTDIR  (1u << 19)
    #define PIO_SHIFTCTRL_AUTOPULL      (1u << 17)

    pio->sm[sm_num_VSync].shiftctrl = PIO_SHIFTCTRL_FJOIN_TX |
                                      // (PIO_NUM_OUT_PINS<<25) |
                                      PIO_SHIFTCTRL_OUT_SHIFTDIR |
                                      PIO_SHIFTCTRL_AUTOPULL;
    pio->sm[sm_num_HSync].shiftctrl = PIO_SHIFTCTRL_FJOIN_TX |
                                      // (PIO_NUM_OUT_PINS<<25) |
                                      PIO_SHIFTCTRL_OUT_SHIFTDIR |
                                      PIO_SHIFTCTRL_AUTOPULL;
    pio->sm[sm_num_VGA_RGB].shiftctrl = PIO_SHIFTCTRL_FJOIN_TX |
                                      // (PIO_NUM_OUT_PINS<<25) |
                                      PIO_SHIFTCTRL_OUT_SHIFTDIR |
                                      PIO_SHIFTCTRL_AUTOPULL;

    // pio->txf[sm_num_VGA_RGB] = 0;
}

#include "generated/pio_VGA_SYNC.h"
#include "generated/pio_VGA_RGB.h"


#endif

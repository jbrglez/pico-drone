#ifndef I2C_C
#define I2C_C

#include "hardware.h"
#include "uart.c"

#include "clocks.c"


#define I2C_restart (1<<10)
#define I2C_stop (1<<9)
#define I2C_write (0<<8)
#define I2C_read  (1<<8)


internal void i2c_init(void) {
    hw_set_bits(&resets_hw->reset, RESET_I2C0);
    hw_clear_bits(&resets_hw->reset, RESET_I2C0);
    while(!(resets_hw->reset_done & RESET_I2C0));

    hw_set_bits(&resets_hw->reset, RESET_I2C1);
    hw_clear_bits(&resets_hw->reset, RESET_I2C1);
    while(!(resets_hw->reset_done & RESET_I2C1));

    i2c0_hw->enable = 0;

    hw_write_masked(&i2c0_hw->con, I2C_CON_SPEED_FAST, I2C_CON_SPEED_BITS);

    i2c0_hw->tx_tl = 0;
    i2c0_hw->rx_tl = 0;

    // i2c0_hw->dma_cr = (1 << 1) | (1 << 0);

    // #define CYCLES  126
    // #define CYCLES  63
    #define CYCLES  20
    #define I2C_HCNT    (5 * CYCLES)
    #define I2C_LCNT    (6 * CYCLES)
    u32 hcnt = 5 * CYCLES;
    u32 lcnt = 6 * CYCLES;
    u32 hold = 1 * CYCLES;
    u32 spklen = (lcnt < 16) ? 1 : lcnt / 16;

    i2c0_hw->ss_scl_hcnt = hcnt;
    i2c0_hw->ss_scl_lcnt = lcnt;
    i2c0_hw->fs_scl_hcnt = hcnt;
    i2c0_hw->fs_scl_lcnt = lcnt;
    i2c0_hw->fs_spklen   = spklen;
    hw_write_masked(&i2c0_hw->sda_hold, hold << 0, 0xFFFF << 0);

    io_bank0_hw->io[I2C_PIN_SDA].ctrl = GPIO_FUNC_I2C;
    io_bank0_hw->io[I2C_PIN_SCL].ctrl = GPIO_FUNC_I2C;
    pads_bank0_hw->io[I2C_PIN_SDA] = PADS_BANK0_IO_INPUT_ENABLE | PADS_BANK0_IO_DRIVE_4MA | PADS_BANK0_IO_PULL_UP_EN | PADS_BANK0_IO_SCHMITT | PADS_BANK0_IO_SLEW_SLOW;
    pads_bank0_hw->io[I2C_PIN_SCL] = PADS_BANK0_IO_INPUT_ENABLE | PADS_BANK0_IO_DRIVE_4MA | PADS_BANK0_IO_PULL_UP_EN | PADS_BANK0_IO_SCHMITT | PADS_BANK0_IO_SLEW_SLOW;

    i2c0_hw->enable = 1;
}


internal i32 i2c_read_byte_blocking(i8 restart, i8 stop) {
    while (!(i2c0_hw->status & I2C_STATUS_TX_FIFO_NOT_FULL));
    i2c0_hw->data_cmd = I2C_read | ((stop) ? I2C_stop : 0) | ((restart) ? I2C_restart : 0);

    u32 abort = 0;
    do {
        abort = i2c0_hw->clr_tx_abrt;
    } while (!abort && !(i2c0_hw->status & I2C_STATUS_RX_FIFO_NOT_EMPTY));
    return (!abort) ? (i32)(i2c0_hw->data_cmd & 0xFF) : -1;
}


internal i32 i2c_read_buffer_blocking(u8 *bytes, u32 len, i8 restart, i8 stop) {
    for (u32 i = 0; i < len; i++) {
        i32 val = i2c_read_byte_blocking((i == 0) ? restart : 0, (i == (len - 1)) ? stop : 0);
        if (val == -1) return -1;
        bytes[i] = (u8)val;
    }
    return 0;
}


internal i32 i2c_try_read_byte_blocking(void) {
    i2c0_hw->data_cmd = I2C_read  | I2C_stop;

    u32 abort = 0;
    do {
        abort = i2c0_hw->clr_tx_abrt;
    } while (!abort && !(i2c0_hw->status & (1<<3)));

    if (abort)
        return -1;

    return (i32)(i2c0_hw->data_cmd & 0xFF);
}


internal i32 reserved_addr(u8 addr) {
    return (addr & 0x78) == 0 || (addr & 0x78) == 0x78;
}


#ifdef CONFIG_USE_UART

internal void bus_scan() {
    uart_puts("\nI2C Bus Scan\n");
    uart_puts("     0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F\n");

    for (i32 addr = 0; addr < (1 << 7); ++addr) {
        if (addr % 16 == 0) {
            uart_hex_8(addr);
            uart_puts(" ");
        }

        // Skip over any reserved addresses.
        i32 ret;
        if (reserved_addr(addr)) {
            ret = -1;
        }
        else {
            i2c0_hw->enable = 0;
            i2c0_hw->tar = addr;
            i2c0_hw->enable = 1;
            ret = i2c_try_read_byte_blocking();
        }

        uart_puts(ret < 0 ? "." : "@");
        uart_puts(addr % 16 == 15 ? "\n" : "  ");
    }
    uart_puts("Bus scan done.\n\n");
}

#else

#define bus_scan()

#endif


#endif

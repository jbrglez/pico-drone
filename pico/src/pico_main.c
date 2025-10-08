#include "config.h"
#include "hardware.h"
#include "my_math.c"
#include "uart.c"
#include "clocks.c"

#include "VGA_draw.c"

#include "adc.c"
#include "dma.c"
#include "pio.c"
#include "i2c.c"

#include "pwm.c"

#include "MPU6050.c"


typedef struct {
    fix32 acclr[3];
    fix32 acclr_LPF[3];
    fix32 gyro[3];
    fix32 gyro_angle[3];
    fix32 angle_measure[2];
    fix32 angle_desired;
    fix32 angle_KMN;
    fix32 throtle_frac;
    fix32 phi;
    fix32 rho;
    fix32 phi_LPF;
    fix32 rho_LPF;
} gr_data_t;

static gr_data_t *meas_data = 0;
static volatile u32 meas_data_idx = 0;
#define MEAS_DATA_LEN 0x400
#define MEAS_DATA_IDX_MASK 0x3FF



internal void busy_wait_cycles(u32 num_cycles) {
    asm volatile (
        ".syntax unified\n"
        "1: subs %0, #3\n"
        "bcs 1b\n"
    : "+l" (num_cycles) : : "cc", "memory"
    );
}


internal void init_out_pin(i32 n) {
    hw_clear_bits(&sio_hw->gpio_oe, 1<<n);
    hw_clear_bits(&sio_hw->gpio_out, 1<<n);
    io_bank0_hw->io[n].ctrl = GPIO_FUNC_SIO;
    sio_hw->gpio_oe_set = 1<<n;
}


internal void pin_to_1(i32 n) {
        sio_hw->gpio_out_set = 1<<n;
}

internal void pin_to_0(i32 n) {
        sio_hw->gpio_out_clr = 1<<n;
}

internal void pin_switch(i32 n) {
        sio_hw->gpio_out_xor = 1<<n;
}



extern const u32 __pico_heap_start__;
u32 used_memory_addr_GLOBAL = 0;


internal void *get_memory(u32 size, u32 align_num_bits) {
    u32 addr = used_memory_addr_GLOBAL;

    u32 align_mask = (1<<align_num_bits) - 1;
    addr +=  align_mask;
    addr &= ~align_mask;

    used_memory_addr_GLOBAL = addr + size;
    return (void *)(addr);
}


int runtime_init() {
    used_memory_addr_GLOBAL = __pico_heap_start__;
    frames[0] = get_memory(640 * 480 / 2, 4);
    frames[1] = frames[0];
    meas_data = get_memory(MEAS_DATA_LEN * sizeof(gr_data_t), 8);
    for (u32 i = 0; i < MEAS_DATA_LEN * sizeof(gr_data_t) / 4; i ++ ) {
        ((u32 *)meas_data)[i] = 0;
    }
    pixels_GLOB = frames[0];

    return 0;
}



void start_core1(uintptr_t vectors_core1, uintptr_t sp, uintptr_t entry) {
    // uart_puts("\n\nstarting CORE 1:\n");
    // uart_puts("\n\t vtor: \t");
    // uart_hex(vectors_core1);
    // uart_puts("\n\t sp: \t");
    // uart_hex(sp);
    // uart_puts("\n\t entry: \t");
    // uart_hex(entry);

    const u32 cmd_seq[] = { 0, 0, 1, vectors_core1, sp, entry};

    u32 i = 0;
    do {
        u32 cmd = cmd_seq[i];

        if (cmd == 0) {
            while (sio_hw->fifo_st & SIO_FIFO_ST_VLD) {
                (void)sio_hw->fifo_rd;
            }
            asm volatile("sev");
        }

        while (!(sio_hw->fifo_st & SIO_FIFO_ST_RDY));
        sio_hw->fifo_wr = cmd;
        asm volatile("sev");

        while(!(sio_hw->fifo_st & SIO_FIFO_ST_VLD)) {
            asm volatile("wfe");
        }
        u32 response = sio_hw->fifo_rd;

        i = (response == cmd) ? (i + 1) : 0;

    } while (i < 6);
}


void hellow_core() {
    uart_puts("\n\n hellow from core: ");
    uart_hex(sio_hw->cpuid);
    uart_puts("\n");
}



int main_2() {

    // asm volatile("bkpt");
    uart_puts("\n1234*");
    uart_puts("\n exe on core 1");
    hellow_core();


    #define NUM_POINTS 1024
    fix32 *sin_val = get_memory(sizeof(fix32) * NUM_POINTS, 2);
    for (i32 i = 0; i < NUM_POINTS; i++) {
        fix32 x = divide_i32_to_fix32(i, 32);
        fix32 cos_val = cos(x);
        sin_val[i] = cos_val;
    }

    u32 c_frame_count = glob_frame_count;
    u32 led_counter = 0;
    u32 idx_old = 0;


    screen_t scr =  {
        .memory = frames[0],
        .screen_width = 640,
        .screen_height = 480,
    };

    data_buf_t d_buf = {
        .data = meas_data,
        .data_step = sizeof(gr_data_t),
        .data_len = MEAS_DATA_LEN,
    };

    pio_dma_memset_wait((u32)frames[0], 640*480/2, 0);

    while (1) {

        u64 time_begin = time_us();

        while (glob_frame_count == c_frame_count) {
            asm volatile("nop");
        };
        c_frame_count = glob_frame_count;


        if ((led_counter++ & 0xF) == 0) {
            pin_switch(25);
        }


        u32 idx_current = meas_data_idx;

        draw_box(&scr, 0, 0, 638, 478, 7);

        // draw_hex16(frames[0], 640, 480, 230, 100, 1, 1, 0x1BFA);
        // draw_char_small(frames[0], 640, 480, 240, 120,  3, 8);
        //
        // for (u8 i = 0; i < 16; i++) {
        //     draw_char_small(frames[0], 640, 480, 230 + i * 6, 140,  3, i);
        // }

        i32 wdt = 300;
        i32 hgt = 220;

        #define RED   1
        #define GREEN 2
        #define YELLOW 3
        #define BLUE  4
        #define PINK  5
        #define CYAN  6
        #define WHITE 7


        i32 x_a = 15;
        i32 y_a = 10;
        fix32 acclr_mM = fix32_from_i32(100);
        draw_box(&scr, x_a, y_a, wdt, hgt, WHITE);
        redraw_graph_circular_buf(&scr, x_a, y_a, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->acclr[0]), -acclr_mM, acclr_mM, idx_current, idx_old, RED);
        redraw_graph_circular_buf(&scr, x_a, y_a, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->acclr[1]), -acclr_mM, acclr_mM, idx_current, idx_old, GREEN);
        redraw_graph_circular_buf(&scr, x_a, y_a, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->acclr[2]), -acclr_mM, acclr_mM, idx_current, idx_old, BLUE);

        redraw_graph_circular_buf(&scr, x_a, y_a, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->acclr_LPF[0]), -acclr_mM, acclr_mM, idx_current, idx_old, RED);
        redraw_graph_circular_buf(&scr, x_a, y_a, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->acclr_LPF[1]), -acclr_mM, acclr_mM, idx_current, idx_old, GREEN);
        redraw_graph_circular_buf(&scr, x_a, y_a, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->acclr_LPF[2]), -acclr_mM, acclr_mM, idx_current, idx_old, BLUE);


        i32 x_g = 325;
        i32 y_g = 10;
        fix32 gyro_mM = fix32_from_i32(1);
        draw_box(&scr, x_g, y_g, wdt, hgt, WHITE);
        redraw_graph_circular_buf(&scr, x_g, y_g, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->gyro[0]), -gyro_mM, gyro_mM, idx_current, idx_old, RED);
        redraw_graph_circular_buf(&scr, x_g, y_g, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->gyro[1]), -gyro_mM, gyro_mM, idx_current, idx_old, GREEN);
        redraw_graph_circular_buf(&scr, x_g, y_g, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->gyro[2]), -gyro_mM, gyro_mM, idx_current, idx_old, BLUE);


        i32 x_ga = 15;
        i32 y_ga = 240;
        fix32 angles_m = fix32_from_i32(-90);
        fix32 angles_M = fix32_from_i32(50);
        draw_box(&scr, x_ga, y_ga, wdt, hgt, WHITE);
        redraw_graph_circular_buf(&scr, x_ga, y_ga, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->gyro_angle[0]), angles_m, angles_M, idx_current, idx_old, RED);
        // redraw_graph_circular_buf(&scr, x_ga, y_ga, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->gyro_angle[1]), angles_m, angles_M, idx_current, idx_old, GREEN);
        // redraw_graph_circular_buf(&scr, x_ga, y_ga, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->gyro_angle[2]), angles_m, angles_M, idx_current, idx_old, BLUE);

        // redraw_graph_circular_buf(&scr, x_ga, y_ga, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->rho),            angles_m, angles_M, idx_current, idx_old, PINK);
        // redraw_graph_circular_buf(&scr, x_ga, y_ga, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->phi),            angles_m, angles_M, idx_current, idx_old, YELLOW);
        redraw_graph_circular_buf(&scr, x_ga, y_ga, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->rho_LPF),        angles_m, angles_M, idx_current, idx_old, PINK);
        // redraw_graph_circular_buf(&scr, x_ga, y_ga, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->phi_LPF),        angles_m, angles_M, idx_current, idx_old, YELLOW);

        redraw_graph_circular_buf(&scr, x_ga, y_ga, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->angle_KMN),     angles_m, angles_M, idx_current, idx_old, WHITE);
        redraw_graph_circular_buf(&scr, x_ga, y_ga, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->angle_desired), angles_m, angles_M, idx_current, idx_old, CYAN);


        i32 x_tf = 325;
        i32 y_tf = 240;
        fix32 t_m = divide_i32_to_fix32(-1, 10);
        fix32 t_M = divide_i32_to_fix32(11, 10);
        draw_box(&scr, x_tf, y_tf, wdt, hgt, WHITE);
        redraw_graph_circular_buf(&scr, x_tf, y_tf, wdt, hgt, &d_buf, (u32)(&((gr_data_t *)NULL)->throtle_frac), t_m, t_M, idx_current, idx_old, CYAN);

        idx_old = idx_current;
    }
}



int main() {
    hw_set_bits(  &resets_hw->reset, (RESET_IO_BANK0 | RESET_PADS_BANK0));
    hw_clear_bits(&resets_hw->reset, (RESET_IO_BANK0 | RESET_PADS_BANK0));
    while (!(resets_hw->reset_done & (RESET_IO_BANK0 | RESET_PADS_BANK0)));

    pin_to_1(LED_1_PIN);

    // Force the power supply into PWM mode.
    init_out_pin(23);
    pin_to_1(23);
    // -------------------------------------

    init_out_pin(25);
    init_out_pin(LED_1_PIN);
    init_out_pin(LED_2_PIN);

    pin_to_1(25);

    clocks_init();
    uart_init();


    uart_puts("\r\e[2J"); // Clear screen
    uart_puts(" Starting \n");
    uart_puts("======================================\n");
    uart_puts("======================================\n");


    // =========================================================================
    // =========================================================================


    // uart_puts("\n HEAP START ADDR:\t");
    // uart_hex(__pico_heap_start__);
    //
    // uart_puts("\n frames" );
    // uart_puts("\tADDR_0:  ");
    // uart_hex((u32)frames[0]);
    // uart_puts("\tADDR_1:  ");
    // uart_hex((u32)frames[1]);
    //
    // uart_puts("\n used_memory:\t");
    // uart_hex(used_memory_addr_GLOBAL);


    init_reset_PIO();


    load_pio_program(&VGA_sync, pio0_hw);
    load_pio_program(&VGA_RGB,  pio0_hw);

    u16 clk_div_int = 0x1;
    // u16 clk_div_int = 0x8000;

    u32 x, y;
    check_pio_XY(pio0_hw, PIO0_RGB_SM, &x, &y);
    uart_puts("\n\nPIO_RGB\tx = ");
    uart_hex(x);
    uart_puts("\ty = ");
    uart_hex(y);
    uart_puts("\n\n");

    put_pio_XY(pio0_hw, PIO0_RGB_SM, 640 - 1, 640 - 1);

    check_pio_XY(pio0_hw, PIO0_RGB_SM, &x, &y);
    uart_puts("\n\nPIO_RGB\tx = ");
    uart_hex(x);
    uart_puts("\ty = ");
    uart_hex(y);
    uart_puts("\n\n");

    init_pio_out_pin(pio0_hw, 0, 6);
    pio_program_SM_config(&VGA_sync, pio0_hw, PIO0_VSYNC_SM,
                     6, 1,  // OUT
                     0, 0,  // SET
                     0, 2,  // SIDE / IN
                     6*clk_div_int, 0); // CLK_DIV: INT / FRAC
    init_pio_out_pin(pio0_hw, 0, 8);
    pio_program_SM_config(&VGA_sync, pio0_hw, PIO0_HSYNC_SM,
                     8, 1,  // OUT
                     0, 0,  // SET
                     0, 2,  // SIDE / IN
                     6*clk_div_int, 0); // CLK_DIV: INT / FRAC
    init_pio_out_pin(pio0_hw, 0, 10);
    init_pio_out_pin(pio0_hw, 0, 11);
    init_pio_out_pin(pio0_hw, 0, 12);
    // init_pio_out_pin(pio0_hw, 0, 13);
    pio_program_SM_config(&VGA_RGB, pio0_hw, PIO0_RGB_SM,
                     10, 4,  // OUT
                     0, 0,  // SET
                     0, 2,  // SIDE / IN
                     3*clk_div_int, 0); // CLK_DIV: INT / FRAC

    init_VGA_program(pio0_hw, PIO0_VSYNC_SM, PIO0_HSYNC_SM, PIO0_RGB_SM);

    dma_configure_transfers();
    activate_pio_dma();

    pio_mask_begin_sm_exec(pio0_hw, 1<<PIO0_VSYNC_SM | 1<<PIO0_HSYNC_SM | 1<<PIO0_RGB_SM );



    // =========================================================================
    //                              START CORE1
    // =========================================================================

    hellow_core();
    extern const u32 __vectors;
    // start_core1((uintptr_t)&__vectors, 0x50100000 + 4*1024 - 256, (uintptr_t)main_2);
    start_core1((uintptr_t)&__vectors, 0x20042000, (uintptr_t)main_2);

    // =========================================================================
    // =========================================================================


    uart_puts("\n--------------");

    // -------------------------------
    //          Testing math
    // -------------------------------

    // uart_puts("\n");
    // // for (i32 i = 30; i < 32; i++) {
    // for (i32 i = -320; i < 320; i++) {
    //     // fix32 x = divide_i32_to_fix32(i, 32);
    //     fix32 x = divide_i32_to_fix32(i, 32);
    //     fix32 cos_val = cos(x);
    //
    //     uart_puts("\t[");
    //     print_ihex(x);
    //     uart_puts(", ");
    //     print_ihex(cos_val);
    //     uart_puts("],\n");
    // }


    uart_puts("\n--------------");


    init_adc();

    pin_to_0(25);
    pin_to_1(LED_2_PIN);


    i2c_init();
    bus_scan();
    i2c_config_MPU6050();
    i2c_config_MPU6050();


    pwm_init();
    pwm_pin_init(5);
    pwm_slice_init();
    start_pwm_slice();

    uart_puts("\n<***************>\r\n\n");


    pin_to_0(25);

    mpu650_init_gyro_offset();

    pin_to_1(25);

    // -----------------------------------------------------
    // -----------------------------------------------------

    u32 LED_counter = 0;


    fix32 acclr_fix32[3] = { 0, 0, 0 };
    fix32 acclr_LPF_fix32[3] = {0, 0, 0};
    fix32 gyro_fix32[3] = { 0, 0, 0 };

    fix32 phi, rho;
    fix32 phi_LPF, rho_LPF;
    mpu6050_read_fix32(acclr_fix32, gyro_fix32);
    get_rho_phi_from_acclr_fix32(acclr_fix32, &rho, &phi);

    fix32 gyro_angle_fix32[3] = { rho, phi, 0 };

    fix32 desired_angle = rho + divide_i16_to_fix32(1, 10);

    fix32 throtle_frac_pid = 0;
    fix32 throtle_frac_pid_old = 0;

    u64 time_target = time_us() + 1000;
    i16 loop_time_ms = 4;

    fix32 one = fix32_from_i32(1);

    fix32 k_LPF = divide_i16_to_fix32(10, 100);

    fix32 angle_KMN = rho;

    while(1) {

        while (time_us() < time_target);
        time_target = time_us() + 1000 * loop_time_ms;

        if ((LED_counter++ & 0xFF) == 0) {
            pin_switch(LED_1_PIN);
        }

        // ---------------------------------------------------------------------

        i16 d_angle_change = (i16)(adc_get_sample_next() >> 4) - 128;
        if (d_angle_change > 0xC) {
            d_angle_change -= 0xC;
        }
        else if (d_angle_change < -0XC) {
            d_angle_change += 0xC;
        }
        else {
            d_angle_change = 0;
        }

        fix32 d_angle_frac = divide_i16_to_fix32(d_angle_change, 128);
        fix32 d_angle_velocity = divide_i16_to_fix32(40, 250);

        desired_angle += multiply_fix32(d_angle_frac, d_angle_velocity);

        // ---------------------------------------------------------------------

        fix32 dt_seconds = divide_i16_to_fix32(loop_time_ms, 1000);
        fix32 gyro_angle_delta_deg[3];
        mpu6050_read_fix32(acclr_fix32, gyro_fix32);
        get_rho_phi_from_acclr_fix32(acclr_fix32, &rho, &phi);
        get_angle_delta_deg_fix32(gyro_fix32, gyro_angle_delta_deg, dt_seconds);

        gyro_angle_fix32[0] += gyro_angle_delta_deg[0];
        gyro_angle_fix32[1] += gyro_angle_delta_deg[1];
        gyro_angle_fix32[2] += gyro_angle_delta_deg[2];

        acclr_LPF_fix32[0] = multiply_fix32(one - k_LPF, acclr_LPF_fix32[0]) + multiply_fix32(k_LPF, acclr_fix32[0]);
        acclr_LPF_fix32[1] = multiply_fix32(one - k_LPF, acclr_LPF_fix32[1]) + multiply_fix32(k_LPF, acclr_fix32[1]);
        acclr_LPF_fix32[2] = multiply_fix32(one - k_LPF, acclr_LPF_fix32[2]) + multiply_fix32(k_LPF, acclr_fix32[2]);
        get_rho_phi_from_acclr_fix32(acclr_LPF_fix32, &rho_LPF, &phi_LPF);

        fix32 gain_KMN = divide_i16_to_fix32(4, 100);
        fix32 new_angle_KMN = angle_KMN + gyro_angle_delta_deg[0];
        angle_KMN = new_angle_KMN + multiply_fix32(gain_KMN, rho - new_angle_KMN);

        // ---------------------------------------------------------------------

        throtle_frac_pid = throtle_pid(desired_angle, angle_KMN, loop_time_ms);
        throtle_frac_pid = MIN(one, throtle_frac_pid);
        throtle_frac_pid = MAX(0, throtle_frac_pid);

        // fix32 k_PID = divide_i16_to_fix32(5, 10);
        // throtle_frac_pid_old = multiply_fix32(one - k_PID, throtle_frac_pid_old) + multiply_fix32(k_PID, throtle_frac_pid);
        // throtle_frac_pid = throtle_frac_pid_old;

        fix32 delay_pid_fix32 = throtle_frac_pid * 476;
        u32 delay_pid = delay_pid_fix32 >> DECIMAL_BITS;

        pwm_hw->slice[2].cc  = (1000 + delay_pid) << 16;

        // ---------------------------------------------------------------------

        meas_data[MEAS_DATA_IDX_MASK & meas_data_idx++] = (gr_data_t) {
            .acclr = {acclr_fix32[0], acclr_fix32[1], acclr_fix32[2]},
            .acclr_LPF = {acclr_LPF_fix32[0], acclr_LPF_fix32[1], acclr_LPF_fix32[2]},
            .gyro = {gyro_angle_delta_deg[0], gyro_angle_delta_deg[1], gyro_angle_delta_deg[2]},
            .gyro_angle = {gyro_angle_fix32[0], gyro_angle_fix32[1], gyro_angle_fix32[2]},
            .angle_measure = {phi, rho},
            .angle_desired = desired_angle,
            .angle_KMN = angle_KMN,
            .throtle_frac = throtle_frac_pid,
            .phi = phi,
            .rho = rho,
            .phi_LPF = phi_LPF,
            .rho_LPF = rho_LPF,
        };

        // ---------------------------------------------------------------------

        uart_puts("g:(");
        print_ihex_fix32(gyro_fix32[0]);
        uart_puts(",");
        print_ihex_fix32(gyro_fix32[1]);
        uart_puts(",");
        print_ihex_fix32(gyro_fix32[2]);
        uart_puts(")\t");

        uart_puts("g_a_deg:(");
        print_ihex_fix32(gyro_angle_delta_deg[0]);
        uart_puts(",");
        print_ihex_fix32(gyro_angle_delta_deg[1]);
        uart_puts(",");
        print_ihex_fix32(gyro_angle_delta_deg[2]);
        uart_puts(")\t");

        uart_puts("angl_g_deg:(");
        print_ihex_fix32(gyro_angle_fix32[0]);
        uart_puts(",");
        print_ihex_fix32(gyro_angle_fix32[1]);
        uart_puts(",");
        print_ihex_fix32(gyro_angle_fix32[2]);
        uart_puts(")\n");

    }

    return 0;
}



int exit() {
	return -1;
}


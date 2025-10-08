#ifndef MPU6050_C
#define MPU6050_C


#include "my_math.c"
#include "i2c.c"
#include "uart.c"


internal void i2c_config_MPU6050() {
    i2c0_hw->enable = 0;
    i2c0_hw->tar = 0x68;
    i2c0_hw->enable = 1;

    i2c0_hw->data_cmd = I2C_write | 0x6B;
    i2c0_hw->data_cmd = I2C_write | 0x80 | I2C_stop;

    busy_wait_us(250 * 1000);

    // CONFIG
    i2c0_hw->data_cmd = I2C_write | 0x1A;
    i2c0_hw->data_cmd = I2C_write | 0x05 | I2C_stop;

    // GYRO_CONFIG
    i2c0_hw->data_cmd = I2C_write | 0x1B;
    i2c0_hw->data_cmd = I2C_write | 0x00 | I2C_stop;
    // i2c0_hw->data_cmd = I2C_write | 0x08 | I2C_stop;

    // ACCEL_CONFIG
    i2c0_hw->data_cmd = I2C_write | 0x1C;
    i2c0_hw->data_cmd = I2C_write | 0x08 | I2C_stop;
    // i2c0_hw->data_cmd = I2C_write | 0x00 | I2C_stop;

    i2c0_hw->data_cmd = I2C_write | 0x6B;
    i2c0_hw->data_cmd = I2C_write | 0x01 | I2C_stop;

    busy_wait_us(100 * 1000);
}


internal void mpu6050_read_raw(i16 *acclr, i16 *gyro, i16 *temp_MPU) {
    u8 buffer[6];

    // Reading acceleration registers from register 0x3B for 6 bytes
    i2c0_hw->data_cmd = I2C_write | 0x3B;
    i2c_read_buffer_blocking(buffer, 6, TRUE, TRUE);
    for (int i = 0; i < 3; i++) {
        acclr[i] = (buffer[i * 2] << 8 | buffer[(i * 2) + 1]);
    }

    // Reading gyroscope registers from register 0x43 for 6 bytes
    i2c0_hw->data_cmd = I2C_write | 0x43;
    i2c_read_buffer_blocking(buffer, 6, TRUE, TRUE);
    for (int i = 0; i < 3; i++) {
        gyro[i] = (buffer[i * 2] << 8 | buffer[(i * 2) + 1]);;
    }

    // Now temperature from reg 0x41 for 2 bytes
    i2c0_hw->data_cmd = I2C_write | 0x41;
    i2c_read_buffer_blocking(buffer, 2, TRUE, TRUE);
    *temp_MPU = buffer[0] << 8 | buffer[1];
}



fix32 g_acclr_offset_fix32[3] = {0};
fix32 g_gyro_offset_fix32[3]  = {0};

internal void mpu650_init_gyro_offset() {
    #define gyro_n_avg 0x100

    i32 gyro_offset_sum[3];
    gyro_offset_sum[0] = 0;
    gyro_offset_sum[1] = 0;
    gyro_offset_sum[2] = 0;

    u8 buffer[6];

    // busy_wait_us(250 * 1000);
    busy_wait_us(500* 1000);

    for (u32 i = 0; i < gyro_n_avg; i++) {
        busy_wait_us(1000);

        i2c0_hw->data_cmd = I2C_write | 0x43;
        i2c_read_buffer_blocking(buffer, 6, TRUE, TRUE);
        for (int i = 0; i < 3; i++) {
            gyro_offset_sum[i] += (i16)((u16)buffer[i * 2] << 8 | (u16)buffer[(i * 2) + 1]);
        }
    }

    for (int i = 0; i < 3; i++) {
        g_gyro_offset_fix32[i] = divide_i32_to_fix32(gyro_offset_sum[i], gyro_n_avg) >> (DECIMAL_BITS / 2);
    }
}


internal void mpu6050_read_fix32(fix32 *acclr, fix32 *gyro) {
    u8 buffer[6];

    // Reading acceleration registers from register 0x3B for 6 bytes
    i2c0_hw->data_cmd = I2C_write | 0x3B;
    i2c_read_buffer_blocking(buffer, 6, TRUE, TRUE);
    for (int i = 0; i < 3; i++) {
        i16 acclr_i16 = (i16)((u16)buffer[i * 2] << 8 | (u16)buffer[(i * 2) + 1]);
        fix32 acclr_i = (fix32)((i32)acclr_i16 << (DECIMAL_BITS - 8));
        acclr[i] = acclr_i - g_acclr_offset_fix32[i];
    }

    // Reading gyroscope registers from register 0x43 for 6 bytes
    i2c0_hw->data_cmd = I2C_write | 0x43;
    i2c_read_buffer_blocking(buffer, 6, TRUE, TRUE);
    for (int i = 0; i < 3; i++) {
        i16 gyro_i16 = (i16)((u16)buffer[i * 2] << 8 | (u16)buffer[(i * 2) + 1]);
        fix32 gyro_i = (fix32)((i32)gyro_i16 << (DECIMAL_BITS - 8));
        gyro[i] = gyro_i - g_gyro_offset_fix32[i];
    }
}


internal void get_angle_delta_deg_fix32(fix32 *gyro, fix32 *angle_delta, fix32 dt) {
    fix32 gyro_scale = divide_i16_to_fix32(500, 1<<(16 - 8));

    fix32 w_x = multiply_fix32(gyro[0], gyro_scale);
    fix32 w_y = multiply_fix32(gyro[1], gyro_scale);
    fix32 w_z = multiply_fix32(gyro[2], gyro_scale);

    angle_delta[0] = multiply_fix32(w_x, dt);
    angle_delta[1] = multiply_fix32(w_y, dt);
    angle_delta[2] = multiply_fix32(w_z, dt);
}


internal void get_rho_phi_from_acclr_fix32(fix32 *acclr, fix32 *rho, fix32 *phi) {
    fix32 acclr_x_sq = multiply_fix32(acclr[0], acclr[0]);
    fix32 acclr_y_sq = multiply_fix32(acclr[1], acclr[1]);
    fix32 acclr_z_sq = multiply_fix32(acclr[2], acclr[2]);

    fix32 phi_rad = atan(multiply_fix32(-acclr[0], sqrt_inv(acclr_y_sq + acclr_z_sq)));
    fix32 rho_rad = atan(multiply_fix32( acclr[1], sqrt_inv(acclr_x_sq + acclr_z_sq)));

    fix32 rad_to_degrees = divide_i32_to_fix32(1800000, 31416);
    *phi = multiply_fix32(phi_rad, rad_to_degrees);
    *rho = multiply_fix32(rho_rad, rad_to_degrees);
}


internal fix32 throtle_pid(fix32 desired_angle, fix32 measured_angle, i16 dt_ms) {

    static fix32 integral = 0;
    static u8 idx = 0;
    static fix32 err_hist[256];

    fix32 K_p = divide_i16_to_fix32(-1, 80);
    fix32 K_i = divide_i16_to_fix32(-1, 400);
    fix32 K_d = divide_i16_to_fix32(-8, 2);

    fix32 err = desired_angle - measured_angle;

    integral += (dt_ms * err) >> 8;
    integral = MAX(integral, fix32_from_i16(-0x1C0));
    integral = MIN(integral, fix32_from_i16( 0x80));
    // uart_puts("\n integral = ");
    // print_ihex_fix32(integral);
    // uart_puts("\n");

    // fix32 diff = err - err_hist[(u8)(idx - 3)];
    fix32 diff = 0;
    #define num_avg_diff 8
    for (i32 i = 1; i <= num_avg_diff; i++) {
        diff += divide_fix32_with_i32(err - err_hist[(u8)(idx - i)], i);
    }
    diff = divide_fix32_with_i32(diff, num_avg_diff * dt_ms);

    fix32 throtle_fraction = 0;
    throtle_fraction += multiply_fix32(K_p, err);
    throtle_fraction += multiply_fix32(K_i, integral);
    throtle_fraction += multiply_fix32(K_d, diff);

    err_hist[idx++] = err;

    // fix32 one = fix32_from_i32(1);
    // throtle_fraction_change = MIN(one, throtle_fraction_change);
    // throtle_fraction_change = MAX(0, throtle_fraction_change);

    return throtle_fraction;
}


#endif

#ifndef CONFIG_H
#define CONFIG_H


#define CONFIG_USE_UART

#define I2C_PIN_SCL 17
#define I2C_PIN_SDA 16

#define DMA_ADC_CH 0



#define DMA_PIO_VSYNC_CH_1 1
#define DMA_PIO_VSYNC_CH_2 2

#define DMA_PIO_HSYNC_CH_1 3
#define DMA_PIO_HSYNC_CH_2 4

#define DMA_PIO_RGB_CH_1 9
#define DMA_PIO_RGB_CH_2 10

#define PIO0_VSYNC_SM 1
#define PIO0_HSYNC_SM 2
#define PIO0_RGB_SM  0



#define DMA_COPY_CH 5

#define PIO_FIRST_OUT_PIN 6
#define PIO_NUM_OUT_PINS 8

#define UART_TX_PIN 0
#define UART_RX_PIN 1
#define UART_BAUD_RATE 1152000

#define LED_1_PIN 2
#define LED_2_PIN 3

#endif

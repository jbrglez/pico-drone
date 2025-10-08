#ifndef DMA_C
#define DMA_C

#include "hardware.h"
#include "config.h"
#include "adc.c"
#include "pio.c"


internal void pio_dma_memset(u32 dst, u32 len, volatile u32 val) {
    while(dma_hw->ch[DMA_COPY_CH].al1_ctrl & DMA_CH_BUSY_BIT);
    dma_hw->ch[DMA_COPY_CH].transfer_count = len;
    dma_hw->ch[DMA_COPY_CH].read_addr = (u32)(&val);
    dma_hw->ch[DMA_COPY_CH].al1_ctrl = (DREQ_PERMANENT << DMA_CH_CTRL_TREQ_SEL_LSB) |
                                           (DMA_COPY_CH << DMA_CH_CTRL_CHAIN_TO_LSB) |
                                           DMA_CH_CTRL_INCR_WRITE |
                                           // DMA_CH_CTRL_INCR_READ |
                                           DMA_CH_CTRL_DATA_SIZE_BYTE |
                                           DMA_CH_CTRL_EN;
    dma_hw->ch[DMA_COPY_CH].al2_write_addr_trig = dst;
}


internal void pio_dma_memset_wait(u32 dst, u32 len, volatile u32 val) {
    while(dma_hw->ch[DMA_COPY_CH].al1_ctrl & DMA_CH_BUSY_BIT);
    dma_hw->ch[DMA_COPY_CH].transfer_count = len;
    dma_hw->ch[DMA_COPY_CH].read_addr = (u32)(&val);
    dma_hw->ch[DMA_COPY_CH].al1_ctrl = (DREQ_PERMANENT << DMA_CH_CTRL_TREQ_SEL_LSB) |
                                           (DMA_COPY_CH << DMA_CH_CTRL_CHAIN_TO_LSB) |
                                           DMA_CH_CTRL_INCR_WRITE |
                                           // DMA_CH_CTRL_INCR_READ |
                                           DMA_CH_CTRL_DATA_SIZE_BYTE |
                                           DMA_CH_CTRL_EN;
    dma_hw->ch[DMA_COPY_CH].al2_write_addr_trig = dst;
    while(dma_hw->ch[DMA_COPY_CH].al1_ctrl & DMA_CH_BUSY_BIT);
}


void isr_dma_1(void) {
    u32 remaining_ints = dma_hw->ints1;

    for (u32 i = 0; remaining_ints && (i < 12); i++) {
        u32 bit = 1 << i;
        if (remaining_ints & bit) {
            remaining_ints ^= bit;
            hw_set_bits(&dma_hw->ints1, bit);

            // if (i == DMA_COPY_CH) {
            // }
        }
    }
}


internal void dma_configure_transfers(void) {
    hw_set_bits(&resets_hw->reset, RESET_DMA);
    hw_clear_bits(&resets_hw->reset, RESET_DMA);
    while (!(resets_hw->reset_done & RESET_DMA));

    if (sio_hw->cpuid == 0) {
        nvic_hw->icpr = DMA_IRQ_0;
        nvic_hw->iser = DMA_IRQ_0;
        nvic_hw->icpr = DMA_IRQ_1;
        nvic_hw->iser = DMA_IRQ_1;
    }

    // dma_hw->inte1 = (1 << DMA_ADC_CH) | (1 << DMA_COPY_CH);
    dma_hw->ch[DMA_COPY_CH].al1_ctrl = (DREQ_PERMANENT << DMA_CH_CTRL_TREQ_SEL_LSB) |
                                           (DMA_COPY_CH << DMA_CH_CTRL_CHAIN_TO_LSB) |
                                           DMA_CH_CTRL_INCR_WRITE |
                                           DMA_CH_CTRL_INCR_READ |
                                           // DMA_CH_CTRL_DATA_SIZE_WORD |
                                           DMA_CH_CTRL_DATA_SIZE_BYTE |
                                           DMA_CH_CTRL_EN;


    dma_hw->inte0 = (1 << DMA_PIO_RGB_CH_1) | (1 << DMA_PIO_RGB_CH_2);

    dma_hw->ch[DMA_PIO_VSYNC_CH_1].read_addr  = (u32)(&VSync_time);
    dma_hw->ch[DMA_PIO_VSYNC_CH_1].write_addr = (u32)(&pio0_hw->txf[PIO0_VSYNC_SM]);
    dma_hw->ch[DMA_PIO_VSYNC_CH_1].al1_ctrl = (PIO0_VSYNC_SM << DMA_CH_CTRL_TREQ_SEL_LSB) |
                                        DMA_CH_CTRL_IRQ_QUIET |     // CHECK: Is it better to remove this?
                                        (DMA_PIO_VSYNC_CH_2 << DMA_CH_CTRL_CHAIN_TO_LSB) |
                                        DMA_CH_CTRL_INCR_READ |
                                        DMA_CH_CTRL_RING_SEL_READ |
                                        (4<<DMA_CH_CTRL_RING_SIZE_LSB) |
                                        DMA_CH_CTRL_DATA_SIZE_WORD |
                                        DMA_CH_CTRL_HIGH_PRIORITY |
                                        DMA_CH_CTRL_EN;
    dma_hw->ch[DMA_PIO_VSYNC_CH_2].read_addr  = (u32)(&VSync_time);
    dma_hw->ch[DMA_PIO_VSYNC_CH_2].write_addr = (u32)(&pio0_hw->txf[PIO0_VSYNC_SM]);
    dma_hw->ch[DMA_PIO_VSYNC_CH_2].al1_ctrl = (PIO0_VSYNC_SM << DMA_CH_CTRL_TREQ_SEL_LSB) |
                                        DMA_CH_CTRL_IRQ_QUIET |     // CHECK: Is it better to remove this?
                                        (DMA_PIO_VSYNC_CH_1 << DMA_CH_CTRL_CHAIN_TO_LSB) |
                                        DMA_CH_CTRL_INCR_READ |
                                        DMA_CH_CTRL_RING_SEL_READ |
                                        (4<<DMA_CH_CTRL_RING_SIZE_LSB) |
                                        DMA_CH_CTRL_DATA_SIZE_WORD |
                                        DMA_CH_CTRL_HIGH_PRIORITY |
                                        DMA_CH_CTRL_EN;

    dma_hw->ch[DMA_PIO_HSYNC_CH_1].read_addr  = (u32)(&HSync_time);
    dma_hw->ch[DMA_PIO_HSYNC_CH_1].write_addr = (u32)(&pio0_hw->txf[PIO0_HSYNC_SM]);
    dma_hw->ch[DMA_PIO_HSYNC_CH_1].al1_ctrl = (PIO0_HSYNC_SM << DMA_CH_CTRL_TREQ_SEL_LSB) |
                                        DMA_CH_CTRL_IRQ_QUIET |     // CHECK: Is it better to remove this?
                                        (DMA_PIO_HSYNC_CH_2 << DMA_CH_CTRL_CHAIN_TO_LSB) |
                                        DMA_CH_CTRL_INCR_READ |
                                        DMA_CH_CTRL_RING_SEL_READ |
                                        (4<<DMA_CH_CTRL_RING_SIZE_LSB) |
                                        DMA_CH_CTRL_DATA_SIZE_WORD |
                                        DMA_CH_CTRL_HIGH_PRIORITY |
                                        DMA_CH_CTRL_EN;
    dma_hw->ch[DMA_PIO_HSYNC_CH_2].read_addr  = (u32)(&HSync_time);
    dma_hw->ch[DMA_PIO_HSYNC_CH_2].write_addr = (u32)(&pio0_hw->txf[PIO0_HSYNC_SM]);
    dma_hw->ch[DMA_PIO_HSYNC_CH_2].al1_ctrl = (PIO0_HSYNC_SM << DMA_CH_CTRL_TREQ_SEL_LSB) |
                                        DMA_CH_CTRL_IRQ_QUIET |     // CHECK: Is it better to remove this?
                                        (DMA_PIO_HSYNC_CH_1 << DMA_CH_CTRL_CHAIN_TO_LSB) |
                                        DMA_CH_CTRL_INCR_READ |
                                        DMA_CH_CTRL_RING_SEL_READ |
                                        (4<<DMA_CH_CTRL_RING_SIZE_LSB) |
                                        DMA_CH_CTRL_DATA_SIZE_WORD |
                                        DMA_CH_CTRL_HIGH_PRIORITY |
                                        DMA_CH_CTRL_EN;

    // dma_hw->ch[DMA_PIO_RGB_CH_1].read_addr  = (u32)(&VGA_RGB_time);
    dma_hw->ch[DMA_PIO_RGB_CH_1].write_addr = (u32)(&pio0_hw->txf[PIO0_RGB_SM]);
    dma_hw->ch[DMA_PIO_RGB_CH_1].al1_ctrl = (PIO0_RGB_SM << DMA_CH_CTRL_TREQ_SEL_LSB) |
                                        // DMA_CH_CTRL_IRQ_QUIET |     // CHECK: Is it better to remove this?
                                        (DMA_PIO_RGB_CH_2 << DMA_CH_CTRL_CHAIN_TO_LSB) |
                                        DMA_CH_CTRL_INCR_READ |
                                        DMA_CH_CTRL_RING_SEL_READ |
                                        // (8<<DMA_CH_CTRL_RING_SIZE_LSB) |
                                        // (5<<DMA_CH_CTRL_RING_SIZE_LSB) |
                                        DMA_CH_CTRL_DATA_SIZE_WORD |
                                        DMA_CH_CTRL_HIGH_PRIORITY |
                                        DMA_CH_CTRL_EN;
    // dma_hw->ch[DMA_PIO_RGB_CH_2].read_addr  = (u32)(&VGA_RGB_time);
    // dma_hw->ch[DMA_PIO_RGB_CH_2].read_addr  = (u32)(&VGA_RGB_time);
    dma_hw->ch[DMA_PIO_RGB_CH_2].write_addr = (u32)(&pio0_hw->txf[PIO0_RGB_SM]);
    dma_hw->ch[DMA_PIO_RGB_CH_2].al1_ctrl = (PIO0_RGB_SM << DMA_CH_CTRL_TREQ_SEL_LSB) |
                                        // DMA_CH_CTRL_IRQ_QUIET |     // CHECK: Is it better to remove this?
                                        (DMA_PIO_RGB_CH_1 << DMA_CH_CTRL_CHAIN_TO_LSB) |
                                        DMA_CH_CTRL_INCR_READ |
                                        DMA_CH_CTRL_RING_SEL_READ |
                                        // (5<<DMA_CH_CTRL_RING_SIZE_LSB) |
                                        // (8<<DMA_CH_CTRL_RING_SIZE_LSB) |
                                        DMA_CH_CTRL_DATA_SIZE_WORD |
                                        DMA_CH_CTRL_HIGH_PRIORITY |
                                        DMA_CH_CTRL_EN;


}


internal void activate_pio_dma(void) {
    dma_hw->ch[DMA_PIO_HSYNC_CH_2].transfer_count = 0x4;
    dma_hw->ch[DMA_PIO_VSYNC_CH_2].transfer_count = 0x4;
    pio_dma_configure_ch(DMA_PIO_RGB_CH_2);

    dma_hw->ch[DMA_PIO_HSYNC_CH_1].al1_transfer_count_trig = 0x8;
    dma_hw->ch[DMA_PIO_VSYNC_CH_1].al1_transfer_count_trig = 0x8;
    pio_dma_configure_ch(DMA_PIO_RGB_CH_1);

    // u32 len = dma_debug_hw->ch[DMA_ADC_CH].dbg_tcr;
    // dma_hw->ch[DMA_PIO_RGB_CH_1].al1_transfer_count_trig =  len >> 2;

    // dma_hw->ch[DMA_PIO_RGB_CH_1].al1_transfer_count_trig =  160*120/4;
    // dma_hw->ch[DMA_PIO_RGB_CH_1].al1_transfer_count_trig =  160/4;
    dma_hw->ch[DMA_PIO_RGB_CH_1].al1_transfer_count_trig =  320/4;
}


global volatile u32 glob_frame_count = 0;

void isr_dma_0(void) {
    u32 remaining_ints = dma_hw->ints0;

    for (u32 i = 0; remaining_ints && (i < 12); i++) {
        u32 bit = 1 << i;
        if (remaining_ints & bit) {
            remaining_ints ^= bit;
            hw_set_bits(&dma_hw->ints0, bit);

            if (i == DMA_PIO_RGB_CH_1) {
                pio_dma_configure_ch(DMA_PIO_RGB_CH_1);
                glob_frame_count++;
            }
            else if (i == DMA_PIO_RGB_CH_2) {
                pio_dma_configure_ch(DMA_PIO_RGB_CH_2);
                glob_frame_count++;
            }
        }
    }
}


#endif

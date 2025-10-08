#ifndef ADC_C
#define ADC_C

#include "hardware.h"
#include "config.h"
#include "uart.c"


#define GPIO_ADC_0 26u
#define GPIO_ADC_1 27u


internal void init_adc(void) {
    hw_set_bits(&resets_hw->reset, RESET_ADC);
    hw_clear_bits(&resets_hw->reset, RESET_ADC);
    while (!(resets_hw->reset_done & RESET_ADC));

    adc_hw->cs = ADC_CS_EN;

    while (!(adc_hw->cs & ADC_CS_READY));

    io_bank0_hw->io[GPIO_ADC_0].ctrl = GPIO_FUNC_NULL;
    io_bank0_hw->io[GPIO_ADC_1].ctrl = GPIO_FUNC_NULL;
    pads_bank0_hw->io[GPIO_ADC_0] = PADS_BANK0_IO_INPUT_ENABLE;
    pads_bank0_hw->io[GPIO_ADC_1] = PADS_BANK0_IO_INPUT_ENABLE;

    adc_hw->cs = (0 << ADC_CS_AINSEL_LSB) | ADC_CS_EN;
    adc_hw->fcs = (1 << ADC_FCS_TRESH_LSB) | ADC_FCS_DREQ_EN | ADC_FCS_SHIFT | ADC_FCS_EN;
}


internal u16 adc_get_sample() {
    while(!(adc_hw->cs & ADC_CS_READY));
    hw_set_bits(&adc_hw->cs, ADC_CS_START_ONCE);
    while(!(adc_hw->cs & ADC_CS_READY));
    return adc_hw->result;
}


internal u16 adc_get_sample_next() {
    if(adc_hw->cs & ADC_CS_READY) {
        return adc_get_sample();
    }
    else {
        return adc_hw->result;
    }
}


internal void adc_stop_dma_transfers_running(void) {
    hw_clear_bits(&adc_hw->cs, ADC_CS_START_MANY);
}


internal void adc_stop_capturing(void) {
    hw_clear_bits(&adc_hw->cs, ADC_CS_ERR_STICKY | ADC_CS_START_MANY | ADC_CS_START_ONCE);
    hw_clear_bits(&dma_hw->inte1, 1 << DMA_ADC_CH);
    dma_hw->abort = 1 << DMA_ADC_CH;
    while(dma_hw->abort);
    while(dma_hw->ch[DMA_ADC_CH].al1_ctrl & DMA_CH_BUSY_BIT);
    dma_hw->intr = 1 << DMA_ADC_CH;
    hw_set_bits(&dma_hw->inte1, 1 << DMA_ADC_CH);
}


#endif

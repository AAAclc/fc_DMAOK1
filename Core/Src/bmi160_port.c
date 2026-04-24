#include "bmi160.h"
#include "hardware_config.h"

volatile uint8_t spi_transfer_complete = 0;

void SPI_Write_CS(uint8_t state) {
    HAL_GPIO_WritePin(BMI160_CS_PORT, BMI160_CS_PIN, state ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi) {
    if (hspi == &hspi1) {
        spi_transfer_complete = 1;
    }
}

void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi) {
    if (hspi == &hspi1) {
        spi_transfer_complete = 1;
    }
}

void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi) {
    if (hspi == &hspi1) {
        spi_transfer_complete = 1;
    }
}

int8_t user_spi_read(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len) {
    uint8_t read_cmd = reg_addr | 0x80;
    
    SPI_Write_CS(0);
    
    spi_transfer_complete = 0;
    HAL_SPI_Transmit_DMA(&hspi1, &read_cmd, 1);
    while (spi_transfer_complete == 0);
    
    spi_transfer_complete = 0;
    HAL_SPI_Receive_DMA(&hspi1, data, len);
    while (spi_transfer_complete == 0);
    
    SPI_Write_CS(1);
    return BMI160_OK;
}

int8_t user_spi_write(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len) {
    uint8_t tx_buffer[256];
    tx_buffer[0] = reg_addr;
    memcpy(&tx_buffer[1], data, len);
    
    SPI_Write_CS(0);
    spi_transfer_complete = 0;
    HAL_SPI_Transmit_DMA(&hspi1, tx_buffer, len + 1);
    while (spi_transfer_complete == 0);
    SPI_Write_CS(1);
    return BMI160_OK;
}

void user_delay_ms(uint32_t ms) {
    HAL_Delay(ms);
}
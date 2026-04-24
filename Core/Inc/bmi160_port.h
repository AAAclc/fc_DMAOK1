#ifndef __BMI160_PORT_H
#define __BMI160_PORT_H

#include "stdint.h"

// 你的外部SPI和GPIO定义（如果需要在port.c里用HAL库的外部变量，也在这里 extern 一下）
#include "stm32f4xx_hal.h"

// 若CS/引脚需要也可在这里声明 extern
// extern SPI_HandleTypeDef hspi1;
// #define BMI160_CS_PORT GPIOA
// #define BMI160_CS_PIN  GPIO_PIN_4

#ifdef __cplusplus
extern "C" {
#endif

// 声明适配函数（只声明，不要实现）
int8_t user_spi_read(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len);
int8_t user_spi_write(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len);
void user_delay_ms(uint32_t ms);

#ifdef __cplusplus
}
#endif

#endif // __BMI160_PORT_H
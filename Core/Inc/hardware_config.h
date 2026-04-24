#ifndef HARDWARE_CONFIG_H
#define HARDWARE_CONFIG_H
#include "stm32f4xx_hal.h"
extern SPI_HandleTypeDef hspi1;
extern UART_HandleTypeDef huart1;
#define BMI160_CS_PORT GPIOA
#define BMI160_CS_PIN GPIO_PIN_4

void SPI_Write_CS(uint8_t state);
#endif
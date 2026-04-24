/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "dma.h"
#include "spi.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "bmi160.h"
#include "hardware_config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bmi160_defs.h"
#include "bmi160_port.h"
#include "sensor_calibration.h"

extern volatile uint8_t spi_transfer_complete;
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
struct bmi160_dev bmi160dev;
struct bmi160_sensor_data accel, gyro;
SensorData_t raw_data, calibrated_data;
uint8_t calibration_mode = 1; // 1: 校准模式, 0: 正常模式

void bmi160_init_spi() {
    bmi160dev.id = 0; // dev_addr对SPI无用
    bmi160dev.intf = BMI160_SPI_INTF;
    bmi160dev.read = user_spi_read;
    bmi160dev.write = user_spi_write;
    bmi160dev.delay_ms = user_delay_ms;
    if (bmi160_init(&bmi160dev) != BMI160_OK) {
       HAL_UART_Transmit(&huart1, (uint8_t*)"Failed to initialize BMI160\r\n", 30, HAL_MAX_DELAY);
        while (1);
    }
    bmi160dev.accel_cfg.odr = BMI160_ACCEL_ODR_100HZ;
    bmi160dev.accel_cfg.range = BMI160_ACCEL_RANGE_2G;
    bmi160dev.accel_cfg.bw = BMI160_ACCEL_BW_NORMAL_AVG4;
    bmi160dev.accel_cfg.power = BMI160_ACCEL_NORMAL_MODE;
    bmi160dev.gyro_cfg.odr = BMI160_GYRO_ODR_100HZ;
    bmi160dev.gyro_cfg.range = BMI160_GYRO_RANGE_2000_DPS;
    bmi160dev.gyro_cfg.bw = BMI160_GYRO_BW_NORMAL_MODE;
    bmi160dev.gyro_cfg.power = BMI160_GYRO_NORMAL_MODE;
    bmi160_set_sens_conf(&bmi160dev);
}
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_SPI1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  
printf("Hello from printf!\r\n");
 
// 检查BMI160芯片ID
  uint8_t tx_data[2] = {0x80 | 0x00, 0x00}; // 读取命令 + 空字节
  uint8_t rx_data[2] = {0};
  
  char buffer[64];
  
  // 测试SPI通信
  sprintf(buffer, "Testing SPI communication...\r\n");
  HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
  
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET); // CS低电平
  HAL_Delay(1); // 短暂延迟
  
  spi_transfer_complete = 0;
  HAL_StatusTypeDef spi_status = HAL_SPI_TransmitReceive_DMA(&hspi1, tx_data, rx_data, 2);
  while (spi_transfer_complete == 0);
  
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET); // CS高电平
  
  sprintf(buffer, "SPI Status: %d\r\n", spi_status);
  HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
  
  sprintf(buffer, "TX Data: 0x%02X 0x%02X\r\n", tx_data[0], tx_data[1]);
  HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
  
  sprintf(buffer, "RX Data: 0x%02X 0x%02X\r\n", rx_data[0], rx_data[1]);
  HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
  
  uint8_t chip_id = rx_data[1]; // 第二个字节是芯片ID
  
  sprintf(buffer, "BMI160 Chip ID: 0x%02X\r\n", chip_id);
  HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
  
  if (chip_id != 0xD1) {
      sprintf(buffer, "ERROR: Invalid chip ID! Expected 0xD1\r\n");
      HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
      
      // 尝试不同的SPI模式
      sprintf(buffer, "Trying alternative SPI communication...\r\n");
      HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
      
      // 简单的SPI回环测试
      uint8_t test_tx = 0xAA;
      uint8_t test_rx = 0;
      HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
      spi_transfer_complete = 0;
      HAL_SPI_TransmitReceive_DMA(&hspi1, &test_tx, &test_rx, 1);
      while (spi_transfer_complete == 0);
      HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
      
      sprintf(buffer, "SPI Loopback Test: TX=0x%02X, RX=0x%02X\r\n", test_tx, test_rx);
      HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
      
      while(1); // 停止执行
  }

bmi160_init_spi();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
     bmi160_get_sensor_data((BMI160_ACCEL_SEL | BMI160_GYRO_SEL), &accel, &gyro, &bmi160dev);
        
        // 转换为实际物理单位（整数运算避免浮点问题）
        int32_t accel_x_mg = (accel.x * 1000) / 16384;  // 转换为mg (1G = 1000mg)
        int32_t accel_y_mg = (accel.y * 1000) / 16384;
        int32_t accel_z_mg = (accel.z * 1000) / 16384;
        
        int32_t gyro_x_dps = (gyro.x * 10) / 164;        // 转换为0.1°/s精度
        int32_t gyro_y_dps = (gyro.y * 10) / 164;
        int32_t gyro_z_dps = (gyro.z * 10) / 164;
        
        char buffer[128];
        sprintf(buffer, "Acc(LSB): %6d,%6d,%6d  Gyro(LSB): %6d,%6d,%6d\r\n", 
            accel.x, accel.y, accel.z, gyro.x, gyro.y, gyro.z);
        HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
        
        sprintf(buffer, "Acc(mg): %6d,%6d,%6d  Gyro(0.1°/s): %6d,%6d,%6d\r\n\r\n", 
            accel_x_mg, accel_y_mg, accel_z_mg, gyro_x_dps, gyro_y_dps, gyro_z_dps);
        HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
        HAL_Delay(100);
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
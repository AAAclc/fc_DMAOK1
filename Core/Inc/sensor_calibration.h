/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    sensor_calibration.h
  * @brief   BMI160传感器校准功能头文件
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

#ifndef __SENSOR_CALIBRATION_H
#define __SENSOR_CALIBRATION_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>

/* Constants -----------------------------------------------------------------*/
#define CALIBRATION_SAMPLES     1000    // 校准采样点数

/* Type Definitions ----------------------------------------------------------*/

/**
  * @brief  传感器数据结构体
  */
typedef struct
{
    int16_t accel_x;    // 加速度计X轴
    int16_t accel_y;    // 加速度计Y轴
    int16_t accel_z;    // 加速度计Z轴
    int16_t gyro_x;     // 陀螺仪X轴
    int16_t gyro_y;     // 陀螺仪Y轴
    int16_t gyro_z;     // 陀螺仪Z轴
} SensorData_t;

/**
  * @brief  传感器校准参数结构体
  */
typedef struct
{
    // 加速度计校准参数
    int32_t accel_offset_x;
    int32_t accel_offset_y;
    int32_t accel_offset_z;
    float accel_scale_x;
    float accel_scale_y;
    float accel_scale_z;
    
    // 陀螺仪校准参数
    int32_t gyro_offset_x;
    int32_t gyro_offset_y;
    int32_t gyro_offset_z;
    
    // 校准统计数据
    uint32_t sample_count;
    int32_t accel_sum_x, accel_sum_y, accel_sum_z;
    int32_t gyro_sum_x, gyro_sum_y, gyro_sum_z;
    int32_t accel_sum_sq_x, accel_sum_sq_y, accel_sum_sq_z;
    int32_t gyro_sum_sq_x, gyro_sum_sq_y, gyro_sum_sq_z;
    
    // 校准状态
    uint8_t calibration_complete;
} SensorCalibration_t;

/* Function Prototypes -------------------------------------------------------*/

/**
  * @brief  初始化传感器校准
  */
void SensorCalibration_Init(void);

/**
  * @brief  收集校准数据
  * @param  accel_x, accel_y, accel_z: 加速度计原始数据
  * @param  gyro_x, gyro_y, gyro_z: 陀螺仪原始数据
  */
void SensorCalibration_CollectData(int16_t accel_x, int16_t accel_y, int16_t accel_z,
                                   int16_t gyro_x, int16_t gyro_y, int16_t gyro_z);

/**
  * @brief  计算校准参数
  */
void SensorCalibration_Calculate(void);

/**
  * @brief  应用校准到原始数据
  * @param  raw: 原始传感器数据
  * @param  calibrated: 校准后的传感器数据
  */
void SensorCalibration_Apply(SensorData_t *raw, SensorData_t *calibrated);

/**
  * @brief  检查校准是否完成
  * @retval 校准状态（0: 未完成，1: 已完成）
  */
uint8_t SensorCalibration_IsComplete(void);

/**
  * @brief  获取校准进度
  * @retval 校准进度（0-100）
  */
uint8_t SensorCalibration_GetProgress(void);

#ifdef __cplusplus
}
#endif

#endif /* __SENSOR_CALIBRATION_H */
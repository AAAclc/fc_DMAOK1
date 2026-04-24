/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    sensor_calibration.c
  * @brief   BMI160传感器校准功能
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
#include "sensor_calibration.h"
#include "main.h"
#include <math.h>

/* Private variables ---------------------------------------------------------*/
SensorCalibration_t sensor_calib;

/* Private function prototypes -----------------------------------------------*/
static void calculate_mean(SensorCalibration_t *calib, int16_t accel_x, int16_t accel_y, int16_t accel_z, 
                           int16_t gyro_x, int16_t gyro_y, int16_t gyro_z);
static void calculate_variance(SensorCalibration_t *calib);

/**
  * @brief  初始化传感器校准结构体
  * @param  None
  * @retval None
  */
void SensorCalibration_Init(void)
{
    sensor_calib.sample_count = 0;
    
    // 加速度计校准参数
    sensor_calib.accel_offset_x = 0;
    sensor_calib.accel_offset_y = 0;
    sensor_calib.accel_offset_z = 0;
    sensor_calib.accel_scale_x = 1.0f;
    sensor_calib.accel_scale_y = 1.0f;
    sensor_calib.accel_scale_z = 1.0f;
    
    // 陀螺仪校准参数
    sensor_calib.gyro_offset_x = 0;
    sensor_calib.gyro_offset_y = 0;
    sensor_calib.gyro_offset_z = 0;
    
    // 统计数据清零
    sensor_calib.accel_sum_x = 0;
    sensor_calib.accel_sum_y = 0;
    sensor_calib.accel_sum_z = 0;
    sensor_calib.gyro_sum_x = 0;
    sensor_calib.gyro_sum_y = 0;
    sensor_calib.gyro_sum_z = 0;
    
    sensor_calib.accel_sum_sq_x = 0;
    sensor_calib.accel_sum_sq_y = 0;
    sensor_calib.accel_sum_sq_z = 0;
    sensor_calib.gyro_sum_sq_x = 0;
    sensor_calib.gyro_sum_sq_y = 0;
    sensor_calib.gyro_sum_sq_z = 0;
    
    sensor_calib.calibration_complete = 0;
}

/**
  * @brief  收集校准数据
  * @param  accel_x, accel_y, accel_z: 加速度计原始数据
  * @param  gyro_x, gyro_y, gyro_z: 陀螺仪原始数据
  * @retval None
  */
void SensorCalibration_CollectData(int16_t accel_x, int16_t accel_y, int16_t accel_z,
                                   int16_t gyro_x, int16_t gyro_y, int16_t gyro_z)
{
    if (sensor_calib.sample_count < CALIBRATION_SAMPLES)
    {
        calculate_mean(&sensor_calib, accel_x, accel_y, accel_z, gyro_x, gyro_y, gyro_z);
        sensor_calib.sample_count++;
        
        // 每100个样本输出进度
        if (sensor_calib.sample_count % 100 == 0)
        {
            char buffer[64];
            sprintf(buffer, "Calibration progress: %d/%d\r\n", 
                    sensor_calib.sample_count, CALIBRATION_SAMPLES);
            HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
        }
    }
    else if (!sensor_calib.calibration_complete)
    {
        // 数据收集完成，开始计算校准参数
        SensorCalibration_Calculate();
        sensor_calib.calibration_complete = 1;
    }
}

/**
  * @brief  计算校准参数
  * @param  None
  * @retval None
  */
void SensorCalibration_Calculate(void)
{
    if (sensor_calib.sample_count < CALIBRATION_SAMPLES)
        return;
    
    char buffer[128];
    
    // 计算陀螺仪偏移量（零偏）
    sensor_calib.gyro_offset_x = sensor_calib.gyro_sum_x / CALIBRATION_SAMPLES;
    sensor_calib.gyro_offset_y = sensor_calib.gyro_sum_y / CALIBRATION_SAMPLES;
    sensor_calib.gyro_offset_z = sensor_calib.gyro_sum_z / CALIBRATION_SAMPLES;
    
    // 计算加速度计偏移量
    sensor_calib.accel_offset_x = sensor_calib.accel_sum_x / CALIBRATION_SAMPLES;
    sensor_calib.accel_offset_y = sensor_calib.accel_sum_y / CALIBRATION_SAMPLES;
    
    // 对于z轴，需要考虑重力影响
    // 假设传感器水平放置，z轴应该感受到1G重力
    int32_t expected_z = 16384; // 2G量程下1G对应的LSB值
    sensor_calib.accel_offset_z = (sensor_calib.accel_sum_z / CALIBRATION_SAMPLES) - expected_z;
    
    // 计算加速度计量程缩放因子
    calculate_variance(&sensor_calib);
    
    // 输出校准结果
    sprintf(buffer, "=== Calibration Complete ===\r\n");
    HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
    
    sprintf(buffer, "Gyro Offsets: X=%d, Y=%d, Z=%d\r\n", 
            sensor_calib.gyro_offset_x, sensor_calib.gyro_offset_y, sensor_calib.gyro_offset_z);
    HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
    
    sprintf(buffer, "Accel Offsets: X=%d, Y=%d, Z=%d\r\n", 
            sensor_calib.accel_offset_x, sensor_calib.accel_offset_y, sensor_calib.accel_offset_z);
    HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
    
    sprintf(buffer, "Accel Scales: X=%.4f, Y=%.4f, Z=%.4f\r\n", 
            sensor_calib.accel_scale_x, sensor_calib.accel_scale_y, sensor_calib.accel_scale_z);
    HAL_UART_Transmit(&huart1, (uint8_t*)buffer, strlen(buffer), HAL_MAX_DELAY);
}

/**
  * @brief  应用校准到原始数据
  * @param  raw: 原始传感器数据
  * @param  calibrated: 校准后的传感器数据
  * @retval None
  */
void SensorCalibration_Apply(SensorData_t *raw, SensorData_t *calibrated)
{
    if (!sensor_calib.calibration_complete)
    {
        // 如果校准未完成，直接复制原始数据
        *calibrated = *raw;
        return;
    }
    
    // 应用陀螺仪校准（减去零偏）
    calibrated->gyro_x = raw->gyro_x - sensor_calib.gyro_offset_x;
    calibrated->gyro_y = raw->gyro_y - sensor_calib.gyro_offset_y;
    calibrated->gyro_z = raw->gyro_z - sensor_calib.gyro_offset_z;
    
    // 应用加速度计校准（减去偏移量并应用缩放）
    calibrated->accel_x = (int16_t)((raw->accel_x - sensor_calib.accel_offset_x) * sensor_calib.accel_scale_x);
    calibrated->accel_y = (int16_t)((raw->accel_y - sensor_calib.accel_offset_y) * sensor_calib.accel_scale_y);
    calibrated->accel_z = (int16_t)((raw->accel_z - sensor_calib.accel_offset_z) * sensor_calib.accel_scale_z);
}

/**
  * @brief  获取校准状态
  * @param  None
  * @retval 校准状态（0: 未完成，1: 已完成）
  */
uint8_t SensorCalibration_IsComplete(void)
{
    return sensor_calib.calibration_complete;
}

/**
  * @brief  获取校准进度
  * @param  None
  * @retval 校准进度（0-100）
  */
uint8_t SensorCalibration_GetProgress(void)
{
    return (sensor_calib.sample_count * 100) / CALIBRATION_SAMPLES;
}

/**
  * @brief  计算均值和平方和
  */
static void calculate_mean(SensorCalibration_t *calib, int16_t accel_x, int16_t accel_y, int16_t accel_z, 
                           int16_t gyro_x, int16_t gyro_y, int16_t gyro_z)
{
    // 累加加速度计数据
    calib->accel_sum_x += accel_x;
    calib->accel_sum_y += accel_y;
    calib->accel_sum_z += accel_z;
    
    // 累加加速度计平方和（用于计算方差）
    calib->accel_sum_sq_x += (int32_t)accel_x * accel_x;
    calib->accel_sum_sq_y += (int32_t)accel_y * accel_y;
    calib->accel_sum_sq_z += (int32_t)accel_z * accel_z;
    
    // 累加陀螺仪数据
    calib->gyro_sum_x += gyro_x;
    calib->gyro_sum_y += gyro_y;
    calib->gyro_sum_z += gyro_z;
    
    // 累加陀螺仪平方和
    calib->gyro_sum_sq_x += (int32_t)gyro_x * gyro_x;
    calib->gyro_sum_sq_y += (int32_t)gyro_y * gyro_y;
    calib->gyro_sum_sq_z += (int32_t)gyro_z * gyro_z;
}

/**
  * @brief  计算方差和缩放因子
  */
static void calculate_variance(SensorCalibration_t *calib)
{
    // 计算加速度计各轴的方差
    int32_t mean_x = calib->accel_sum_x / CALIBRATION_SAMPLES;
    int32_t mean_y = calib->accel_sum_y / CALIBRATION_SAMPLES;
    int32_t mean_z = calib->accel_sum_z / CALIBRATION_SAMPLES;
    
    int32_t var_x = (calib->accel_sum_sq_x / CALIBRATION_SAMPLES) - (mean_x * mean_x);
    int32_t var_y = (calib->accel_sum_sq_y / CALIBRATION_SAMPLES) - (mean_y * mean_y);
    int32_t var_z = (calib->accel_sum_sq_z / CALIBRATION_SAMPLES) - (mean_z * mean_z);
    
    // 计算各轴的标准差比例（用于缩放因子）
    float std_x = sqrtf((float)var_x);
    float std_y = sqrtf((float)var_y);
    float std_z = sqrtf((float)var_z);
    
    // 计算平均标准差
    float avg_std = (std_x + std_y + std_z) / 3.0f;
    
    // 计算缩放因子（使各轴灵敏度一致）
    if (std_x > 0) calib->accel_scale_x = avg_std / std_x;
    if (std_y > 0) calib->accel_scale_y = avg_std / std_y;
    if (std_z > 0) calib->accel_scale_z = avg_std / std_z;
}
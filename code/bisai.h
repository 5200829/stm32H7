#ifndef __BISAI_H
#define __BISAI_H

#include "fun.h"

float getOptimalMf(float j1_j0_sq, float j2_j0_sq, float j3_j0_sq, float j4_j0_sq);


void find_nearest_peaks(float *FFT_output, int *left_peak, int *right_peak);

float GetGainByFrequency(uint16_t freq);
// typedef enum {
//    FILTER_TYPE_UNKNOWN,  // 未知类型
//    FILTER_TYPE_LOW_PASS, // 低通滤波器
//    FILTER_TYPE_HIGH_PASS,// 高通滤波器
//    FILTER_TYPE_BAND_PASS // 带通滤波器
//} FilterType;
// 滤波器类型定义
typedef enum {
    FILTER_TYPE_UNKNOWN,    // 未知类型
    FILTER_TYPE_LOW_PASS,   // 低通滤波器
    FILTER_TYPE_HIGH_PASS,  // 高通滤波器
    FILTER_TYPE_BAND_PASS,  // 带通滤波器
    FILTER_TYPE_BAND_STOP,  // 带阻滤波器
    FILTER_TYPE_FLAT        // 完全平坦（特殊场景）
} FilterType;
FilterType determineFilterType(float *gainData);
#endif




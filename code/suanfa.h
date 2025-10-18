#ifndef __SUANFA_H
#define __SUANFA_H



#include "fun.h"

extern float  phase_diff;
void suoxiang(float my_pl); 
float pid_update(float error, float dt);
float32_t parabolic_interpolation(float32_t *fft_abs, uint32_t peak_idx, uint32_t fft_size_a);
float pid_update(float error, float dt);
void adc_xiangwei(float32_t *fft_input_xiangwei,float32_t *fft_output_xiangwei,float32_t *fft_input_xiangwei_2,float32_t *fft_output_xiangwei_2); 
#endif





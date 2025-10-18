#include "suanfa.h"


//插值算法
float32_t parabolic_interpolation(float32_t *fft_abs, uint32_t peak_idx, uint32_t fft_size_a) {
    // 边界检查
    if(peak_idx == 0 || peak_idx >= (fft_size_a-1)) {
        return (float32_t)peak_idx;
    }
    
    float32_t y0 = fft_abs[peak_idx-1];
    float32_t y1 = fft_abs[peak_idx];
    float32_t y2 = fft_abs[peak_idx+1];
    
    // 计算分母并检查有效性
    float32_t denominator = y0 - 2.0f*y1 + y2;
    if(fabsf(denominator) < 1e-10f) {
        return (float32_t)peak_idx;
    }
    
    // 更稳定的计算公式
    float32_t delta_k = 0.5f * (y2 - y0) / denominator;
    
    // 确保结果在合理范围内
    delta_k = fmaxf(-0.5f, fminf(0.5f, delta_k));
    
    return (float32_t)peak_idx + delta_k;
}

float  phase_diff=0;                     //相位差
/**
 * @brief 基于最小二乘法求解最优 m_f
 * @param fft_input_xiangwei   adc1输入 
 * @param fft_output_xiangwei  adc1输出
 * @param fft_input_xiangwei_2  dc2输入
 * @param fft_output_xiangwei_2  dc2输出
 * @return 
 */
//******************注意！！！！************
//使用前确保是双adc输入，且两个adc采用相同定时器触发！ fft出来后不要进行归一化处理！！！每一个adc通道都记得用一次fft
void adc_xiangwei(float32_t *fft_input_xiangwei,float32_t *fft_output_xiangwei,float32_t *fft_input_xiangwei_2,float32_t *fft_output_xiangwei_2)        //测量相位
{
				 //找出两个fft结果的最大值下标
      uint16_t max_index1 = 0;
      uint16_t max_index2 = 0;
 
      float32_t max_magnitude1 = fft_output_xiangwei[3];
      float32_t max_magnitude2 = fft_output_xiangwei_2[3];
      for(int i = 2; i < fft_size_two; i++) {
          if(fft_output_xiangwei[i] > max_magnitude1) {
              max_magnitude1 = fft_output_xiangwei[i];
              max_index1 = i;
          }
          if(fft_output_xiangwei_2[i] > max_magnitude2) {
            max_magnitude2 = fft_output_xiangwei_2[i];
            max_index2 = i;
        }
      }		 
			// 获取最大幅值频率分量的实部和虚部
      float32_t real1 = fft_input_xiangwei[max_index1 * 2];
      float32_t imag1 = fft_input_xiangwei[max_index1 * 2 + 1];
      float32_t real2 = fft_input_xiangwei_2[max_index2 * 2];
      float32_t imag2 = fft_input_xiangwei_2[max_index2 * 2 + 1];

      // 计算相位
      float32_t phase1 = atan2(imag1, real1);
      float32_t phase2 = atan2(imag2, real2);                  

      // 将相位从弧度转换为角度
			phase1 = phase1 * (180.0 / PI);
      phase2 = phase2 * (180.0 / PI);

      // 计算相位差（角度）
      phase_diff = phase2 - phase1;			

      // 将相位差限制在 -180 到 180 度之间			
			while (phase_diff > 180.0) {
          phase_diff -= 360.0;
      }
      while (phase_diff < -180.0) {
          phase_diff += 360.0;
      }
}

// 在全局变量区域添加
float Kp = 0.003f;    // 比例系数，需要根据实际调整
float Ki = 0.5;   // 积分系数，需要根据实际调整
float integral = 0; // 积分项
float prev_error = 0; // 上一次误差

float pid_update(float error, float dt) {
    // 比例项
    float proportional = Kp * error;
    
    // 积分项
    integral += Ki * error * dt;
    
    // 防止积分饱和
    if(integral > 100.0f) integral = 100.0f;
    if(integral < -100.0f) integral = -100.0f;
    
    // PID输出
    float output = proportional + integral;
    
    prev_error = error;
    return output;
}



void suoxiang(float my_pl)                            //软件锁相--通过ad9834控制
{
	                                               //			   PID控制更新频率
	float dt = 0.001f;  // 控制周期1ms
  float freq_adjust = pid_update(phase_diff, dt);
  float new_freq = my_pl + freq_adjust;  // 基准频率1000Hz
 //AD9834_SetFrequency(FREQ_REG_0,new_freq,SINE_WAVE);  // 更新DDS频率		
	control_dds_ch0(1, new_freq, 0, 0,WAVE_SIN); 
	
}













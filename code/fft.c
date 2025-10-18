#include "fft.h"



float32_t Win_Function_Buf[fft_size];

// 修改后的平顶窗函数（修正归一化）
void flattop(uint16_t Length) {
    const float a0 = 0.21557895f;  // 使用标准平顶窗系数
    const float a1 = 0.41663158f;
    const float a2 = 0.277263158f;
    const float a3 = 0.083578947f;
    const float a4 = 0.006947368f;
    
    for (uint16_t i = 0; i < Length; i++) {
        float theta = 2 * PI * i / (Length - 1);
        Win_Function_Buf[i] = a0 
                           - a1 * arm_cos_f32(theta) 
                           + a2 * arm_cos_f32(2 * theta) 
                           - a3 * arm_cos_f32(3 * theta) 
                           + a4 * arm_cos_f32(4 * theta);
    }
}

                                                           // 初始化汉宁窗（在main()中调用一次）
float32_t hanning_window[fft_size];


void Init_Hanning_Window(void) {
    for (int i = 0; i < fft_size; i++) {
        hanning_window[i] = 0.5f - 0.5f * arm_cos_f32(2 * PI * i / (fft_size - 1));
    }
}
void fft_2(float32_t *fft_input_2,float32_t *fft_output_2,uint16_t *adc_in_2)                                         //第二次fft  
{
	  
	 // while(dma2_flag);
//	  HAL_TIM_Base_Stop(&htim8);
//	  HAL_ADC_Stop_DMA(&hadc1);
	  for(int i = 0; i < fft_size; i++)
       { 
				 //****加窗(精准测量幅度不能使用）
				  float32_t sample = (float32_t)adc_in_2[i] / 65535.0f * 3.3f;                     // 假设12位ADC，3.3V参考电压
          fft_input_2[i * 2] = sample * hanning_window[i];                           // 实部（加窗）
          fft_input_2[i * 2 + 1] = 0.0f; 
				   
//           fft_input_2[i*2] = (float)(adc_in_2[i])/65535*3.3;            //实部赋值  偶数下标
//						
//					 fft_input_2[i*2 + 1] = 0;                                    //虚部赋值  奇数下标
       }
			 
			 arm_cfft_f32(&arm_cfft_sR_f32_len1024,fft_input_2,0,1);  //  傅里叶变换，1024是运算的点数，第三个参数0是正变换，1是反变换，第四个参数一般是1
			 
			 arm_cmplx_mag_f32(fft_input_2,fft_output_2,fft_size);         //取模函数  把复数变成实数
			 
			 fft_output_2 [0] /= fft_size;
			 
			 for(int i= 1;i<fft_size;i++)        //输出各自谐波幅度值
					{
						fft_output_2[i] /= fft_size_two;         //交流分量
					}
		
}



void fft_1(float32_t *fft_input_1,float32_t *fft_output_1,uint16_t *adc_in_1)                                               //第一次fft
{
	  
   // 平顶窗的补偿系数（约1/0.215）
    const float flat_top_compensation = 1.0f / 0.215f; // 约4.65

	for(int i = 0; i < fft_size; i++)
       { 
				   //****加窗
				  float32_t sample = (float32_t)adc_in_1[i] / 65535.0f * 3.3f;                     // 假设12位ADC，3.3V参考电压
          fft_input_1[i * 2] = sample * Win_Function_Buf[i];                           // 实部（加窗）
          fft_input_1[i * 2 + 1] = 0.0f;                                             // 虚部
//				 
//           fft_input_1[i*2] = (float)(adc_in_1[i])/65535*3.3;            //实部赋值  偶数下标
//						
//					 fft_input_1[i*2 + 1] = 0;                                    //虚部赋值  奇数下标
       }
			 
			 arm_cfft_f32(&arm_cfft_sR_f32_len1024,fft_input_1,0,1);  //  傅里叶变换，1024是运算的点数，第三个参数0是正变换，1是反变换，第四个参数一般是1

			 arm_cmplx_mag_f32(fft_input_1,fft_output_1,fft_size);         //取模函数  把复数变成实数
			 
//			fft_output_1 [0] /= fft_size;
			 fft_output_1 [0] = (fft_output_1 [0]/fft_size)*flat_top_compensation;
//			 for(int i= 1;i<fft_size;i++)                            //输出各自谐波幅度值
//					{
//						fft_output_1[i] /= fft_size_two;         //交流分量
//					}
			  for(int i = 1; i < fft_size; i++)
       {
        // 交流分量处理（包含窗函数补偿和FFT归一化）
        fft_output_1[i] = (fft_output_1[i] / fft_size_two) * flat_top_compensation;
       }                                     
}


//arm_rfft_fast_init_f32(&fftInstance, fft_size);                                 //失败！！！
//arm_rfft_fast_instance_f32 fftInstance;  // FFT实例
//static float32_t fft_buf1[fft_size*2], fft_buf2[fft_size*2];
//static float32_t analytic1[fft_size*2], analytic2[fft_size*2];
//float32_t adc1_float[fft_size];
//float32_t adc2_float[fft_size]; // 修改为fft_size以匹配使用
//float32_t Calculate_Initial_Phase_Difference(void) {
//	    float32_t mean1 = 0, mean2 = 0;
////    float32_t fft_buf1[fft_size * 2]; // 信号1的FFT复数输出（实部+虚部交替存储）
////    float32_t fft_buf2[fft_size * 2]; // 信号2的FFT复数输出
////    float32_t analytic1[fft_size * 2]; // 信号1的解析信号
////    float32_t analytic2[fft_size * 2]; // 信号2的解析信号
//    
//    // === 第一步：信号预处理 ===
//    // 1. 去直流分量（消除ADC偏移）
//    
//    // === 第一步：信号预处理 ===
//    // 1. 去直流分量（消除ADC偏移）
//    for(int i=0; i<fft_size; i++) {
//        mean1 += ADC1_DATA[i];
//        mean2 += ADC2_DATA[i];
//    }
//    mean1 /= fft_size;
//    mean2 /= fft_size;

//    for(int i=0; i<fft_size; i++) {
//        adc1_float[i] = (ADC1_DATA[i] - mean1) * hanning_window[i];
//        adc2_float[i] = (ADC2_DATA[i] - mean2) * hanning_window[i];
//    }

//    // === 希尔伯特变换 ===
//    // 信号1处理
//    arm_rfft_fast_f32(&fftInstance, adc1_float, fft_buf1, 0);
//    for(int i=2; i<fft_size; i+=2) {
//        float32_t temp = fft_buf1[i];
//        fft_buf1[i] = fft_buf1[i+1];
//        fft_buf1[i+1] = -temp;
//    }
//    fft_buf1[0] = fft_buf1[1] = 0;
//    arm_rfft_fast_f32(&fftInstance, fft_buf1, analytic1, 1);
//    
//    // 信号2处理（修正错误）
//    arm_rfft_fast_f32(&fftInstance, adc2_float, fft_buf2, 0);
//    for(int i=2; i<fft_size; i+=2) {
//        float32_t temp = fft_buf2[i];
//        fft_buf2[i] = fft_buf2[i+1]; // 修正：使用fft_buf2自身的虚部数据
//        fft_buf2[i+1] = -temp;
//    }
//    fft_buf2[0] = fft_buf2[1] = 0;
//    arm_rfft_fast_f32(&fftInstance, fft_buf2, analytic2, 1);

//    // === 相位差计算 ===
//    int ref_point = fft_size/4; // 取1/4处采样点（避开窗边缘）
//    float32_t phase1 = atan2f(analytic1[ref_point*2+1], analytic1[ref_point*2]);
//    float32_t phase2 = atan2f(analytic2[ref_point*2+1], analytic2[ref_point*2]);
//    
//    float32_t phase_diff = fmodf((phase1 - phase2) * 180.0f / PI + 180.0f, 360.0f) - 180.0f;
//    return phase_diff;
//}

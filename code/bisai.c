#include "bisai.h"


#define MAIN_PEAK_INDEX 250
#define SEARCH_START 220
#define SEARCH_END 280
#define THRESHOLD 0.025f
// 查找最近的左右尖峰
void find_nearest_peaks(float *FFT_output, int *left_peak, int *right_peak) {
    *left_peak = -1;  // 初始化左侧尖峰为无效值
    *right_peak = -1; // 初始化右侧尖峰为无效值

    // 向左搜索（从主峰-1开始到220）
    for (int i = MAIN_PEAK_INDEX - 2; i >= SEARCH_START; i--) {
        if ((FFT_output[i] > THRESHOLD )&& (FFT_output[i]>FFT_output[i-1]) &&( FFT_output[i]>FFT_output[i+1])) {
            *left_peak = i;
            break; // 找到第一个即停止
        }
    }

    // 向右搜索（从主峰+1开始到280）
    for (int j = MAIN_PEAK_INDEX + 2; j <= SEARCH_END; j++) {
        if ((FFT_output[j] > THRESHOLD )&& (FFT_output[j]>FFT_output[j-1]) &&( FFT_output[j]>FFT_output[j+1])) {
            *right_peak = j;
            break; // 找到第一个即停止
        }
    }
}




// 贝塞尔函数平方比查找表结构体
typedef struct {
    float mf;                  // 调频系数 m_f
    float j1_j0_sq;            // (J?/J?)2
    float j2_j0_sq;            // (J?/J?)2
    float j3_j0_sq;            // (J?/J?)2
    float j4_j0_sq;            // (J?/J?)2
} BesselRatio_t;

// 贝塞尔函数平方比查找表（覆盖 m_f 从 1.0 到 5.0，步长 0.1）
const BesselRatio_t besselTable[] = {
    {1.0f,  0.331f, 0.023f, 0.001f, 0.000f},
    {1.1f,  0.428f, 0.036f, 0.001f, 0.000f},
    {1.2f,  0.551f, 0.056f, 0.002f, 0.000f},
    {1.3f,  0.709f, 0.087f, 0.004f, 0.000f},
    {1.4f,  0.914f, 0.134f, 0.008f, 0.000f},
    {1.5f,  1.188f, 0.206f, 0.014f, 0.001f},
    {1.6f,  1.566f, 0.318f, 0.025f, 0.001f},
    {1.7f,  2.108f, 0.501f, 0.046f, 0.002f},
    {1.8f,  2.926f, 0.811f, 0.084f, 0.005f},
    {1.9f,  4.253f, 1.371f, 0.162f, 0.010f},
    {2.0f,  6.635f, 2.484f, 0.332f, 0.023f},
    {2.1f,  11.635f, 5.056f, 0.760f, 0.059f},
    {2.2f,  25.378f, 12.814f, 2.163f, 0.186f},
    {2.3f,  94.487f, 55.541f, 10.501f, 1.002f},
    {2.4f,  43029.938f, 29537.174f, 6241.493f, 657.613f},
    {2.5f,  105.555f, 84.993f, 20.041f, 2.325f},
    {2.6f,  23.654f, 22.479f, 5.908f, 0.753f},
    {2.7f,  9.610f, 10.866f, 3.181f, 0.445f},
    {2.8f,  4.903f, 6.665f, 2.172f, 0.332f},
    {2.9f,  2.801f, 4.641f, 1.684f, 0.282f},
    {3.0f,  1.700f, 3.494f, 1.412f, 0.258f},
    {3.1f,  1.062f, 2.771f, 1.249f, 0.249f},
    {3.2f,  0.666f, 2.281f, 1.148f, 0.249f},
    {3.3f,  0.411f, 1.928f, 1.086f, 0.256f},
    {3.4f,  0.242f, 1.663f, 1.051f, 0.270f},
    {3.5f,  0.131f, 1.456f, 1.035f, 0.289f},
    {3.6f,  0.059f, 1.289f, 1.036f, 0.315f},
    {3.7f,  0.018f, 1.151f, 1.051f, 0.347f},
    {3.8f,  0.001f, 1.034f, 1.078f, 0.388f},
    {3.9f,  0.005f, 0.932f, 1.119f, 0.438f},
    {4.0f,  0.028f, 0.841f, 1.173f, 0.501f},
    {4.1f,  0.071f, 0.758f, 1.243f, 0.579f},
    {4.2f,  0.136f, 0.680f, 1.331f, 0.678f},
    {4.3f,  0.227f, 0.606f, 1.441f, 0.804f},
    {4.4f,  0.351f, 0.534f, 1.579f, 0.966f},
    {4.5f,  0.520f, 0.462f, 1.756f, 1.182f},
    {4.6f,  0.751f, 0.389f, 1.983f, 1.473f},
    {4.7f,  1.074f, 0.313f, 2.286f, 1.880f},
    {4.8f,  1.541f, 0.233f, 2.702f, 2.471f},
    {4.9f,  2.251f, 0.150f, 3.301f, 3.375f},
    {5.0f,  3.402f, 0.069f, 4.220f, 4.853f}
};

// 查找表长度
#define BESSEL_TABLE_LEN (sizeof(besselTable) / sizeof(BesselRatio_t))



/**
 * @brief 计算两个数组的均方误差（MSE）
 * @param ref  参考数组（查找表数据）
 * @param meas 测量数组（FFT计算结果）
 * @param len  数组长度
 * @return 均方误差值
 */
static float calcMSE(const float* ref, const float* meas, uint8_t len) {
    float mse = 0.0f;
    for (uint8_t i = 0; i < len; i++) {
        float diff = ref[i] - meas[i];
        mse += diff * diff;
    }
    return mse / len;
}


/**
 * @brief 基于最小二乘法求解最优 m_f
 * @param j1_j0_sq  (J?/J?)2 测量值
 * @param j2_j0_sq  (J?/J?)2 测量值
 * @param j3_j0_sq  (J?/J?)2 测量值
 * @param j4_j0_sq  (J?/J?)2 测量值
 * @return 最优调频系数 m_f
 */
float getOptimalMf(float j1_j0_sq, float j2_j0_sq, float j3_j0_sq, float j4_j0_sq) {
    float minMSE = 1e9f; // 初始化最小误差
    float bestMf = 0.0f; // 初始化最优 m_f
    float meas[4] = {j1_j0_sq, j2_j0_sq, j3_j0_sq, j4_j0_sq};

    for (uint32_t i = 0; i < BESSEL_TABLE_LEN; i++) {
        const BesselRatio_t* entry = &besselTable[i];
        float ref[4] = {
            entry->j1_j0_sq,
            entry->j2_j0_sq,
            entry->j3_j0_sq,
            entry->j4_j0_sq
        };

        // 计算当前 m_f 对应的均方误差
        float mse = calcMSE(ref, meas, 4);

        // 更新最小误差和最优 m_f
        if (mse < minMSE) {
            minMSE = mse;
            bestMf = entry->mf;
        }
    }

    return bestMf;
}


//if(rx_ready_flag==1)              //调制判断
//				{
//					shuzi_judgment(FFT_output_2);
//				}
//				if(rx_ready_flag==0)
//				{
//					MONI_judgment(FFT_output_2);
//				}
//				if(rx_ready_flag==3)
//				{
//					for(int i= 0;i<512;i+=3)                                                             //用于 vofa，测试使用
//			  {
//				  sprintf(show,"add 3,0,%d\xff\xff\xff",(int)(FFT_output_2[i]*1000));
//			    HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//			  }
//				}
//			  switch (tiaozhi_way)
//				{
//					case 1:
//						 ma = (max[1] + max[2])/(max[0]);
//					   sprintf(show,"t2.txt=\"AM:%.3f\"\xff\xff\xff",ma);
//				     HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//					   sprintf(show,"t3.txt=\"                    \"\xff\xff\xff");
//				     HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//					   break;
//					case 2:
//						 find_nearest_peaks(FFT_output_2,&left_peak_fm,&right_peak_fm);
//             int chazhi = 250-left_peak_fm;
//					   mf=getOptimalMf(((FFT_output_2[left_peak_fm]+FFT_output_2[right_peak_fm])/2)*((FFT_output_2[left_peak_fm]+FFT_output_2[right_peak_fm])/2)/(FFT_output_2[250]*FFT_output_2[250]),
//				     ((FFT_output_2[left_peak_fm-1*chazhi]+FFT_output_2[right_peak_fm+1*chazhi])/2)*((FFT_output_2[left_peak_fm-1*chazhi]+FFT_output_2[right_peak_fm+1*chazhi])/2)/(FFT_output_2[250]*FFT_output_2[250]),
//					   ((FFT_output_2[left_peak_fm-2*chazhi]+FFT_output_2[right_peak_fm+2*chazhi])/2)*((FFT_output_2[left_peak_fm-2*chazhi]+FFT_output_2[right_peak_fm+2*chazhi])/2)/(FFT_output_2[250]*FFT_output_2[250]),
//					   ((FFT_output_2[left_peak_fm-3*chazhi]+FFT_output_2[right_peak_fm+3*chazhi])/2)*((FFT_output_2[left_peak_fm-3*chazhi]+FFT_output_2[right_peak_fm+3*chazhi])/2)/(FFT_output_2[250]*FFT_output_2[250]));
//				     f_max=mf * (250-left_peak_fm)*200;
//					   sprintf(show,"t3.txt=\"dtf:%.3f\"\xff\xff\xff",f_max);
//				     HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//					   sprintf(show,"t2.txt=\"FM:%.3f\"\xff\xff\xff",mf);
//				     HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//					   break;
//					case 3:
//						 sprintf(show,"t2.txt=\"cw\"\xff\xff\xff");
//				     HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//					   sprintf(show,"t3.txt=\"                    \"\xff\xff\xff");
//				     HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//             break;
//          case 4:
//         		 rca = 	(idx[0] - idx[1]) *200;
//					   sprintf(show,"t2.txt=\"ASK Rc:%d\"\xff\xff\xff",rca);
//				     HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//					   sprintf(show,"t3.txt=\"                    \"\xff\xff\xff");
//				     HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//					   break;
//					case 5:
//						find_nearest_peaks(FFT_output_2,&left_peak_fm,&right_peak_fm);
//            int chazhi_2 = 250-left_peak_fm;
//					  rcf= (250-left_peak_fm)*400;
//					  sprintf(show,"t2.txt=\"FSK Rc:%d\"\xff\xff\xff",rcf);
//				    HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//					  sprintf(show,"t3.txt=\"                    \"\xff\xff\xff");
//				    HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//						 if(idx[1] > idx[0])
//						 {
//							 
//							 rcf = (idx[1] - idx[0]) *200;
//							 sprintf(show,"t2.txt=\"FSK Rc:%d\"\xff\xff\xff",rcf);
//				       HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//							 sprintf(show,"t3.txt=\"                    \"\xff\xff\xff");
//				       HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//						 }
//						 else
//						 {
//							 rcf = (idx[0] - idx[1]) *200;
//							 sprintf(show,"t2.txt=\"FSK Rc:%d\"\xff\xff\xff",rcf);
//				       HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//							 sprintf(show,"t3.txt=\"                    \"\xff\xff\xff");
//				       HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//						 }
//						 break;
//					case 6:
//					{
//						if(idx[1] > idx[0])
//						 {
//							 rcp = (idx[1] - idx[0]) *200;
//							 sprintf(show,"t2.txt=\"PSK \"\xff\xff\xff");
//				       HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//							 sprintf(show,"t3.txt=\"Rc:%4d\"\xff\xff\xff",rcp);
//				       HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//						 }
//						 else
//						 {
//							 rcp = (idx[0] - idx[1]) *200;
//							 sprintf(show,"t2.txt=\"PSK \"\xff\xff\xff");
//				       HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//							 sprintf(show,"t3.txt=\"Rc:%4d\"\xff\xff\xff",rcp);
//				       HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
//						 }
//						 break;
//					}
//						
//				}



// 频率-增益查找表结构体
typedef struct {
    uint16_t frequency; // 频率值，单位Hz
    float gain;         // 对应的增益值
} FreqGainEntry;

// 频率-增益查找表
static const FreqGainEntry freqGainLUT[] = {
    {100, 0.21f},
    {200, 0.21f},
    {300, 0.23f},
    {400, 0.25f},
    {500, 0.27f},
    {600, 0.29f},
    {700, 0.31f},
    {800, 0.35f},
    {900, 0.37f},
    {1000, 0.4f},
    {1100, 0.43f},
    {1200, 0.46f},
    {1300, 0.49f},
    {1400, 0.53f},
    {1500, 0.57f},
    {1600, 0.61f},
    {1700, 0.63f},
    {1800, 1.68f},  // 注意：这里1.8k的值与1.7k和1.9k相比可能有异常
    {1900, 0.72f},
    {2000, 0.76f},
    {2100, 0.81f},
    {2200, 0.85f},
    {2300, 0.89f},
    {2400, 0.93f},
    {2500, 0.99f},
    {2600, 0.03f}, // 注意：这里可能是1.03的笔误
    {2700, 1.09f},
    {2800, 1.13f},
    {2900, 1.18f},
    {3000, 1.22f}
};

// 查找表大小
#define FREQ_GAIN_LUT_SIZE (sizeof(freqGainLUT) / sizeof(freqGainLUT[0]))

/**
 * @brief 根据频率查找对应的增益值
 * @param freq 输入频率(Hz)
 * @return 对应的增益值，如果频率不在表中则返回-1
 */
float GetGainByFrequency(uint16_t freq) {
    for (uint16_t i = 0; i < FREQ_GAIN_LUT_SIZE; i++) {
        if (freqGainLUT[i].frequency == freq) {
            return freqGainLUT[i].gain;
        }
    }
    return -1.0f; // 未找到对应的频率
}


// 定义增益数据数组大小
#define GAIN_DATA_SIZE 500

// 定义滤波器类型枚举
//typedef enum {
//    FILTER_TYPE_UNKNOWN,  // 未知类型
//    FILTER_TYPE_LOW_PASS, // 低通滤波器
//    FILTER_TYPE_HIGH_PASS,// 高通滤波器
//    FILTER_TYPE_BAND_PASS // 带通滤波器
//} FilterType;

// 增益数据数组 (实际应用中应替换为真实数据)
//float gainData[GAIN_DATA_SIZE];

// 分段信息结构体
typedef struct {
    int8_t type;      // 类型：1=上升, -1=下降, 0=平坦
    uint16_t start;   // 起始索引
    uint16_t length;  // 段长度
    float slope;      // 平均斜率
} Segment;

/**
 * @brief 分析滤波器类型（主函数）
 * @param gainData 输入数据数组（固定460点）
 * @return FilterType 枚举值
 * 
 * @note 算法流程：
 * 1. 动态分段：识别上升/下降/平坦段
 * 2. 模式匹配：检查典型特征组合
 * 3. 趋势分析：综合判断整体趋势
 */
FilterType determineFilterType(float *gainData) {
    /*================ 参数配置 ================*/
    const uint16_t DATA_POINTS = 294;       // 总数据点数
    const uint16_t min_flat = 5;            // 最小平坦段长度
    const uint16_t min_slope = 13;          // 最小斜坡段长度（原15调整为13）
    const float slope_thresh = 0.00055f;    // 斜率阈值（提高灵敏度）
    const float significant_slope = 0.0022f;// 显著斜率阈值
    const float flat_threshold = 0.9f;      // 平坦占比阈值

    /*================ 阶段1：动态分段 ================*/
   
    uint16_t shangsheng_count = 0;
    uint16_t xiajaing_count = 0;
    float slope_sum=0 ;

    for (uint16_t i = 0; i < DATA_POINTS-1; i++) 
	 {
		 slope_sum=gainData[i+1]-gainData[i];
		 if(slope_sum>0)
		 {
			 shangsheng_count++;
		 }
		 if(slope_sum<0)
		 {
			 xiajaing_count++;
		 }
		 
	 }
	 if(shangsheng_count>286)
	 {
		 return FILTER_TYPE_HIGH_PASS;
	 }
	 else if(xiajaing_count>286 )
	 {
		 return FILTER_TYPE_LOW_PASS;
	 }
	 else
	 {
		 shangsheng_count=0;
		 xiajaing_count=0;
		 for (uint16_t i = 0; i < 10; i++)
     {
			 slope_sum=gainData[i+1]-gainData[i];
		 
		 if(slope_sum>0)
		 {
			 shangsheng_count++;
		 }
		 if(slope_sum<0)
		 {
			 xiajaing_count++;
		 }
		 }		
     if(shangsheng_count>=7 && xiajaing_count<=3)
	 {
		 return FILTER_TYPE_BAND_PASS;
	 }
	 else if(xiajaing_count>=7 && shangsheng_count<=3)
	 {
		 return FILTER_TYPE_BAND_STOP;
	 }		 
	 }
	 return FILTER_TYPE_UNKNOWN;
        
}








#include "lvbo.h"


//一阶互补滤波
//****** alpha越大，波形越不平滑，但幅度趋近于准确。alpha越小，越平滑，会减小幅度
//****** 适用于测基频（低频）
//****** 对fft出来的结果，测量频率没有什么帮助，赋幅值也会减弱，不建议使用
float alpha = 0.8f;   //代表对真实测量的波形的信任程度（正比）  



/**
  * @brief   一阶互补滤波
	* @param   newSample：最新电压  prevFiltered：上一次测量的电压
  */
uint16_t firstOrderFilter(uint16_t newSample, uint16_t prevFiltered)
{
    return (uint16_t)(alpha * newSample + (1.0f - alpha) * prevFiltered);
}

/**
  * @brief  一阶互补滤波
	* @param  顾名思义
  */
void applyFirstOrderFilter(uint16_t* input, uint16_t* output, uint32_t length)
{
    if(length == 0) return;
    
    output[0] = input[0]; // 初始化第一个值
    
    for(int i = 1; i < length; i++) {
        output[i] = firstOrderFilter(input[i], output[i-1]);
    }
}







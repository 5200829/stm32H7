#ifndef __AD9834_H
#define __AD9834_H


#include "fun.h"




// 波形定义（完全保持原定义）
#define TRIANGLE_WAVE    0x2002  //三角波
#define SINE_WAVE        0x2008  //正弦波
#define SQUARE_WAVE      0x2028  //方波
#define PIN_SW           0x200   //引脚控制使能位

/* AD9834晶振频率75MHz */ 
#define AD9834_SYSTEM_COLCK     75000000UL 

/* AD9834 控制引脚定义 */
#define AD9834_Control_Port  GPIOA
#define AD9834_FSYNC_PIN     GPIO_PIN_2    //A2
#define AD9834_SCLK_PIN      GPIO_PIN_3    //A3
#define AD9834_SDATA_PIN     GPIO_PIN_6    //A6
#define AD9834_RESET_PIN     GPIO_PIN_7    //A7
#define AD9834_FS_PORT       GPIOB
#define AD9834_FS_PIN        GPIO_PIN_7    //B0
#define AD9834_PS_PORT       GPIOB
#define AD9834_PS_PIN        GPIO_PIN_8    //B1

// HAL库GPIO操作宏定义（保持相同功能）
#define AD9834_FSYNC_SET   HAL_GPIO_WritePin(AD9834_Control_Port, AD9834_FSYNC_PIN, GPIO_PIN_SET)
#define AD9834_FSYNC_CLR   HAL_GPIO_WritePin(AD9834_Control_Port, AD9834_FSYNC_PIN, GPIO_PIN_RESET)
#define AD9834_SCLK_SET    HAL_GPIO_WritePin(AD9834_Control_Port, AD9834_SCLK_PIN, GPIO_PIN_SET)
#define AD9834_SCLK_CLR    HAL_GPIO_WritePin(AD9834_Control_Port, AD9834_SCLK_PIN, GPIO_PIN_RESET)
#define AD9834_SDATA_SET   HAL_GPIO_WritePin(AD9834_Control_Port, AD9834_SDATA_PIN, GPIO_PIN_SET)
#define AD9834_SDATA_CLR   HAL_GPIO_WritePin(AD9834_Control_Port, AD9834_SDATA_PIN, GPIO_PIN_RESET)
#define AD9834_RESET_SET   HAL_GPIO_WritePin(AD9834_Control_Port, AD9834_RESET_PIN, GPIO_PIN_SET)
#define AD9834_RESET_CLR   HAL_GPIO_WritePin(AD9834_Control_Port, AD9834_RESET_PIN, GPIO_PIN_RESET)
#define AD9834_PS_SET      HAL_GPIO_WritePin(AD9834_PS_PORT, AD9834_PS_PIN, GPIO_PIN_SET)
#define AD9834_PS_CLR      HAL_GPIO_WritePin(AD9834_PS_PORT, AD9834_PS_PIN, GPIO_PIN_RESET)
#define AD9834_FS_SET      HAL_GPIO_WritePin(AD9834_FS_PORT, AD9834_FS_PIN, GPIO_PIN_SET)
#define AD9834_FS_CLR      HAL_GPIO_WritePin(AD9834_FS_PORT, AD9834_FS_PIN, GPIO_PIN_RESET)

// 寄存器定义（完全保持原定义）
#define FREQ_REG_0         0x4000  //频率寄存器0
#define FREQ_REG_1         0x8000  //频率寄存器1
#define PHASE_REG_0        0xC000  //相位寄存器0
#define PHASE_REG_1        0xE000  //相位寄存器1

/* AD9834函数声明 */ 
void AD9834_Init(void);               //AD9834引脚初始化
void AD9834_Write_16Bits(uint32_t data); //向AD9834写入16位数据
void AD9834_SetFrequency(uint16_t reg, float fre, uint16_t type); //设置频率值
void AD9834_SetPhase(uint16_t reg, uint16_t val); //设置相位值


#endif




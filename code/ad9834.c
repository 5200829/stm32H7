#include "ad9834.h"

/**************************************************************** 
** 函数名称 ：AD9834_Write_16Bits
** 函数功能 ：向AD9834写入16为数据
** 入口参数 ：data --  要写入的16位数据
** 出口参数 ：无
** 函数说明 ：完全保持原STM32F1版本的实现逻辑
*****************************************************************/ 
void AD9834_Write_16Bits(uint32_t data) 
{ 
    uint8_t i = 0; 

    AD9834_SCLK_SET; 
    AD9834_FSYNC_CLR; 

    for(i=0; i<16; i++)      
    { 
        if(data & 0x8000) 
            AD9834_SDATA_SET; 
        else 
            AD9834_SDATA_CLR; 

        AD9834_SCLK_CLR;
        data <<= 1; 
        AD9834_SCLK_SET; 
    } 

    AD9834_SDATA_SET; 
    AD9834_FSYNC_SET; 
}

/**************************************************************** 
** 函数名称 ：AD9834_Init
** 函数功能 ：初始化AD9834引脚
** 入口参数 ：无 
** 出口参数 ：无
** 函数说明 ：严格保持原初始化流程，仅修改为HAL库GPIO配置
*****************************************************************/ 
void AD9834_Init(void) 
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    /* GPIO Ports Clock Enable */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* 配置控制端口引脚 (PA3-PA6) */
    GPIO_InitStruct.Pin = AD9834_FSYNC_PIN | AD9834_SCLK_PIN | 
                         AD9834_SDATA_PIN | AD9834_RESET_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(AD9834_Control_Port, &GPIO_InitStruct);

    /* 配置FS和PS引脚 (PB0-PB1) */
    GPIO_InitStruct.Pin = AD9834_FS_PIN | AD9834_PS_PIN;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    
    /* 初始化引脚状态（与原代码完全一致） */
    AD9834_FS_CLR;
    AD9834_PS_CLR;

    /* 保持原初始化序列 */
    AD9834_Write_16Bits(0x2100);
    AD9834_Write_16Bits(0x2038);
    AD9834_Write_16Bits(0xC000);
    AD9834_Write_16Bits(0x2100);
}

/**************************************************************** 
** 函数名称 ：AD9834_SetFrequency
** 函数功能 ：设置频率值
** 入口参数 ：reg -- 要写入的平率寄存器(FREQ_REG_0/FREQ_REG_1) 
**            fre -- 频率值  范围：(0Hz~268435455Hz)
**            type -- 波形类型及控制方式
** 出口参数 ：无
** 函数说明 ：完全保持原频率计算和设置逻辑
*****************************************************************/ 
void AD9834_SetFrequency(uint16_t reg, float fre, uint16_t type)
{
    uint16_t freqHi = reg;
    uint16_t freqLo = reg;

    unsigned long val = (268435456.0/AD9834_SYSTEM_COLCK)*fre;
    freqHi |= ((val & 0xFFFC000) >> 14);
    freqLo |= ((val & 0x3FFF));

    AD9834_Write_16Bits(type);
    AD9834_Write_16Bits(freqLo);
    AD9834_Write_16Bits(freqHi);
}

/**************************************************************** 
** 函数名称 ：AD9834_SetPhase
** 函数功能 ：设置相位
** 入口参数 ：reg -- 要写入的寄存器(PHASE_REG_0/PHASE_REG_1)
**            val -- 相位值 范围：(0~4095对应0°~360°)
** 出口参数 ：无
** 函数说明 ：完全保持原相位设置逻辑
*****************************************************************/ 
void AD9834_SetPhase(uint16_t reg, uint16_t val)
{
    uint16_t phase = reg | val;
    AD9834_Write_16Bits(phase);
}






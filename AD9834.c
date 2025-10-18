#include "AD9834.h"
void my_gpio(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3|GPIO_PIN_8, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);

  /*Configure GPIO pins : PA6 PA8 */
  GPIO_InitStruct.Pin = GPIO_PIN_3|GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PC7 */
  GPIO_InitStruct.Pin = GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
}
/**************************************************************** 

函数名称: AD9834_Write_16Bits 

功    能: 向AD9834写入16为数据 

参    数: regValue --  要写入的16位数据 

返回值  : 无 

*****************************************************************/ 

static void AD9834_Write_16Bits(SPI_HandleTypeDef hspi,uint16_t regValue) 
{  
   HAL_SPI_Transmit(&hspi,(uint8_t *)&regValue,1,1000);  
} 

static void AD9834_2_Write_16Bits(SPI_HandleTypeDef hspi,uint16_t regValue) 
{  
   HAL_SPI_Transmit(&hspi,(uint8_t *)&regValue,1,1000);  
}


/**************************************************************** 

函数名称: AD9834_Init 

功    能: 初始化AD9834控制引脚 参    数: hsps1 

返回值  : 无 

*****************************************************************/ 

void AD9834_Init(SPI_HandleTypeDef hspi) 
 
{
	
	AD9834_PS_CLR;
	AD9834_FS_CLR; 
	
	AD9834_Write_16Bits(hspi,0x2100);
	AD9834_Write_16Bits(hspi, 0x2038);
	AD9834_Write_16Bits(hspi,0xC000);
	AD9834_Write_16Bits(hspi,0x2100);
} 
void AD9834_2_Init(SPI_HandleTypeDef hspi) 
 
{
	
	AD9834_2_PS_CLR;
	AD9834_2_FS_CLR; 
	
	AD9834_Write_16Bits(hspi,0x2100);
	AD9834_Write_16Bits(hspi,0x2038);
	AD9834_Write_16Bits(hspi,0xC000);
	AD9834_Write_16Bits(hspi,0x2100);
} 
/**************************************************************** 

函数名称: AD9834_SetFreq 

功    能: 设置频率值 

参    数: freq_number -- 要写入的平率寄存器(FREQ_0或FREQ_1) 

          freq -- 频率值 (Freq_value(value)=Freq_data(data)*FCLK/2^28) 

返回值  : 无 

*****************************************************************/ 
void AD9834_SetFreq(SPI_HandleTypeDef hspi,uint16_t reg,unsigned long freq, uint16_t type) 
{
    uint16_t freqHi = reg;
		uint16_t freqLo = reg;
		
		unsigned long val = (unsigned long)(268435456.0/AD9834_SYSTEM_COLCK*freq);
		
		freqHi |= ((val & 0xFFFC000)>>14);
		freqLo |= ((val & 0x3FFF));
	
		
    
		AD9834_Write_16Bits(hspi,type); 
    AD9834_Write_16Bits(hspi,freqLo);    
		AD9834_Write_16Bits(hspi,freqHi);    
} 

//void AD9834_2_SetFreq(SPI_HandleTypeDef hspi,uint16_t reg,unsigned long freq, uint16_t type) 
//{
//    uint16_t freqHi = reg;
//		uint16_t freqLo = reg;
//		
//		unsigned long val = (unsigned long)(268435456.0/AD9834_SYSTEM_COLCK*freq);
//		
//		freqHi |= ((val & 0xFFFC000)>>14);
//		freqLo |= ((val & 0x3FFF));
//	
//		
//    
//		AD9834_Write_16Bits(hspi,type); 
//    AD9834_Write_16Bits(hspi,freqLo);    
//		AD9834_Write_16Bits(hspi,freqHi);    
//}
/**************************************************************** 

函数名称: AD9834_SetPhase 

功    能: 设置相位 

参    数: freq_number -- 要写入的平率寄存器(FREQ_0或FREQ_1) 

          freq -- 频率值 (Freq_value(value)=Freq_data(data)*FCLK/2^28) 

返回值  : 无 

*****************************************************************/ 

 void AD9834_SetPhase(SPI_HandleTypeDef hspi,uint16_t reg, uint16_t val) 
{
    uint16_t phase = reg | val;
		
		AD9834_Write_16Bits(hspi,phase);
		  
} 


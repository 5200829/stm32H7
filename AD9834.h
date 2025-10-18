#ifndef __AD9834_H 
#define __AD9834_H 
//#include "sys.h"
#include "gpio.h"
#include "spi.h"


// sck--spi_sck   sda--spi_mosi   fsy --spi_nss  
//SPI_NSS: 连接dds片选引脚    SPI_SCK：连接dds时钟信号  SPI_MOSI：连接dds数据输入引脚
#define Triangle_Wave     0x2002 

#define Sine_Wave         0x2008 

#define Square_Wave       0x2028

#define PIN_SW            0x200

/* AD9834晶振频率 */ 

#define AD9834_SYSTEM_COLCK     75000000UL 
 
//============================复位===================================================
#define AD9834_RESET_SET   HAL_GPIO_WritePin(GPIOC,GPIO_PIN_7,GPIO_PIN_SET) 

#define AD9834_RESET_CLR   HAL_GPIO_WritePin(GPIOC,GPIO_PIN_7,GPIO_PIN_RESET) 

#define AD9834_2_RESET_SET   HAL_GPIO_WritePin(GPIOC,GPIO_PIN_8,GPIO_PIN_SET) 

#define AD9834_2_RESET_CLR   HAL_GPIO_WritePin(GPIOC,GPIO_PIN_8,GPIO_PIN_RESET)
//============================相位控制================================================
#define AD9834_PS_SET			HAL_GPIO_WritePin(GPIOA,GPIO_PIN_3,GPIO_PIN_SET)

#define AD9834_PS_CLR			HAL_GPIO_WritePin(GPIOA,GPIO_PIN_3,GPIO_PIN_RESET)

#define AD9834_2_PS_SET			HAL_GPIO_WritePin(GPIOA,GPIO_PIN_11,GPIO_PIN_SET)

#define AD9834_2_PS_CLR			HAL_GPIO_WritePin(GPIOA,GPIO_PIN_11,GPIO_PIN_RESET)
//============================频率控制=================================================
#define AD9834_FS_SET			HAL_GPIO_WritePin(GPIOA,GPIO_PIN_8,GPIO_PIN_SET)

#define AD9834_FS_CLR			HAL_GPIO_WritePin(GPIOA,GPIO_PIN_8,GPIO_PIN_RESET)

#define AD9834_2_FS_SET			HAL_GPIO_WritePin(GPIOA,GPIO_PIN_12,GPIO_PIN_SET)

#define AD9834_2_FS_CLR			HAL_GPIO_WritePin(GPIOA,GPIO_PIN_12,GPIO_PIN_RESET)



 
//============================频率寄存器=================================================
#define FREQ_REG_0      0x4000

#define FREQ_REG_1      0x8000
//============================频率寄存器=================================================
#define PHASE_REG_0     0xC000

#define PHASE_REG_1     0xE000
 
 

/* AD9834函数声明 */ 

void my_gpio(void);
void AD9834_Init(SPI_HandleTypeDef hspi); //AD9834初始化
void AD9834_2_Init(SPI_HandleTypeDef hspi); 
void AD9834_SetFreq(SPI_HandleTypeDef hspi,uint16_t reg,unsigned long freq, uint16_t type);  //设置频率

void AD9834_SetPhase(SPI_HandleTypeDef hspi,uint16_t reg, uint16_t val); //设置相位

#endif /* AD9834_H */ 


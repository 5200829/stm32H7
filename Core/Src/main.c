/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "dac.h"
#include "dma.h"
#include "memorymap.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stdio.h"
#include "arm_math.h"
#include "arm_const_structs.h"
//#include "AD9834.h"
#include "fun.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
#define ADDR_FWORD0     0x10    // 通道0频率控制字
#define ADDR_FWORD1     0x11    // 通道1频率控制字
#define ADDR_PWORD0     0x12    // 通道0相位控制字
#define ADDR_PWORD1     0x13    // 通道1相位控制字
#define ADDR_AWORD0     0x14    // 通道0幅度控制字
#define ADDR_AWORD1     0x15    // 通道1幅度控制字
#define ADDR_WAVETPYE0  0x16    // 通道0幅度控制字
#define ADDR_WAVETPYE1  0x17    // 通道1幅度控制字
#define ADDR_SYNC       0x06    // 同步更新寄存器
#define ADDR_UPDATE     0x07

uint16_t WAVE_SIN		=		0x00;
uint16_t WAVE_SQUARE		=	0x01;
uint16_t WAVE_TRI			 = 0x02;

#define m_Fclk          100				
#define BAUDRATE        9600  // 波特率需与FPGA端一致



uint32_t CH0_Fword;
uint16_t CH0_Pword;
uint8_t CH0_Aword;
uint32_t CH1_Fword;
uint16_t CH1_Pword;
uint8_t CH1_Aword;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
//#define ADC_BUFFER_LENGTH 1024;
//#define FFT_LEN ADC_BUFFER_LENGTH
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
//#define fft_size	((uint32_t) 1024)           // fft采样点数
//ALIGN_32BYTES(__attribute__((section (".RAM_D3")))
                        //adc1采集    
__attribute__((section(".AXIRAM")))  uint16_t ADC1_DATA[fft_size]; 
__attribute__((section(".AXIRAM")))  uint16_t ADC2_DATA[fft_size];          //adc2采集    
//__attribute__((section(".AXIRAM")))  uint16_t AD_Value[4];				//存储ad原始数据 （用于定时器+adc+dma多通道）
//uint16_t ADC_DATA_BY_LVBO[fft_size];   //滤波后的adc

#define SAMPLE_DAC_COUNT_2  2000   // 用于DAC发送（发送一个波的点数）
#define SAMPLE_DAC_COUNT_3  200   // 用于DAC发送（发送一个波的点数）

#define SAMPLE_ADC_COUNT_2  200   // 用于ADC发送（发送一个波的点数）

//#define SAMPLE_COUNT        100   // 每次发送的采样点数（发送一个波的点数）


uint8_t dma_flag=0;               // DMA传输完成标志（主循环判断）
uint8_t dma2_flag=1;

uint8_t rac_dat;                  //用于串口接收数据

//float32_t output_buf[SAMPLE_COUNT];   
//adc双通道参考：https://blog.csdn.net/m0_73849363/article/details/147141711 
__attribute__((section(".DTCMRAM"))) float32_t FFT_input[fft_size*2];            //fft输入  
__attribute__((section(".DTCMRAM"))) float32_t FFT_input_2[fft_size*2];          //fft输入      用于双通道adc
                   //fft次数
 //	  ADC1_DATA-----FFT_input------FFT_output
//	  ADC2_DATA-----FFT_input_2----FFT_output_2

__attribute__((section(".DTCMRAM"))) float32_t FFT_output[fft_size];             //fft输出
__attribute__((section(".DTCMRAM"))) float32_t FFT_output_2[fft_size];             //fft输出      用于双通道adc  



uint32_t fft_size_two= fft_size/2;        

__attribute__((section(".DTCMRAM"))) float max[4];                           //fft出来后最大值

__attribute__((section(".DTCMRAM"))) uint16_t idx[4];                        //最大值对应的数组下标
//float fudu;
float pl,fd,pl_2;                            //用于第一次fft后    pl:       最大的频率，        pl_2          :次大频率
float pl_code,pl_2_code;                     //用于第二次fft后    pl_code： 最大的频率，        pl_2_code     :次大频率
float pinlv=204800;                          //频率
 
 uint16_t DAC_DATA_2[SAMPLE_DAC_COUNT_2];    //用于DAC输出
 
 uint16_t DAC_DATA_3[SAMPLE_DAC_COUNT_3];    //用于DAC输出
 
 __attribute__((section(".DTCMRAM"))) float32_t ADC_DATA_output[SAMPLE_ADC_COUNT_2];       //用于ADC输出         用于串口屏，蓝牙


// const uint16_t Sine12bit[100]={	0x0800,0x0881,0x0901,0x0980,0x09FD,0x0A79,0x0AF2,0x0B68,0x0BDA,0x0C49,        //正弦波查找表
//0x0CB3,0x0D19,0x0D79,0x0DD4,0x0E29,0x0E78,0x0EC0,0x0F02,0x0F3C,0x0F6F,	
//0x0F9B,0x0FBF,0x0FDB,0x0FEF,0x0FFB,0x0FFF,0x0FFB,0x0FEF,0x0FDB,0x0FBF,
//0x0F9B,0x0F6F,0x0F3C,0x0F02,0x0EC0,0x0E78,0x0E29,0x0DD4,0x0D79,0x0D19,
//0x0CB3,0x0C49,0x0BDA,0x0B68,0x0AF2,0x0A79,0x09FD,0x0980,0x0901,0x0881,
//0x0800,0x077F,0x06FF,0x0680,0x0603,0x0587,0x050E,0x0498,0x0426,0x03B7,	
//0x034D,0x02E7,0x0287,0x022C,0x01D7,0x0188,0x0140,0x00FE,0x00C4,0x0091,
//0x0065,0x0041,0x0025,0x0011,0x0005,0x0001,0x0005,0x0011,0x0025,0x0041,
//0x0065,0x0091,0x00C4,0x00FE,0x0140,0x0188,0x01D7,0x022C,0x0287,0x02E7,
//0x034D,0x03B7,0x0426,0x0498,0x050E,0x0587,0x0603,0x0680,0x06FF,0x077F,
//};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void PeriphCommonClock_Config(void);
static void MPU_Config(void);
/* USER CODE BEGIN PFP */

void control_dds_ch0(uint8_t ch0_state,float freq,uint16_t pha,float amp,uint8_t wave_type)
{
			
	if(ch0_state)
	{
		CH0_Fword = 1.0 * 65536 * 65536 * freq/(m_Fclk * 1000000);
        CH0_Pword = pha*4096/360;
        CH0_Aword = amp;

        send_cmd(ADDR_FWORD0, CH0_Fword);    // 发送频率控制字
        HAL_Delay(50);
        send_cmd(ADDR_PWORD0, CH0_Pword);    // 发送相位控制字
        HAL_Delay(50);
        send_cmd(ADDR_AWORD0, CH0_Aword);    // 发送幅度控制字
        HAL_Delay(50);
				send_cmd(ADDR_WAVETPYE0, wave_type);    // 发送波形控制字
        HAL_Delay(50);
   }
	
		
}
void control_dds_ch1(uint8_t ch1_state,float freq,uint16_t pha,float amp,uint8_t wave_type)
{
			
	if(ch1_state)
	{
		CH1_Fword = 1.0 * 65536 * 65536 * freq/(m_Fclk * 1000000);
        CH1_Pword = pha*4096/360;
        CH1_Aword = amp;

        send_cmd(ADDR_FWORD1, CH1_Fword);    // 发送频率控制字
        HAL_Delay(50);
        send_cmd(ADDR_PWORD1, CH1_Pword);    // 发送相位控制字
        HAL_Delay(50);
        send_cmd(ADDR_AWORD1, CH1_Aword);    // 发送幅度控制字
        HAL_Delay(50);
				send_cmd(ADDR_WAVETPYE1, wave_type);    // 发送波形控制字
        HAL_Delay(50);
   }
	
		
}
// 使能通道
void DDS_EnableChannels(uint8_t ch0_en, uint8_t ch1_en) {
    uint8_t enable = (ch1_en << 1) | ch0_en;
    send_cmd(ADDR_SYNC, enable);
}

// 更新影子寄存器
void DDS_UpdateShadowRegisters(void) {
    send_cmd(ADDR_UPDATE, 0xFF); // 0xFF表示更新所有参数
}

void find_max(float32_t *fft_out_find_max)      //找出最大的前四个值，和其对应的数组下标
{
	max[0]=0;
	max[1]=0;
	max[2]=0;
	max[3]=0;
	idx[0]=0;
	idx[1]=0;
	idx[2]=0;
	idx[3]=0;
	for(int i =2;i<fft_size_two;i++)
  {
		
		if((fft_out_find_max[i] > max[0]) &&  (fft_out_find_max[i] > fft_out_find_max[i-1]) && (fft_out_find_max[i] > fft_out_find_max[i+1]))
		{
			max[0] = fft_out_find_max[i];
			idx[0] = i;
		}
	}
		
	for(int i =2;i<fft_size_two;i++)
	{
		if(i!= idx[0])
		{
			if((fft_out_find_max[i] > max[1]) &&  (fft_out_find_max[i] > fft_out_find_max[i-1]) && (fft_out_find_max[i] > fft_out_find_max[i+1]))
      {
				max[1] = fft_out_find_max[i];
			  idx[1] = i;
      }				
		}
	}
	
	for(int i =2;i<fft_size_two;i++)
  {
		if((i!= idx[0]) &&  (i!= idx[1]) )
		{
			if((fft_out_find_max[i] > max[2]) &&  (fft_out_find_max[i] > fft_out_find_max[i-1]) && (fft_out_find_max[i] > fft_out_find_max[i+1]))
      {
				max[2] = fft_out_find_max[i];
			  idx[2] = i;
      }
		}
	}
	for(int i =2;i<fft_size_two;i++)
  {
		if((i!= idx[0]) && (i!= idx[1]) && (i!= idx[2])  )
		{
			if((fft_out_find_max[i] > max[3]) &&  (fft_out_find_max[i] > fft_out_find_max[i-1]) && (fft_out_find_max[i] > fft_out_find_max[i+1]))
      {
				max[3] = fft_out_find_max[i];
			  idx[3] = i;
      }
		}
	}
	
}


//void panduan(void)                      //判断三角波的频率  （信号分离装置）
//{
//	if((idx[3]>=(idx[2]*3-5)) && (idx[3] <=(idx[2]*3+5)))
//	{
//		sanjiao=idx[2]* pinlv/1024;
//	}
//	if((idx[3]>=(idx[1]*3-5)) && (idx[3] <=(idx[1]*3+5)))
//	{
//		sanjiao=idx[1]* pinlv/1024;
//	}
//}

void tiaozhen(void)                                                //动态调整采样率
{
	if(tigao_flag==0)
	{
		if(pl>50000 || pl_2>50000)
   {
		TIM3 -> ARR = 488-1;

		pinlv = 409600;

		
  }	
	if(pl<=50000 && pl_2<=50000)
	{
		TIM3 -> ARR = 976-1;
		pinlv = 204800;	
  }
	}
	if(tigao_flag==1)
	{
		if(pl>50000 || pl_2>50000)
   {
		TIM3 -> ARR = 325-1;
		pinlv = 614400;
		
  }	
	if(pl<=50000 && pl_2<=50000)
	{
		TIM3 -> ARR = 488-1;
		pinlv = 409600;
		
  }
	}
	
}


float triangle_wave(float t, float freq, float phase_shift, float amplitude)         //生成三角波
{
     float period = 1.0f / freq;
     float phase = fmodf(t + phase_shift + period / 4.0f, period);                   // 相位调整
     return (2.0f * amplitude * (0.5f - fabsf(phase / period - 0.5f)));
}
void zhengxian_dac_ware_pl_1(void)                                                   //生成正弦波（dac)
{
//	for (int i = 0; i < SAMPLE_DAC_COUNT_2; i++)        { 	
//    float t =   (float)i /(100000*SAMPLE_DAC_COUNT_2   );
//		DAC_DATA_2[i]=((0.75*sin(2 * PI * t * 100000  )+2)*4095)/3.3;
//		
//	}
	for (int i = 0; i < SAMPLE_DAC_COUNT_2; i++)        { 	
    float t =   (float)i /(100000*SAMPLE_DAC_COUNT_2   );
		DAC_DATA_2[i]=(ture_fudu*4095)/3.3;
		
	}
}
void zhengxian_adc_ware_pl(void)                                                     //生成正弦波(adc)
{
	for (int i = 0; i < SAMPLE_ADC_COUNT_2; i++)        { 	
    float t =   (float)i /(100000*SAMPLE_ADC_COUNT_2   );
		ADC_DATA_output[i]=sin(2 * PI * t * 100000 );
		
	}
}
void zhengxian_dac_ware_pl_2(void)                                                //生成正弦波(dac2)
{
	for (int i = 0; i < SAMPLE_DAC_COUNT_3; i++)        { 	
    float t =   (float)i /(100000*SAMPLE_DAC_COUNT_3   );
		DAC_DATA_3[i]=((sin(2 * PI * t * 100000  )+2)/3.3)*4095;
		
	}
}







float a;                   //增益
uint32_t saop=200;             //扫频
uint32_t saop_opit=200;
char show[50];

float adc_fudu;           //用于adc检测幅度有效值
float adc_fudu_last;
uint8_t saop_flag=0;
float zengy_250[440];
float pinl_250[440];
int xiabiao=0;
uint8_t tongp_stat=0;
uint8_t pinc_state=0;
//uint8_t tiaozhi_way=0;    //tiaozhi_way=1：AM   tiaozhi_way=2:PM  tiaozhi_way=3:CW
//float ma,mf,f_max;
//int left_peak_fm, right_peak_fm;
//void MONI_judgment(float32_t *moni_input)
//{
//	uint8_t zhufeng=0;
//	for(int i=(250-100);i<=(250+100);i++)
//	{
//		if((moni_input[i]>moni_input[i-1])&&(moni_input[i]>moni_input[i+1])&&(moni_input[i]>0.05))
//		{
//			zhufeng++;
//		}
//	}
//	if(zhufeng==3)
//	{
//		tiaozhi_way=1;
//		
//		
//	}
//	else if(zhufeng>3)
//	{
//		tiaozhi_way=2;
//	}
//	else
//	{
//		tiaozhi_way=3;
//	}
//	
//}
//tiaozhi_way=4:ask  tiaozhi_way=5:fsk   tiaozhi_way=6:psk
//uint16_t rca,rcf,rcp;
//void shuzi_judgment(float32_t *shuzi_input)
//{
//	uint8_t zhufeng_shuzi=0;
//  
//		if(shuzi_input[250]>0.24)
//		{
//			tiaozhi_way=4;
//			return;
//		}
//	
//	  else
//		{
//			if(max[0] + max[1] >0.6)
//			{
//				tiaozhi_way=6;
//			}
//      else
//      {
//				tiaozhi_way=5;
//			}
//			
//		}
//	
//	
//	
//}                   
//float  chazhi_1,chazhi_2,chazhi_3;

//float Calculate_Phase(void) {
//  float V_dc, A, B, delta_phi;

//  
//  
//  // 转换为电压值（假设ADC参考电压3.3V）
//  V_dc = max[0]-1;

//  // 已知两路信号的幅值A和B（需提前校准或测量）
//  A = 1.0f;  // Signal1的幅值（单位：V）
//  B = 1.0f;  // Signal2的幅值（单位：V）

//  // 计算相位差（弧度）
//  delta_phi = acosf(2.0f * V_dc / (A * B));

//  // 转换为角度（可选）
//  delta_phi = delta_phi * 180.0f / 3.1415926f;

//  return delta_phi;  // 返回相位差（单位：度）
//}
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* Configure the peripherals common clocks */
  PeriphCommonClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  MX_TIM3_Init();
  MX_DAC1_Init();
  MX_TIM7_Init();
  MX_TIM2_Init();
  MX_UART4_Init();
  MX_ADC2_Init();
  MX_TIM5_Init();
  MX_ADC3_Init();
  MX_TIM8_Init();
  /* USER CODE BEGIN 2 */
	
//	HAL_TIM_IC_Start_IT(&htim5,TIM_CHANNEL_1);
//	HAL_TIM_IC_Start_IT(&htim5,TIM_CHANNEL_2);
	
	
	
	//AD9834_Init(hspi1);                                   //ad9834初始化
  //AD9834_2_Init(hspi2);

Init_Hanning_Window();                                     //汉宁窗，适合用于区分三角波，方波，正弦波，虽然fft出来幅度由衰减，但是比例不变！！！也可以用来区分调制信号
                                                           //粗略估计区分三角波和方波、正弦波按比例算下来误差允许范围为0.05都是完全可以接受的
flattop(fft_size);		                                     //平顶窗	用于精确计算幅度值		

zhengxian_adc_ware_pl();
// HAL_ADC_Start_DMA(&hadc2,(uint32_t *)ADC2_DATA,1024);     //adc2  
// HAL_TIM_Base_Start(&htim8);
                                                            
//HAL_UARTEx_ReceiveToIdle_DMA(&huart1, rac_buffer, 20);     //dma串口不定长中断接收         
//__HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);		       // 手动关闭DMA_IT_HT中断  

                                                             
//HAL_UARTEx_ReceiveToIdle_DMA(&huart2, rac_buffer, 20);     //dma串口不定长中断接收         
//__HAL_DMA_DISABLE_IT(&hdma_usart2_rx, DMA_IT_HT);		       // 手动关闭DMA_IT_HT中断

                                                          
HAL_UARTEx_ReceiveToIdle_DMA(&huart4, rac_buffer_4, 50);   //dma串口不定长中断接收            
__HAL_DMA_DISABLE_IT(&hdma_uart4_rx, DMA_IT_HT);		       // 手动关闭DMA_IT_HT中断


 HAL_ADC_Start_DMA(&hadc1,(uint32_t *)ADC1_DATA,1024);   //双通道adc，注意用同一个定时器触发！
 HAL_ADC_Start_DMA(&hadc2,(uint32_t *)ADC2_DATA,1024);
// HAL_TIM_Base_Start(&htim8); 
 
//HAL_ADC_Start_DMA(&hadc2,(uint32_t *)ADC2_DATA,1024);      //注意看adc用哪个定时器触发！
//HAL_ADC_Start_DMA(&hadc1,(uint32_t *)ADC1_DATA,1024);    //adc1
//HAL_TIM_Base_Start(&htim8);

                                                   
//HAL_ADC_Start_DMA(&hadc3, (uint32_t*)AD_Value, 4);      //adc+tim+dma多通道采集（4个通道）

	zhengxian_dac_ware_pl_2();                             //
	zhengxian_dac_ware_pl_1();                             //
	zhengxian_adc_ware_pl();                               //产生正弦波（用于串口屏，蓝牙）
	
//	 for(int i= 0;i<SAMPLE_COUNT_2;i++)
//	{
//		sprintf(show,"%d\r\n",ADC_DATA_output[i]);
//		HAL_UART_Transmit(&huart1,(uint8_t *)show,strlen(show),500);
//	}
//  HAL_Delay(50);
	  TIM8 -> ARR = 1953-1;
	  pinlv = 102400;
	  HAL_TIM_Base_Start(&htim8);
	  HAL_Delay(50);

//  for(int i= 0;i<1024;i++)                                                             //用于 vofa，测试使用
//			{
//				sprintf(show,"%f\r\n",ADC_DATA_BY_LVBO[i]*3.3/16383);
//			  HAL_UART_Transmit(&huart1,(uint8_t *)show,strlen(show),500);
//			}
   

//	a = ((1.0f/20000.0f)*(180.0f/360.0f))*10000000.0f;
	HAL_DAC_Start_DMA(&hdac1,DAC_CHANNEL_1,(uint32_t*)DAC_DATA_2,SAMPLE_DAC_COUNT_2,DAC_ALIGN_12B_R);                  //板载dac
	//HAL_DAC_Start_DMA(&hdac1,DAC_CHANNEL_2,(uint32_t*)DAC_DATA_2,SAMPLE_DAC_COUNT_2,DAC_ALIGN_12B_R);
	
//	HAL_TIM_Base_Start(&htim2);
	HAL_TIM_Base_Start(&htim7);
	
	
//	TIM7->CNT = 65535-1000;
//	TIM2->CNT = 0;

//	HAL_TIM_Base_Stop(&htim2);
//	HAL_TIM_Base_Stop(&htim7);
//  TIM2->CNT = 65535 - (250 - TIM2->CNT);


    control_dds_ch0(1, 3000, 0, 0,WAVE_SIN);                           //fpga发波
		control_dds_ch1(1, 5100, 0, 0,WAVE_SIN);
		DDS_UpdateShadowRegisters();
    DDS_EnableChannels(1, 1);                                              // 使能两个通道
		send_cmd(ADDR_SYNC, 0x03);                                             // 同步两个通道
    HAL_Delay(50);

// float new_freq;
//   AD9834_Init();                                                          //ad9834发波
//	 AD9834_SetFrequency(FREQ_REG_0,3000,SINE_WAVE);
//                                                           
//   AD9834_SetFrequency(FREQ_REG_0,1000,SINE_WAVE|PIN_SW);//设置频率寄存器0 频率为1000Hz正弦波 使能FS引脚控制输出频率    //FSK调制
//	 AD9834_SetFrequency(FREQ_REG_1,5000,SINE_WAVE|PIN_SW);//设置频率寄存器1 频率为5000Hz正弦波 使能FS引脚控制输出频率
//   AD9834_SetPhase(PHASE_REG_0,1023);                    //设置相位寄存器0：90°相位，范围：0-4095(0-360°)
//	 
//	 AD9834_SetFrequency(FREQ_REG_0,1000,SINE_WAVE|PIN_SW);//设置频率寄存器0 频率为1000hz正弦波 使能PS引脚控制输出相位
//	 AD9834_SetPhase(PHASE_REG_0,0);  		//设置相位寄存器0：0°相位，范围：0-4095(0-360°)
//	 AD9834_SetPhase(PHASE_REG_1,1023);  //设置相位寄存器1：90°相位，范围：0-4095(0-360
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
//		AD9834_FS_SET;//选择相位寄存器0 的相位值
//		HAL_Delay(2);
//		AD9834_FS_CLR;//选择相位寄存器1 的相位值
//		HAL_Delay(2);
		
//		control_dds_ch0(1, 1000, 90, 0,WAVE_SIN);
//		HAL_Delay(2);
//		control_dds_ch0(1, 5000, 90, 0,WAVE_SIN);
//		HAL_Delay(2);
		
//		 for(int i= 0;i<SAMPLE_ADC_COUNT_2;i++)
//	   {
//		    
//			  UART_SendData_lanya(i,ADC_DATA_output);
//	   } 
//    HAL_Delay(500);
//  	TIM7->CNT = 65535-250;
//	  TIM2->CNT = 0;		  
//		uart_rac();  
//    if(ture_dianya_state==1)
//   {
//		 ture_dianya_state=0;
//		 control_dds_ch0(1, ture_dianya, 0, 0,WAVE_SIN); 
//	   a=GetGainByFrequency(ture_dianya);
//   }
//	 if(ture_fudu_state==1)
//	 {
//		 ture_fudu_state=0;
//		 if(ture_fudu*a<=2.26)
//		 {
//			 ture_fudu=(ture_fudu*a-0.02)/2;
//		 }
//		 else
//		 {
//			 ture_fudu=(ture_fudu*a)/2;
//		 }
//		 zhengxian_dac_ware_pl_1();
//		 HAL_DAC_Start_DMA(&hdac1,DAC_CHANNEL_1,(uint32_t*)DAC_DATA_2,SAMPLE_DAC_COUNT_2,DAC_ALIGN_12B_R);
//	 }



	 switch(state_ut)
	 {
		 case 2:
			 if(state_ut==2)
			 {
				 saop=800;
				 saop_opit=800;
				 state_ut=4;
		     ture_fudu=1.5;
		     zhengxian_dac_ware_pl_1();
		     HAL_DAC_Start_DMA(&hdac1,DAC_CHANNEL_1,(uint32_t*)DAC_DATA_2,SAMPLE_DAC_COUNT_2,DAC_ALIGN_12B_R);
			 }
			 
			 break;
		 case 4:
			 control_dds_ch0(1, saop, 0, 0,WAVE_SIN);
		 //AD9834_SetFrequency(FREQ_REG_0,saop,SINE_WAVE);
		 saop+=200;
		 if(saop==60200)  
		 { 
			 state_ut=13;
			 saop=800;
		 }
		 HAL_Delay(10);
			 break;
		 case 5:
			 ture_fudu=1.968;
		   zhengxian_dac_ware_pl_1();
		   HAL_DAC_Start_DMA(&hdac1,DAC_CHANNEL_1,(uint32_t*)DAC_DATA_2,SAMPLE_DAC_COUNT_2,DAC_ALIGN_12B_R);
		   break;
     case 3:
			 tongp_stat=0;
		   
			 ture_fudu=0.49;
		   zhengxian_dac_ware_pl_1();
		   HAL_DAC_Start_DMA(&hdac1,DAC_CHANNEL_1,(uint32_t*)DAC_DATA_2,SAMPLE_DAC_COUNT_2,DAC_ALIGN_12B_R);
		   break;
		 case 6:
			 state_ut=-1;
		 control_dds_ch0(1, ture_dianya, 0, 0,WAVE_SIN);
    //AD9834_SetFrequency(FREQ_REG_0,ture_dianya,SINE_WAVE);		 
	   a=GetGainByFrequency(ture_dianya);        //查表
			 break;
		 case 7:
			 state_ut=-1;
		 if((ture_fudu+0.02)*a<=2.26)
		 {
			 ture_fudu=((ture_fudu+0.02)*a-0.02)/2;
		 }
		 else
		 {
			 ture_fudu=((ture_fudu+0.02)*a)/2;
		 }
		 zhengxian_dac_ware_pl_1();
		 HAL_DAC_Start_DMA(&hdac1,DAC_CHANNEL_1,(uint32_t*)DAC_DATA_2,SAMPLE_DAC_COUNT_2,DAC_ALIGN_12B_R);
			 break;
		 case 13:
			 state_ut = 3;  // 状态标记
sprintf(show, "t0.txt=\"success\"\xff\xff\xff");
HAL_UART_Transmit(&huart4, (uint8_t *)show, strlen(show), 500);
FilterType filterType = determineFilterType(zengy_250);  // 调用分析函数

// 使用switch-case提高可读性
switch(filterType) {
    case FILTER_TYPE_LOW_PASS:
        sprintf(show, "t2.txt=\"low_pass\"\xff\xff\xff");
        break;
    case FILTER_TYPE_HIGH_PASS:
        sprintf(show, "t2.txt=\"high_pass\"\xff\xff\xff");
        break;
    case FILTER_TYPE_BAND_PASS:
        sprintf(show, "t2.txt=\"band_pass\"\xff\xff\xff");
        break;
    case FILTER_TYPE_BAND_STOP:  // 增加带阻类型判断
        sprintf(show, "t2.txt=\"band_stop\"\xff\xff\xff");
        break;
    case FILTER_TYPE_FLAT:       // 增加平坦类型判断
        sprintf(show, "t2.txt=\"flat\"\xff\xff\xff");
        break;
    default:
        sprintf(show, "t2.txt=\"UNKNOWN\"\xff\xff\xff");
}

// 统一发送串口数据
HAL_UART_Transmit(&huart4, (uint8_t *)show, strlen(show), 500);
break;
	 }
	 
	 
	 
	 
//	 if(state_ut==2)
//	 {
//		 state_ut=4;
//		 ture_fudu=0.49;
//		 zhengxian_dac_ware_pl_1();
//		 HAL_DAC_Start_DMA(&hdac1,DAC_CHANNEL_1,(uint32_t*)DAC_DATA_2,SAMPLE_DAC_COUNT_2,DAC_ALIGN_12B_R);
//	 }
//	 if(state_ut==4)
//	 {
//		 
//		 control_dds_ch0(1, saop, 0, 0,WAVE_SIN);
//		 saop+=200;
//		 if(saop==50200)
//		 {
//			 saop=800;
//		 }
//	 }
		
		if(dma_flag==1)
		{	  
        HAL_TIM_Base_Stop(&htim8);
			  HAL_ADC_Stop_DMA(&hadc2);
        HAL_ADC_Stop_DMA(&hadc1);			
			  
			
			
//				sprintf(show,"t2.txt=\"cw\"\xff\xff\xff");
//				HAL_UART_Transmit(&huart1,(uint8_t *)show,strlen(show),500);
//				HAL_Delay(500);
			
//			  HAL_TIM_Base_Stop(&htim3);
//			  HAL_ADC_Stop_DMA(&hadc1);
			  
//进行第一次fft：
			    
//          for(int i=0;i<1024;i++)
//			    {
//						adc_fudu+=ADC1_DATA[i];
//						if(i==1023)
//						{
//							adc_fudu=adc_fudu/1024;
//							adc_fudu_last=adc_fudu*3.3/65535;
//						}
//					}
//					for(int i=0;i<1024;i++)
//			    {
//						adc_fudu+=ADC2_DATA[i];
//						if(i==1023)
//						{
//							adc_fudu=adc_fudu/1024;
//						}
//					}

          if(state_ut!=9)
					{
						if(pinc_state==0)
						{
							pinc_state=1;
				      TIM8 -> ARR = 1953-1;
	            pinlv = 102400;
					    HAL_ADC_Start_DMA(&hadc1,(uint32_t *)ADC1_DATA,1024); 
              HAL_ADC_Start_DMA(&hadc2,(uint32_t *)ADC2_DATA,1024);
	            HAL_TIM_Base_Start(&htim8);
					    while(dma2_flag)
					   {
					   }
	           HAL_TIM_Base_Stop(&htim8);
			       HAL_ADC_Stop_DMA(&hadc2);
             HAL_ADC_Stop_DMA(&hadc1);
						}
						 fft_1(FFT_input,FFT_output,ADC1_DATA);
					   fft_1(FFT_input_2,FFT_output_2,ADC2_DATA);
					   find_max(FFT_output);
					}
// 	      fft_2(FFT_input,FFT_output,ADC1_DATA);
//				fft_2(FFT_input_2,FFT_output_2,ADC2_DATA);
//				find_max(FFT_output);
//				pl=idx[0]* pinlv/1024;
//				adc_xiangwei(FFT_input,FFT_output,FFT_input_2,FFT_output_2);
//				float dt = 0.001f;  // 控制周期1ms
//        float freq_adjust = pid_update(phase_diff, dt);
//        new_freq = pl + freq_adjust;  // 基准频率1000Hz

//        AD9834_SetFrequency(FREQ_REG_0,new_freq,SINE_WAVE);  // 更新DDS频率		


//          fft_1(FFT_input,FFT_output,ADC1_DATA);
//					fft_1(FFT_input_2,FFT_output_2,ADC2_DATA);
//					 find_max(FFT_output);
//				  pl=idx[0]* pinlv/1024;
//				adc_xiangwei(FFT_input,FFT_output,FFT_input_2,FFT_output_2);
//				suoxiang(pl);
				
//			 
//			  pl=idx[0]* pinlv/1024;
			  if(state_ut==4)
        {
					if(saop_flag==1)
					{
						saop_opit+=200;
						xiabiao++;
						a=((max[0]*2)/3);
						pinl_250[xiabiao]=saop_opit;
						zengy_250[xiabiao]=a;
						
					}
					if(saop-400==800)
					{
						a=((max[0]*2)/3);
						pinl_250[xiabiao]=saop_opit;
						zengy_250[xiabiao]=a;
						saop_flag=1;
						
					}
					
					if(xiabiao==450)
					{
						saop_flag=0;
						xiabiao=0;
					}
					
					
				}
       if(state_ut==9)
       {
				 if(tongp_stat==0)
				 {
					 pinc_state=0;
					 tongp_stat=1;
				   TIM8 -> ARR = 976-1;
	         pinlv = 204800;
					 HAL_ADC_Start_DMA(&hadc1,(uint32_t *)ADC1_DATA,1024); 
           HAL_ADC_Start_DMA(&hadc2,(uint32_t *)ADC2_DATA,1024);
	         HAL_TIM_Base_Start(&htim8);
					 while(dma2_flag)
					 {
					 }
	         HAL_TIM_Base_Stop(&htim8);
			     HAL_ADC_Stop_DMA(&hadc2);
           HAL_ADC_Stop_DMA(&hadc1);
				 }
				 
				 fft_2(FFT_input,FFT_output,ADC1_DATA);
				 fft_2(FFT_input_2,FFT_output_2,ADC2_DATA);
				 find_max(FFT_output_2);
				 pl_2=idx[0]* pinlv/1024;
				 int i=(pl_2-600)/200-1;
				 ture_fudu=(zengy_250[i]*2-0.02)/2;
				 //ture_fudu=(0.384-0.02)/2;
				 //ture_fudu=(1-0.02)/2;
		     zhengxian_dac_ware_pl_1();
		     HAL_DAC_Start_DMA(&hdac1,DAC_CHANNEL_1,(uint32_t*)DAC_DATA_2,SAMPLE_DAC_COUNT_2,DAC_ALIGN_12B_R);
				 adc_xiangwei(FFT_input,FFT_output,FFT_input_2,FFT_output_2);
				 suoxiang(pl_2);
			 }				 
//			  find_max(FFT_output);
//			  pl=idx[0]* pinlv/1024;
			  //adc_xiangwei(FFT_input,FFT_output,FFT_input_2,FFT_output_2)       			
			  dma_flag	= 0;
			  dma2_flag	= 1;
//			  for(int i= 0;i<512;i++)                                                             //用于 vofa，测试使用
//			  {
//				  sprintf(show,"%f\r\n",FFT_output[i]);
//			    HAL_UART_Transmit(&huart2,(uint8_t *)show,strlen(show),500);
//			  }
//        if(rx_ready_flag==3)
//				{
//					UART_SendData_chuankopin(SAMPLE_ADC_COUNT_2,ADC_DATA_output);
//				}
        
        HAL_ADC_Start_DMA(&hadc1,(uint32_t *)ADC1_DATA,1024); 
        HAL_ADC_Start_DMA(&hadc2,(uint32_t *)ADC2_DATA,1024);
				HAL_TIM_Base_Start(&htim8);				
//			HAL_Delay(50);
// 进行第二次fft:

//        HAL_TIM_Base_Start(&htim8);
//	      HAL_ADC_Start_DMA(&hadc1,(uint32_t *)ADC_DATA,1024);
//			  fft_2(FFT_input,FFT_output,ADC1_DATA);
//			  find_max(FFT_output);			  
//			  pl=idx[1]* pinlv/1024;
//				MONI_judgment(FFT_output);
//				pl_2_code=idx[2]* pinlv/1024;     			  
//				dma_flag	= 0;
//				dma2_flag	= 1;
//				HAL_TIM_Base_Start(&htim8);
//        HAL_ADC_Start_DMA(&hadc1,(uint32_t *)ADC1_DATA,1024);
//        HAL_Delay(50);
// 把采样率调整回来：

//				TIM3 -> ARR = 976-1;
//		    pinlv = 204800;
//				HAL_TIM_Base_Start(&htim3);
//				HAL_ADC_Start_DMA(&hadc1,(uint32_t *)ADC_DATA,1024);
//				HAL_Delay(20);
			}
//		
  }
	
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 2;
  RCC_OscInitStruct.PLL.PLLN = 64;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 5;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_3;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief Peripherals Common Clock Configuration
  * @retval None
  */
void PeriphCommonClock_Config(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Initializes the peripherals clock
  */
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInitStruct.PLL2.PLL2M = 2;
  PeriphClkInitStruct.PLL2.PLL2N = 12;
  PeriphClkInitStruct.PLL2.PLL2P = 3;
  PeriphClkInitStruct.PLL2.PLL2Q = 2;
  PeriphClkInitStruct.PLL2.PLL2R = 2;
  PeriphClkInitStruct.PLL2.PLL2RGE = RCC_PLL2VCIRANGE_3;
  PeriphClkInitStruct.PLL2.PLL2VCOSEL = RCC_PLL2VCOMEDIUM;
  PeriphClkInitStruct.PLL2.PLL2FRACN = 0;
  PeriphClkInitStruct.AdcClockSelection = RCC_ADCCLKSOURCE_PLL2;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */


void  HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
	
	if(hadc->Instance==ADC3)
	{		
		
	}
}


	
void DMA1_Stream1_IRQHandler(void)
{
	
	/* 传输完成中断ж� */
	if((DMA1->LISR & DMA_FLAG_TCIF1_5) != RESET)
	{
		
       
		
		/*
		   1��ʹ�ô˺���Ҫ�ر�ע�⣬��1��������ַҪ32�ֽڶ��룬��2������Ҫ��32�ֽڵ���������
		   2�����봫������жϣ���ǰDMA����ʹ�û�������ǰ�벿�֣��û����Բ�����벿�֡�
		*/
		//SCB_InvalidateDCache_by_Addr((uint32_t *)(&ADC_DATA[512]), 512);
		//SCB_InvalidateDCache();

		dma_flag = 1;
		dma2_flag=0;
		/* �����־ */
		DMA1->LIFCR = DMA_FLAG_TCIF1_5;
		HAL_TIM_Base_Stop(&htim8);
		//HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_2);
	}

	/* �봫半传输完成中断ж� */    
	if((DMA1->LISR & DMA_FLAG_HTIF1_5) != RESET)
	{
		/*
		   1��ʹ�ô˺���Ҫ�ر�ע�⣬��1��������ַҪ32�ֽڶ��룬��2������Ҫ��32�ֽڵ���������
		   2������봫������жϣ���ǰDMA����ʹ�û������ĺ�벿�֣��û����Բ���ǰ�벿�֡�
		*/
		
		//SCB_InvalidateDCache();
		
        
		/* �����־ */
		
		
		//SCB_InvalidateDCache_by_Addr((uint32_t *)(&ADC_DATA[0]), 512);
		DMA1->LIFCR = DMA_FLAG_HTIF1_5;
		
	}

	/* ��������ж� */
	if((DMA1->LISR & DMA_FLAG_TEIF1_5) != RESET)
	{
		/* �����־ */
		DMA1->LIFCR = DMA_FLAG_TEIF1_5;
	}

	/* ֱ��ģʽ�����ж� */
	if((DMA1->LISR & DMA_FLAG_DMEIF1_5) != RESET)
	{
		/* �����־ */
		DMA1->LIFCR = DMA_FLAG_DMEIF1_5;
	}
}

void DMA1_Stream3_IRQHandler(void)
{
    /* 传输完成中断处理 */
    if((DMA1->LISR & DMA_FLAG_TCIF3_7) != RESET)
    {
        /*
           注意事项：
           1. 使用缓存失效函数需确保：(1)地址32字节对齐 (2)大小为32字节倍数
           2. 在传输完成中断中，DMA当前使用缓冲区前半部分，用户可处理后半部分数据
        */
        //SCB_InvalidateDCache_by_Addr((uint32_t *)(&ADC_DATA[512]), 512);
        //SCB_InvalidateDCache();
        
        dma_flag = 1;  // 设置传输完成标志
        dma2_flag = 0;
        
        /* 清除标志位 */
        DMA1->LIFCR = DMA_FLAG_TCIF3_7;
        HAL_TIM_Base_Stop(&htim8);
			
        //HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_2);
    }

    /* 半传输完成中断处理 */    
    if((DMA1->LISR & DMA_FLAG_HTIF3_7) != RESET)
    {
        /*
           注意事项：
           1. 使用缓存失效函数需确保：(1)地址32字节对齐 (2)大小为32字节倍数
           2. 在半传输中断中，DMA当前使用缓冲区后半部分，用户可处理前半部分数据
        */
        //SCB_InvalidateDCache_by_Addr((uint32_t *)(&ADC_DATA[0]), 512);
        
        /* 清除标志位 */
        DMA1->LIFCR = DMA_FLAG_HTIF3_7;
    }

    /* 传输错误中断 */
    if((DMA1->LISR & DMA_FLAG_TEIF3_7) != RESET)
    {
        /* 清除标志位 */
        DMA1->LIFCR = DMA_FLAG_TEIF3_7;
    }

    /* 直接模式错误中断 */
    if((DMA1->LISR & DMA_FLAG_DMEIF3_7) != RESET)
    {
        /* 清除标志位 */
        DMA1->LIFCR = DMA_FLAG_DMEIF3_7;
    }
}



void HAL_UART_ErrorCallback(UART_HandleTypeDef * huart)
{
//    if(huart->Instance == USART2)
//    {
//		HAL_UARTEx_ReceiveToIdle_DMA(&huart2, rac_buffer, 20); // 接收发生错误后重启
//		__HAL_DMA_DISABLE_IT(&hdma_usart2_rx, DMA_IT_HT);		   // 手动关闭DMA_IT_HT中断
//		memset(rac_buffer, 0, 20);							   // 清除接收缓存
//        
//    }
		if(huart->Instance == USART1)
    {
		HAL_UARTEx_ReceiveToIdle_DMA(&huart2, rac_buffer, 50); // 接收发生错误后重启
		__HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);		   // 手动关闭DMA_IT_HT中断
		memset(rac_buffer, 0, 50);							   // 清除接收缓存
        
    }
		if(huart->Instance == UART4)
    {
		HAL_UARTEx_ReceiveToIdle_DMA(&huart4, rac_buffer, 50); // 接收发生错误后重启
		__HAL_DMA_DISABLE_IT(&hdma_uart4_rx, DMA_IT_HT);		   // 手动关闭DMA_IT_HT中断
		memset(rac_buffer, 0, 50);							   // 清除接收缓存
        
    }
}

/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{

  /* Disables the MPU */
  HAL_MPU_Disable();

  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

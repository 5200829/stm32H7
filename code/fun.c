#include "fun.h"


uint8_t tigao_flag;
uint16_t rac_flag;
uint8_t rac_buffer_4[50];
uint8_t rac_buffer[50];
char try[20];


void UART_SendData_lanya(int i,float32_t *adc_data)                    //蓝牙发送  注意：幅度不要超过100！
{
	char show[20];
	unsigned char Tx_Data[100];
	Tx_Data[0]=0xA5;                
  Tx_Data[1]=(double)((adc_data[i]+1)*10);
  Tx_Data[2]= Tx_Data[1];
  Tx_Data[2]=Tx_Data[2]&0x00FF;
  Tx_Data[3]=0x5A; 
	HAL_UART_Transmit(&huart1,&Tx_Data[0],1,500);
	HAL_UART_Transmit(&huart1,&Tx_Data[1],1,500);
	HAL_UART_Transmit(&huart1,&Tx_Data[2],1,500);
	HAL_UART_Transmit(&huart1,&Tx_Data[3],1,500);
}

void UART_SendData_chuankopin(int sample_count,float32_t *adc_data_2)  //串口屏发送
{

	for(int i=0;i<sample_count;i++)
	{
		sprintf(show,"add 2,0,%d\xff\xff\xff",(int)(adc_data_2[i]*40+100));
		HAL_Delay(10);
		HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
						 
	}
	
	sprintf(show,"cle 2,0\xff\xff\xff");
	HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
}

void send_cmd(uint8_t addr, uint64_t data)
{
    uint8_t writebuffer[8] = {0xAA, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x88};
    
    writebuffer[2] = addr;
    
    writebuffer[3] = (uint8_t)(data & 0x000000FF);
    writebuffer[4] = (uint8_t)((data >> 8) & 0x000000FF);
    writebuffer[5] = (uint8_t)((data >> 16) & 0x000000FF);
    writebuffer[6] = (uint8_t)((data >> 24) & 0x000000FF);
    
    HAL_UART_Transmit(&huart1, writebuffer, sizeof(writebuffer), HAL_MAX_DELAY);
}




uint8_t rx_ready_flag=0;
// 安全传输函数（支持大端/小端可选）                          //和msp432通信
void Send_ADC_Array(uint16_t* data, uint16_t len) {
    #define BATCH_SIZE 32  // 减小块大小
    uint8_t tx_buf[2 + BATCH_SIZE*2];
    
    for(int i=0; i<len; i+=BATCH_SIZE) {
        // 添加块编号(防丢包)
        tx_buf[0] = 0xAA; 
        tx_buf[1] = (i / BATCH_SIZE) & 0xFF; // 块序号
        
        // 填充数据
        for(int j=0; j<BATCH_SIZE && (i+j)<len; j++) {
            tx_buf[2+j*2] = data[i+j] >> 8;
            tx_buf[3+j*2] = data[i+j] & 0xFF;
        }
        
        // 流控发送
        HAL_UART_Transmit(&huart1, tx_buf, 2 + BATCH_SIZE*2, 100);
        
        // 等待接收端响应
        while(!rx_ready_flag) {
            HAL_Delay(1);
        }
        rx_ready_flag = 0;
    }
}

float bianlian=0;
float ture_dianya;
float ture_dianya_state;
float ture_fudu_state;
float ture_fudu=0.49;
float jingdu=1;
float jingdu_2=1000000;
float fudu=0;
uint8_t state_ut=3;
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef * huart, uint16_t Size)
{
//    if(huart->Instance == USART2)
//    {
//        if (Size <= 50)
//        {
//            HAL_UARTEx_ReceiveToIdle_DMA(&huart2, rac_buffer, 50); // 接收完毕后重启
//            HAL_UART_Transmit(&huart2, rac_buffer, Size, 0xffff);         // 将接收到的数据再发出
//            __HAL_DMA_DISABLE_IT(&hdma_usart2_rx, DMA_IT_HT);		   // 手动关闭DMA_IT_HT中断
//            memset(rac_buffer, 0, 50);							   // 清除接收缓存
//        }
//        else  // 接收数据长度大于BUFF_SIZE，错误处理
//        {
//            
//        }
//    }
		if(huart->Instance == USART1)
    {
        if (Size <= 50)
        {
            HAL_UARTEx_ReceiveToIdle_DMA(&huart1, rac_buffer, 50); // 接收完毕后重启
            if( rac_buffer[0] == '1')
						{
							rx_ready_flag=1;
						}
					  if(rac_buffer[0] == '0')
						{
							rx_ready_flag=0;
						}
						if(rac_buffer[0] == '3')
						{
							rx_ready_flag=3;
						}if(rac_buffer[0] == '4')
						{
							rx_ready_flag=4;
						}
            __HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);		   // 手动关闭DMA_IT_HT中断
            memset(rac_buffer, 0, 50);							   // 清除接收缓存
        }
        else  // 接收数据长度大于BUFF_SIZE，错误处理
        {
            
        }
    }
		if(huart->Instance == UART4)
    {
        if (Size <= 50)
        {
            HAL_UARTEx_ReceiveToIdle_DMA(&huart4, rac_buffer_4, 50); // 接收完毕后重启
					switch(rac_buffer_4[0])
					{
						case 'g':
							state_ut=0;
						  
							break;
						case 'h':
							state_ut=1;
						  break;
						case '1':
							state_ut=2;
						  break;
						case '0':
							state_ut=13;
						  break;
						case '3':
							state_ut=5;
						  break;
						case '4':
							state_ut=3;
						  break;
						case 'm':
							state_ut=9;
						  break;
						case 'n':
							state_ut=3;
						  break;
					}
					switch(state_ut)
					{
						
						case 0:{
							
					switch(rac_buffer_4[0])
					{

						case '5':
							
							bianlian=bianlian+1*jingdu_2;
							jingdu_2/=10;
							break;
						case '6':
							bianlian=bianlian+2*jingdu_2;
							jingdu_2/=10;
							break;
						case '7':
							bianlian=bianlian+3*jingdu_2;
							jingdu_2/=10;
							break;
						case '8':
							bianlian=bianlian+4*jingdu_2;
							jingdu_2/=10;
							break;
						case '9':
							bianlian=bianlian+5*jingdu_2;
							jingdu_2/=10;
							break;
						case 'a':
							bianlian=bianlian+6*jingdu_2;
							jingdu_2/=10;
							break;
						case 'b':
							bianlian=bianlian+7*jingdu_2;
							jingdu_2/=10;
							break;
						case 'c':
							bianlian=bianlian+8*jingdu_2;
							jingdu_2/=10;
							break;
						case 'd':
							bianlian=bianlian+9*jingdu_2;
							jingdu_2/=10;
							break;
						case 'e':
							bianlian=bianlian+0*jingdu_2;
							jingdu_2/=10;
							break;
						case 'j':
							ture_dianya=bianlian;
						  jingdu_2=1000000;
						  bianlian=0;
						  state_ut=6;
						  sprintf(show,"t0.txt=\"%.2f\"\xff\xff\xff",ture_dianya);
	            HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
						  ture_dianya_state=1;
						  
							break;
						case 'f':
							jingdu=0.1;
							break;
					}
					break;
				}
						
						case 1:
						{
							switch(rac_buffer_4[0])
							{
								case '5':
							bianlian=bianlian+1*jingdu;
							jingdu/=10;
							break;
						case '6':
							bianlian=bianlian+2*jingdu;
							jingdu/=10;
							break;
						case '7':
							bianlian=bianlian+3*jingdu;
							jingdu/=10;
							break;
						case '8':
							bianlian=bianlian+4*jingdu;
							jingdu/=10;
							break;
						case '9':
							bianlian=bianlian+5*jingdu;
							jingdu/=10;
							break;
						case 'a':
							bianlian=bianlian+6*jingdu;
							jingdu/=10;
							break;
						case 'b':
							bianlian=bianlian+7*jingdu;
							jingdu/=10;
							break;
						case 'c':
							bianlian=bianlian+8*jingdu;
							jingdu/=10;
							break;
						case 'd':
							bianlian=bianlian+9*jingdu;
							jingdu/=10;
							break;
						case 'e':
							bianlian=bianlian+0*jingdu;
							jingdu/=10;
							break;
						case 'f':
//							jingdu=0.1;
							break;
						case 'k':
							ture_fudu=bianlian;
						  jingdu=1;
						  bianlian=0;
						state_ut=7;
						ture_fudu_state=1;
						sprintf(show,"t0.txt=\"%.2f\"\xff\xff\xff",ture_fudu);
	            HAL_UART_Transmit(&huart4,(uint8_t *)show,strlen(show),500);
							break;
							}
							
							break;
						}
					}
          
					  
            __HAL_DMA_DISABLE_IT(&hdma_uart4_rx, DMA_IT_HT);		   // 手动关闭DMA_IT_HT中断
            memset(rac_buffer_4, 0, 50);							   // 清除接收缓存
        }
        else  // 接收数据长度大于BUFF_SIZE，错误处理
        {
            
        }
    }
}

void HAL_UART_IdleCpltCallback(UART_HandleTypeDef *huart)
{
	
}
//uint32_t timestampA = 0, timestampB = 0;
float cap_value_1,cap_value_2,cap_xaingwei;
int j,o;
float my_tim5=200.0f/200000000.0f;
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
	
	if(htim -> Instance == TIM5)
	{
//		if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
//	  {
//			cap_value_1=HAL_TIM_ReadCapturedValue(&htim5,TIM_CHANNEL_1);
//		  cap_value_1=my_tim5*cap_value_1;
//			j++;
//		}
		if(htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2)
	  {
			TIM5 ->CNT =0;
			cap_value_2=HAL_TIM_ReadCapturedValue(&htim5,TIM_CHANNEL_2);
			cap_value_2 = my_tim5 * cap_value_2;
			j--; 
			
		}
		if(j==0)
		{
			cap_xaingwei=fabs(cap_value_1-cap_value_2);
			cap_xaingwei=(cap_xaingwei/10000)*360;
			j=0;
			//TIM5 ->CNT =0;
			
		}
		if(j>=2 || j<=(-2))
		{
			j=0;
			//TIM5 ->CNT =0;
			
		}
	}
}


























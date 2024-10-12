#include "adc.h"
#include "globalval.h"
#include <math.h>


#define NUMOFADCCHN 8
#define NUMOFADCBUF 64
//---------------------------全局变量----------------------------------------------	 
u16 uADCvalue[NUMOFADCCHN*NUMOFADCBUF];
adc gadc(uADCvalue,NUMOFADCCHN*NUMOFADCBUF); 
adc * padc=&gadc;
u32 AD_channel[8];
//s16 temperature;
#ifdef __cplusplus
 extern "C" {
#endif


	 
//---------------------------GD32F105 usart硬件相关配置----------------------------------------------	 
void adc_gpio_config(void)
{
	rcu_periph_clock_enable(RCU_ADC0);
	rcu_periph_clock_enable(RCU_GPIOA);
	rcu_periph_clock_enable(RCU_GPIOB);
	rcu_periph_clock_enable(RCU_GPIOC);
  gpio_init(GPIOA,GPIO_MODE_AIN,GPIO_OSPEED_50MHZ,GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3);
	gpio_init(GPIOB,GPIO_MODE_AIN,GPIO_OSPEED_50MHZ,GPIO_PIN_1);
	gpio_init(GPIOC,GPIO_MODE_AIN,GPIO_OSPEED_50MHZ,GPIO_PIN_4|GPIO_PIN_5);

	 rcu_periph_clock_enable(RCU_DMA0);
	 rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV6 );//ADC时钟最大为14M,从APB2取得，因此对APB2 6分频，时钟为12M
}		 





void adc_config(void)
{
	 adc_deinit(ADC0);//reset ADC 
	 adc_mode_config(ADC_MODE_FREE);//ADC mode config
	 adc_special_function_config(ADC0, ADC_CONTINUOUS_MODE, DISABLE);// ADC contineous function DISABLE 单次模式
	 adc_special_function_config(ADC0, ADC_SCAN_MODE, ENABLE);// ADC scan mode ENABLE 多通道扫描
	 adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);//ADC data alignment config 右对齐
	 adc_channel_length_config(ADC0, ADC_REGULAR_CHANNEL, 8); //ADC channel length config 共8个通道
	
	 /* ADC regular channel config */
	 adc_regular_channel_config(ADC0, 0, ADC_CHANNEL_0,ADC_SAMPLETIME_13POINT5);
	 adc_regular_channel_config(ADC0, 1, ADC_CHANNEL_1,ADC_SAMPLETIME_13POINT5);
	 adc_regular_channel_config(ADC0, 2, ADC_CHANNEL_2,ADC_SAMPLETIME_13POINT5);
	 adc_regular_channel_config(ADC0, 3, ADC_CHANNEL_3,ADC_SAMPLETIME_13POINT5);
	 adc_regular_channel_config(ADC0, 4, ADC_CHANNEL_14,ADC_SAMPLETIME_13POINT5);
	 adc_regular_channel_config(ADC0, 5, ADC_CHANNEL_15,ADC_SAMPLETIME_13POINT5);
	 adc_regular_channel_config(ADC0, 6, ADC_CHANNEL_9,ADC_SAMPLETIME_13POINT5);
	 adc_regular_channel_config(ADC0, 7, ADC_CHANNEL_17,ADC_SAMPLETIME_239POINT5);
	 
	 /* ADC trigger config */
    adc_external_trigger_source_config(ADC0, ADC_REGULAR_CHANNEL, ADC0_1_2_EXTTRIG_REGULAR_NONE);
    adc_external_trigger_config(ADC0, ADC_REGULAR_CHANNEL, ENABLE);
	
	 /* enable ADC interface */
    adc_enable(ADC0);
    //delay_1ms(1);
	
	 /* ADC DMA function enable */
    adc_dma_mode_enable(ADC0);
    /* ADC software trigger enable */
    adc_software_trigger_enable(ADC0, ADC_REGULAR_CHANNEL);
	
}

void dma_config(uint16_t * adc_value,uint16_t data_size)
{
    /* ADC_DMA_channel configuration */
    dma_parameter_struct dma_data_parameter;
    
    /* ADC DMA_channel configuration */
    dma_deinit(DMA0, DMA_CH0);
    
    /* initialize DMA single data mode */
    dma_data_parameter.periph_addr  = (uint32_t)(&ADC_RDATA(ADC0));
    dma_data_parameter.periph_inc   = DMA_PERIPH_INCREASE_DISABLE;
    dma_data_parameter.memory_addr  = (uint32_t)adc_value;//数据存放的所在内存地址
    dma_data_parameter.memory_inc   = DMA_MEMORY_INCREASE_ENABLE;
    dma_data_parameter.periph_width = DMA_PERIPHERAL_WIDTH_16BIT;
    dma_data_parameter.memory_width = DMA_MEMORY_WIDTH_16BIT;  
    dma_data_parameter.direction    = DMA_PERIPHERAL_TO_MEMORY;
    dma_data_parameter.number       = data_size;//缓冲空间大小，要在DMA未启动前设置
    dma_data_parameter.priority     = DMA_PRIORITY_HIGH;
    dma_init(DMA0, DMA_CH0, &dma_data_parameter);
    dma_circulation_enable(DMA0, DMA_CH0);
  
    /* enable DMA channel */
    dma_channel_enable(DMA0, DMA_CH0);
}


	 
	 
#ifdef __cplusplus
}
#endif



adc::adc(uint16_t * adc_value,uint16_t data_size)
{
	adc_gpio_config();
	dma_config( adc_value,data_size);
	adc_config();
	m_adc_value=adc_value;
	m_data_size=data_size;
	//m_enableflag=0;
}




void adc::reInit(void)
{
	adc_gpio_config();
	dma_config( m_adc_value,m_data_size);
	adc_config();
}


void adc:: startADC(void)
{
	 adc_software_trigger_enable(ADC0, ADC_REGULAR_CHANNEL);
}

extern u8 gtaskdetect2;
void adc::ReadADResult(void)
{u8 i,k;
 u32 result=0;	
  
	 
	 gtaskdetect2=0;

	for(k=0;k<NUMOFADCCHN-1;k++)
	   {
	     for(i=0;i<NUMOFADCBUF;i++)
	     {
				   result+=uADCvalue[i*NUMOFADCCHN+k];
			 }
			 
			 AD_channel[k]=result;
			    result=0;
			 
			 if(k==6)
														{
															
															float ftmp;//,ln,A;
													
															 ftmp=(float)3.38* AD_channel[k]/4096/64;		
                                                 ftmp=(float)log(0.47*ftmp/(3.38-ftmp));//0.47  上拉电阻为4.7K,温度传感器基准电阻为10K 4700/10000=0.47
	                                             ftmp=(float)298.15*ftmp/3950;
                                                 ftmp=(float)(25-273.15*ftmp)/(ftmp+1);
															
															    if(ftmp>-30)
																	{
																		*((s16 *)(&gpSysData[ENV_TEMP]))=ftmp*100;
																	}
																	else
																	{
																		*((s16 *)(&gpSysData[ENV_TEMP]))=2500;
																	}
														}								
			 
			 
			 
		 }
		 
		 
		 
		 
		 
		 
		  startADC() ;
	
	
	
}




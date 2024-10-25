#include "globalval.h"

/*
#ifdef __cplusplus
 extern "C" {
#endif

volatile unsigned int ulHighFrequencyTimerTicks = 0UL;

u32 gcount=0;
void TIM2_IRQHandler(void)	 //定时5ms
{

	 if ( TIM_GetITStatus(TIM2 , TIM_IT_Update) != RESET )
	 {
		  TIM_ClearITPendingBit(TIM2 , TIM_FLAG_Update); //定时1s
				;
				 //ulHighFrequencyTimerTicks++;
				 gcount++;
			  JinGuiOnLineCount();
			  JinGuiOutLineCheckCount();
			  DownOnTicK();
	 }
}

#ifdef __cplusplus
}
#endif


void TIM2_Init(void)//1ms中断一次
{
   TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
   NVIC_InitTypeDef NVIC_InitStructure;
	 SystemInit();
	  RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE);
   NVIC_InitStructure.NVIC_IRQChannel=TIM2_IRQn;
   NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=0;
   NVIC_InitStructure.NVIC_IRQChannelSubPriority=0;
   NVIC_InitStructure.NVIC_IRQChannelCmd=ENABLE;
   NVIC_Init(&NVIC_InitStructure);
	   //基础设置，时基和比较输出设置，由于这里只需定时，所以不用OC比较输出
		//RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE);
		//TIM_OCInitTypeDef TIM_OCInitStructure;
		//reset TIM2
		TIM_DeInit(TIM2);
		//a period is 10000 times
		TIM_TimeBaseStructure.TIM_Period=(10000-1); //1000为1ms进一次中断，2000为2ms进一次中断
		//
		TIM_TimeBaseStructure.TIM_Prescaler=7200;//division number   is 7200
		//set clock division
		TIM_TimeBaseStructure.TIM_ClockDivision=TIM_CKD_DIV1; //or TIM_CKD_DIV2 or TIM_CKD_DIV4
		//count up
		TIM_TimeBaseStructure.TIM_CounterMode=TIM_CounterMode_Up;

		TIM_TimeBaseInit(TIM2,&TIM_TimeBaseStructure);
	  //clear the TIM2 overflow interrupt flag
	  TIM_ClearFlag(TIM2,TIM_FLAG_Update);
	  //TIM2 overflow interrupt enable
	  TIM_ITConfig(TIM2,TIM_IT_Update,ENABLE);
	  //enable TIM2

	  TIM_Cmd(TIM2,ENABLE);
 }
*/

u16 gtimeCount100ms = 0;
u32 gtimeCount1s = 0;

#ifdef __cplusplus
extern "C"
{
#endif

	void BattCoManageDealy(void) // 处理电池共管的延迟标志位
	{
		u16 *lu16p_BusV = ((u16 *)pModuledata->GetDataAddr(VOLTAGE)); // 母线电压
		u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC);	  // 电池电压
		s16 *BattI = (s16 *)pModuledata->GetDataAddr(CURRENT_AC);	  // 电池电流

		if (gu16_DownTime > 0 && DownFlag == 1)
		{
			gu16_DownTime--;
		}
		if(Overtime>0 &&OverLimt_Flag==1)	//超限流5S后则认为超限流  避免误判
		{
			Overtime--;
		}
		else if(OverLimt_Flag==0)
		{
			Overtime=5;		
		}
		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = gbattco.Deal_OnlineFun(j_num);
			if (i == 0xFF)
			{
				continue;
			}

			if (BattV[DCbuf[i]] * 10 >= gDCDC_para[i].BatMax_V - 200 && BattI[DCbuf[i]] < 100 && Soc_Delay[i] > 0) // 维持满电状态30S
			{
				Soc_Delay[i]--;
			}
		}

		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = gbattco.Deal_OnlineFun(j_num);
			if (i == 0xFF)
			{
				continue;
			}
			if ((lu16p_BusV[DCbuf[i]] * 10 > gCoBattPara.TurnCharge_BusV) && Recover_Time > 0) // 母线电压大于母排下限值
			{
				Recover_Time--;
				break;
			}
		}

		if (Downtime > 0 && Act_Flag == 0 && gCoBattPara.pb_onff == 0 && gAcFlag == 0 && ACRunMode != SpikeMode && ACRunMode != PeakMode) // 无铅酸 无核容、无市电、非尖高峰的时候再--
		{
			Downtime--;
			if (Downtime > 1800)
			{
				Downtime = 1800;
			}
		}

		if (gu16_E2Ptime > 0) // 每6分钟保持参数到EEPROM
		{
			gu16_E2Ptime--;
			if (gu16_E2Ptime > 360)
			{
				gu16_E2Ptime = 360;
			}
		}
		if (gCoBattPara.Nuclear_onff == 1 && ShutDownFlag == 0 && gchargeStatus != 1 && pModule->m_batdcCount > 0) // 打开开关核容,有市电，周期才计数, 不是CL状态
		{
			if (Act_Flag == 0 && Manual_Nu == 0)
			{
				gCoBattPara.Nu_Time--; // 核容周期
			}

			if (gCoBattPara.Nu_Time < 1)
			{
				// gCoBattPara.Nu_Time=1;
				Act_Flag = 1;
			}
			else if (gCoBattPara.Nu_Time > 1)
			{
				Act_Flag = 0;
				gu8_Act_AllowFlag = 0;
			}
		}
		else if (gCoBattPara.Nuclear_onff == 0)
		{
			Act_Flag = 0;
			gCoBattPara.Nu_Time = gCoBattPara.Nuclear_T * 3600;
		}

		if (Act_Flag == 1)
		{
			if (gCoBattPara.DisCharge_Mode != 2 && gCoBattPara.DisCharge_Mode != 3) // 共放
			{
				for (u8 i = 0; i < DCDC_NUM; i++)
				{
					if (gu8_Itime[i] > 0)
					{
						gu8_Itime[i]--;
					}
				}
			}
			else // 优先级放电
			{
				for (u8 i = 0; i < DCDC_NUM; i++)
				{
					if (gCoBattPara.gCoBattId[i].DisCharge_priority == DisChargePri_Now && gu8_Itime[i] > 0)
					{
						gu8_Itime[i]--;
					}
				}
			}
		}
	}
	void TIMER1_IRQHandler(void)
	{

		if (timer_interrupt_flag_get(TIMER1, TIMER_INT_FLAG_UP) == SET)
		{
			timer_interrupt_flag_clear(TIMER1, TIMER_INT_FLAG_UP);
			gtimeCount100ms++;
			if (gtimeCount100ms == 6000)
				gtimeCount100ms = 0;
			if (gtimeCount100ms % 10 == 0)
			{
				BattCoManageDealy();
				Swtmr1_Callback(NULL);
				gtimeCount1s++;
			}
			Swtmr2_Callback(NULL);
		}
	}

#ifdef __cplusplus
}
#endif

// void TIM0_Init(void)        //高级定时器
//{
//
//
//         /* 初始化GPIO */
//     rcu_periph_clock_enable(RCU_GPIOE);
//     rcu_periph_clock_enable(RCU_AF);

//    /* PWM输出管脚为复用推挽模式 */
//    gpio_init(GPIOE, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_13);
//    gpio_init(GPIOE, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_14);
//        gpio_pin_remap_config(GPIO_TIMER0_FULL_REMAP, ENABLE);
//
//         timer_oc_parameter_struct timer_ocintpara;
//         timer_parameter_struct timer0_parameter;
//         rcu_periph_clock_enable(RCU_TIMER0);//开启定时器时钟
//
//                timer_deinit(TIMER0);//复位定时器
//
//          timer_struct_para_init(&timer0_parameter);
//          timer0_parameter.prescaler         =72-1;  // 预分频：72MHz 72000000hz
//    timer0_parameter.alignedmode       = TIMER_COUNTER_EDGE;  // 边沿对齐计数
//    timer0_parameter.counterdirection  = TIMER_COUNTER_UP;  // 向上计数
//    timer0_parameter.period            = (2000 - 1);  // 周期：   500hz  0.002s
//    //timer0_parameter.repetitioncounter = 0;  // 重复计数器，
//                timer_init(TIMER0, &timer0_parameter);
//

//          timer_ocintpara.outputstate  = TIMER_CCX_ENABLE;  // 使能输出比较
//    timer_ocintpara.ocpolarity   = TIMER_OC_POLARITY_HIGH;  // 输出极性为高，即高电平有效
//    timer_ocintpara.ocidlestate  = TIMER_OC_IDLE_STATE_LOW;  // 空闲电平低
//
//    timer_channel_output_config(TIMER0, TIMER_CH_2, &timer_ocintpara);//选择通道2
//                timer_channel_output_config(TIMER0, TIMER_CH_3, &timer_ocintpara);//选择通道3
//
//
//
//    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_2,600);  // 设置输出比较值     30%占空比
//                 timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_3,500);  // 设置输出比较值     25%占空比
//
//    timer_channel_output_mode_config(TIMER0, TIMER_CH_2, TIMER_OC_MODE_PWM0);  // 设置为PWM模式0
//                 timer_channel_output_mode_config(TIMER0, TIMER_CH_3, TIMER_OC_MODE_PWM0);//设置通道3  PWM模式0
//
//    timer_channel_output_shadow_config(TIMER0, TIMER_CH_2, TIMER_OC_SHADOW_DISABLE);  // 关闭输出比较影子
//                timer_channel_output_shadow_config(TIMER3, TIMER_CH_3, TIMER_OC_SHADOW_DISABLE);
//
//    timer_primary_output_config(TIMER0, ENABLE);  // 使能所有通道

//    timer_auto_reload_shadow_enable(TIMER0);  // 使能自动重装载影子   使能TIMERx_CAR寄存器的影子寄存器
//    timer_enable(TIMER0);  // 使能定时器
//
//}

void TIM1_Init(void)
{
	timer_parameter_struct timer_parameter;

	timer_deinit(TIMER1);

	rcu_periph_clock_enable(RCU_TIMER1);

	timer_struct_para_init(&timer_parameter);
	timer_parameter.prescaler = 7200;
	timer_parameter.alignedmode = TIMER_COUNTER_EDGE;
	timer_parameter.counterdirection = TIMER_COUNTER_UP;
	timer_parameter.period = (1000 - 1);
	timer_parameter.clockdivision = TIMER_CKDIV_DIV1;

	timer_init(TIMER1, &timer_parameter);
	timer_interrupt_flag_clear(TIMER1, TIMER_INT_FLAG_UP);

	nvic_irq_enable(TIMER1_IRQn, 3, 0);

	timer_interrupt_enable(TIMER1, TIMER_INT_UP);

	timer_enable(TIMER1);
}

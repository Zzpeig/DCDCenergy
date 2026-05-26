#include "globalval.h"
#include "LiBattery.h"

extern u8 LiBWarnFlag;
//extern u8 circmd;
extern u8 gtaskdetect1;
extern u8 batttestcount;
extern u16 battdeletectcount;
extern u16 gscreensleep;
extern u8 gled2onoff;
extern u8 ghadBattFlagStatus;
extern uTIME gTimer;
extern u8 AHUTimeOut;
extern u8 check_charge_flag1;
extern u8 check_charge_flag2;
extern u8 check_model_flag2;
extern u8 save_day_record_flag;
extern u8 oneminuteflag;
extern u8 sy_save_flag;
//extern u32 OnlineLiBatt;
extern u8 OnlineLiBattCounter[BatteryPack_Max];
extern u8 offsetChangeFlag;
extern u8 char_error_flag;
extern s8 gmoduleTPdeay;
extern s8 gmoduleTPdeay2;
extern u8 saveDayProfitSu;
extern u8 saveMonProfitSu;
// u8 aa[]={1,2,3,4,5,6};
// u32 gtest1=0;
u16 Times_1s = 0;
u8 force_bms = 1;					   // 强制进入BMS计时
u16 count_num = 1, save_count_num = 1; // 关于收益计时
u16 PowerIN_Timer = 0;				   // 充电/不充不放模式下的停电来电后的计时
u8 vol_setCount = 0;				   // 电压设置计时

void Swtmr1_Callback(void *parameter)
{
	static u8 startdelay = 50;
	Times_1s++;

	gtaskdetect1 = 0;
	// gtest1++;
	if (startdelay > 0)
		startdelay--;
	if (startdelay == 0)
	{
		genableTimeFlag = 1;
	}

	if (genableTimeCount > 0)
		genableTimeCount--; // 开机十秒内不读取AD值

	if ((gbattDownMod == 2) && (ModuleOnlineMessage[1] == 0)) // 模块数在线数为0
	{
		if (gbattDownCount > 0)
			gbattDownCount--;
	}
	else
	{
		gbattDownCount = gbattDownTime * 60;
	}

	if ((gbattDownMod == 1) && (gpAlarmbit->bit_BATTDOWN_ALARM == 1))
	{
		if (gbattDownDelay > 0)
			gbattDownDelay--;
	}

	pMonitor->ChargeConversionAndSleepOnSec();
	SpeakOnTick();

	if (gledtimer == 1)
	{
		gledtimer = 0;
	}
	else
	{
		gledtimer = 1;
	}

	if (ghadBattFlagStatus == 1)
	{
		if (batttestcount > 0)
		{
			batttestcount--;
		}
	}

	if (battdeletectcount > 0)
	{
		battdeletectcount--;
	}

	// gIO.setOnOff(WARN_LED);

	if (isUpDataTimeOut > 0)
	{
		isUpDataTimeOut--;
	}
	if (isUpDataTimeOut == 0)
	{

		ErrEscUpData(); // 清除标志位，释放分配的内存空间
	}

	if (gscreensleep > 0)
	{
		gscreensleep--;
	}

	if (gled2onoff > 0)
	{
		gled2onoff--;
	}

	DownElectronicOnTick();

	// pgh52c0->SaverUserEenergy();

	if (delayPassWord > 0)
		delayPassWord--;

	/////////////////////////////////////////////////////////////  错峰可调部分  /////////////////////////////////////////////////////
//	calc_TOT_SOC(); // 每秒计算一次SOC 更新一次负载电流

		updateRemainCap();// 每秒计算一次SOC 更新一次负载电流
	//		if(Times_1s % 20==0 && char_error_flag==1)		//市电停电
	//		{
	//
	//		}

//	// 部分周期指令更新
//	if (Times_1s % 30 == 0)
//	{
//		if (circmd > 0)
//			circmd = 0;
//		else
//			circmd = 1;
//	}

	// 动态电压下发间隔
	if (offsetChangeFlag == 0x10 && vol_setCount != 0)
	{
		vol_setCount++;
		if (vol_setCount % 10 == 0)
			vol_setCount = 0;
	}

	if (gmoduleTPdeay > 0)
	{
		gmoduleTPdeay--;
	}

	if (gmoduleTPdeay2 > 0)
	{
		gmoduleTPdeay2--;
	}
	// 锂电池在线电池检测
	// LiBattOnlineJudge();

	// 强制执行错峰逻辑
	if (force_bms % 5 == 0) // 30S强制进入一次BMS_TASK
	{
		check_model_flag2 = 1;
		force_bms = 1; // 重新计数
	}
	else
	{
		force_bms++;
	}

	// 充电 不充不放时停电后来点计时
	if (PowerIN_Timer >= 1) // 市电来电后被赋值为1 超过600（10分钟）清零
	{
		PowerIN_Timer++;
	}

	// 时段电量检测判断
	if (AHUTimeOut % 30 == 0) // 30s进入一次
	{
		u32 TaskTick = xTaskGetTickCount();
//		AHUsedJudge();			  // 判断时段电量是否用完
		if (char_error_flag == 1) // 市电停电计算总放电容量
			powerFailureCalDisAH(TaskTick);
		AHUTimeOut = 1; // 重新计数
	}
	else
	{
		AHUTimeOut++;
	}
	
	 //收益 if(gTimer.hour == 0 && gTimer.min == 0 && gTimer.sec == 1)
	if (((gTimer.hour == 23 && gTimer.min == 55 && gTimer.sec > 0)||
			(gTimer.hour == 23 && gTimer.min == 58 && gTimer.sec > 0)) && (save_day_record_flag == 0) && (saveDayProfitSu == 0 || saveMonProfitSu == 0)) // 新一天
	//if(gTimer.hour == 23 && gTimer.min == 58 && gTimer.sec == 1)
	{
		save_day_record_flag = 1;
		InDischarAH = 0;
	}
	
	if(saveDayProfitSu == 1 && gTimer.hour == 0 && gTimer.min == 0 && gTimer.sec > 0)
	{
		saveDayProfitSu = 0;		//新的一天需要保存
		
		if(saveMonProfitSu == 1)
			saveMonProfitSu = 0;		
	}

	if (count_num % 60 == 0)
	{
		oneminuteflag = 1; // 一分钟标志位
		count_num = 1;	   // 重新计时
	}
	else
	{
		count_num++;
	}

	if (save_count_num % 900 == 0)
	{
		sy_save_flag = 1;	// 15分钟保存一次收益
		save_count_num = 1; // 重新计时
	}
	else
	{
		save_count_num++;
	}
}

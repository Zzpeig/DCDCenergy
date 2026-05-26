#include "LiBattery.h"
#include "globalval.h"
#include "linkstack.h"
#include "monitor.h"
#include "h52c0.h"
#include <math.h>
#include <stdlib.h>
#include "BattCoManage.h"

#define  BATT_ONLINE_DELAT 200
#define BATTCOMM_SOI 0x7E
#define BATTCOMM_EOI 0x0D
#define BATTCOMM_VER 0x20
#define BATT_MAX_NUM BatteryPack_Max
#define BATTERY_START_ADDR 1
#define SINGLE_HEX_FRAME_LENGTH 250   //原来64


//Power_Monitoring_Para_Type Power_Monitoring_Para_Bat[BatteryPack_Max]; // 电池设置参数
Get_AD_Quantitative_Data_Type AD_Quan_Data[BatteryPack_Max];		   // 电池信息
//BMS_WARNandPROTECTION_t AlarmAndProtectionFlag[BatteryPack_Max];
SysCurState SysCurState_para;

//u32 OnlineLiBatt = 0;
u32 LiBatcomm = 0;							   // 标志那个电池已出通讯告警
u8 OnlineLiBattCounter[BatteryPack_Max] = {0}; // 32位对应32个电池,倒计时
u8 cir_num = 1;
u8 ydt1363_readOthers = 0;
u8 temp1 = 1, temp2 = 1; // 1号电池，第一条指令
u8 *bat_NO = &temp1;
u8 *cmd_NO = &temp2;

u8 cur_b = 0, cur_s = 0; // cur_b 大时段 cur_s 小时段

u8 pre_VolOffset = 0;
u8 model_check1, model_check2, model_check3, check_charge_flag1;
u8 check_model_flag2 = 1;
u8 Get_Data_Flag_01H = 1, Get_Data_Flag_92H = 1, SendFlag_92H = 1, SendFlag_01H = 1; // 获取BMS信息
u8 tick_tock;
u8 set_vbus_flag = 0, set_vbat_flag = 0, check_charge_flag2 = 0; // 设置电压的标志位
u8 Set_MOS_Num = 0;
u8 Set_Ibat_Numb = 0, Set_MOS_Type = 0;
u8 chksum_01H = 0, chksum_rev_01H;
u8 ChargeCoe = 15;		// 停电来电后按照0.15c来充电
u8 send_addr[33] = {0}; // 前32个为需要设置的地址，第33个为需要设置的个数 用于控制某一电池MOS管的开关以及电压电流设置


// 计算收益和发电量

u8 save_day_record_flag = 1; // 一天标志位
u8 Day_Record_Flag = 1;


// 突发指令使用
u8 Emerg_Flag = 0;

u8 LiBWarnFlag = 0;
u16 LiBMSWarnNums = 0; // 统计已经触发的锂电BMS告警与保护数  32*(16*5+16) = 3072(32组电池最多告警)
// 到达安全放电电量标志位  时段电量放完标志位
u8 SafePowerFlag = 0, AHUsedOutFlag = 0;

u32 InDischarAH = 0; // 刚进入时段时的总放


u16 v_dischar2 = 5350, v_dischar = 5350;
u16 chksum_rev2 = 0;
u16 chksum_bms = 0;
u16 command_data = 0;
//u16 TOT_SOC = 0, TOT_SOH = 0;

u8 AHUTimeOut = 1;

u16 CLR_Now = 0;

u8 battHasComm = 0;

u32 ydt1363_mouduleCommerr = 0;

s32 RealTimeBatcur = 0; // 统计实时电流
u16 Load_Current = 0;	// 负载电流
u16 UsedPowerAH = 0;
u32 OutDischarAH = 0;



u16 BattOnlineFLAG=0;	//电池在线标志
extern u8 char_error_flag;	// 判断是否时异常状态
extern u8 loadcur_flag;		// 更新负载电流标志位
extern u8 offsetChangeFlag; // 压差偏移改变标志位

extern u16 PHO_EXCESS_CHARGE_VOL;



extern float TOT_Spike_Cost;
extern float TOT_Peak_Cost;
extern float TOT_Normal_Cost;
extern float TOT_Trough_Cost;
extern u8 locatFlag_day;	 // 已保存的天数
extern u8 dayFullFlag;	 // 30日记满
extern u8 locatFlag_mon;	//已保存月份
extern u8 monFullFlag;		//12月记满
extern u32 TOT_PhoPower; // 光伏总发电量
extern u16 PowerIN_Timer;
extern SysProfit gMOnCal;
extern u8 saveDaySu;
extern u8 saveMonSu;
extern u16 Cur_BusV;
//==================================光伏多余电量对电池充电==============================//

// 置0 -> 退出光伏多余电量对电池充电
// 置1 -> 平时/尖峰/高峰  光伏多余电量对电池开启充电/增加充电系数
// 置2 -> 平时/尖峰/高峰  回退到上一步
// 置3 -> 平时/尖峰/高峰  保持现状
u8 Pho_ExcessPower_Charge_Flag = 0;
s8 Pho_ExcessPower_ChargeCur[32] = {0}; // 保存光伏充电系数
s8 Single_ChargeBat_Add = 0;			// 符合充电条件的电池地址 0：没有 其他：电池地址

linkstack HisRecord(10); // 保存充电系数历史记录

/**
 *	冒泡排序(小 大)
 *
 */
void Bubble_sort(u16 arr[], u8 size)
{
	u8 j, i;
	u16 tem;
	for (i = 0; i < size - 1; i++)
	{
		int count = 0;
		for (j = 0; j < size - 1 - i; j++)
		{
			if (arr[j] > arr[j + 1])
			{
				tem = arr[j];
				arr[j] = arr[j + 1];
				arr[j + 1] = tem;
				count = 1;
			}
		}
		if (count == 0)
			break;
	}
}



/**
 * @Brief		16进制转为u16 u32 Done_u16_data[32]为两字节处理结果 Done_u32_data[16]为4字节处理结果
 * @para		data:待处理的数据 len：数据长度 type：转换类型 1：u16 2：u32
 * @return
 * @sample usage
 */
u16 Done_u16_data[32] = {0}; // 根据协议，一帧数据不会超过64个字节
u32 Done_u32_data[16] = {0}; // 根据协议，一帧数据不会超过64个字节
u8 batt_rec_No = 0;
s8 HexToU16_U32(u8 *get_data, u8 type)
{
	u8 i = 0;
	u8 len = get_data[2]; // 原始数据长度
	u8 data[64] = {0};
	u8 batNO = get_data[0] - 0XD5;
	//	memset(Done_u16_data,0,sizeof(Done_u16_data));
	//	memset(Done_u32_data,0,sizeof(Done_u32_data));
	if (get_data[1] == 0x06 || get_data[1] == 0x10) // 对于设置指令的返回值不进行处理
	{
		return -1;
	}

	if (batNO >= 1 && batNO <= battID[2])
	{
		batt_rec_No = batNO;
	}
	else
	{
		return -1;
	}
	// 获取数据段
	for (u8 p = 3; p < len + 3; p++)
	{
		data[p - 3] = get_data[p];
	}

	if (len > 64 || len % 2 != 0 || len == 0)
		return -1; // 数据过长返回 数据为奇数返回 数据长度为0也返回

	if (type == EX_U16)
	{
		for (u8 j = 0; j < len; j += 2)
		{
			Done_u16_data[i] = data[j] << 8 | data[j + 1]; // 取两个字节
			i++;
		}
		return 0;
	}
	else if (type == EX_U32)
	{
		for (u8 k = 0; k < len; k += 4)
		{
			Done_u32_data[i] = data[k] << 24 | data[k + 1] << 16 | data[k + 2] << 8 | data[k + 3]; // 取四个字节
			i++;
		}
		return 0;
	}
	else
	{
		return -1;
	}
}
/**
 * @Brief  处理BMS的告警和保护信息
 * @para
 * @return
 * @sample usage
 */


/**
 * @Brief 切换时段
 * @para
 * @return
 * @sample usage
 */
u8 pre_mode_manual = 0, pre_clr_manual = 0, pre_stagger_mode = 0, pre_onlineBatNum = 0;
extern u8 calAHFlag;
extern u8 ModeSwitch_Flag;
extern u8 CurrentVGet_FLag;
extern Queue<u8> priorityThatWarning;
u32 currentCapacity = 0;



void Fun_Clear_Pho_ChargeCur()
{
	// Pho_ExcessPower_Charge_Flag = NORMAL_MODEL;
	for (u8 i = 0; i < 32; i++)
	{
		if (Pho_ExcessPower_ChargeCur[i] != 0)
			Pho_ExcessPower_ChargeCur[i] = 0;
	}

	while (HisRecord.GetCount() > 0)
	{
		HisRecord.pop();
	}
}

/*
	光伏有多余电量对电池充电 -> 筛选可以充电的电池组地址（0 <= 该组电池充电电流 < 最大充电电流（0.2C）） -> 增加充电电流
	筛选电池充电条件 ：1）电池在线 2）SOC最低，3）不存在过压告警和保护，4）0 <= 该组充电电流 < 最大充电电流， 5）无断路器告警（开关未断开）
	返回0 -> 没有符合条件的电池组
	返回>0 -> 存在符合条件的电池组
*/
s8 Fun_Get_AbleCharge_BatteryAdd()
{
	s8 setaddr = -1;
	if(battHasComm == 1)
	{
		u16 min_soc = 10000;

		for (u8 i = 0; i < battID[2]; i++)
		{
			// 电池组出现过压告警/保护 || SOC==100，清空充电电流
			if (OnlineLiBattCounter[i] > 0 &&
				((AD_Quan_Data[i].BattWarning & 0x0001) != 0 ||	  // 单体过压告警  单体过压保护
				 AD_Quan_Data[i].SOC == 10000))
				{
					if (Pho_ExcessPower_ChargeCur[i] != 0)
					{
						Pho_ExcessPower_ChargeCur[i] = 0;
					}
				}
			// 挑选符合条件的电池
			if (OnlineLiBattCounter[i]> 0 &&		// 电池在线
				AD_Quan_Data[i].SOC <= min_soc &&						// SOC最低
				AD_Quan_Data[i].SOC < 10000 &&							// 电池未充满
				(AD_Quan_Data[i].BattWarning & 0x0001) == 0 &&			// 单体过压告警	单体过压保护
				(Pho_ExcessPower_ChargeCur[i] < batt_cap * 20 / 100) && // 电池最大加12A
				(Pho_ExcessPower_ChargeCur[i] >= 0))
			{
				min_soc = AD_Quan_Data[i].SOC;
				setaddr = i + 1;
			}
		}
		return setaddr;
	}
	else
	{
		u8 i=0,j=0;
		for (i = 0; i < pModule->m_batdcCount; i++)
		{
			j = gbattco.Deal_OnlineFun(i);
			if (gCoBattPara.gCoBattId[j].Charge_priority == ChargePri_Now)
			{
				if((gCoBattPara.gCoBattId[j].Charge_LimitI < syspara_setting.UpLimit_Pho * (gCoBattPara.gCoBattId[j].BattEle /10 ))
								&& gCoBattPara.gCoBattId[j].Charge_LimitI < 10000)
				{
					setaddr = j;
					break;
				}
			}
		}
		
		return setaddr;
	}
}

/*设置平时 / 尖峰 / 高峰时段CLR_NOW   根据光伏情况 */
u16 Fun_Set_CLR_Now(void)
{
	static u8 change_flag = 1; // 调整动态系数标志位 标志为1 表示调整系数
	static s32 sec_pre = 0;	   // 存储上次调整动态系数的时间， 间隔一定时间后再继续调整
	u16 Active_CLR = 0;
	s32 sec_now = gTimer.hour * 60 * 60 + gTimer.min * 60 + gTimer.sec; // 当前时间

	//u16 PHO_EXCESS_CHARGE_VOL_Stable = gSetfloatV + 30; // 光伏稳定电压为浮充电压+0.3V
	u16 PHO_EXCESS_CHARGE_VOL_Stable = Cur_BusV+30; // 光伏稳定电压为浮充电压+0.3V
	if (pModule->m_scrCount == 0) // 不存在光伏模块
	{
		Pho_ExcessPower_Charge_Flag = NORMAL_MODEL; // NORMAL_MODEL 0	退出光伏多余电量对电池分组充电的状态
		Fun_Clear_Pho_ChargeCur();					// 清除充电系数历史记录

		return SysCurState_para.cur_typeAndclr.st_clr;
	}
	else // 存在光伏模块
	{
		if(capCalPara.ActualValue == 0)
		{
					if (sec_now > sec_pre && sec_now - sec_pre >= 15) // 每隔30s进入一次逻辑
					change_flag = 1;
				else if (sec_now <= sec_pre)
					sec_pre = sec_now;

				static s32 delay_check_time = 0; // 延迟检查时间

				if (change_flag == 1)
				{
					//================光伏开启电压 > 系统电压 -> 光伏不足====================//
					if ((*(pMonitor->m_psysV)) < PHO_EXCESS_CHARGE_VOL_Stable) // 54.3 > 系统电压
					{
						delay_check_time = sec_now; // 记录时间

						if (HisRecord.GetCount() > 0)
						{
							Pho_ExcessPower_Charge_Flag = RETURN_BACK;
							SysCurState_para.cur_typeAndclr.st_type = 1;

							HisRecord.pop(); // 出栈

							if (HisRecord.GetCount() > 0)
								HisRecord.GetTop(Pho_ExcessPower_ChargeCur); // 获取上一步的充电电流  获取上次32组电池的数据
						}

						if (HisRecord.GetCount() == 0)
						{
							Pho_ExcessPower_Charge_Flag = NORMAL_MODEL;
							Fun_Clear_Pho_ChargeCur(); // 清空充电电流和记录

							// 退出光伏 还原刚进入光伏时的情况
							if (SafePowerFlag == 1 || AHUsedOutFlag == 1)
							{
								SysCurState_para.cur_typeAndclr.st_type = 3;
							}
							else if (char_error_flag > 0)
							{
								SysCurState_para.cur_typeAndclr.st_type = 0;
							}
						}
					}

					//================光伏稳定电压 < 系统电压 -> 光伏充足====================//
					else if ((*(pMonitor->m_psysV)) > Cur_BusV + 50 && Cur_BusV > 0) // 光伏稳定电压 < 系统电压   RealTimeBatcur/100为实际锂电BUS电流
					{
						// Battery_Record_Type = Sufficient_PV;
						if (sec_now <= delay_check_time)
						{
							delay_check_time = 0;
						}

						if (sec_now - delay_check_time >= 120) // 光伏功率不足延迟120s充电
						{

							Pho_ExcessPower_Charge_Flag = INCREASE_CHARGE_CUR;
							SysCurState_para.cur_typeAndclr.st_type = 1;
							if(battHasComm == 0)
								gCoBattPara.Charge_Mode = 1;
							

							Single_ChargeBat_Add = Fun_Get_AbleCharge_BatteryAdd(); // 获取充电电池地址

							if (Single_ChargeBat_Add == -1) // 没有电池组满足条件
							{
								Pho_ExcessPower_Charge_Flag = KEEP_NOW_CUR;
							}
							else
							{
								if(battHasComm == 0)
									Single_ChargeBat_Add+=1;
								
								
								if (Pho_ExcessPower_ChargeCur[Single_ChargeBat_Add - 1] == 0) // 该地址电池第一次充，则先充1A，其余1A往上累加充
									Pho_ExcessPower_ChargeCur[Single_ChargeBat_Add - 1] = 2;  // 增加1A电流(BMS最低有效2A)
								else if (model_check1 == 1 || gCoBattPara.gCoBattId[Single_ChargeBat_Add - 1].Charge_LimitI/100 == Pho_ExcessPower_ChargeCur[Single_ChargeBat_Add - 1])
								{
									 Pho_ExcessPower_ChargeCur[Single_ChargeBat_Add - 1] += 1; // 增加1A电流
								}
								HisRecord.push(Pho_ExcessPower_ChargeCur); // 入栈  将当前32组电池的充电电流信息都进行了保存（这算一次入栈）
							}
						}
					}

					sec_pre = sec_now; // 保存此次修改Active_CLR时间点
					change_flag = 0;
				}
		}
		else
		{
			memset(&Pho_ExcessPower_ChargeCur,0,sizeof(Pho_ExcessPower_ChargeCur));		//清除光伏电流
		}
		

		return Active_CLR;
	}
}



u16 TD_Standby_DischarAh = 0;
void powerFailureCalDisAH(u8 tick)
{
	pMonitor->getBattDischageSOC(tick); // 计算铅酸总放
}



SysProfit GetProfit(u8 * curpage , u8 type) //存FLASH收益记录
{
	SysProfit Profit;
	s8 readAddr = 0;
	
	
	u8 position = 0,maxPage = 0,fullFlag = 0;
	u16 desAdress = 0;
	
	if(type == GET_DAY)
	{
		maxPage = 30;
		
		if(locatFlag_day < maxPage)
			position = locatFlag_day;
		
		desAdress = SYS_EarningsAndPower_DAYSTAR;
		fullFlag = dayFullFlag;
	}
	else if(type == GET_MON)
	{
		maxPage = 12;
		
		if(locatFlag_mon < maxPage)
			position = locatFlag_mon;
		
		desAdress = SYS_EarningsAndPower_MONSTAR;
		fullFlag = monFullFlag;
	}
	
	
	if(fullFlag == 0)
	{
		//控制最大页数
		*(curpage+1) = position;
		
		//控制当前页
		if (*curpage > position)
			*curpage = 1; 				
		if (*curpage <= 0)
			*curpage = position; 
		
		
		
		readAddr = position - *curpage;	
		if(readAddr < 0)
		{
			memset(&Profit,0,sizeof(Profit));
		}
		else
		{
		  pgh52c0->readI2C(desAdress + readAddr * 36, (u8 *)&Profit, 36); // 保存当时年
		}
		
	}
	else
	{
		if(type == GET_DAY)
			*(curpage+1) = maxPage;
		else if(type == GET_MON)
			*(curpage+1) = maxPage;
		
		if (*curpage > maxPage)
			*curpage = 1; 				
		if (*curpage == 0)
			*curpage = maxPage;
		
		readAddr = position - *curpage;	
		if(readAddr>=0)
		{
			pgh52c0->readI2C(desAdress + readAddr * 36, (u8 *)&Profit, 36); // 保存当时年
		}
		else
		{
			readAddr = readAddr + maxPage;
			pgh52c0->readI2C(desAdress + readAddr * 36, (u8 *)&Profit, 36); // 保存当时年
		}
	}
		
	return Profit;
}

/*
**	保存日电量和收益
*/
u8 save_day_record(u8 day, SysProfit profit)
{

	pgh52c0->writeI2C(SYS_EarningsAndPower_DAY, (u8 *)&day, 1); // 保存已记录的天数

	pgh52c0->writeI2C(SYS_EarningsAndPower_DAYSTAR + 0 + day * 36, (u8 *)&(profit.sy_year), 2); // 保存当时年
	pgh52c0->writeI2C(SYS_EarningsAndPower_DAYSTAR + 2 + day * 36, (u8 *)&(profit.sy_mon), 1);	// 保存当时月
	pgh52c0->writeI2C(SYS_EarningsAndPower_DAYSTAR + 3 + day * 36, (u8 *)&(profit.sy_day), 1);	// 保存当时日

	pgh52c0->writeI2C(SYS_EarningsAndPower_DAYSTAR + 4 + day * 36, (u8 *)&profit.sys_power, 12); // 保存日电量
	pgh52c0->writeI2C(SYS_EarningsAndPower_DAYSTAR + 16 + day * 36, (u8 *)&profit.sys_cost, 20); // 保存日收益
	return 1;
}


u8 get_day_record(u8 day, SysProfit* profit)
{
	pgh52c0->readI2C(SYS_EarningsAndPower_DAYSTAR + day * 36, (u8 *)profit,36); // 保存已记录的天数
	return 1;
}

/*
**	保存月电量和收益
*/
void save_mon_record(u8 mon, SysProfit profit)
{

	pgh52c0->writeI2C(SYS_EarningsAndPower_MON, (u8 *)&mon, 1); // 保存已记录的月份数

	pgh52c0->writeI2C(SYS_EarningsAndPower_MONSTAR + 0 + mon * 36, (u8 *)&(profit.sy_year), 2); // 保存当时的年
	pgh52c0->writeI2C(SYS_EarningsAndPower_MONSTAR + 2 + mon * 36, (u8 *)&(profit.sy_mon), 1);	// 保存当时的月
	pgh52c0->writeI2C(SYS_EarningsAndPower_MONSTAR + 3 + mon * 36, (u8 *)&(profit.sy_day), 1);	// 保存当时日

	pgh52c0->writeI2C(SYS_EarningsAndPower_MONSTAR + 4 + mon * 36, (u8 *)&(profit.sys_power), 12); // 保存月电量
	pgh52c0->writeI2C(SYS_EarningsAndPower_MONSTAR + 16 + mon * 36, (u8 *)&(profit.sys_cost), 20); // 保存月收益
}

u8 get_mon_record(u8 mon, SysProfit* profit)
{
	pgh52c0->readI2C(SYS_EarningsAndPower_MONSTAR + mon * 36, (u8 *)profit,36); // 保存已记录的天数
	return 1;
}

void get_dayAndmonth_numb()
{
	pgh52c0->readI2C(SYS_EarningsAndPower_DAY, (u8 *)&locatFlag_day, 1); // 保存已记录的天数
	pgh52c0->readI2C(SYS_EarningsAndPower_MON, (u8 *)&dayFullFlag, 1); // 保存已记录的天数
	
	pgh52c0->readI2C(SYS_EarningsAndPower_DAY, (u8 *)&locatFlag_day, 1); // 保存已记录的天数
	pgh52c0->readI2C(SYS_EarningsAndPower_MON, (u8 *)&dayFullFlag, 1); // 保存已记录的天数
}

float DayPowerIn[2], DayCostIn[5]; // 尖峰  高峰  平时  低谷  深谷  上一天开始时的日收益
float PhoPowerIn=0;

u8 oneminuteflag = 0, get_inpower_flag = 1, sy_save_flag = 0,saveDayProfitSu = 0,saveMonProfitSu = 0;
u16 bfone_busV[DCDC_NUM] = {0};
float ydtAvrgV[DCDC_NUM] = {0};		//用于将DCDC传的总充总放（AH->wh）进行单位换算
void GetUsedPower(void)
{
	u8 i=0,k=0;
	float avrgV[DCDC_NUM] = {0};
	float charge_wh_temp = 0, dischar_wh_temp = 0;
	static float charge_ah_temp[DCDC_NUM] = {0}, dischar_ah_temp[DCDC_NUM] = {0};
	static float phoModule_total_energy = 0;
	SysProfit Dayprofit,Tmpprofit;
	
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC); // 电池电压
	u8 *typedata = (u8 *)pModuledata->GetDataAddr(MODULETYPE);
	

	if (save_day_record_flag == 1) // 到达日记录时间点
	{
		save_day_record_flag = 0;

		if (Day_Record_Flag == 1) // 开机获取一次（只会进入一次）
		{
			//统计总放
			DayPowerIn[0] = TOT_Spike_Power + TOT_Peak_Power + TOT_Normal_Power + TOT_Trough_Power + TOT_DeepTrough_Power;
			//统计总充
			DayPowerIn[1] = TOT_Spike_CharPower + TOT_Peak_CharPower + TOT_Normal_CharPower + TOT_Trough_CharPower+ TOT_DeepTrough_CharPower;
			//统计光伏发电量
			PhoPowerIn = PhModule_Total_OutELectricity;
			
			DayCostIn[0] = TOT_Spike_Cost;
			DayCostIn[1] = TOT_Peak_Cost;
			DayCostIn[2] = TOT_Normal_Cost;
			DayCostIn[3] = TOT_Trough_Cost;
			DayCostIn[4] = TOT_DeepTrough_Cost;

			Day_Record_Flag = 2; // 跑循环
		}
		else if (Day_Record_Flag == 2)
		{
			float DayPower[3], DayCost[5], PowerTemp = 0;

			
			//累计一天总放
			PowerTemp = TOT_Spike_Power + TOT_Peak_Power + TOT_Normal_Power + TOT_Trough_Power + TOT_DeepTrough_Power;
			DayPower[0] = PowerTemp - DayPowerIn[0];
			
			PowerTemp = 0;
			
			//累计一天总充
			PowerTemp = TOT_Spike_CharPower + TOT_Peak_CharPower + TOT_Normal_CharPower + TOT_Trough_CharPower+ TOT_DeepTrough_CharPower;
			DayPower[1] = PowerTemp - DayPowerIn[1];
			
			//累计一天光伏发电量
			DayPower[2] = PhModule_Total_OutELectricity - PhoPowerIn;
			
			DayCost[0] = TOT_Spike_Cost - DayCostIn[0];
			DayCost[1] = TOT_Peak_Cost - DayCostIn[1];
			DayCost[2] = TOT_Normal_Cost - DayCostIn[2];
			DayCost[3] = TOT_Trough_Cost - DayCostIn[3];
			DayCost[4] = TOT_DeepTrough_Cost - DayCostIn[4];
			
			

			// 保存某天的收益和已存天数
			Dayprofit.sy_year = gTimer.year;
			Dayprofit.sy_mon = gTimer.mon;
			Dayprofit.sy_day = gTimer.day;		
			
			gMOnCal.sy_year = gTimer.year;
			gMOnCal.sy_mon = gTimer.mon;
			
			
			Dayprofit.sys_power[0] = DayPower[0];//电池总放电量
			Dayprofit.sys_power[1] = DayPower[1];//电池总充电量
			Dayprofit.sys_power[2] = DayPower[2];//光伏发电量	
			
			gMOnCal.sys_power[0] +=DayPower[0];//电池总放电量
			gMOnCal.sys_power[1] += DayPower[1];//电池总充电量
			gMOnCal.sys_power[2] += DayPower[2];//光伏发电量

			for (u8 i = 0; i < 5; i++)
			{
				Dayprofit.sys_cost[i] = DayCost[i];
				gMOnCal.sys_cost[i] += DayCost[i];
			}
			
			if(saveMonSu != gMOnCal.sy_mon)
			{
				if( (Is_Leap_Year(gTimer.year) == 1 && gTimer.mon == 2 && gTimer.day == mon_table[1]+1)
					|| gTimer.day == mon_table[gTimer.mon-1] )  
				{
					//闰年闰月
					save_mon_record(locatFlag_mon,gMOnCal);
					get_mon_record(locatFlag_mon,&Tmpprofit);					
					
					if(memcmp(&gMOnCal,&Tmpprofit,sizeof(SysProfit)) == 0)
					{
						saveMonProfitSu = 1;
						saveMonSu = gMOnCal.sy_mon;
						
						locatFlag_mon++;
						if (locatFlag_mon >= 12)
						{
							locatFlag_mon = 0;
							monFullFlag = 1;
						}
						pgh52c0->savePara(&locatFlag_mon);
					}
					else
					{
						saveMonProfitSu = 0;
					}	
				}
			}
			
			memset(&gMOnCal,0,sizeof(gMOnCal));  	//清空数据
			memset(&Tmpprofit,0,sizeof(Tmpprofit));  	//清空数据
			
			//两次保存
			if(saveDaySu != Dayprofit.sy_day)
			{
				save_day_record(locatFlag_day, Dayprofit);		// 保存昨天的数据	
				get_day_record(locatFlag_day,&Tmpprofit);
				
				if(memcmp(&Dayprofit,&Tmpprofit,sizeof(SysProfit)) == 0)
				{
					saveDayProfitSu = 1;//日收益保存成功
					saveDaySu = Dayprofit.sy_day;
					
					locatFlag_day++;
					if (locatFlag_day >= 30)
					{
						locatFlag_day = 0;
						dayFullFlag = 1;
					}
					pgh52c0->savePara(&locatFlag_day);

					DayPowerIn[0] = TOT_Spike_Power + TOT_Peak_Power + TOT_Normal_Power + TOT_Trough_Power + TOT_DeepTrough_Power;
					DayPowerIn[1] = TOT_Spike_CharPower + TOT_Peak_CharPower + TOT_Normal_CharPower + TOT_Trough_CharPower+ TOT_DeepTrough_CharPower;
					PhoPowerIn = PhModule_Total_OutELectricity; 
					
					DayCostIn[0] = TOT_Spike_Cost;
					DayCostIn[1] = TOT_Peak_Cost;
					DayCostIn[2] = TOT_Normal_Cost;
					DayCostIn[3] = TOT_Trough_Cost;
					DayCostIn[4] = TOT_DeepTrough_Cost;
				}
				else
				{
					saveDayProfitSu = 0;
				}
				
			}
			// WritePhoPowerGenerate();	//保存光伏发电量
		}
	}

	////////////   上面为 日 月记录保存    /////////////
		
	///////////    下面计算每分钟电量收益累加  /////////
	if (get_inpower_flag == 1) // 每分钟统计一次 、 开机进来一次
	{
	
		for (i = 0; i < pModule->m_pmoduleaddr[2]; i++)
		{
			if(typedata[i] == BATTDCDC)
			{
				for(k = 0; k < DCDC_NUM ; k++)
				{
					if(gCoBattPara.gCoBattId[k].DCDC_ChargeCAP !=0 && DCbuf[k] == i)
					{
						charge_ah_temp[k] = gCoBattPara.gCoBattId[k].DCDC_ChargeCAP;		//保存总放
						dischar_ah_temp[k] = gCoBattPara.gCoBattId[k].DCDC_DisChargeCAP;		//保存总放
						bfone_busV[k] = BattV[i];		//记录此时电池电压
						break;
					}
							
				}
			}
			else
				continue;
			}
		
		phoModule_total_energy = TOT_PhoPower; // 保存光伏模块发电量 一分钟后再用 TOT_PhoPower - phoModule_total_energy
		get_inpower_flag = 0;
	}
		
	if (oneminuteflag == 1)
	{

		float phoModule_kwh_oneMin = 0; 

		oneminuteflag = 0;
		get_inpower_flag = 1;


		for (i = 0; i < pModule->m_pmoduleaddr[2]; i++)
		{
			if(typedata[i] == BATTDCDC)
			{
				for(k = 0; k < DCDC_NUM ; k++)
				{
					if(gCoBattPara.gCoBattId[k].DCDC_ChargeCAP !=0 && DCbuf[k] == i)
					{	
						charge_ah_temp[k] = gCoBattPara.gCoBattId[k].DCDC_ChargeCAP  - charge_ah_temp[k];		//计算前后总充差  当前 - 一分钟前
						dischar_ah_temp[k] = gCoBattPara.gCoBattId[k].DCDC_DisChargeCAP  - dischar_ah_temp[k]; //计算前后总放差
						avrgV[k] = (BattV[i] + bfone_busV[k])/(2*100.0);		//计算前后电池电压的平均值		
						break;
					}	
				}
				
			}	
			else
				continue;
		}
		
		for(k = 0; k < DCDC_NUM ; k++)
		{
			charge_wh_temp += (charge_ah_temp[k] / 360.0 )* avrgV[k];
			dischar_wh_temp += (dischar_ah_temp[k] / 360.0)* avrgV[k];
			ydtAvrgV[k] = avrgV[k];
		}
		
		//单位转换 wh->kwh
		charge_wh_temp = charge_wh_temp / 1000.0;		
		dischar_wh_temp = dischar_wh_temp / 1000.0;
		
		
		
		memset(&charge_ah_temp,0,sizeof(charge_ah_temp));
		memset(&dischar_ah_temp,0,sizeof(dischar_ah_temp));
		memset(&avrgV,0,sizeof(avrgV));
		
		if (charge_wh_temp < 0 || dischar_wh_temp < 0 || (charge_wh_temp > 0.512) || (dischar_wh_temp > 0.512))
		{ // 结束时刻记录点电量比开始时刻少时直接返回；结束时刻记录点电量比开始时刻多太多时直接返回
			return;
		}

		bkp_data_write((bkp_data_register_enum)19, 0x5A5A);

		phoModule_kwh_oneMin = (TOT_PhoPower - phoModule_total_energy) / 1000; // 光伏模块1分钟发电量
		if (phoModule_kwh_oneMin < 0)
		{
			phoModule_kwh_oneMin = 0;
		}

		PhModule_Total_OutELectricity += phoModule_kwh_oneMin; // 光伏模块1分钟发电量累计到系统

		float TroughTime_Price = (float)eleRate[TroughMode] / 1000; // 元/kwh
		float PeakTime_Price = (float)eleRate[PeakMode] / 1000;
		float OrdinaryTime_Price = (float)eleRate[NormalMode] / 1000;
		float PinacleTime_Price = (float)eleRate[SpikeMode] / 1000;
		float DeepTroughTime_Price = (float)eleRate[DeepTroughMode] / 1000;

		if (SysCurState_para.cur_stagger == DeepTroughMode)
		{

			TOT_DeepTrough_Power +=  dischar_wh_temp; // 单位千瓦时 度
			
			TOT_DeepTrough_CharPower += charge_wh_temp;

			TOT_DeepTrough_Cost += (phoModule_kwh_oneMin - (charge_wh_temp - dischar_wh_temp)) * DeepTroughTime_Price;

			TOT_Pho_Cost += phoModule_kwh_oneMin * DeepTroughTime_Price;
		}
		else if (SysCurState_para.cur_stagger == TroughMode)
		{
			
			TOT_Trough_Power += dischar_wh_temp; // 单位千瓦时 度
			
			TOT_Trough_CharPower += charge_wh_temp;
			
			TOT_Trough_Cost += (phoModule_kwh_oneMin - (charge_wh_temp - dischar_wh_temp)) * TroughTime_Price;

			TOT_Pho_Cost += phoModule_kwh_oneMin * TroughTime_Price;
		}
		else if (SysCurState_para.cur_stagger == PeakMode)
		{
			TOT_Peak_Power += dischar_wh_temp; // 单位千瓦时 度
			
			TOT_Peak_CharPower += charge_wh_temp;
			
			TOT_Peak_Cost += (phoModule_kwh_oneMin - (charge_wh_temp - dischar_wh_temp)) * PeakTime_Price;

			TOT_Pho_Cost += phoModule_kwh_oneMin * PeakTime_Price;
		}
		else if (SysCurState_para.cur_stagger == NormalMode || SysCurState_para.cur_stagger == RUNNULL) // 模式为未定义时，电价为平时的电价
		{

			TOT_Normal_Power += dischar_wh_temp;
			
			TOT_Normal_CharPower += charge_wh_temp;

			TOT_Normal_Cost += (phoModule_kwh_oneMin - (charge_wh_temp - dischar_wh_temp)) * OrdinaryTime_Price;

			TOT_Pho_Cost += phoModule_kwh_oneMin * OrdinaryTime_Price;
		}
		else if (SysCurState_para.cur_stagger == SpikeMode)
		{

			TOT_Spike_Power += dischar_wh_temp;
			
			TOT_Spike_CharPower += charge_wh_temp;

			TOT_Spike_Cost += (phoModule_kwh_oneMin - (charge_wh_temp - dischar_wh_temp)) * PinacleTime_Price;

			TOT_Pho_Cost += phoModule_kwh_oneMin * PinacleTime_Price;
		}
	}
	
	if (sy_save_flag == 1)
	{
		// 15分钟保存电量和收益
		sy_save_flag = 0;
		pgh52c0->savePara(&TOT_DeepTrough_Power, 4);
		pgh52c0->savePara(&TOT_Trough_Power, 4);
		pgh52c0->savePara(&TOT_Peak_Power, 4);
		pgh52c0->savePara(&TOT_Normal_Power, 4);
		pgh52c0->savePara(&TOT_Spike_Power, 4);
		pgh52c0->savePara(&PhModule_Total_OutELectricity, 4);

		pgh52c0->savePara(&TOT_DeepTrough_CharPower, 4);
		pgh52c0->savePara(&TOT_Trough_CharPower, 4);
		pgh52c0->savePara(&TOT_Peak_CharPower, 4);
		pgh52c0->savePara(&TOT_Normal_CharPower, 4);
		pgh52c0->savePara(&TOT_Spike_CharPower, 4);

		pgh52c0->savePara(&TOT_DeepTrough_Cost, 4);
		pgh52c0->savePara(&TOT_Trough_Cost, 4);
		pgh52c0->savePara(&TOT_Peak_Cost, 4);
		pgh52c0->savePara(&TOT_Normal_Cost, 4);
		pgh52c0->savePara(&TOT_Spike_Cost, 4);
		pgh52c0->savePara(&TOT_Pho_Cost, 4);
		
		pgh52c0->savePara(&gMOnCal,36);
	}
}


s32 Last_loadcur = 0;
u16 calLoadTimes = 0;
u8 calAHFlag = 0;



extern s16 gs16_totalBatI;
void BMS_Task_manual()
{
	u16 Safe_Backchar_Power = RechargePower * 10;
	u32 vTaskTick = xTaskGetTickCount();

	if ((Emerg_Flag & Set_Ibat) != 0 || (Emerg_Flag & Set_CMos) != 0) // 是否有突发指令 设置充电电流和控制MOS管
	{
		check_model_flag2 = 0; // 存在突发指令,不进行电池运行模式检查
	}

	//首页充放电状态显示
	if (gs16_totalI < -2)
	{
		gcourrentWorkStatus = 3; // 放电
	}
	else 
	{
		if (gs16_totalI > 2)
		{
			gcourrentWorkStatus = 0; // 充电
		}
		else
		{
			gcourrentWorkStatus = 4; // 待机
		}
	}

	
		
		// 市电停电处理
		if (((gs16_totalBatI / 1000) < -5) && (SysCurState_para.cur_typeAndclr.st_type == 1 || SysCurState_para.cur_typeAndclr.st_type == 3)) // 充电/不充不放 && 放电电流大于 5A
		{
			if (PowerIN_Timer == 0) // 开始停电计时
			{
				PowerIN_Timer = 1;
			}
			else if (PowerIN_Timer / 60 >= 5) // 为模式转换提供过度(时段电量用完转不充不放，可能有放电电流且模式为3的情况)
			{
				PowerIN_Timer = 0;
				if ((RealTimeBatcur / 100) < -5)
				{
//					calAHFlag = 1;						 // 开始计算放电容量市电停电
					char_error_flag = 1;				 // 异常标准位置1
					pgh52c0->savePara(&char_error_flag); // 保存异常标志位
				}
			}
		}
		else
		{

			if (char_error_flag == 1) // 是否会与浮充均充冲突
			{
				if (RealTimeBatcur / 100 >= 0 && Total_SOC*10 >= Safe_Backchar_Power)
				{
					if (PowerIN_Timer == 0) // 开始计时
					{
						PowerIN_Timer = 1;
					}
					else if (PowerIN_Timer / 60 >= 10) // 清除char_error_flag 10分钟
					{
						PowerIN_Timer = 0;
						char_error_flag = 0; // 异常标准位置0
						AHUsedOutFlag = 0;
						TD_Standby_DischarAh = 0;

						pgh52c0->savePara(&char_error_flag); // 保存异常标志位
					}
				}
				else // 清除来电计时
				{
					PowerIN_Timer = 0;
				}
			}
			else
			{
				PowerIN_Timer = 0;
			}
		}

		if (char_error_flag > 0) // 充放电异常
		{
			SysCurState_para.cur_typeAndclr.st_type = 0; // 可充  停电后保证充电MOS管打开
		}

		if ((SysCurState_para.cur_typeAndclr.st_type == 2 && (SafePowerFlag == 1 || AHUsedOutFlag == 1))) // 放电状态下  达到安全电量 || 时段电量用完
		{
			SysCurState_para.cur_typeAndclr.st_type = 3;
		}

		GetUsedPower();	 // 计算收益
		Fun_Set_CLR_Now(); // 光伏逻辑
		
		
}

//void calc_TOT_SOC() 
//{
//	u32 soc1 = 0, soh1 = 0;
//	for (u8 i = 0; i < battID[1]; i++)
//	{
//		if (AD_Quan_Data[i].SOC != 0 && (AD_Quan_Data[i].SOC <= 10000) &&
//			AD_Quan_Data[i].SOH != 0 && (AD_Quan_Data[i].SOH <= 10000) && OnlineLiBattCounter[i] > 0) // 计算SOC，剔除SOC为0的、熔丝断开的、不在线的
//		{
//			soc1 += (AD_Quan_Data[i].SOC * AD_Quan_Data[i].SOH);
//			soh1 += (AD_Quan_Data[i].SOH);
//		}
//	}

//	RealTimeBatcur = gs16_totalI;

//	 if (soh1 == 0)
//    {
//        TOT_SOC = 0;    // 或标记为无效值（如0xFFFF）
//        TOT_SOH = 0;
//        return;
//    }

//	 // 4. 去掉冗余除法，直接计算（数学等价，更高效）
//    TOT_SOC = (u32)(soc1 / soh1);
//    TOT_SOH = soh1 / 100;

//    // 5. 钳位到合法范围（0~10000，对应0%~100%）
//    if (TOT_SOC > 10000) TOT_SOC = 10000;
//    if (TOT_SOH > 10000) TOT_SOH = 10000;
//	
////	原
////	soc1 = soc1 / 100;
////	TOT_SOH = soh1 / 100;
////	TOT_SOC = soc1 / TOT_SOH; // 9800   98%
//}

/*******************************************************************************************************************/
//电池容量绑定
//只要绑定的电池中无掉线，若不同则更新实际容量，保存BattEle
//只要绑定的电池中有掉线，则容量以双向DCDC实际容量为准
void BattCapBinding()
{
	
    // 遍历所有 DCDC 模块
    for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
    {
        u8 i = gbattco.Deal_OnlineFun(j_num);
		u8 bindcount=0;	//该双向DCDC绑定电池数
        u32 battcap = 0;
		u32 battsoc = 0; //总SOC 最后平均
        bool isBattOffline = true;

        // 遍历绑定的电池列表
        for (u8 k = 0; k < BINDNUM; k++)
        {
            u8 bindId = gCoBattPara.gCoBattId[i].BattbindID[k];

            // 绑定ID为0，跳过
            if (bindId == 0)
            {
                continue;
            }
			else
			{
				bindcount++;
			}
			//如果bindId全为0，会导致BattEle被赋值为0
			isBattOffline = false;
			
            // 电池离线，直接终止循环
            if (OnlineLiBattCounter[bindId - 1] == 0)
            {
                isBattOffline = true;
                break;
            }

            // 电池在线，累加容量
            battcap += AD_Quan_Data[bindId - 1].B_capacity;
			
			battsoc+= AD_Quan_Data[bindId - 1].SOC;
        }

        // 所有电池都在线 → 更新电量并保存
        if (!isBattOffline)
        {
            u16 newBattEle = battcap / 10;
            if (gCoBattPara.gCoBattId[i].BattEle != newBattEle)
            {
                gCoBattPara.gCoBattId[i].BattEle = newBattEle;
                SAVE_EEPROM(COMGPARA_START, Co_BattPara, gCoBattId[i].BattEle,&gCoBattPara.gCoBattId[i].BattEle, 2);
            }
        }
		
		// 所有电池都在线 → 更新SOC
        if (!isBattOffline)
		{
			u16 newBattSoc =battsoc /bindcount/10;//取平均SOC
			gCoBattPara.gCoBattId[i].Batt_SOC=newBattSoc;
		}
    }
}

//u32 totalBattdisCap = 0;
void SetBattWarning(void)
{
	   AlarmType WarnType[11]={ 
			                        BMS_ENV_OVERTEMP         ,BMS_ENV_LOWTEMP           ,MONOMER_OverVOL   ,
		                          MONOMER_LowVOL  ,TOTVOL_OverVOL  ,TOTVOL_LowVOL ,
		                          BATOFFLINE  ,BATOFFLINE    ,BATOFFLINE   ,  
		                          SOC         ,BATOFFLINE
		                        };
 AlarmBehavior Behavior[11]={ BROKEN    ,BROKEN      ,BROKEN    , 
	                            BROKEN     ,BROKEN     ,BROKEN     ,
	                            SHORT_CIRCUIT    ,OVER_DHG  ,OVER_CHG , 
	                            LOW_     ,VOLT_DIFF_OVER
                             };
		       u16 WarnCode[11]={ 
						                  ENVTEMP_TEMP_HIGH  ,ENVTEMP_TEMP_LOW ,BATT_CELL_VOLT_HIGH ,
					                    BATT_CELL_VOLT_LOW ,BATT_VOLT_HIGH   ,BATT_VOLT_LOW       ,
					                    BATT_SHORT         ,BATT_OVER_DHG    ,BATT_OVER_CHG       ,
					                    BATT_SOC_LOW       ,BATT_VOLT_DIFF_OVER
					                  };
			
			 for(u8 i=0;i<BatteryPack_Max;i++)
			{
				     for(u8 j=0;j<11;j++)  //环境温度，单体电压，总体电压，短路
						{
							   if((AD_Quan_Data[i].prBattWarning & WarnCode[j] ) == 0)
							{
							
								 if((AD_Quan_Data[i].BattWarning & WarnCode[j] ) == WarnCode[j])
								 {
									 
									   addAlarm(WarnType[j],i+1,Behavior[j]);
									   AD_Quan_Data[i].prBattWarning|= WarnCode[j] ;
									 
									
								 }
							} 
							else if((AD_Quan_Data[i].prBattWarning & WarnCode[j]) == WarnCode[j])
							{
								  if((AD_Quan_Data[i].BattWarning & WarnCode[j]) == 0)
								 {
									   minusAlarm(WarnType[j],i+1,Behavior[j]);
									   AD_Quan_Data[i].prBattWarning &= ~(WarnCode[j]);
									 
									
								 }
							}
							
						}
						
						
						 //电池温度高
							if((AD_Quan_Data[i].prBattWarning & BATT_TEMP_HIGH ) == 0)
							{
							
								 if(
									   ((AD_Quan_Data[i].BattWarning & BATT_DHG_TEMP_HIGH ) == BATT_DHG_TEMP_HIGH) || //电池放电温度高
							       ((AD_Quan_Data[i].BattWarning & BATT_CHG_TEMP_HIGH ) == BATT_CHG_TEMP_HIGH)  //电池充电温度高
							     )
								 
								 {
									 
									   addAlarm(Batt_OverTEMP,i+1,NO);
									   AD_Quan_Data[i].prBattWarning|= BATT_TEMP_HIGH ;
									 
									
								 }
							} 
							else if((AD_Quan_Data[i].prBattWarning & BATT_TEMP_HIGH) == BATT_TEMP_HIGH)
							{
								  if(
										     ((AD_Quan_Data[i].BattWarning & BATT_DHG_TEMP_HIGH) == 0) &&//
									       ((AD_Quan_Data[i].BattWarning & BATT_CHG_TEMP_HIGH) == 0) 
								    )
								 {
									   minusAlarm(Batt_OverTEMP,i+1,NO);
									   AD_Quan_Data[i].prBattWarning &= ~(BATT_TEMP_HIGH);
									 
									
								 }
							}
							
							
							 //电池温度低
							if((AD_Quan_Data[i].prBattWarning & BATT_TEMP_LOW ) == 0)
							{
							
								 if(
									   ((AD_Quan_Data[i].BattWarning & BATT_DHG_TEMP_LOW ) == BATT_DHG_TEMP_LOW) || //电池放电温度低
							       ((AD_Quan_Data[i].BattWarning & BATT_CHG_TEMP_LOW ) == BATT_CHG_TEMP_LOW)  //电池充电温度低
							     )
								 
								 {
									 
									   addAlarm(Batt_LowTEMP,i+1,NO);
									   AD_Quan_Data[i].prBattWarning|= BATT_TEMP_LOW ;
									 
									
								 }
							} 
							else if((AD_Quan_Data[i].prBattWarning & BATT_TEMP_LOW) == BATT_TEMP_LOW)
							{
								  if(
										     ((AD_Quan_Data[i].BattWarning & BATT_DHG_TEMP_LOW) == 0) &&//
									       ((AD_Quan_Data[i].BattWarning & BATT_CHG_TEMP_LOW) == 0) 
								    )
								 {
									   minusAlarm(Batt_LowTEMP,i+1,NO);
									   AD_Quan_Data[i].prBattWarning &= ~(BATT_TEMP_LOW);
									 
									
								 }
							}
			}
		
		
}





//计算ydt1363校验码
u16 CalChecksum(u8* asciiData, u16 dataLength) 
{
    u16 sum = 0;
    
    // 遍历每个十六进制字节 跳过SOI
    for (u16 i = 0; i < dataLength; i++) 
		{        
        sum += asciiData[i];	// ASCII字符累加
    }
    // 取反加1
    sum = ~sum + 1;
    
    return sum;
}

u8 AsciiToHex(u8 c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return 0;
}

static bool IsValidHexAscii(u8 c)
{
    return ((c >= '0' && c <= '9') || 
            (c >= 'A' && c <= 'F') || 
            (c >= 'a' && c <= 'f'));
}

u8 AsciiToByte(u8 high, u8 low)
{
    return (AsciiToHex(high) << 4) | AsciiToHex(low);
}

//将两字节数据交换高低字节
u16 swapTwoBytes(u16 value) 
{
    // 将低字节移到高字节位置，将高字节移到低字节位置
    return ((value & 0xFF) << 8) | ((value & 0xFF00) >> 8);
}

//计算ydt1363长度校验
u16 CalLength(u16 lenId)
{
    // 初始化总和为 0
    u8 sum = 0;
    // 提取 LENID 的每 4 位并相加
    for (u8 i = 0; i < 16; i += 4) {
        sum += (lenId >> i) & 0x0F;
    }
    // 计算模 16 的余数
    u8 remainder = sum % 16;
    // 对余数取反加 1
    u8 result = ~remainder + 1;
    // 组合 LCHKSUM 和 LENID 得到 LENGTH
    u16 length = (result << 12) | lenId;

    return length;
}

//HEX数据帧转为ASCII
void HexFrameToAscii(u8 *frame, u8 hexValue, u8* startPos) 
{
    u8 i = 2;
    u8 tmp;
		u8* output = &frame[*startPos];
    while (i--) {
        tmp = (hexValue >> (4 * i)) & 0x0F; // 提取高4位或低4位
        if (tmp < 10) {
            *output = tmp + '0'; // ASCII码0-9
        } else {
            *output = tmp + 'A' - 10; // ASCII码A-F
        }
        output++; // 移动指针到下一个位置
    }
		
		*startPos += 2;
}

u8 ydtSendData[30] = {0};
u16 cycleFrameNumber = 0;
//打包轮询指令 infoLength HEX字节数  info 16进制数据
s8 PackBattCmdPolling(u8 addr, u8 cid1, u8 cid2, u16 infoLength, const u8* info)
{
	#define SINGLE_ASCII_FRAME_LENGTH 128
	// 计算实际需要的帧长度
    u8 cidCount = ((cid1 == 0) ? 0 : 1) + ((cid2 == 0) ? 0 : 1);
    u16 requiredSize = 1 + 1 + 1 + cidCount + 2 + infoLength + 2 + 1;
    
		//最好保证满足一帧的最大长度
    if (requiredSize > SINGLE_ASCII_FRAME_LENGTH)
		{
        return -1; // 缓冲区过小
    }

    u8 pos = 0;
		
    // 起始字节SOI
		ydtSendData[pos++] = BATTCOMM_SOI;
    // 协议版本VER
		HexFrameToAscii(ydtSendData,BATTCOMM_VER,&pos);
		
    // 目标地址ADDR
		HexFrameToAscii(ydtSendData,addr,&pos);
    
    // 添加有效CID
    if (cid1 != 0) 
			HexFrameToAscii(ydtSendData,cid1,&pos);
		
    if (cid2 != 0) 
			HexFrameToAscii(ydtSendData,cid2,&pos);
		
		cycleFrameNumber = cid1 << 8 | cid2;
    
    // 数据长度LENGTH
		if(infoLength == NULL || info == NULL)
		{
			HexFrameToAscii(ydtSendData,0,&pos);
			HexFrameToAscii(ydtSendData,0,&pos);
		}
		else
		{
			u16 resLength = CalLength(infoLength * 2);
			u8 highByteLength = (u8)(resLength >> 8);
			
			HexFrameToAscii(ydtSendData,highByteLength,&pos);
			
			HexFrameToAscii(ydtSendData,(u8)resLength,&pos);
			
			for(u8 i = 0; i < infoLength; i++)
			{
				HexFrameToAscii(ydtSendData,info[i],&pos);
			}
			
			
			// 数据字段INFO
			//memcpy(&ydtSendData[pos], info, infoLength);
			//pos += infoLength;
		}
    
    // 计算校验和CHKSUM (包含INFO的所有字节)
    u16 checksum = CalChecksum(&ydtSendData[1], pos - 1);
		u8 highByteChecksum = (u8)(checksum >> 8);
		HexFrameToAscii(ydtSendData,highByteChecksum,&pos);
		HexFrameToAscii(ydtSendData,(u8)checksum,&pos);
    
    // 结束字节EOI
    ydtSendData[pos++] = BATTCOMM_EOI;
		return pos;
}

void AsciiFrameToHex(u8* asciiData, u16 asciiDataLength, u8* hexData, u16 hexDataMaxLength, u16* vailHexDataNum)
{
    // 初始化有效计数为0，避免未定义值
    *vailHexDataNum = 0;
    u16 index = 0;

    // 指针合法性检查：避免空指针访问崩溃
    if (asciiData == NULL || hexData == NULL || vailHexDataNum == NULL)
        return;

    // 遍历ASCII数据，每2个字符转换为1个HEX字节
    for (u16 i = 0; i < asciiDataLength; i += 2)
    {
        // 关键修复1：判断是否有完整的2个字符，避免数组越界（处理奇数长度输入）
        if (i + 1 >= asciiDataLength)
            break;

        // 关键修复2：判断输出缓冲区是否已满，避免溢出
        if (index >= hexDataMaxLength)
            break;

        // 关键修复3：AsciiToByte参数传值错误（原传索引i/i+1，应传对应ASCII字符）
        u8 highByte = asciiData[i];    // 高4位对应的ASCII字符
        u8 lowByte = asciiData[i + 1]; // 低4位对应的ASCII字符

        // 新增：ASCII字符合法性检查（仅允许0-9、A-F、a-f）
        if (!IsValidHexAscii(highByte) || !IsValidHexAscii(lowByte))
            continue; // 跳过非法字符组，不生成错误HEX

        // 转换并存储HEX字节
        hexData[index] = AsciiToByte(highByte, lowByte);
        index++; // 仅转换成功后，索引才递增
    }

    // 返回实际有效转换的HEX字节数
    *vailHexDataNum = index;
}














//u8 ydtQueryCmd[3] = {0x42,0x44,0x47}; 
u8 ydtQueryCmd[2] = {0x42,0x44}; 
void BattCmdPollingCommon(bool parseDoneFlag)
{
	static u8 timeoutCount = 10;
	if(parseDoneFlag == false)
	{
		timeoutCount--;
		
		if(timeoutCount > 0)
		{
			return;
		}
	}
	
	timeoutCount = 10;
		
	
	
	u8 byteNum = 0;
	u8 cmdMaxNum = (sizeof(ydtQueryCmd) / sizeof(ydtQueryCmd[0])) - 1;
	static u8 battNum = BATTERY_START_ADDR;
	static u8 cmdNum = 0;

	byteNum = PackBattCmdPolling(battNum,0x4A,ydtQueryCmd[cmdNum],NULL,NULL);
//	if(ydtQueryCmd[cmdNum] == 0x42)
//		recvBattCount[0]++;
	pusart1->SendDataEx(ydtSendData,byteNum);
	
	if(battNum >= BATT_MAX_NUM)
	{
		battNum = BATTERY_START_ADDR;
		cmdNum++;
		if(cmdNum > cmdMaxNum)
			cmdNum = 0;
	}
	else
	{
		battNum++;
	}
}



u32 totalBreamin=0;
void updateRemainCap()
{
//	u16 totalcap_tmp = 0;
//	s16 totalbatI_tmp = 0;
//	s16 totalbusI_tmp = 0;
//	u16 new_soc=0;
//	
//	s16 *BattI = (s16 *)pModuledata->GetDataAddr(CURRENT_AC); // 电池电流
	
	Total_SOC=0;
	if(battHasComm==1)
	{
		u16 totalBcap=0;
		totalBreamin=0;
		for(u8 i=0;i<BatteryPack_Max;i++)
		{
			totalBcap+=AD_Quan_Data[i].B_capacity;
			totalBreamin+=AD_Quan_Data[i].remainCap*1000;
		}
		Total_SOC=totalBreamin/totalBcap;
	}
	
	if(Total_SOC>1000)
	{
		Total_SOC=1000;
	}
	
	RealTimeBatcur = gs16_totalI;		//负载电流
	
	
	//告警
	if (Total_SOC <= syspara_setting.SafeCap_Coe  && Total_SOC != 0) // SafeDischarPower 2000
	{
		if (((LiBWarnFlag >> AHSafe_FLAG) & 0x01) == 0)
		{
			addAlarm(BATSAFEOUT, 0, NO);
			LiBWarnFlag |= 1 << AHSafe_FLAG;
		}
		SafePowerFlag = 1; // 小于安全电量进行保护 保护标志位为1
	}
	else
	{
		if (((LiBWarnFlag >> AHSafe_FLAG) & 0x01) == 1)
		{
			minusAlarm(BATSAFEOUT, 0, NO);
			LiBWarnFlag &= ~(1 << AHSafe_FLAG);
		}
		SafePowerFlag = 0;
	}
	
	
}


void parseBatteryData(u16 cycleFrameNumber, u8 address, u8* hexFrame, u16 hexDataLength)
{
	u8 vCellNum = 0, tmpNum = 0;
	
//	AD_Quan_Data[address - 1].Nexttime = BATT_ONLINE_DELAT;//超时计数重置
	battHasComm=1;	//表示电池有协议
	if(cycleFrameNumber == 0x4A42)
	{
		TelemetryDataStruct* telemetryData = (TelemetryDataStruct*)hexFrame;
		
		AD_Quan_Data[address - 1].Cell_Num = telemetryData->cellCount;
		
		AD_Quan_Data[address - 1].remainCap = swapTwoBytes(telemetryData->batteryRemainingCapacity);
		
		u16 cellVMax = 0,cellVMin = 0;
		
		for(u8 i = 0; i < 16; i++)
		{
			u16 cellVolValue = swapTwoBytes(telemetryData->cellVoltage[i]);
			
			AD_Quan_Data[address - 1].Monomer_Voltage[i] = cellVolValue;
			
			if(cellVMax == 0)
				cellVMax = cellVolValue;
			
			if(cellVMin == 0)
				cellVMin = cellVolValue;
			
			if(cellVolValue > cellVMax)
				cellVMax = cellVolValue;
			else if(cellVolValue < cellVMin)
				cellVMin = cellVolValue;
		}
		
		AD_Quan_Data[address - 1].CellVMax = cellVMax;
		AD_Quan_Data[address - 1].CellVMin = cellVMin;
		
		
		u16 cellTempMax = 0, cellTempMin = 0;
		
		for(u8 j = 0; j < 4; j++)
		{
			u16 cellTmpValue = swapTwoBytes(telemetryData->coreTemp[j]);
			cellTmpValue = cellTmpValue / 100;
			AD_Quan_Data[address - 1].TemP[j] = cellTmpValue;
			
			if(cellTempMax == 0)
				cellTempMax = cellTmpValue;
			
			if(cellTempMin == 0)
				cellTempMin = cellTmpValue;
			
			if(cellTmpValue > cellTempMax)
				cellTempMax = cellTmpValue;
			else if(cellTmpValue < cellTempMin)
				cellTempMin = cellTmpValue;
			
		}
		
		AD_Quan_Data[address - 1].Mono_Tempt_Max = cellTempMax;
		AD_Quan_Data[address - 1].Mono_Tempt_Min = cellTempMin;
		
		AD_Quan_Data[address - 1].Ibat = swapTwoBytes(telemetryData->batteryCurrent);
		AD_Quan_Data[address - 1].Vbat = swapTwoBytes(telemetryData->batteryTotalVoltage);
		
		AD_Quan_Data[address - 1].B_capacity = swapTwoBytes(telemetryData->batteryTotalCapacity); //电池通讯放大100倍
		AD_Quan_Data[address - 1].SOC = swapTwoBytes(telemetryData->soc) * 100;
		AD_Quan_Data[address - 1].SOH = swapTwoBytes(telemetryData->soh) * 100;
		
		
//		updateRemainCap();
	}
	else if(cycleFrameNumber == 0x4A44)
	{
		u16 battWarn = 0;
		u8 vCellNum = 0, tCellNum =0;
		u8 index = 3 + 16 + 1 + 4 + 6;	//电压事件代码
		
		u8 volEventCode = hexFrame[index];	//电压事件代码
		
		if((volEventCode & 0x01) == 1 || ((volEventCode >> 1) & 0x01) == 1)
		{
			battWarn |= (1 << 0);	//单体过压告警  单体过压保护
		}
		else if(((volEventCode >> 2) & 0x01) == 1 || ((volEventCode >> 3) & 0x01) == 1)
		{
			battWarn |= (1 << 1);	//单体欠压告警/保护
		}
		else if(((volEventCode >> 4) & 0x01) == 1 || ((volEventCode >> 5) & 0x01) == 1)
		{
			battWarn |= (1 << 2);	//总体过压告警/保护
		}
		else if(((volEventCode >> 6) & 0x01) == 1 || ((volEventCode >> 7) & 0x01) == 1)
		{
			battWarn |= (1 << 3);	//总体欠压告警/保护
		}
		
		u16 tmpEventCode = hexFrame[index + 1];	//温度事件代码
		
		if((tmpEventCode & 0x01) == 1 || ((tmpEventCode >> 1) & 0x01) == 1)
		{
			battWarn |= (1 << 6);	//电池充过温告警
		}
		else if(((tmpEventCode >> 2) & 0x01) == 1  || ((tmpEventCode >> 3) & 0x01) == 1)
		{
			battWarn |= (1 << 7);	//电池充欠温告警
		}
		else if(((tmpEventCode >> 4) & 0x01) == 1 || ((tmpEventCode >> 5) & 0x01) == 1)
		{
			battWarn |= (1 << 13);	//放电过温告警
		}
		else if(((tmpEventCode >> 6) & 0x01) == 1 || (((tmpEventCode >> 7) & 0x01) == 1))
		{
			battWarn |= (1 << 14);	//放电低温告警
		}
		else if(((tmpEventCode >> 8) & 0x01) == 1 || ((tmpEventCode >> 9) & 0x01) == 1)
		{
			battWarn |= (1 << 8);	//环境高温告警
		}
		else if(((tmpEventCode >> 10) & 0x01) == 1 || ((tmpEventCode >> 11) & 0x01) == 1)
		{
			battWarn |= (1 << 9);	//环境低温告警
		}
		
		 

		
		u8 currentEventCode = hexFrame[index + 3];	//电流事件代码
		
		if((currentEventCode & 0x01) == 1 || ((currentEventCode >> 1) & 0x01) == 1)
		{
			battWarn |= (1 << 4);	//充过流告警
		}
		else if(((currentEventCode >> 2) & 0x01) == 1 || ((currentEventCode >> 3) & 0x01) == 1 || ((currentEventCode >> 4) & 0x01) == 1)
		{
			battWarn |= (1 << 5);	//放过流告警
		}
		else if(((currentEventCode >> 5) & 0x01) == 1)
		{
			battWarn |= (1 << 15);	//短路保护
		}
		
//		u8 mosTmpAlarmState = hexFrame[index - 5];	//MOS温度告警状态
//		
//		if(mosTmpAlarmState == HIGH_ALARM)
//		{
//			battWarn |= (1 << 10);	//MOS过温告警
//		}
		
		u8 socAlarmState = hexFrame[index + 4];   //荷电状态（SOC）告警
		  
		if(socAlarmState == 1)
		{
			battWarn |= (1 << 11);	//SOC告警
		}
		
		u8 fetEventCode = hexFrame[index + 5];	//读取充放电MOS状态
		
		if(((fetEventCode >> 1) & 0x01) == 1)
		{
			AD_Quan_Data[address - 1].MOS_Charg = 1;
		}
		else
		{
			AD_Quan_Data[address - 1].MOS_Charg = 0x55;
		}
		
		if((fetEventCode & 0x01) == 1)
		{
			AD_Quan_Data[address - 1].MOS_DisCharg = 1;
		}
		else
		{
			AD_Quan_Data[address - 1].MOS_DisCharg = 0x55;
		}
		
		u8 sysStatusCode = hexFrame[index + 6];
		
		//待机
		if((sysStatusCode & 0x01) == 0 && ((sysStatusCode & 0x02) == 0))
			AD_Quan_Data[address - 1].B_Status = 3;
		
		//直通放电
		if((sysStatusCode & 0x01) != 0 && ((sysStatusCode & 0x02) == 0))
			AD_Quan_Data[address - 1].B_Status =2;
		
		//直通充电
		if((sysStatusCode & 0x01) == 0 && ((sysStatusCode & 0x02) != 0))
			AD_Quan_Data[address - 1].B_Status = 1;
		
		AD_Quan_Data[address - 1].BattWarning = battWarn;
		
	}
	else if(cycleFrameNumber == 0x4A47)
	{
//		u8 index = 1 + 2*7 + 1 + 2*12 + 2*27 + 2*13;
//		u16 chargeClrValue = hexFrame[index] << 8;
//		chargeClrValue |= hexFrame[index + 1];   //充电限流
	}
	
}

void *DuleWithDataBatteryCommon(u8 *recData,u16 *dataLength)
{
	u16 dataLen = *dataLength;
	
	if(dataLen < 1)
		return NULL;
	
	//校验帧头 帧尾
	if (recData[0] != BATTCOMM_SOI || recData[dataLen - 1] != BATTCOMM_EOI)  
		return NULL;

	// 解析基本字段
    u8 version = AsciiToByte(recData[1], recData[2]);
    u8 address = AsciiToByte(recData[3], recData[4]);
    u8 rtn = AsciiToByte(recData[7], recData[8]);
    
    // 校验版本、地址和RTN
    if (version != BATTCOMM_VER || 
        address < BATTERY_START_ADDR || 
        address > BATT_MAX_NUM ||
        rtn != 0) {
        return NULL;
    }
	
	u16 recCRC = AsciiToByte(recData[dataLen - 3], recData[dataLen - 2]);
	recCRC |= AsciiToByte(recData[dataLen - 5], recData[dataLen - 4]) << 8;
		
	u16 calCRC = CalChecksum(&recData[1],dataLen - 6);
	
	if(recCRC != calCRC)
		return NULL;

	//获取数据长度
	u16 tmpLen = (AsciiToByte(recData[9], recData[10]) << 8) | AsciiToByte(recData[11], recData[12]);
	tmpLen &= 0x0FFF; 
	
	//将ASCII码数据长度转为HEX数据长度
	u16 hexDataLength = 0;
	u8 hexFrame[SINGLE_HEX_FRAME_LENGTH] = {0};
	
	//将数据段转为HEX
	AsciiFrameToHex(&recData[13], tmpLen, hexFrame, SINGLE_HEX_FRAME_LENGTH, &hexDataLength);
	
	BattOnlineFLAG|=1<<address;//在线标志
	OnlineLiBattCounter[address-1]= BATT_ONLINE_DELAT;
	parseBatteryData(cycleFrameNumber, address, hexFrame, hexDataLength);
	
	cycleFrameNumber = 0;
}


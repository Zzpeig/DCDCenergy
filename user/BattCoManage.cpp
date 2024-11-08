#include "BattCoManage.h"
#include "LiBattery.h"
#include "globalval.h"

Co_BattPara gCoBattPara;
DCDC_Para gDCDC_para[DCDC_NUM];
battco gbattco;
u8 SaveICflag[DCDC_NUM]={0};

u8 BattStatusFlag[DCDC_NUM] = {0};	   // 电池状态  1：充满电   0：不满电
s8 BattNuFlag[DCDC_NUM] = {0};		   // 核容完成标志位  -1:电流小导致核容失败   0:未核容过  	1:核容中   2:核容完成
u8 NuFinshFlag[DCDC_NUM] = {0};		   // 该电池核容过一次 标志位
u8 DisChargePri_tmp[DCDC_NUM] = {0};   // 电池放电优先级排序 Pri_tmp[序号]=优先级
u8 ChargePri_tmp[DCDC_NUM] = {0};	   // 电池充电优先级排序 Pri_tmp[序号]=优先级
u8 DisChargePri_Now = 1;			   // 当前放电优先级
u8 ChargePri_Now = 1;				   // 当前充电优先级
u32 DisChargeFirstEle[DCDC_NUM] = {0}; // 用于计算放电SOC 每计算SOC前更新此时电量
u32 ChargeFirstEle[DCDC_NUM] = {0};	   // 用于计算充电SOC 每计算SOC前更新此时电量
u32 BeginEle[DCDC_NUM] = {0};		   // 用于计算SOH放电前电量
u8 Act_Flag = 0;					   // 主动核容标志位
u8 DisCAPinit_flag[DCDC_NUM] = {0};
u8 CAPinit_flag[DCDC_NUM] = {0};
u8 Change_FLAG[DCDC_NUM] = {0};												 // 更换优先级标志位
u8 DChange_FLAG[DCDC_NUM] = {0};											 // 更换优先级标志位
u8 AheadOp_Flag[DCDC_NUM] = {0};											 // 提前开启标志位
u8 DisMinPri = 1;															 // 最小放电优先级（1是最大）
u8 MinPri = 1;																 // 最小充电优先级
u8 ALLE_FLag = 0;															 // SOC都>=80
u8 ALLT_FLag = 0;															 // SOC都=100
u8 DCbuf[DCDC_NUM] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};		 // DCbuf[物理地址]=软件地址
u8 Online_addr[DCDC_NUM] = {0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0xFE}; // 避免与DCDC_addr=0xFF相同引起判断错误
u8 gu8_Dcdcstatus;															 // 1363协议共管状态
u8 Manual_Nu;																 // 手动核容
u32 gu32_DCDCstatu[DCDC_NUM] = {0};											 // 告警状态
u8 gu8_SetDischargeNum[DCDC_NUM] = {0};										 // 设置放电模式次数
u8 gu8_SetChargeNum[DCDC_NUM] = {0};										 // 设置充电模式次数
u8 gu8_StatuFlag[DCDC_NUM] = {0};											 // 上电获取状态过一次
u16 gu16_E2Ptime = 360;														 // 写入EEPROM倒计时
s16 gs16_SOCtmp[DCDC_NUM] = {0};										     // 电池剩余电量
u8 gu8_GetINum[DCDC_NUM] = {0};												 // 获取电池电流次数 超过10次就不发送
u8 gu8_Itime[DCDC_NUM] = {60, 60, 60, 60, 60, 60, 60, 60};					 // 核容时小电流计时一分钟
u16 gu16_BACAP[DCDC_NUM] = {0};												 // 核容时放电容量
u8 DCDC_List[2] = {1, DCDC_NUM};											 // 列表
u8 Save_Flag = 0;															 // 修改过参数标志位
s16 gs16_totalI = 0;														 // 母线总电流
u8 ShutDownFlag = 0;														 // 模块自动转放电，认为停电进入放电控制逻辑
u8 BattLowVFlag[DCDC_NUM] = {0};											 // 双向DCDC电池欠压
u16 Downtime = 1800;														 // 停电恢复判断下拉间隔时间
u8 gu16_DownTime = 0;														 // 下拉母线电压后延迟3s,然后判断是否来市电（无市电标志位）
u8 DownFlag = 0;															 // 无Pb时停电下拉标志位  每半小时下拉一次
u16 BattLowDiffer[DCDC_NUM] = {0};											 // 双向DCDC自动开机压差
u16 Recover_Time = 0;														 // 母线电压>母排下限时，延迟5分钟再給双向DCDC充电,初始化为0目的系统刚上电不用在充电逻辑处等5分钟再开机
u8 Set_Flag = 0;															 // 设置跟随铅酸电池电压 只设1次
u8 Set_Flag2 = 0;															 // 设置尖高峰跟随铅酸电池电压+0.5V 只设1次
u8 gu8_Setminflag = 0;
u8 gu8_Act_AllowFlag = 0;								   // 允许核容标志位
u8 Alarm_Flag[DCDC_NUM] = {0};							   // 告警标志位  如果告警恢复了充放电优先级都从1开始检测
u8 Soc_Delay[DCDC_NUM] = {30, 30, 30, 30, 30, 30, 30, 30}; // 满足满电条件后要维持30S才让SOC变成100%
u16 Pb_V = 0;											   // 跟随Pb时的放电电压
u8 OverLimt_Flag = 0;									   // 超限流值标志位  （超当前优先级+Pri_Num）
u8 Pri_Num = 0;											   // 在超限流值时同时开启两个优先级电池   开启：（当前优先级+Pri_Num）
u8 Overtime = 0;										   // 超限流延时
u8 ShutDown_Delay = 60;									   // 在充电逻辑下1分钟还是放电模式 则认为停电	   第三重保障

u16 Delayboot_Time = 120;
u8 Delayboot_Flag = 0;
u8 ChargeFUll[DCDC_NUM] = {0};
u32 Current_DisCap[DCDC_NUM] = {0};
// 找到在线的模块对应逻辑地址
u8 battco::Deal_OnlineFun(u8 num)
{
	for (u8 j_num = 0; j_num < DCDC_NUM; j_num++)
	{
		if (DCbuf[j_num] == Online_addr[num])
		{
			return j_num;
		}
	}
	return 0xFF;
}

// 设置放电模式
bool battco::SetDisCharge()
{
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC); // 电池电压
	s16 *BattI = (s16 *)pModuledata->GetDataAddr(CURRENT_AC); // 电池电流
//	u8 id = 0;
	u8 *plimitdat = ((u8 *)pModuledata->GetDataAddr(LIMIT_CURR_STATUS)); // 电池充放电状态
	u8 *DCDConoff = (u8 *)pModuledata->GetDataAddr(ONOFF);				 // 0开机  1关机
	u16 Lim_Itmp = 0;													 // 当前优先级下的总放电限流值
	u16 Prilimit = 0;
	u16 LowPrilimit = 0;
	// 超放电限流值处理
	if (gCoBattPara.DisCharge_Mode == 2 || gCoBattPara.DisCharge_Mode == 3)
	{
		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i_num = Deal_OnlineFun(j_num);
			if (i_num == 0xff)
			{
				continue;
			}

			if ((gCoBattPara.gCoBattId[i_num].DisCharge_priority <= DisChargePri_Now + Pri_Num) && (BattV[DCbuf[i_num]] * 10 > gDCDC_para[i_num].BatMin_V + gCoBattPara.gCoBattId[i_num].Batt_LowDiffer && DCDConoff[DCbuf[i_num]] == 0))
			{
				Prilimit += gCoBattPara.gCoBattId[i_num].Dis_LimitI; // 要先加完再判断
			}

			if ((gCoBattPara.gCoBattId[i_num].DisCharge_priority <= DisChargePri_Now + (Pri_Num - 1)) && DCDConoff[DCbuf[i_num]] == 0 && Pri_Num >= 1)
			{
				LowPrilimit += gCoBattPara.gCoBattId[i_num].Dis_LimitI; // 要先加完再判断
			}

			if (gCoBattPara.gCoBattId[i_num].DisCharge_priority == DisChargePri_Now) // 当前优先级电流
			{
				Lim_Itmp += gCoBattPara.gCoBattId[i_num].Dis_LimitI;
			}
		}

		if (Lim_Itmp > (*(u16 *)&gpSysData[USER_CURR]) * 10 + 500) // 当前放电优先级放电限流值 > 负载电流
		{
			OverLimt_Flag = 0;
			Pri_Num = 0;
		}
		else if(LowPrilimit > (*(u16 *)&gpSysData[USER_CURR]) * 10 + 500 && Pri_Num >= 1)
		{
			Pri_Num--;
		}

		if ((*(u16 *)&gpSysData[USER_CURR]) * 10 > Prilimit) // 负载电流超过当前优先级+prinum放电限流值
		{
			OverLimt_Flag = 1;
		}

		if (OverLimt_Flag == 1 && Overtime == 0)
		{

			if (Pri_Num < DCDC_NUM)
			{
				Pri_Num++;
			}
			Overtime = 5;
			OverLimt_Flag = 0;
		}
	}
	/*
	if (Manual_Nu == 1) // 上位机控制核容
	{
		for (u8 k_num = 0; k_num < pModule->m_batdcCount; k_num++)
		{
			u8 i = Deal_OnlineFun(k_num);
			if (i == 0xFF)
			{
				continue;
			}
			if (gCoBattPara.gCoBattId[i].Star_Nu == 1 && BattStatusFlag[i] == 1)
			{
				BattNuFlag[i] = 1;
			}
		}
		// 待开发（控制放电）
	}
	else if (Act_Flag == 1 && gu8_Act_AllowFlag == 1 && gCoBattPara.Nuclear_onff == 1) // 周期核容
	{

		for (u8 k_num = 0; k_num < pModule->m_batdcCount; k_num++)
		{
			u8 i = Deal_OnlineFun(k_num);
			if (i == 0xff)
			{
				continue;
			}

			if (BattNuFlag[i] == 1)
			{
				break;
			}
			if (k_num == pModule->m_batdcCount - 1) // 如果都没有核容启动标志位1 ,（核容失败的标志位为-1，不满足核容的标志位为0）
			{
				if (gWorkShiftMode != 0) // 如果开错峰 并且都不满足核容
				{
					DisChargePri_Now = 1; // 核完还有剩余电池 并还处于尖高峰则从优先级1开始放电
										  //							return false;
				}
				else
				{
					gCoBattPara.Nu_Time += 10 * 3600;
				}
				gu8_Act_AllowFlag = 0;
				Act_Flag = 0;
				Manual_Nu = 0;

				return false;
			}
		}

		if (gCoBattPara.DisCharge_Mode == 0 || gCoBattPara.DisCharge_Mode == 1) // 共放模式
		{
			for (id = 0; id < pModule->m_batdcCount; id++)
			{
				u8 i = Deal_OnlineFun(id);
				if (i == 0xff)
				{
					continue;
				}
				if (BattNuFlag[i] == 1) // 核容启动标志位=1
				{

					if (gCoBattPara.gCoBattId[i].DCMode != 1) // 不是放电模式的话继续设置
					{
						// 设置放电模式
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_DISCHARGE);

						pcanruleln->GetDCDC_Para(0, GET_DCMODE);
					}

					if (BattI[DCbuf[i]] > gCoBattPara.gs16_FailI) // 5A放电电流不满足
					{

						if (gu8_Itime[i] < 1)
						{
							if (Act_Flag == 1 && ShutDownFlag == 0) // 主动核容 &&有市电
							{

								BattNuFlag[i] = -1;

								if (gCoBattPara.gCoBattId[i].Charge_LimitI != 50) // 充电限流设置成0.5A
								{
									pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 50, SET_LIM_I);
									pcanruleln->GetDCDC_Para(0, SET_LIM_I);
								}

								if (gCoBattPara.gCoBattId[i].DCMode != 0) // 设置充电模式
								{
									pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_CHARGE);
									pcanruleln->GetDCDC_Para(0, GET_DCMODE);
								}

								gu16_BACAP[i] = 0;
							}
						}
					}
					else
					{
						gu8_Itime[i] = 60;
					}
				}
				else
				{
					if (gCoBattPara.gCoBattId[i].Charge_LimitI != 50) // 充电限流设置成0.5A
					{
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 50, SET_LIM_I);
						pcanruleln->GetDCDC_Para(0, SET_LIM_I);
					}

					if (gCoBattPara.gCoBattId[i].DCMode != 0) // 设置充电模式
					{
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_CHARGE);
						pcanruleln->GetDCDC_Para(0, GET_DCMODE);
					}
				}
			}
		}
		else if (gCoBattPara.DisCharge_Mode == 2 || gCoBattPara.DisCharge_Mode == 3) // 优先放电模式
		{
			for (u8 k_num = 0; k_num < pModule->m_batdcCount; k_num++)
			{
				u8 i = Deal_OnlineFun(k_num);
				if (i == 0xff)
				{
					continue;
				}
				if (gCoBattPara.gCoBattId[i].DisCharge_priority == DisChargePri_Now) // 优先级
				{
					if (BattNuFlag[i] == 1)
					{

						// 设置放电模式
						if (gCoBattPara.gCoBattId[i].DCMode != 1) // 不是放电模式的话继续设置
						{
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_DISCHARGE);

							pcanruleln->GetDCDC_Para(0, GET_DCMODE);
						}

						if (BattI[DCbuf[i]] > gCoBattPara.gs16_FailI) // 放电电流不满足
						{
							if (gu8_Itime[i] < 1)
							{
								if (Act_Flag == 1 && ShutDownFlag == 0) // 主动核容 &&有市电
								{

									BattNuFlag[i] = -1;
									DChange_FLAG[i] = 1;

									if (gCoBattPara.gCoBattId[i].Charge_LimitI != 50) // 充电限流设置成0.5A
									{
										pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 50, SET_LIM_I);
										pcanruleln->GetDCDC_Para(0, SET_LIM_I);
									}

									if (gCoBattPara.gCoBattId[i].DCMode != 0) // 设置充电模式
									{
										pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_CHARGE);
										pcanruleln->GetDCDC_Para(0, GET_DCMODE);
									}
									gu16_BACAP[i] = 0;
								}
							}
						}
						else
						{
							gu8_Itime[i] = 60;
						}
					}
					else
					{
						// 不满足核容条件
						if (gCoBattPara.gCoBattId[i].Charge_LimitI != 50) // 充电限流设置成0.5A
						{
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 50, SET_LIM_I);
							pcanruleln->GetDCDC_Para(0, SET_LIM_I);
						}

						if (gCoBattPara.gCoBattId[i].DCMode != 0) // 设置充电模式
						{
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_CHARGE);
							pcanruleln->GetDCDC_Para(0, GET_DCMODE);
						}

						DChange_FLAG[i] = 1;
					}
				}
			}

			for (u8 k_num = 0; k_num < pModule->m_batdcCount; k_num++) // 目的：两个For函数是为了先开后关。 若核容完后将电池先关再开下一优先级电池核容，并且此时无市电，会引起自动放电
			{
				u8 i = Deal_OnlineFun(k_num);
				if (i == 0xff)
				{
					continue;
				}
				if ((*(u16 *)&gpSysData[USER_CURR]) * 10 > Lim_Itmp) // 超放电限流值 核容逻辑 可能出现优先级1没放完 由优先级2来放电  所以要加判断
				{
					if (gCoBattPara.gCoBattId[i].DisCharge_priority != DisChargePri_Now) // 不等于当前优先级的电池
					{
						if (gs16_totalI * (-10) <= Lim_Itmp)
						{
							if (gCoBattPara.gCoBattId[i].Charge_LimitI != 50) // 充电限流设置成0.5A
							{
								pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 50, SET_LIM_I);
								pcanruleln->GetDCDC_Para(0, SET_LIM_I);
							}

							if (gCoBattPara.gCoBattId[i].DCMode != 0) // 设置充电模式
							{
								pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_CHARGE);
								pcanruleln->GetDCDC_Para(0, GET_DCMODE);
							}
						}

						if (BattNuFlag[i] == 2 && DCDConoff[DCbuf[i]] != 1 && BattV[DCbuf[i]] * 10 < gDCDC_para[i].BatMin_V + gCoBattPara.gCoBattId[i].Batt_LowDiffer) // 核容完就关机  电池电压已经低于截止电压+压差才关 推迟10H后只看未核容的电池，核容过的电池就有可能超过截止电压
						{
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 1, SET_ONOFF); // 关机

							pcanruleln->GetDCDC_Para(0, GET_STATUS);
						}
					}
					else if (gCoBattPara.gCoBattId[i].DisCharge_priority <= DisChargePri_Now + Pri_Num) // 小于优先级+pri电池 放电
					{
						// 设置放电模式
						if (gCoBattPara.gCoBattId[i].DCMode != 1)
						{
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_DISCHARGE);

							pcanruleln->GetDCDC_Para(0, GET_DCMODE);
							break;
						}
						if (BattV[DCbuf[i]] * 10 >= gDCDC_para[i].BatMin_V + gCoBattPara.gCoBattId[i].Batt_LowDiffer && DCDConoff[DCbuf[i]] != 0) // 关机就开机  增加压差指令的问题： 会出现未到截止电压电池也开不起来
						{
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_ONOFF);

							pcanruleln->GetDCDC_Para(0, GET_STATUS);
						}
						else if (BattV[DCbuf[i]] * 10 < gDCDC_para[i].BatMin_V + gCoBattPara.gCoBattId[i].Batt_LowDiffer && DCDConoff[DCbuf[i]] != 0) // 关机并且小于截止电压＋回差则认为SOC=0;
						{
							gCoBattPara.gCoBattId[i].Batt_SOC = 0;
						}
						else if (BattNuFlag[i] == 2 && DCDConoff[DCbuf[i]] != 1 && BattV[DCbuf[i]] * 10 < gDCDC_para[i].BatMin_V + gCoBattPara.gCoBattId[i].Batt_LowDiffer) // 核容完就关机  电池电压已经低于截止电压+压差才关 推迟10H后只看未核容的电池，核容过的电池就有可能超过截止电压
						{
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 1, SET_ONOFF); // 关机

							pcanruleln->GetDCDC_Para(0, GET_STATUS);
						}
					}
				}
				else // 未超放电限流值
				{
					if (gCoBattPara.gCoBattId[i].DisCharge_priority != DisChargePri_Now)
					{
						if (gCoBattPara.gCoBattId[i].Charge_LimitI != 50) // 充电限流设置成0.5A
						{
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 50, SET_LIM_I);
							pcanruleln->GetDCDC_Para(0, SET_LIM_I);
						}

						if (gCoBattPara.gCoBattId[i].DCMode != 0) // 设置充电模式
						{
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_CHARGE);
							pcanruleln->GetDCDC_Para(0, GET_DCMODE);
						}

						if (BattNuFlag[i] == 2 && DCDConoff[DCbuf[i]] != 1 && BattV[DCbuf[i]] * 10 < gDCDC_para[i].BatMin_V + gCoBattPara.gCoBattId[i].Batt_LowDiffer) // 核容完就关机  电池电压已经低于截止电压+压差才关 推迟10H后只看未核容的电池，核容过的电池就有可能超过截止电压
						{
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 1, SET_ONOFF); // 关机

							pcanruleln->GetDCDC_Para(0, GET_STATUS);
						}
					}
				}
			}
		}
	}
	else */
	if (gCoBattPara.DisCharge_Mode == 0 || gCoBattPara.DisCharge_Mode == 1) // 手动/自动共放模式
	{

		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (i == 0xff)
			{
				continue;
			}

			// 广播  避免连续多条发送失败
//			if (gCoBattPara.pb_onff == 1)
//			{
//				if (gDCDC_para[i].BusMin_V != gCoBattPara.TurnDCharge_BusV)
//				{
//					pcanruleln->SetDCDC_Para(0, gCoBattPara.TurnDCharge_BusV, SET_MIN_V);
//					pcanruleln->GetDCDC_Para(0, SET_MIN_V);
//					break;
//				}

//				if (gDCDC_para[i].BusMax_V != Pb_V)
//				{
//					pcanruleln->SetDCDC_Para(0, Pb_V, SET_MAX_V);
//					pcanruleln->GetDCDC_Para(0, SET_MAX_V);
//					Set_Flag2 = 1;
//					break;
//				}
//			}
			if (gCoBattPara.gCoBattId[i].DCMode != 1) // 不是放电模式的话继续设置
			{
				pcanruleln->SetDCDC_Para(0, 0, SET_DISCHARGE);

				pcanruleln->GetDCDC_Para(0, GET_DCMODE);
				break;
			}

			if (BattV[DCbuf[i]] * 10 >= gDCDC_para[i].BatMin_V + gCoBattPara.gCoBattId[i].Batt_LowDiffer && DCDConoff[DCbuf[i]] != 0) // 关机&&电池电压>电池下限值加压差 才能开机
			{
				pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_ONOFF);
				pcanruleln->GetDCDC_Para(0, GET_STATUS);
			}
			else if (BattV[DCbuf[i]] * 10 < gDCDC_para[i].BatMin_V + gCoBattPara.gCoBattId[i].Batt_LowDiffer && DCDConoff[DCbuf[i]] != 0) // 关机并且小于截止电压＋回差则认为SOC=0;
			{
				gCoBattPara.gCoBattId[i].Batt_SOC = 0;
			}
		}
	}
	else if (gCoBattPara.DisCharge_Mode == 2 || gCoBattPara.DisCharge_Mode == 3) // 优先放电模式
	{

		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (i == 0xff)
			{
				continue;
			}
			if (gCoBattPara.gCoBattId[i].DisCharge_priority == DisChargePri_Now && gCoBattPara.gCoBattId[i].Batt_SOC != 0) // 优先级   SOC=0的不设置
			{

				// 设置放电模式
				if (gCoBattPara.gCoBattId[i].DCMode != 1)
				{
					pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_DISCHARGE);

					pcanruleln->GetDCDC_Para(0, GET_DCMODE);
					break;
				}

				if (BattV[DCbuf[i]] * 10 >= gDCDC_para[i].BatMin_V + gCoBattPara.gCoBattId[i].Batt_LowDiffer && DCDConoff[DCbuf[i]] != 0) // 关机就开机  增加压差指令的问题： 会出现未到截止电压电池也开不起来
				{
					pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_ONOFF);

					pcanruleln->GetDCDC_Para(0, GET_STATUS);
				}
				else if (BattV[DCbuf[i]] * 10 < gDCDC_para[i].BatMin_V + gCoBattPara.gCoBattId[i].Batt_LowDiffer && DCDConoff[DCbuf[i]] != 0) // 关机并且小于截止电压＋回差则认为SOC=0;
				{
					gCoBattPara.gCoBattId[i].Batt_SOC = 0;
				}
			}
			else if (AheadOp_Flag[i] == 1 && gCoBattPara.gCoBattId[i].DisCharge_priority == DisChargePri_Now - 1 && DisChargePri_Now > 1)
			{

				if (gCoBattPara.gCoBattId[i].DCMode != 1) // 不是放电模式的话继续设置
				{

					pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_DISCHARGE);
					pcanruleln->GetDCDC_Para(0, GET_DCMODE);
				}

				if (gDCDC_para[i].BusMax_V != Pb_V)
				{
					pcanruleln->SetDCDC_Para(DCbuf[i] + 1, Pb_V, SET_MAX_V);
					pcanruleln->GetDCDC_Para(0, SET_MAX_V);
				}

				if (BattV[DCbuf[i]] * 10 >= gDCDC_para[i].BatMin_V + gCoBattPara.gCoBattId[i].Batt_LowDiffer && DCDConoff[DCbuf[i]] != 0) // 关机就开机  后续增加压差指令！！！
				{
					pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_ONOFF);

					pcanruleln->GetDCDC_Para(0, GET_STATUS);
				}
				else if (BattV[DCbuf[i]] * 10 < gDCDC_para[i].BatMin_V + gCoBattPara.gCoBattId[i].Batt_LowDiffer && DCDConoff[DCbuf[i]] != 0) // 关机并且小于截止电压＋回差则认为SOC=0;
				{
					gCoBattPara.gCoBattId[i].Batt_SOC = 0;
				}
			}
			else // 非该优先级下的模块
			{
				if (gCoBattPara.gCoBattId[i].DisCharge_priority > DisChargePri_Now + Pri_Num)
				{
					if (gCoBattPara.gCoBattId[i].Charge_LimitI != 50) // 充电限流设置成0.5A
					{
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 50, SET_LIM_I);
						pcanruleln->GetDCDC_Para(0, SET_LIM_I);
					}

					if (gCoBattPara.gCoBattId[i].DCMode != 0) // 设置充电模式
					{
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_CHARGE);
						pcanruleln->GetDCDC_Para(0, GET_DCMODE);
					}
				}

				if (gCoBattPara.gCoBattId[i].DisCharge_priority <= DisChargePri_Now + Pri_Num)
				{
					// 设置放电模式
					if (gCoBattPara.gCoBattId[i].DCMode != 1)
					{
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_DISCHARGE);

						pcanruleln->GetDCDC_Para(0, GET_DCMODE);
						break;
					}

					if (BattV[DCbuf[i]] * 10 >= gDCDC_para[i].BatMin_V + gCoBattPara.gCoBattId[i].Batt_LowDiffer && DCDConoff[DCbuf[i]] != 0) // 关机就开机  增加压差指令的问题： 会出现未到截止电压电池也开不起来
					{
						Delayboot_Flag = 1;
						if (Delayboot_Time == 0)
						{
							Delayboot_Time = syspara_setting.Delayed_boot * 60;
							Delayboot_Flag = 0;
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_ONOFF);
							pcanruleln->GetDCDC_Para(0, GET_STATUS);
						}
					}
					else if (BattV[DCbuf[i]] * 10 < gDCDC_para[i].BatMin_V + gCoBattPara.gCoBattId[i].Batt_LowDiffer && DCDConoff[DCbuf[i]] != 0) // 关机并且小于截止电压＋回差则认为SOC=0;
					{
						gCoBattPara.gCoBattId[i].Batt_SOC = 0;
					}
				}
			}
		}
	}

	return true;
}

// 计算相关放电数据SOC
void battco::DealDisCharge()
{
	s16 *BattI = (s16 *)pModuledata->GetDataAddr(CURRENT_AC); // 电池电流
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC); // 电池电压
	s32 CAPdiffer[DCDC_NUM] = {0};
	s32 ls32_ChargeDiffer[DCDC_NUM] = {0};

	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
	{
		u8 i = Deal_OnlineFun(j_num);
		if (i == 0xff)
		{
			continue;
		}
		if (DisCAPinit_flag[i] == 1 && CAPinit_flag[i] == 1) // 监控初次上电要先读取放电电量才能再计算SOC，
		{

			if (gCoBattPara.gCoBattId[i].Batt_SOC < 1 && BattI[DCbuf[i]] <= (-100))
			{
				gCoBattPara.gCoBattId[i].Batt_SOC = 1;
			}

			if (BattV[DCbuf[i]] * 10 <= gDCDC_para[i].BatMin_V)
			{
				gCoBattPara.gCoBattId[i].Batt_SOC = 0;
				gs16_SOCtmp[i] = 0;
			}

			if (gCoBattPara.gCoBattId[i].Batt_SOC > 1000)
			{
				gCoBattPara.gCoBattId[i].Batt_SOC = 1000;
			}

			if ((gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP / 36) > DisChargeFirstEle[i]) // 新值要大于旧值
			{
				CAPdiffer[i] = (gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP / 36) - DisChargeFirstEle[i]; // 放电差0.1AH
			}
			else if ((gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP / 36) < DisChargeFirstEle[i]) // 否则旧值清0
			{
				DisChargeFirstEle[i] = gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP / 36;
			}

			if ((gCoBattPara.gCoBattId[i].DCDC_ChargeCAP / 36) > ChargeFirstEle[i]) // 新值要大于旧值
			{

				ls32_ChargeDiffer[i] = (gCoBattPara.gCoBattId[i].DCDC_ChargeCAP / 36) - ChargeFirstEle[i]; // 充电差
			}
			else if ((gCoBattPara.gCoBattId[i].DCDC_ChargeCAP / 36) < ChargeFirstEle[i])
			{
				ChargeFirstEle[i] = gCoBattPara.gCoBattId[i].DCDC_ChargeCAP / 36;
			}

			//					ls32_ChargeDiffer[i]=((gCoBattPara.gCoBattId[i].DCDC_ChargeCAP/36)-ChargeFirstEle[i]);
			//					CAPdiffer[i]=((gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP/36)-DisChargeFirstEle[i]); //放电差
			//					ls32_ChargeDiffer[i]=((gCoBattPara.gCoBattId[i].DCDC_ChargeCAP/36)-ChargeFirstEle[i])*1000;
			//					CAPdiffer[i]=((gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP/36)-DisChargeFirstEle[i])*1000; //放电差

			// if (NuFinshFlag[i] == 0)
			// {
			// 	if (CAPdiffer[i] * 1000 >= gCoBattPara.gCoBattId[i].Batt_CAP || ls32_ChargeDiffer[i] * 1000 >= gCoBattPara.gCoBattId[i].Batt_CAP) // SOC变化小于0.1%则退出   CAPdiffer[i]<gCoBattPara.gCoBattId[i].Batt_CAP/1000*1000     容量/1000=0.1%所需容量 再放大1000倍计算
			// 	{
			// 	}
			// 	else
			// 	{
			// 		continue;
			// 	}
			// }
			// else if (NuFinshFlag[i] == 1)
			// {
			gCoBattPara.gCoBattId[i].BattEle = gCoBattPara.gCoBattId[i].Batt_SOH * gCoBattPara.gCoBattId[i].Batt_CAP / 1000;
			if (CAPdiffer[i] * 1000 >= gCoBattPara.gCoBattId[i].BattEle || ls32_ChargeDiffer[i] * 1000 >= gCoBattPara.gCoBattId[i].BattEle) // SOC变化小于0.1%则退出
			{
			}
			else
			{
				continue;
			}
			// }
			DisChargeFirstEle[i] = gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP / 36; // 记录初次累计放电电量Ah 保存用于下次计算
			ChargeFirstEle[i] = gCoBattPara.gCoBattId[i].DCDC_ChargeCAP / 36;		// 记录当前累计充电电量Ah  保存此次电量

			// if (Act_Flag == 1 && gu8_Act_AllowFlag == 1) // 在核容放电的时候才可以累计
			// {
			// 	gu16_BACAP[i] += CAPdiffer[i];
			// }

			// if (NuFinshFlag[i] == 1) // 核容完成
			// {
			// 	// 用实际容量
				gs16_SOCtmp[i] = gs16_SOCtmp[i] - CAPdiffer[i] + ls32_ChargeDiffer[i]; // 此时容量=剩余容量-放电差
				if (gs16_SOCtmp[i] < 0)
				{
					gs16_SOCtmp[i] = 0; // 10=1AH
					gCoBattPara.gCoBattId[i].Batt_SOC = 1;
				}
				else
				{
					gCoBattPara.gCoBattId[i].Batt_SOC = (gs16_SOCtmp[i] * 1000) / gCoBattPara.gCoBattId[i].BattEle;
				}
			// }
			// else
			// {

				// 用额定容量
				// gs16_SOCtmp[i] = gs16_SOCtmp[i] - CAPdiffer[i] + ls32_ChargeDiffer[i]; // 此时容量=剩余容量-放电差
				// if (gs16_SOCtmp[i] < 0)
				// {
				// 	gs16_SOCtmp[i] = 0; // 10=1AH
				// 	gCoBattPara.gCoBattId[i].Batt_SOC = 1;
				// }
				// else
				// {
				// 	gCoBattPara.gCoBattId[i].Batt_SOC = (gs16_SOCtmp[i] * 1000) / gCoBattPara.gCoBattId[i].Batt_CAP;
				// }
			// }

			if (gCoBattPara.gCoBattId[i].Batt_SOC < 1 && BattI[DCbuf[i]] <= (-100))
			{
				gCoBattPara.gCoBattId[i].Batt_SOC = 1;
			}

			//					if(BattV[DCbuf[i]]*10<=gDCDC_para[i].BatMin_V && (gDCDC_para[i].BatMin_V>=40000))
			if (BattV[DCbuf[i]] * 10 <= gDCDC_para[i].BatMin_V)
			{
				gCoBattPara.gCoBattId[i].Batt_SOC = 0;
				gs16_SOCtmp[i] = 0;
			}
		}
	}
}

// 计算相关充电数据SOC
void battco::DealCharge()
{
	s16 *BattI = (s16 *)pModuledata->GetDataAddr(CURRENT_AC); // 电池电流
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC); // 电池电压
	s32 CAPdiffer[DCDC_NUM] = {0};
	s32 ls32_DischargeDiffer[DCDC_NUM] = {0};

	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
	{
		u8 i = Deal_OnlineFun(j_num);
		if (i == 0xff)
		{
			continue;
		}
		if (gCoBattPara.gCoBattId[i].Batt_SOC < 800 && Alarm_Flag[i] == 0) // 是在线数都小于80 而不是DCDC_NUM
		{
			ALLE_FLag = 0;
			break;
		}
		if (j_num == pModule->m_batdcCount - 1)
		{
			if (ALLE_FLag == 0)
			{
				memset(Change_FLAG, 0, sizeof(Change_FLAG));
				ChargePri_Now = 1;
				ALLE_FLag = 1;
			}
		}
	}

	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
	{
		u8 i = Deal_OnlineFun(j_num);
		if (i == 0xff)
		{
			continue;
		}

		if (CAPinit_flag[i] == 1 && DisCAPinit_flag[i] == 1) // 监控初次上电要先读取充电电量才能再计算SOC
		{

			if (BattI[DCbuf[i]] > 200) // 只要有2A充电电流认为没满电 重置30S
			{
				Soc_Delay[i] = 30;
			}

			// 此处重复是避免初始100%但在充电但SOC变化小于0.1%导致SOC未更新99.9%
			if (gCoBattPara.gCoBattId[i].Batt_SOC > 999 && BattI[DCbuf[i]] > 200) // BattI已经缩小10倍，因此 1A等于100
			{
				gCoBattPara.gCoBattId[i].Batt_SOC = 999;
			}

			if (BattV[DCbuf[i]] * 10 >= gDCDC_para[i].BatMax_V && BattI[DCbuf[i]] < 100 && Soc_Delay[i] == 0)
			{
				gCoBattPara.gCoBattId[i].Batt_SOC = 1000;
				// if (NuFinshFlag[i] == 1)
				// {
					gs16_SOCtmp[i] = gCoBattPara.gCoBattId[i].BattEle;
				// }
				// else
				// {
				// 	gs16_SOCtmp[i] = gCoBattPara.gCoBattId[i].Batt_CAP;
				// }
			}

			if (gCoBattPara.gCoBattId[i].Batt_SOC < 0)
			{
				gCoBattPara.gCoBattId[i].Batt_SOC = 0;
			}

			if (gCoBattPara.gCoBattId[i].Batt_SOC > 1000)
			{
				gCoBattPara.gCoBattId[i].Batt_SOC = 1000;
			}

			if ((gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP / 36) > DisChargeFirstEle[i]) // 新值要大于旧值
			{
				ls32_DischargeDiffer[i] = (gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP / 36) - DisChargeFirstEle[i]; // 放电差0.1AH
			}
			else
			{
				DisChargeFirstEle[i] = gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP / 36;
			}

			if ((gCoBattPara.gCoBattId[i].DCDC_ChargeCAP / 36) > ChargeFirstEle[i]) // 新值要大于旧值
			{

				CAPdiffer[i] = (gCoBattPara.gCoBattId[i].DCDC_ChargeCAP / 36) - ChargeFirstEle[i]; // 充电差
			}
			else
			{
				ChargeFirstEle[i] = gCoBattPara.gCoBattId[i].DCDC_ChargeCAP / 36;
			}

			// if (NuFinshFlag[i] == 0)
			// {
			// 	if (CAPdiffer[i] * 1000 >= gCoBattPara.gCoBattId[i].Batt_CAP || ls32_DischargeDiffer[i] * 1000 >= gCoBattPara.gCoBattId[i].Batt_CAP) // SOC变化小于0.1%则退出   CAPdiffer[i]<gCoBattPara.gCoBattId[i].Batt_CAP/1000*1000     容量/1000=0.1%所需容量 再放大1000倍计算
			// 	{
			// 	}
			// 	else
			// 	{
			// 		continue;
			// 	}
			// }
			// else if (NuFinshFlag[i] == 1)
			// {

				if (CAPdiffer[i] * 1000 >= gCoBattPara.gCoBattId[i].BattEle || ls32_DischargeDiffer[i] * 1000 >= gCoBattPara.gCoBattId[i].BattEle) // SOC变化小于0.1%则退出
				{
				}
				else
				{
					continue;
				}
			// }
			ChargeFirstEle[i] = gCoBattPara.gCoBattId[i].DCDC_ChargeCAP / 36; // 记录当前累计充电电量Ah  保存此次电量
			DisChargeFirstEle[i] = gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP / 36;

			// if (NuFinshFlag[i] == 1) // 核容完成
			// {
			// 	// 用实际容量
				gs16_SOCtmp[i] = gs16_SOCtmp[i] + CAPdiffer[i] - ls32_DischargeDiffer[i]; // 此时容量=剩余容量+充电差
				if (gs16_SOCtmp[i] > gCoBattPara.gCoBattId[i].BattEle)
				{
					gs16_SOCtmp[i] = gCoBattPara.gCoBattId[i].BattEle; // 10=1AH
					gCoBattPara.gCoBattId[i].Batt_SOC = 999;
				}
				else
				{
					gCoBattPara.gCoBattId[i].Batt_SOC = (gs16_SOCtmp[i] * 1000) / gCoBattPara.gCoBattId[i].BattEle;
				}
			// }
			// else
			// {
				// 用额定容量
				// gs16_SOCtmp[i] = gs16_SOCtmp[i] + CAPdiffer[i] - ls32_DischargeDiffer[i]; // 此时容量=剩余容量+充电差-放电差
				// if (gs16_SOCtmp[i] > gCoBattPara.gCoBattId[i].Batt_CAP)
				// {
				// 	gs16_SOCtmp[i] = gCoBattPara.gCoBattId[i].Batt_CAP; // 10=1AH
				// 	gCoBattPara.gCoBattId[i].Batt_SOC = 999;
				// }
				// else
				// {
				// 	gCoBattPara.gCoBattId[i].Batt_SOC = (gs16_SOCtmp[i] * 1000) / gCoBattPara.gCoBattId[i].Batt_CAP;
				// }
			// }

			if (gs16_SOCtmp[i] < 0) // 异常情况
			{
				gs16_SOCtmp[i] = 0; // 10=1AH
				gCoBattPara.gCoBattId[i].Batt_SOC = 1;
			}

			if (gCoBattPara.gCoBattId[i].Batt_SOC > 999 && BattI[DCbuf[i]] > 100) // 此处重复是  避免在设置充电的时候相加到SOC=100%但还在充电未更新成99.9%导致被改优先级
			{
				gCoBattPara.gCoBattId[i].Batt_SOC = 999;
			}

			if (BattV[DCbuf[i]] * 10 >= gDCDC_para[i].BatMax_V && BattI[DCbuf[i]] < 100)
			{
				gCoBattPara.gCoBattId[i].Batt_SOC = 1000;
				if (NuFinshFlag[i] == 1)
				{
					gs16_SOCtmp[i] = gCoBattPara.gCoBattId[i].BattEle;
				}
				else
				{
					gs16_SOCtmp[i] = gCoBattPara.gCoBattId[i].Batt_CAP;
				}
			}

			if (gCoBattPara.gCoBattId[i].Batt_SOC < 0)
			{
				gCoBattPara.gCoBattId[i].Batt_SOC = 0;
			}

			if (BattV[DCbuf[i]] * 10 <= gDCDC_para[i].BatMin_V)
			{
				gCoBattPara.gCoBattId[i].Batt_SOC = 0;
				gs16_SOCtmp[i] = 0;
			}
		}
	}

	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
	{
		u8 i = Deal_OnlineFun(j_num);
		if (i == 0xff)
		{
			continue;
		}
		if (gCoBattPara.gCoBattId[i].Batt_SOC < 1000) // 是在线数都小于80 而不是DCDC_NUM
		{
			ALLT_FLag = 0;
			break;
		}
		if (j_num == pModule->m_batdcCount - 1)
		{
			if (ALLT_FLag == 0)
			{
				//					memset(Change_FLAG,0,sizeof(Change_FLAG));
				//					ChargePri_Now=1;
				ALLT_FLag = 1;
			}
		}
	}
}

void battco::Deal_PriSwit(u8 Dtype)
{
	u8 type_tmp = 0;
	u8 pri_flag = 0; // 判断是由切换引起的++
	type_tmp = Dtype;
	if (type_tmp == 1) // 放电
	{
		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (i == 0xff)
			{
				continue;
			}
			if (gCoBattPara.gCoBattId[i].DisCharge_priority == DisChargePri_Now) // 该优先级下的电池
			{
				if (DChange_FLAG[i] != 1)
				{
					pri_flag = 0;
					break;
				}
				else
				{

					pri_flag = 1;
				}
			}

			if (j_num == pModule->m_batdcCount - 1 && pri_flag == 1) // 如果最后一个j，还没退出证明该优先级下电池Change_FLAG都是1
			{
				memset(DChange_FLAG, 0, sizeof(DChange_FLAG));

				DisChargePri_Now++;

				if (DisChargePri_Now > DisMinPri)
				{
					DisChargePri_Now = 1;
				}

				// if (Act_Flag == 1)
				// {
				// 	if (gCoBattPara.gCoBattId[i].DisCharge_priority == DisChargePri_Now)
				// 	{
				// 		gu8_Itime[i] = 60; // 在切换下一优先级时重置小电流计时
				// 	}
				// }
			}
		}

		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (gCoBattPara.gCoBattId[i].DisCharge_priority == DisChargePri_Now)
			{
				break;
			}
			if (j_num == pModule->m_batdcCount - 1 && gCoBattPara.gCoBattId[i].DisCharge_priority != DisChargePri_Now) // 若当前优先级下的DCDC没有该放电优先级
			{
				DisChargePri_Now++;
				if (DisChargePri_Now > DisMinPri)
				{
					DisChargePri_Now = 1;
				}

				// if (Act_Flag == 1)
				// {
				// 	if (gCoBattPara.gCoBattId[i].DisCharge_priority == DisChargePri_Now)
				// 	{
				// 		gu8_Itime[i] = 60; // 在切换下一优先级时重置小电流计时
				// 	}
				// }
			}
		}
	}
	else if (type_tmp == 0) // 充电
	{
		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (i == 0xff)
			{
				continue;
			}
			if (gCoBattPara.gCoBattId[i].Charge_priority == ChargePri_Now) // 该优先级下的电池
			{
				if (Change_FLAG[i] != 1)
				{
					pri_flag = 0;
					break;
				}
				else
				{
					pri_flag = 1;
				}
			}

			if (j_num == pModule->m_batdcCount - 1 && pri_flag == 1) // 如果最后一个i，还没退出证明该优先级下电池Change_FLAG都是1
			{

				memset(Change_FLAG, 0, sizeof(Change_FLAG));

				ChargePri_Now++;

				if (ChargePri_Now > MinPri)
				{
					ChargePri_Now = 1;
				}
			}
		}

		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (gCoBattPara.gCoBattId[i].Charge_priority == ChargePri_Now)
			{
				break;
			}
			if (j_num == pModule->m_batdcCount - 1 && gCoBattPara.gCoBattId[i].Charge_priority != ChargePri_Now) // 若当前优先级下的DCDC没有该充电优先级
			{
				ChargePri_Now++;
				if (ChargePri_Now > CPrior_Num)
				{
					ChargePri_Now = 1;
				}
			}
		}
	}
}
/*
void battco::Deal_NuJud()
{
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC); // 电池电压
	u8 *DCDConoff = (u8 *)pModuledata->GetDataAddr(ONOFF);
	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
	{
		u8 i = Deal_OnlineFun(j_num);
		if (i == 0xFF)
		{
			continue;
		}
		if ((BattV[DCbuf[i]] * 10) <= gDCDC_para[i].BatMin_V) // 电池电压小于电池测下限电压
		{
			if (BattNuFlag[i] == 1)
			{
				BattNuFlag[i] = 2;	// 核容成功
				NuFinshFlag[i] = 1; // 核容成功过标志位
				gCoBattPara.gCoBattId[i].Batt_SOH = (gu16_BACAP[i] * 100) / (gCoBattPara.gCoBattId[i].Batt_CAP / 10);
				if (gCoBattPara.gCoBattId[i].Batt_SOH > 1000)
				{
					gCoBattPara.gCoBattId[i].Batt_SOH = 1000;
				}
				gCoBattPara.gCoBattId[i].BattEle = gu16_BACAP[i];

				gu16_BACAP[i] = 0;
				gCoBattPara.gCoBattId[i].Batt_SOC = 0;
				gCoBattPara.gCoBattId[i].Nu_Year = gTimer.year;
				gCoBattPara.gCoBattId[i].Nu_Mon = gTimer.mon;
				gCoBattPara.gCoBattId[i].Nu_Day = gTimer.day;
				gCoBattPara.gCoBattId[i].Nu_Hour = gTimer.hour;
				gCoBattPara.gCoBattId[i].Nu_Min = gTimer.min;
				gCoBattPara.gCoBattId[i].Nu_Sec = gTimer.sec;

				gCoBattPara.gCoBattId[i].Star_Nu = 0;
				gs16_SOCtmp[i] = 0;
				if (gCoBattPara.DisCharge_Mode == 2 || gCoBattPara.DisCharge_Mode == 3) // 如果是优先级核容，完成后切换优先级
				{
					DChange_FLAG[i] = 1;
				}
			}
		}
	}

	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
	{
		u8 i = Deal_OnlineFun(j_num);
		if (i == 0xFF)
		{
			continue;
		}

		if (BattNuFlag[i] != 2)
		{
			break;
		}

		if (j_num == pModule->m_batdcCount - 1)
		{

			Act_Flag = 0;
			gCoBattPara.Nu_Time = gCoBattPara.Nuclear_T * 3600; // 都核容成功,周期重新开始
			gu8_Act_AllowFlag = 0;
			memset(BattNuFlag, 0, sizeof(BattNuFlag));
			if (gCoBattPara.pb_onff == 1)
			{
				pcanruleln->GetDCDC_Para(0, GET_OUT_V); // 避免核容完后在尖高峰时刻，有铅酸，再获取一次此时的母线电压，设置此时的母线电压为放电电压，避免给铅酸充电（铅酸不做错峰放电）
			}
		}
	}
}
*/
void battco::SOH_cal()
{
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC); // 电池电压
	//放电
	if (ShutDownFlag == 1 || ((SysCurState_para.cur_typeAndclr.st_type == Discharge_mode) && gWorkShiftMode != 0)) // 放电
	{
		for(u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (i == 0xff)
			{
				continue;
			}
			if(BattStatusFlag[i] == 1)
			{
				Current_DisCap[i] = gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP;
				ChargeFUll[i] = 1;
			}
			else
			{
				if((BattV[DCbuf[i]] * 10) <= gDCDC_para[i].BatMin_V)
				{
					if(ChargeFUll[i] == 1)
					{
						Current_DisCap[i] = gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP - Current_DisCap[i];
						gCoBattPara.gCoBattId[i].BattEle = Current_DisCap[i];
						pgh52c0->writeI2C2(COMGPARA_START + DCDCpara_array + i * DCDC_Para_LEN + Battele, (u8 *)&gCoBattPara.gCoBattId[i].BattEle, 2);	
						gCoBattPara.gCoBattId[i].Batt_SOH = (Current_DisCap[i] * 100) / (gCoBattPara.gCoBattId[i].Batt_CAP / 10);
						pgh52c0->writeI2C2(COMGPARA_START + DCDCpara_array + i * DCDC_Para_LEN + BattSOH, (u8 *)&gCoBattPara.gCoBattId[i].Batt_SOH, 2);			
					}
					
					if (gCoBattPara.gCoBattId[i].Batt_SOH > 1000)
					{
						gCoBattPara.gCoBattId[i].Batt_SOH = 1000;
					}
				}
			}
		}
	}
	//充电
	else
	{
		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (i == 0xFF)
			{
				continue;
			}
			ChargeFUll[i] = 0;
		}
	}
}
/*
void battco::Deal_ImpCap()
{
	u32 Total_cap = 0;	 // 电池加起来剩余容量
	u32 Reserve_Cap = 0; // 应该要保留的容量
						 // u16 *lu16p_BusV=((u16 *)pModuledata->GetDataAddr(VOLTAGE));//母线电压
						 // if (gCoBattPara.DisCharge_Mode == 2 || gCoBattPara.DisCharge_Mode == 3) // 优先放电模式时，最低优先级放电电池总容量的预留比例。
						 // {
						 // 	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
						 // 	{
						 // 		u8 i = Deal_OnlineFun(j_num);
						 // 		if (i == 0xff)
						 // 		{
						 // 			continue;
						 // 		}
						 // 		if (gCoBattPara.gCoBattId[i].DisCharge_priority == DisMinPri) // 优先级
						 // 		{
						 // 			if (NuFinshFlag[i] != 1) // 没有核容成功过用额定容量
						 // 			{
						 // 				Total_cap += (gCoBattPara.gCoBattId[i].Batt_CAP / 10) * gCoBattPara.gCoBattId[i].Batt_SOC;
						 // 				// 重要预留容量=容量*放电容量系数*重要预留系数
						 // 				Reserve_Cap += (gCoBattPara.gCoBattId[i].Batt_CAP / 10) * gCoBattPara.gCoBattId[i].DisCAP_Count * gCoBattPara.Import_CapCount;
						 // 			}
						 // 			else // 实际容量
						 // 			{
						 // 				Total_cap += (gCoBattPara.gCoBattId[i].BattEle / 10) * gCoBattPara.gCoBattId[i].Batt_SOC;
						 // 				Reserve_Cap += (gCoBattPara.gCoBattId[i].BattEle / 10) * gCoBattPara.gCoBattId[i].DisCAP_Count * gCoBattPara.Import_CapCount;
						 // 			}
						 // 		}
						 // 	}
						 // }
						 // else // 共放
						 // {
						 // 	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
						 // 	{
						 // 		u8 i = Deal_OnlineFun(j_num);
						 // 		if (i == 0xFF)
						 // 		{
						 // 			continue;
						 // 		}
						 // 		if (NuFinshFlag[i] != 1) // 没有核容成功过用额定容量
						 // 		{
						 // 			Total_cap += (gCoBattPara.gCoBattId[i].Batt_CAP / 10) * gCoBattPara.gCoBattId[i].Batt_SOC;
						 // 			// 重要预留容量=容量*放电容量系数*重要预留系数
						 // 			Reserve_Cap += (gCoBattPara.gCoBattId[i].Batt_CAP / 10) * gCoBattPara.gCoBattId[i].DisCAP_Count * gCoBattPara.Import_CapCount;
						 // 		}
						 // 		else // 实际容量
						 // 		{
						 // 			Total_cap += (gCoBattPara.gCoBattId[i].BattEle / 10) * gCoBattPara.gCoBattId[i].Batt_SOC;
						 // 			Reserve_Cap += (gCoBattPara.gCoBattId[i].BattEle / 10) * gCoBattPara.gCoBattId[i].DisCAP_Count * gCoBattPara.Import_CapCount;
						 // 		}
						 // 	}
						 // }

	// if (Manual_Nu == 1 || (Act_Flag == 1 && gu8_Act_AllowFlag == 1)) // 核容的时候不看重要预留
	// {
	// 	if (gCoBattPara.Nu_BusV <= gSetfloatV * 10) // 如果核容电压比浮充低 则+0.5V
	// 	{
	// 		gCoBattPara.Nu_BusV = gSetfloatV * 10 + 500;
	// 	}

	// 	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
	// 	{
	// 		u8 i = Deal_OnlineFun(j_num);
	// 		if (gDCDC_para[i].BusMax_V != gCoBattPara.Nu_BusV)
	// 		{

	// 			pcanruleln->SetDCDC_Para(0, gCoBattPara.Nu_BusV, SET_MAX_V);
	// 			pcanruleln->GetDCDC_Para(0, SET_MAX_V);
	// 			break; // 广播后就可以退出了，避免不断下发广播
	// 		}
	// 	}
	// }
	// else
	// {

	if (Total_cap <= Reserve_Cap)
	{
		// 共放的时候总容量小于重要负载容量
		// 广播设置母排侧上限电压44V

		if (((gCoBattPara.DisCharge_Mode == 2 || gCoBattPara.DisCharge_Mode == 3) && DisChargePri_Now == DisMinPri) || (gCoBattPara.DisCharge_Mode == 0) || (gCoBattPara.DisCharge_Mode == 1))
		{
			for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			{
				u8 i = Deal_OnlineFun(j_num);
				if (i == 0xff)
				{
					continue;
				}

				if (gDCDC_para[i].BusMax_V != gCoBattPara.Import_V)
				{
					//新版本升级
					if (gDCDC_para[i].BusMin_V > gCoBattPara.Import_V)
					{
						gu8_Setminflag = 1;
						pcanruleln->SetDCDC_Para(0, gCoBattPara.Import_V, SET_MIN_V);
						pcanruleln->GetDCDC_Para(0, SET_MIN_V);
						break;
					}
					else
					{
						pcanruleln->SetDCDC_Para(0, gCoBattPara.Import_V, SET_MAX_V);
						pcanruleln->GetDCDC_Para(0, SET_MAX_V);

						break;
					}
				}
			}
		}
		else if (DisChargePri_Now != DisMinPri)
		{
			for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			{
				u8 i = Deal_OnlineFun(j_num);
				if (i == 0xff)
				{
					continue;
				}
				if (gDCDC_para[i].BusMax_V != gCoBattPara.Normal_V)
				{
					pcanruleln->SetDCDC_Para(0, gCoBattPara.Normal_V, SET_MAX_V);
					pcanruleln->GetDCDC_Para(0, SET_MAX_V);
					break;
				}
			}
		}
	}
	else
	{
		gu8_Setminflag = 0;

		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (gDCDC_para[i].BusMax_V != gCoBattPara.Normal_V)
			{
				//新版本升级
				if (gDCDC_para[i].BusMin_V > gCoBattPara.Normal_V) // 不太可能   科学设置
				{
					pcanruleln->SetDCDC_Para(0, gCoBattPara.Normal_V, SET_MIN_V);
					pcanruleln->GetDCDC_Para(0, SET_MIN_V);
					break;
				}
				else
				{
					pcanruleln->SetDCDC_Para(0, gCoBattPara.Normal_V, SET_MAX_V);
					pcanruleln->GetDCDC_Para(0, SET_MAX_V);
					break; // 广播后就可以退出了，避免不断下发广播
				}
			}
		}
	}
	// }
}
*/
u16 static_busV = 0;
extern u8 changeflag;
void battco::Set_UpLimitBus()
{
	static u8 flag = 1;
	u16 BusV = *(u16 *)&gpSysData[DCVOLTAGE]; // 母线电压
	if (flag)
	{
		static_busV = BusV;
		flag = 0;
	}
	u16 UplimitV = (static_busV + syspara_setting.Dis_Vol_Diff * 10); //100
	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
	{
		u8 i = Deal_OnlineFun(j_num);
		if (i == 0xff)
		{
			continue;
		}
		if (UplimitV != gDCDC_para[i].BusMax_V || changeflag)
		{
			if (gDCDC_para[i].BusMax_V != UplimitV)
			{
				if (UplimitV <= syspara_setting.MAXDV && UplimitV >= syspara_setting.MINDV)
				{
					pcanruleln->SetDCDC_Para(0, UplimitV * 10, SET_MAX_V);
					pcanruleln->GetDCDC_Para(0, SET_MAX_V);
					changeflag = 0;
					break;
				}
				else if (UplimitV > syspara_setting.MAXDV)
				{
					pcanruleln->SetDCDC_Para(0, syspara_setting.MAXDV * 10, SET_MAX_V);
					pcanruleln->GetDCDC_Para(0, SET_MAX_V);
					changeflag = 0;
					break;
				}
				else if (UplimitV < syspara_setting.MINDV)
				{
					pcanruleln->SetDCDC_Para(0, syspara_setting.MINDV * 10, SET_MAX_V);
					pcanruleln->GetDCDC_Para(0, SET_MAX_V);
					changeflag = 0;
					break;
				}
			}
		}
	}
}

void battco::Batt_DisChargeCo()
{

	u8 *pModuleWRANNING = (u8 *)pModuledata->GetDataAddr(WRANNING);
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC); // 电池电压
	u8 *DCDConoff = (u8 *)pModuledata->GetDataAddr(ONOFF);
	u16 *lu16p_BusV = ((u16 *)pModuledata->GetDataAddr(VOLTAGE)); // 母线电压

	pcanruleln->GetDCDC_Para(0, GET_OUT_I); // 在放电任务里检测母线电流有无超负载

	// 计算相关数据SOC
	this->DealDisCharge();
	/*
	if (gCoBattPara.pb_onff == 1) // 有铅酸时在充电逻辑下母排侧上限电压跟随母排下限值
	{
		pcanruleln->GetDCDC_Para(0, GET_OUT_V); // 在铅酸放电任务里需跟随母线电压

		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (i == 0xff)
			{
				continue;
			}

			if (Act_Flag == 1 && gu8_Act_AllowFlag == 1) // 核容
			{
				Set_Flag = 0;
				Set_Flag2 = 0;
				if (gCoBattPara.Nu_BusV <= gSetfloatV * 10) // 如果核容电压比浮充低 则+0.5V
				{
					gCoBattPara.Nu_BusV = gSetfloatV * 10 + 500;
				}

				if (gDCDC_para[i].BusMax_V != gCoBattPara.Nu_BusV) // 核容时，不等于核容电压则发送
				{
					if (gDCDC_para[i].BusMin_V != gCoBattPara.TurnDCharge_BusV)
					{
						pcanruleln->SetDCDC_Para(0, gCoBattPara.TurnDCharge_BusV, SET_MIN_V);
						pcanruleln->GetDCDC_Para(0, SET_MIN_V);
						break;
					}
					else
					{
						pcanruleln->SetDCDC_Para(0, gCoBattPara.Nu_BusV, SET_MAX_V);
						pcanruleln->GetDCDC_Para(0, SET_MAX_V);

						break;
					}
				}
			}
			else if ((ACRunMode == SpikeMode || ACRunMode == PeakMode) && gWorkShiftMode != 0) // 尖高峰 放电电压比浮充电压高0.5V
			{

				if (lu16p_BusV[DCbuf[i]] * 10 > gSetfloatV * 10 - 500) // 在无停电标志位时用作认为恢复市电 可以重设PB_V
				{
					Set_Flag = 0; // 进入停电时重设PB_V
				}

				if (Pb_V < gSetfloatV * 10) // 在尖高峰 PB_V比浮充还低则重设
				{
					Set_Flag2 = 0;
				}

				if (Set_Flag2 == 0 && Set_Flag == 0)
				{
					if ((*(u16 *)&gpSysData[DCVOLTAGE]) * 10 + 500 >= gCoBattPara.TurnDCharge_BusV)
					{
						Pb_V = (*(u16 *)&gpSysData[DCVOLTAGE]) * 10 + 500;
					}
					else
					{
						Pb_V = gCoBattPara.TurnDCharge_BusV;
					}

					Set_Flag2 = 1;
				}

				if (gDCDC_para[i].BusMax_V != Pb_V)
				{
					pcanruleln->SetDCDC_Para(0, Pb_V, SET_MAX_V);
					pcanruleln->GetDCDC_Para(0, SET_MAX_V);
					break;
				}

				if (gDCDC_para[i].BusMin_V != Pb_V - 1000 && Pb_V - 1000 < gCoBattPara.TurnDCharge_BusV) // 母排下限
				{
					pcanruleln->SetDCDC_Para(0, Pb_V - 1000, SET_MIN_V);
					pcanruleln->GetDCDC_Para(0, SET_MIN_V);
					break;
				}
			}
			else // 停电
			{
				if (Set_Flag == 0)
				{
					//						if(lu16p_BusV[DCbuf[i]]*10 >53000)		//避免尖峰后进入这里已高电压放电 对 Pb 充电，导致放电电压不断递增   尖->停电->低谷->尖->低谷   就会出现该情况
					//						{
					//							break;
					//						}

					if (lu16p_BusV[DCbuf[i]] * 10 >= gCoBattPara.TurnDCharge_BusV)
					{
						Pb_V = lu16p_BusV[DCbuf[i]] * 10;
					}
					else
					{
						Pb_V = gCoBattPara.TurnDCharge_BusV;
					}

					Set_Flag = 1;
				}

				if (gDCDC_para[i].BusMin_V != Pb_V - 1000 && Pb_V - 1000 < gCoBattPara.TurnDCharge_BusV) // 母排下限
				{
					pcanruleln->SetDCDC_Para(0, Pb_V - 1000, SET_MIN_V);
					pcanruleln->GetDCDC_Para(0, SET_MIN_V);
					break;
				}

				if (gDCDC_para[i].BusMax_V != Pb_V) // 母线电压（铅酸电压）不等于放电电压（母排侧上限值）则发送
				{

					pcanruleln->SetDCDC_Para(0, Pb_V, SET_MAX_V);
					pcanruleln->GetDCDC_Para(0, SET_MAX_V);

					break;
				}
			}
		}
		if (Act_Flag == 0 && ACRunMode != SpikeMode && ACRunMode != PeakMode) // 无市电标志位时   尖高峰会抬高电压 影响判断
		{
			for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			{
				u8 i = Deal_OnlineFun(j_num);
				if (lu16p_BusV[DCbuf[i]] * 10 > gSetfloatV * 10 - 500 && gDCDC_para[i].BusMax_V < gSetfloatV * 10 - 500) // 母线电压（铅酸电压）大于浮充电压设定值-0.5V   如果放电电压是53V呢	除非母排下限值设置53V（不合理）
				{
					ShutDownFlag = 0; // 恢复市电
					return;
				}
			}
		}
		memset(gu8_SetChargeNum, 0, sizeof(gu8_SetChargeNum));
	}
	else // 无铅酸电池
	*/
	{

		if (DownFlag == 0)
		{
			// this->Deal_ImpCap(); // 根据普通/重要负载、核容电压设置母排侧上限电压  若下限比上限高则下限值=上限值-1V；
			this->Set_UpLimitBus();
		}
		// 增加整流模块掉线处理
		// 只有无市电、无铅酸、无核容、非尖高峰才可以下拉
		if (DownFlag == 1)
		{
			pcanruleln->GetDCDC_Para(0, GET_OUT_V);

			if (gu16_DownTime == 0) // 下拉3s后再检测母线电压
			{
				DownFlag = 0;
				for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
				{
					u8 i = Deal_OnlineFun(j_num);
					if (lu16p_BusV[DCbuf[i]] * 10 > 53000) // 只要有一个母线电压>53V就认为有市电   主界面的直流电压有误差所以使用模块母线电压
					{
						DownFlag = 0;
						ShutDownFlag = 0; // 恢复市电
						return;
					}
				}
			}
		}

		if (Downtime == 0) // 核容、有铅酸、gAcFlag==1、尖高峰的时候不进行倒计时
		{
			Downtime = 1800; // 半小时
			DownFlag = 1;

			for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			{
				u8 i = Deal_OnlineFun(j_num);

				//						if(gDCDC_para[i].BusMax_V>53500 && gDCDC_para[i].BusMax_V!=gCoBattPara.g_BusMinV+1000 &&gCoBattPara.g_BusMinV+1000<=53500)//(放电电压)母线电压>53.5V才需要 将放电电压拉低至52V（需要考虑母排下限）   假设下限值52.5V就不拉了？
				if (gDCDC_para[i].BusMax_V > 53500)
				{

					/*等待新版升级*/
					if (gDCDC_para[i].BusMin_V > 52000) // 母排下限可与母排上限一直
					{
						pcanruleln->SetDCDC_Para(0, 52000, SET_MIN_V);
						pcanruleln->GetDCDC_Para(0, SET_MIN_V);
					}

					pcanruleln->SetDCDC_Para(0, 52000, SET_MAX_V); // 整流模块默认值53.5V，普通负载输出电压或重要负载输出电压设置
					pcanruleln->GetDCDC_Para(0, SET_MAX_V);
					break; // 广播后就可以退出了，避免不断下发广播
				}
			}

			gu16_DownTime = 3; // 下拉3s后再检测母线电压
		}

		memset(gu8_SetChargeNum, 0, sizeof(gu8_SetChargeNum));
	}

	if (this->SetDisCharge() == true) // 设置放电
	{

		// 在切换放电模式的时候将当前放电优先级设置为1

		//if (Act_Flag == 0) // 只有不是主动核容 并且是优先放电模式的时候才切优先级
		{
			for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			{
				u8 i = Deal_OnlineFun(j_num);
				if (i == 0xff)
				{
					continue;
				}
				if (gCoBattPara.gCoBattId[i].DisCharge_priority == DisChargePri_Now - 1 && DisChargePri_Now > 1) // 因为优先级在高于电池测下限电压0.5V就已经切换了，判断放空优先级要-1
				{
					if ((BattV[DCbuf[i]] * 10) <= gDCDC_para[i].BatMin_V || 
					gCoBattPara.gCoBattId[i].Batt_SOC <= gCoBattPara.gCoBattId[i].DisCAP_Count * 10 || 
					1000 - gCoBattPara.gCoBattId[i].Batt_SOC <= gCoBattPara.gCoBattId[i].Safe_CapCoe * 10) // 电池电压小于电池测下限电压
					{
						if (DCDConoff[DCbuf[i]] != 1)
						{
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 1, SET_ONOFF); // 关机

							pcanruleln->GetDCDC_Para(0, GET_STATUS);
						}

						AheadOp_Flag[i] = 2;

						gCoBattPara.gCoBattId[i].Batt_SOC = 0;
						gs16_SOCtmp[i] = 0;
					}
				}
				else // （即除了优先级-1的电池），或共放模式，或该优先级下的电池一个放空另一个电池电压还没<截止电压+0.5V
				{
					if(((BattV[DCbuf[i]]*10)<=gDCDC_para[i].BatMin_V+200 || 
					gCoBattPara.gCoBattId[i].Batt_SOC <= (gCoBattPara.gCoBattId[i].DisCAP_Count - 10) * 10|| 
					1000 - gCoBattPara.gCoBattId[i].Batt_SOC <= (gCoBattPara.gCoBattId[i].Safe_CapCoe + 10) * 10)
					&& SaveICflag[i]==0)//电池电压小于电池测下限电压+0.2V 则保存
					{
						SaveICflag[i]=1;
						gu16_E2Ptime=0;        //保存I2C
					}

					if ((BattV[DCbuf[i]] * 10) <= gDCDC_para[i].BatMin_V || 
					gCoBattPara.gCoBattId[i].Batt_SOC <= gCoBattPara.gCoBattId[i].DisCAP_Count * 10|| 
					1000 - gCoBattPara.gCoBattId[i].Batt_SOC <= gCoBattPara.gCoBattId[i].Safe_CapCoe * 10) // 电池电压小于电池测下限电压
					{

						gCoBattPara.gCoBattId[i].Batt_SOC = 0;
						gs16_SOCtmp[i] = 0;
						if (DCDConoff[DCbuf[i]] != 1)
						{
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 1, SET_ONOFF);

							pcanruleln->GetDCDC_Para(0, GET_STATUS);
						}

						AheadOp_Flag[i] = 2;
					}
				}

				if (gCoBattPara.gCoBattId[i].DisCharge_priority == DisChargePri_Now && (gCoBattPara.DisCharge_Mode == 2 || gCoBattPara.DisCharge_Mode == 3)) // 该优先级下的电池  并且小于放电优先级才Change
				{
					if ((BattV[DCbuf[i]] * 10) <= gDCDC_para[i].BatMin_V + 500 && DisChargePri_Now < DisMinPri) // 低于下限电压+0.5V开启下一优先级    最低优先级要放空了才能切换下一优先级
					{
						DChange_FLAG[i] = 1;
						if (AheadOp_Flag[i] == 0)
						{
							AheadOp_Flag[i] = 1;
						}
						memset(gu8_SetDischargeNum, 0, sizeof(gu8_SetDischargeNum));
					}
					else if (Alarm_Flag[i] == 1) // 有告警
					{
						DChange_FLAG[i] = 1;
					}
					else if (BattV[DCbuf[i]] * 10 < gDCDC_para[i].BatMin_V + gCoBattPara.gCoBattId[i].Batt_LowDiffer && DCDConoff[DCbuf[i]] != 0) // 关机并且小于截止电压＋回差则认为SOC=0;
					{
						DChange_FLAG[i] = 1;
					}
					//							else if(gCoBattPara.gCoBattId[i].Batt_SOC==0)	//如果放空了，切换优先级 因为告警消除后会从优先级1开始
					//							{
					//								DChange_FLAG[i]=1;
					//							}
					// 如果放空了，切换优先级 因为告警消除后会从优先级1开始
				}
			}
		}

		this->Deal_PriSwit(1); // 判断是否需要切换下一优先级

		// if (Act_Flag == 1 || Manual_Nu == 1)
		// {
		// 	this->Deal_NuJud(); // 核容处理
		// }
	}
}

void battco::SetCharge()
{
	u8 *pModuleWRANNING = (u8 *)pModuledata->GetDataAddr(WRANNING);
	u8 *DCDConoff = (u8 *)pModuledata->GetDataAddr(ONOFF);
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC);			 // 电池电压
	s16 *BattI = (s16 *)pModuledata->GetDataAddr(CURRENT_AC);			 // 电池电流
	u8 *plimitdat = ((u8 *)pModuledata->GetDataAddr(LIMIT_CURR_STATUS)); //
	u16 I_tmp = 0;

	if (gCoBattPara.Charge_Mode == 0) // 共充
	{
		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (i == 0xff)
			{
				continue;
			}
			if ((BattV[DCbuf[i]] * 10) < gDCDC_para[i].BatMax_V) // 小于电池测上限电压才设置充电
			{

				// 设置充电限流值
				// if (NuFinshFlag[i] == 1)
				// {
					I_tmp = gCoBattPara.gCoBattId[i].Charge_Count * gCoBattPara.gCoBattId[i].BattEle / 10 * 10; // 协议只能保存到一位小数，所以/10舍去末尾，再放大10倍
				// }
				// else
				// {
				// 	I_tmp = gCoBattPara.gCoBattId[i].Charge_Count * gCoBattPara.gCoBattId[i].Batt_CAP / 10 * 10;
				// }
				if (I_tmp > 10000 && gCoBattPara.gCoBattId[i].Charge_LimitI != 10000)
				{

					pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 10000, SET_LIM_I);
					pcanruleln->GetDCDC_Para(0, SET_LIM_I);
				}
				else if (gCoBattPara.gCoBattId[i].Charge_LimitI != I_tmp && I_tmp <= 10000)
				{
					pcanruleln->SetDCDC_Para(DCbuf[i] + 1, I_tmp, SET_LIM_I);
					pcanruleln->GetDCDC_Para(0, SET_LIM_I);
				}

				if (gCoBattPara.gCoBattId[i].DCMode != 0 && gu8_SetChargeNum[i] < 15) // 不是充电模式的话继续设置
				{
					pcanruleln->SetDCDC_Para(0, 0, SET_CHARGE);
					for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
					{
						u8 i = Deal_OnlineFun(j_num);
						gu8_SetChargeNum[i]++;
					}
					pcanruleln->GetDCDC_Para(0, GET_DCMODE);
					break;
				}

				if (gCoBattPara.gCoBattId[i].DCMode == 0) // 如果是充电模式
				{
					if (plimitdat[DCbuf[i]] != 0 && gu8_StatuFlag[i] == 1) // 不等于放电状态的时候可以置15
					{
						gu8_SetChargeNum[i] = 15;
					}
				}
			}
		}
	}
	else if (gCoBattPara.Charge_Mode == 1) // 优先充
	{
		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (i == 0xff)
			{
				continue;
			}
			if (gCoBattPara.gCoBattId[i].DCMode != 0 && gu8_SetChargeNum[i] < 15) // 不是充电模式的话继续设置
			{
				pcanruleln->SetDCDC_Para(0, 0, SET_CHARGE); // 广播设置充电模式，避免出现在充电逻辑下有放电模式
				for (u8 k_num = 0; k_num < DCDC_NUM; k_num++)
				{
					gu8_SetChargeNum[k_num]++;
				}
				pcanruleln->GetDCDC_Para(0, GET_DCMODE);
			}

			if (gCoBattPara.gCoBattId[i].Charge_priority == ChargePri_Now) // 该充电优先级下的电池
			{
				if ((BattV[DCbuf[i]] * 10) < gDCDC_para[i].BatMax_V) // 小于电池测上限电压才设置充电
				{
					// 设置充电限流值
					// if (NuFinshFlag[i] == 1)
					// {
						I_tmp = gCoBattPara.gCoBattId[i].Charge_Count * gCoBattPara.gCoBattId[i].BattEle / 10 * 10;
					// }
					// else
					// {
					// 	I_tmp = gCoBattPara.gCoBattId[i].Charge_Count * gCoBattPara.gCoBattId[i].Batt_CAP / 10 * 10;
					// }

					if (I_tmp > 10000 && gCoBattPara.gCoBattId[i].Charge_LimitI != 10000)
					{

						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 10000, SET_LIM_I);
						pcanruleln->GetDCDC_Para(0, SET_LIM_I);
					}
					else if (gCoBattPara.gCoBattId[i].Charge_LimitI != I_tmp)
					{
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, I_tmp, SET_LIM_I);
						pcanruleln->GetDCDC_Para(0, SET_LIM_I);
					}

					if (gCoBattPara.gCoBattId[i].DCMode == 0) // 如果是充电模式并关机就设置开机
					{

						if (plimitdat[DCbuf[i]] != 0 && gu8_StatuFlag[i] == 1) // 在充电模式下不等于放电状态的时候可以置15
						{
							gu8_SetChargeNum[i] = 15;
						}
					}
				}

				if (gCoBattPara.gCoBattId[i].Batt_SOC >= 800 && ALLE_FLag == 0) // 充到80切下一个电池
				{

					Change_FLAG[i] = 1;
				}

				if (gCoBattPara.gCoBattId[i].Batt_SOC >= 1000 && ALLE_FLag == 1 && ALLT_FLag == 0) // 从80到充满后切换下一优先级  ,都充满了不切换优先级
				{
					if ((BattV[DCbuf[i]] * 10) > gDCDC_para[i].BatMax_V - 1000 && BattI[DCbuf[i]] < 200) // 电池电压大于上限值-1V， 防止实际没充满误判100%从而跳过该电池充电
					{
						Change_FLAG[i] = 1;
					}
				}

				if (Alarm_Flag[i] == 1) // 有告警
				{
					Change_FLAG[i] = 1;
				}
			}
			else // 不是该优先级下
			{
				if (gCoBattPara.gCoBattId[i].Charge_LimitI != 50) // 充电限流设置成0.5A
				{
					pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 50, SET_LIM_I);
					pcanruleln->GetDCDC_Para(0, SET_LIM_I);
				}
			}
		}
	}
}

void battco::SetStandby()
{
	u8 *pModuleWRANNING = (u8 *)pModuledata->GetDataAddr(WRANNING);
	u8 *DCDConoff = (u8 *)pModuledata->GetDataAddr(ONOFF);
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC);			 // 电池电压
	s16 *BattI = (s16 *)pModuledata->GetDataAddr(CURRENT_AC);			 // 电池电流
	u8 *plimitdat = ((u8 *)pModuledata->GetDataAddr(LIMIT_CURR_STATUS)); //
	u16 I_tmp = 50;

	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
	{
		u8 i = Deal_OnlineFun(j_num);
		if (i == 0xff)
		{
			continue;
		}
		if ((BattV[DCbuf[i]] * 10) < gDCDC_para[i].BatMax_V) // 小于电池测上限电压才设置充电
		{
			if(gCoBattPara.gCoBattId[i].Charge_LimitI != I_tmp)
			{
				pcanruleln->SetDCDC_Para(DCbuf[i] + 1, I_tmp, SET_LIM_I);
				pcanruleln->GetDCDC_Para(0, SET_LIM_I);
			}
			if (gCoBattPara.gCoBattId[i].DCMode != 0 && gu8_SetChargeNum[i] < 15) // 不是充电模式的话继续设置
			{
				pcanruleln->SetDCDC_Para(0, 0, SET_CHARGE);
				for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
				{
					u8 i = Deal_OnlineFun(j_num);
					gu8_SetChargeNum[i]++;
				}
				pcanruleln->GetDCDC_Para(0, GET_DCMODE);
				break;
			}

			if (gCoBattPara.gCoBattId[i].DCMode == 0) // 如果是充电模式
			{
				if (plimitdat[DCbuf[i]] != 0 && gu8_StatuFlag[i] == 1) // 不等于放电状态的时候可以置15
				{
					gu8_SetChargeNum[i] = 15;
				}
			}
		}
	}

}

void battco::Batt_ChargeCo()
{

	u16 *lu16p_BusV = ((u16 *)pModuledata->GetDataAddr(VOLTAGE)); // 母线电压
	u8 *DCDConoff = (u8 *)pModuledata->GetDataAddr(ONOFF);

	// 要避免一直设置！！！
	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
	{
		u8 i = Deal_OnlineFun(j_num);
		if (i == 0xFF)
		{
			continue;
		}

		if (gDCDC_para[i].BusMin_V != syspara_setting.MINDV * 10) // 需要铅酸先充，再到锂电充
		{
			/*  新版升级*/
			if (gDCDC_para[i].BusMax_V < syspara_setting.MINDV * 10) // 若母排上限<母排下限值，则母排上限与母排下限一致
			{
				pcanruleln->SetDCDC_Para(0, syspara_setting.MINDV * 10, SET_MAX_V);
				pcanruleln->GetDCDC_Para(0, SET_MAX_V);
				break;
			}
			else
			{
				pcanruleln->SetDCDC_Para(0, syspara_setting.MINDV * 10, SET_MIN_V); // 设置母排下限值
				pcanruleln->GetDCDC_Para(0, SET_MIN_V);
				break;
			}
		}

		if (lu16p_BusV[DCbuf[i]] * 10 >= syspara_setting.MINDV * 10 && Recover_Time == 0) // 母线电压>母排下限 && 维持5分钟  才能开机
		{

			if (DCDConoff[DCbuf[i]] != 0)
			{
				pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_ONOFF);
				pcanruleln->GetDCDC_Para(0, GET_STATUS);
			}

			if (BattLowVFlag[i] == 1) // 双向DCDC电池欠压
			{
				pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 1, SET_ACT_BATT);
				pcanruleln->GetDCDC_Para(0, GET_STATUS);
			}
		}
	}
	/*
	if (*(s16 *)&gpSysData[TOTAL_BATTI] < (-20) && gCoBattPara.pb_onff == 1) // 有铅酸&&铅酸放电，锂电不能设置充电，若电压低于下限会将设置充电模式又自动转放电模式，次数大于15次后（后续增加电池侧下限压差指令）
	{
		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (i == 0xFF)
			{
				continue;
			}
			if (gCoBattPara.gCoBattId[i].Charge_LimitI != 50) // 充电限流设置成0.5A
			{
				pcanruleln->SetDCDC_Para(0, 50, SET_LIM_I);
				pcanruleln->GetDCDC_Para(0, SET_LIM_I);
				break;
			}
		}

		// 充电逻辑下铅酸不可能放电，只能说明没转到放电逻辑
		memset(gu8_SetChargeNum, 15, sizeof(gu8_SetChargeNum));
	}
	else */
	if (ShutDown_Delay == 0) // 在充电逻辑下1分钟还是放电模式 则认为停电	   第三重保障
	{
		memset(gu8_SetChargeNum, 15, sizeof(gu8_SetChargeNum));
		ShutDown_Delay = 60;
	}
	else
	{
		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (i == 0xFF)
			{
				continue;
			}
			// 设置充电模式
			if (lu16p_BusV[DCbuf[i]] * 10 >= syspara_setting.MINDV) // 母线电压高于转充电电压 才能设置充电模式 充电限流值   目的：避免在开机的情况下母线电压在母排下限临界值设充电又放电
			{
				if(SysCurState_para.cur_typeAndclr.st_type == Charge_mode)
				{
					this->SetCharge(); // 设置充电
				}
				else if(SysCurState_para.cur_typeAndclr.st_type == Standby_mode)
				{
					this->SetStandby(); // 设置待机
				}
			}
		}
	}

	// 计算SOC
	this->DealCharge();

	// 切换优先级
	this->Deal_PriSwit(0);
}

u8 Old_ModuleNum = 0;
void battco::Batt_CoPara()
{

	s16 *BattI = (s16 *)pModuledata->GetDataAddr(CURRENT_AC); // 电池电流
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC); // 电池电压
	u8 *typedata = (u8 *)pModuledata->GetDataAddr(MODULETYPE);
	u8 *phyaddr = ((u8 *)pModuledata->GetDataAddr(PHASEPOSITION)); // 模块物理地址
	u8 *DCDConoff = (u8 *)pModuledata->GetDataAddr(ONOFF);
	s16 *BUSI = (s16 *)pModuledata->GetDataAddr(CURRENT);		  // 母线电流
	u16 *lu16p_BusV = ((u16 *)pModuledata->GetDataAddr(VOLTAGE)); // 母线电压
	u8 dcdc_addr = 0;

	u8 lu8_Onladdr = 0;
	u16 lu16_Datatmp = 0;
	DisMinPri = 0;
	MinPri = 0;
	pModule->m_ModuleCommStatus = ((CanRuleLn *)pcanruleln)->m_ModuleAddrlistOK;
	gs16_totalI = 0;
	u16 lu16_TmpData = 0;

	memset(Online_addr, 0xFE, sizeof(Online_addr));
	SOH_cal();

	for (dcdc_addr = 0; dcdc_addr < pModule->m_pmoduleaddr[2]; dcdc_addr++) // 在获取模块数中找到双向DCDC
	{

		if ((((u32)1 << dcdc_addr) & pModule->m_ModuleCommStatus) != 0 && typedata[dcdc_addr] == BATTDCDC) // 是双向DCDC模块并在线
		{
			if (phyaddr[dcdc_addr] == 0 || phyaddr[dcdc_addr] > DCDC_NUM) // 排除物理地址为0  并且物理地址大于5
			{
				continue;
			}
			else
			{
				DCbuf[phyaddr[dcdc_addr] - 1] = dcdc_addr; // DCbuf[物理地址]=软件地址
			}
			Online_addr[lu8_Onladdr] = dcdc_addr;
			lu8_Onladdr++;
		}
	}


	if(Old_ModuleNum != lu8_Onladdr)
	{
		Old_ModuleNum = lu8_Onladdr;
		DisChargePri_Now = 1;
		ChargePri_Now = 1;
		memset(AheadOp_Flag, 0, sizeof(AheadOp_Flag));
	}

	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
	{
		u8 i = Deal_OnlineFun(j_num);
		if (i == 0xFF)
		{
			continue;
		}
		// gCoBattPara.gCoBattId[i].BattEle = gCoBattPara.gCoBattId[i].Batt_SOH * gCoBattPara.gCoBattId[i].Batt_CAP / 1000;
		gs16_totalI += BUSI[DCbuf[i]] / 10;

		// if (gCoBattPara.gCoBattId[i].BattEle != 0)
		// {
		// 	NuFinshFlag[i] = 1;
		// }
		// else
		// {
		// 	NuFinshFlag[i] = 0;
		// }

		// if (gCoBattPara.gCoBattId[i].BattEle != 0 && gs16_SOCtmp[i] == 0)
		// {
			gs16_SOCtmp[i] = gCoBattPara.gCoBattId[i].BattEle * gCoBattPara.gCoBattId[i].Batt_SOC / 1000;
		// }
		// else if (gs16_SOCtmp[i] == 0)
		// {
		// 	gs16_SOCtmp[i] = gCoBattPara.gCoBattId[i].Batt_CAP * gCoBattPara.gCoBattId[i].Batt_SOC / 1000;
		// }

		// 找到最小放/充电优先级
		if (gCoBattPara.gCoBattId[i].DisCharge_priority > DisMinPri)
		{
			DisMinPri = gCoBattPara.gCoBattId[i].DisCharge_priority;
		}

		if (gCoBattPara.gCoBattId[i].Charge_priority > MinPri)
		{
			MinPri = gCoBattPara.gCoBattId[i].Charge_priority;
		}

		if (BattI[DCbuf[i]] <= 100 && (BattV[DCbuf[i]] * 10) >= gDCDC_para[i].BatMax_V) // 大于等于电池上限并且小于1A充电电流则满电
		{
			BattStatusFlag[i] = 1; // 满电
		}
		else if ((BattI[DCbuf[i]] <= (-100) || BattI[DCbuf[i]] >= 200) && (BattV[DCbuf[i]] * 10) < gDCDC_para[i].BatMax_V) // 小于电池上限并且有2A充电电流 则不满电
		{
			BattStatusFlag[i] = 0; // 不满电
		}

		if (gDCDC_para[i].BatMax_V != gCoBattPara.gCoBattId[i].Batt_EquChargeV) // 电池测上限电压
		{
			pcanruleln->SetDCDC_Para(DCbuf[i] + 1, gCoBattPara.gCoBattId[i].Batt_EquChargeV, SET_BATT_MAXV);
			gDCDC_para[i].BatMax_V = gCoBattPara.gCoBattId[i].Batt_EquChargeV;
			pcanruleln->GetDCDC_Para(0, SET_BATT_MAXV);
		}

		if (gDCDC_para[i].BatMin_V != gCoBattPara.gCoBattId[i].DisCharge_cutoffV) // 电池测下限电压
		{
			pcanruleln->SetDCDC_Para(DCbuf[i] + 1, gCoBattPara.gCoBattId[i].DisCharge_cutoffV, SET_BATT_MINV);
			pcanruleln->GetDCDC_Para(0, SET_BATT_MINV);
		}

		if (gDCDC_para[i].BusMin_V != syspara_setting.MINDV * 10) // 母线侧下限电压
		{
			pcanruleln->SetDCDC_Para(0, syspara_setting.MINDV * 10, SET_MIN_V);
			pcanruleln->GetDCDC_Para(0, SET_MIN_V);
		}

		/*新版升级 */
		if ((BattLowDiffer[i] * 10) != gCoBattPara.gCoBattId[i].Batt_LowDiffer) // 电池压差
		{
			pcanruleln->SetDCDC_Para(DCbuf[i] + 1, gCoBattPara.gCoBattId[i].Batt_LowDiffer / 10, SET_BATTLOWDIFFER);

			pcanruleln->GetDCDC_Para(0, SET_BATTLOWDIFFER);
		}

		if (gCoBattPara.DisCharge_Mode == 0 || gCoBattPara.DisCharge_Mode == 2) // 自动共放，自动优先级放电模式
		{
			// if (NuFinshFlag[i] == 1) // 有核容完成 则用实际容量
			// {
				lu16_TmpData = gCoBattPara.gCoBattId[i].BattEle;
				lu16_Datatmp = ((lu16_TmpData / 1000) * 10) + ((lu16_TmpData % 1000) / 100);
				if (gCoBattPara.gCoBattId[i].DisEquI != lu16_Datatmp)
				{

					pcanruleln->SetDCDC_Para(DCbuf[i] + 1, lu16_Datatmp, SET_SHAREI); // 设置均流值
					gCoBattPara.gCoBattId[i].DisEquI = lu16_Datatmp;
					pcanruleln->GetDCDC_Para(0, SET_SHAREI);
				}
			// }
			// else
			// {
			// 	lu16_TmpData = gCoBattPara.gCoBattId[i].DisCAP_Count * gCoBattPara.gCoBattId[i].Batt_CAP / 10;
			// 	lu16_Datatmp = ((lu16_TmpData / 1000) * 10) + ((lu16_TmpData % 1000) / 100);
			// 	if (gCoBattPara.gCoBattId[i].DisEquI != lu16_Datatmp && Act_Flag == 0)
			// 	{

			// 		pcanruleln->SetDCDC_Para(DCbuf[i] + 1, lu16_Datatmp, SET_SHAREI); // 设置均流值
			// 		gCoBattPara.gCoBattId[i].DisEquI = lu16_Datatmp;
			// 		pcanruleln->GetDCDC_Para(0, SET_SHAREI);
			// 	}
			// }
		}
		// else // 手动共放，手动优先级放电模式
		// {
		// 	lu16_TmpData = gCoBattPara.gCoBattId[i].Batt_CAP;
		// 	lu16_Datatmp = ((lu16_TmpData / 1000) * 10) + ((lu16_TmpData % 1000) / 100);
		// 	if (gCoBattPara.gCoBattId[i].DisEquI != lu16_Datatmp)
		// 	{

		// 		pcanruleln->SetDCDC_Para(DCbuf[i] + 1, lu16_Datatmp, SET_SHAREI); // 设置均流值
		// 		gCoBattPara.gCoBattId[i].DisEquI = lu16_Datatmp;
		// 		pcanruleln->GetDCDC_Para(0, SET_SHAREI);
		// 	}
		// }
		// if (Act_Flag == 1)
		// {
		// 	//					 lu16_TmpData=gCoBattPara.gCoBattId[i].DisCAP_Count*gCoBattPara.gCoBattId[i].Batt_CAP*gCoBattPara.gCoBattId[i].NuDisCharge_Count/10;			//核容放电限流值
		// 	lu16_TmpData = gCoBattPara.gCoBattId[i].Batt_CAP * gCoBattPara.gCoBattId[i].NuDisCharge_Count / 10 * 10; // 核容放电限流值
		// 	if (lu16_TmpData >= 10900)
		// 	{
		// 		if (gCoBattPara.gCoBattId[i].Dis_LimitI != 10900)
		// 		{
		// 			pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 10900, SET_CURRENT_LIMIT);
		// 			pcanruleln->GetDCDC_Para(0, SET_CURRENT_LIMIT);
		// 		}
		// 	}
		// 	else if (gCoBattPara.gCoBattId[i].Dis_LimitI != lu16_TmpData)
		// 	{
		// 		pcanruleln->SetDCDC_Para(DCbuf[i] + 1, lu16_TmpData, SET_CURRENT_LIMIT);
		// 		pcanruleln->GetDCDC_Para(0, SET_CURRENT_LIMIT);
		// 	}
		// }
		// else
		{
			// lu16_TmpData=gCoBattPara.gCoBattId[i].DisCAP_Count*gCoBattPara.gCoBattId[i].Batt_CAP*gCoBattPara.gCoBattId[i].DisCharge_Count/10;			//放电限流值
			lu16_TmpData = gCoBattPara.gCoBattId[i].Batt_CAP * gCoBattPara.gCoBattId[i].DisCharge_Count / 10 * 10; // 放电限流值
			if (lu16_TmpData >= 10900)
			{
				if (gCoBattPara.gCoBattId[i].Dis_LimitI != 10900)
				{
					pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 10900, SET_CURRENT_LIMIT);
					pcanruleln->GetDCDC_Para(0, SET_CURRENT_LIMIT);
				}
			}
			else if (gCoBattPara.gCoBattId[i].Dis_LimitI != lu16_TmpData)
			{
				pcanruleln->SetDCDC_Para(DCbuf[i] + 1, lu16_TmpData, SET_CURRENT_LIMIT);
				pcanruleln->GetDCDC_Para(0, SET_CURRENT_LIMIT);
			}
		}

		// if (gCoBattPara.gCoBattId[i].Dis_LimitI >= 10900)
		// {
		// 	gCoBattPara.gCoBattId[i].DisLim_Status = 1;
		// }
		// else
		// {
		// 	gCoBattPara.gCoBattId[i].DisLim_Status = 0;
		// }

		// if (gCoBattPara.gCoBattId[i].Charge_LimitI >= 10000)
		// {
		// 	gCoBattPara.gCoBattId[i].Lim_Status = 1;
		// }
		// else
		// {
		// 	gCoBattPara.gCoBattId[i].Lim_Status = 0;
		// }

		// if (gCoBattPara.gCoBattId[i].Star_Nu == 1) // 待开发
		// {

		// 	Manual_Nu = 1;
		// }

		if (lu16p_BusV[DCbuf[i]] * 10 < syspara_setting.MINDV) // 母线电压<母排下限值则重置五分钟
		{
			Recover_Time = syspara_setting.Delayed_boot*60;
		}
	}

	if (gAcFlag == 1) // 因DCDC模块自动转放电则认为停电ShutDownFlag=1，但如果来市电了，但是没有通讯gAcFlag无法变1，ShutDownFlag就会一直保持1
	{
		ShutDownFlag = 0;
		Set_Flag = 0;
		memset(gu8_SetChargeNum, 0, sizeof(gu8_SetChargeNum));
	}
}

// 在oleddisplay处P90 P91 P108 P109记得恢复注释   花屏测试 按下10S观察有没有重新显示

void battco::Batt_Co()
{

	if (pModule->m_batdcCount > 0) // 双向DCDC在线数>0
	{

		Batt_CoPara(); // 电池共管参数设置

		// 整流模块掉线不能用gAcFlag=0判断停电,用DCDC模块低于下限值判断停电，高于上限值判断来电
		if (ShutDownFlag == 1 || ((SysCurState_para.cur_typeAndclr.st_type == Discharge_mode) && gWorkShiftMode != 0)) // 放电
		{

			if (gPeakShaveOnoff == 1) // 削峰填谷
			{
				gu8_Dcdcstatus = 5;
			}
			// else if (Act_Flag == 1)
			// {
			// 	gu8_Dcdcstatus = 4;
			// }
			else if (gCoBattPara.DisCharge_Mode == 0 || gCoBattPara.DisCharge_Mode == 1)
			{
				gu8_Dcdcstatus = 2;
			}
			else if (gCoBattPara.DisCharge_Mode == 2 || gCoBattPara.DisCharge_Mode == 3)
			{
				gu8_Dcdcstatus = 3;
			}

			// if (Act_Flag == 1)
			// {
			// 	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			// 	{
			// 		u8 i = Deal_OnlineFun(j_num);
			// 		if (i == 0xFF)
			// 		{
			// 			continue;
			// 		}

			// 		if (BattStatusFlag[i] == 1) // 满足核容条件
			// 		{
			// 			if (BattNuFlag[i] == 0)
			// 			{

			// 				BattNuFlag[i] = 1;						  // 可以核容
			// 				gu8_Act_AllowFlag = 1;					  // 有满足核容条件的电池才能进入核容放电逻辑
			// 				memset(gu8_Itime, 60, sizeof(gu8_Itime)); // 重置成60
			// 			}
			// 		}
			// 	}
			// }

			memset(Soc_Delay, 30, sizeof(Soc_Delay));
			memset(Change_FLAG, 0, sizeof(Change_FLAG));
			ShutDown_Delay = 60;
			ChargePri_Now = 1;
			
			Batt_DisChargeCo();
		}
		else // 充电
		{
			for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			{
				u8 i = Deal_OnlineFun(j_num);
				if (i == 0xFF)
				{
					continue;
				}

				if (gu8_SetChargeNum[i] < 15) // 都大于15
				{
					break;
				}
				if (j_num == pModule->m_batdcCount - 1)
				{

					for (u8 k_num = 0; k_num < pModule->m_batdcCount; k_num++)
					{
						u8 k = Deal_OnlineFun(k_num);
						if (k == 0xFF)
						{
							continue;
						}

						if (gCoBattPara.gCoBattId[k].DCMode == 1) // 大于15并且有放电模式则认为是模块自动放电，没市电，进入放电控制逻辑
						{
							ShutDownFlag = 1; // 避免停电标志位失效或无停电标志位
//							if (gCoBattPara.pb_onff == 1)
//							{
//								pcanruleln->GetDCDC_Para(0, GET_OUT_V); // 有Pb时，在转放电逻辑前获取母线电压， 确保放电电压能够跟随Pb电压
//							}
							return;
						}
					}
				}
			}

			// if (Act_Flag == 1 && gWorkShiftMode == 0) // 错峰没开的时候
			// {
			// 	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			// 	{
			// 		if (BattStatusFlag[j_num] == 1 && BattNuFlag[j_num] != 2) // 在充电逻辑下充满了  周期到了找未核容过的电池
			// 		{
			// 			gu8_Act_AllowFlag = 1;
			// 			return;
			// 		}

			// 		if (j_num == pModule->m_batdcCount - 1)
			// 		{

			// 			gCoBattPara.Nu_Time += 10 * 3600;
			// 			Act_Flag = 0;
			// 			gu8_Act_AllowFlag = 0;
			// 		}
			// 	}
			// }

			// if (gPeakShaveOnoff == 1)
			// {
			// 	gu8_Dcdcstatus = 5;
			// }
			// else if (gCoBattPara.Charge_Mode == 0)
			// {
			// 	gu8_Dcdcstatus = 0;
			// }
			// else if (gCoBattPara.Charge_Mode == 1)
			// {
			// 	gu8_Dcdcstatus = 1;
			// }

			memset(gu8_SetDischargeNum, 0, sizeof(gu8_SetDischargeNum));
			memset(gu8_GetINum, 0, sizeof(gu8_GetINum));
			memset(DChange_FLAG, 0, sizeof(DChange_FLAG));
			memset(AheadOp_Flag, 0, sizeof(AheadOp_Flag));

			// for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			// {
			// 	u8 i = Deal_OnlineFun(j_num);
			// 	if (i == 0xFF)
			// 	{
			// 		continue;
			// 	}

			// 	if (BattNuFlag[i] != 2)
			// 	{
			// 		BattNuFlag[i] = 0; // 不可以核容
			// 	}
			// 	gu16_BACAP[i] = 0;
			// }

			DisChargePri_Now = 1;
			Downtime = 1800; // 半小时
			Set_Flag = 0;
			Set_Flag2 = 0;
			// if (gCoBattPara.pb_onff == 0) // 无铅酸时
			// {

				this->Set_UpLimitBus();
				// this->Deal_ImpCap(); // 设置母排上限值，目的 在停电时监控反应前可以以普通/重要负载输出电压   不能放在外面是因为在放电逻辑处需要下拉放电电压来判断停电
			// }
			// else // 有铅酸
			// {
			// 	/*  新升级软件 */
			// 	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			// 	{
			// 		u8 i = gbattco.Deal_OnlineFun(j_num);
			// 		if (i == 0xFF)
			// 		{
			// 			continue;
			// 		}

			// 		if (gDCDC_para[i].BusMax_V != gCoBattPara.TurnDCharge_BusV)
			// 		{
			// 			pcanruleln->SetDCDC_Para(0, gCoBattPara.TurnDCharge_BusV, SET_MAX_V); // 有铅酸时，在充电逻辑母排上限与母排下限一致
			// 			pcanruleln->GetDCDC_Para(0, SET_MAX_V);
			// 			break;
			// 		}
			// 	}
			// }

			// 电池测试时双向DCDC下拉47.5V
			if (pMonitor->m_workStatusModeFlag == TEST_MOD)
			{
				for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
				{
					u8 i = gbattco.Deal_OnlineFun(j_num);
					if (i == 0xFF)
					{
						continue;
					}
					if (gDCDC_para[i].BatMin_V != 47000)
					{
						pcanruleln->SetDCDC_Para(0, 47000, SET_MIN_V);
						pcanruleln->GetDCDC_Para(0, SET_MIN_V);
						break;
					}
				}
			}
			else
			{
				Batt_ChargeCo();
			}
		}
	}
	// 每隔六分写入EEPROM中
	if (gu16_E2Ptime == 0)
	{
		gu16_E2Ptime = 360;

		pgh52c0->writeI2C2(COMGPARA_START, (u8 *)&gCoBattPara, sizeof(gCoBattPara));
	}
}

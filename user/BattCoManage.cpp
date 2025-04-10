#include "BattCoManage.h"
#include "LiBattery.h"
#include "globalval.h"
#include <stddef.h>
#include <algorithm>

#define DAY_SECOND 600
#define INVALID_SLOT_ID 0xFF
#define BROADCAST 0

Co_BattPara gCoBattPara;
DCDC_Para gDCDC_para[DCDC_NUM];
battco gbattco;
Queue<u8> priorityThatWarning;

u8 BattStatusFlag[DCDC_NUM] = {0};	   // 电池状态  1：充满电   0：不满电
s8 BattNuFlag[DCDC_NUM] = {0};		   // 核容完成标志位  -1:电流小导致核容失败   0:未核容过  	1:核容中   2:核容完成
u8 NuFinshFlag[DCDC_NUM] = {0};		   // 该电池核容过一次 标志位

u8 DisChargePri_Now = 1;			   // 当前放电优先级
u8 ChargePri_Now = 1;				   // 当前充电优先级
u32 DisChargeFirstEle[DCDC_NUM] = {0}; // 用于计算放电SOC 每计算SOC前更新此时电量
u32 ChargeFirstEle[DCDC_NUM] = {0};	   // 用于计算充电SOC 每计算SOC前更新此时电量
u8 Act_Flag = 0;					   // 主动核容标志位
u8 DisCAPinit_flag[DCDC_NUM] = {0};
u8 CAPinit_flag[DCDC_NUM] = {0};
u8 Change_FLAG[DCDC_NUM] = {0};												 // 更换优先级标志位
u8 DChange_FLAG[DCDC_NUM] = {0};											 // 更换优先级标志位
u8 DisMinPri = 1;															 // 最小放电优先级（1是最大）
u8 MinPri = 1;																 // 最小充电优先级
u8 ALLE_FLag = 0;															 // SOC都>=80
u8 ALLT_FLag = 0;															 // SOC都=100
u8 DCbuf[DCDC_NUM] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};		 // DCbuf[物理地址]=软件地址
u8 Online_addr[DCDC_NUM] = {0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0xFE}; // 避免与DCDC_addr=0xFF相同引起判断错误
u8 gu8_Dcdcstatus;															 // 1363协议共管状态
u32 gu32_DCDCstatu[DCDC_NUM] = {0};											 // 告警状态
u8 gu8_SetChargeNum = 0;
u8 gu8_StatuFlag[DCDC_NUM] = {0};											 // 上电获取状态过一次
u16 gu16_E2Ptime = 360;														 // 写入EEPROM倒计时
u16 gu16_SOCtmp[DCDC_NUM] = {0};										     // 电池剩余电量
u8 gu8_Itime[DCDC_NUM] = {60, 60, 60, 60, 60, 60, 60, 60};					 // 核容时小电流计时一分钟
u16 gu16_BACAP[DCDC_NUM] = {0};												 // 核容时放电容量
u8 DCDC_List[2] = {1, DCDC_NUM};											 // 列表
u8 Save_Flag = 0;															 // 修改过参数标志位
s16 gs16_totalI = 0;														 // 母线总电流
s16 gs16_totalBatI = 0;
u8 ShutDownFlag = 0;														 // 模块自动转放电，认为停电进入放电控制逻辑
u8 BattLowVFlag[DCDC_NUM] = {0};											 // 双向DCDC电池欠压
u16 Downtime = PullDownTime;														 // 停电恢复判断下拉间隔时间
u8 gu16_DownTime = 0;														 // 下拉母线电压后延迟3s,然后判断是否来市电（无市电标志位）
u8 DownFlag = 0;															 // 无Pb时停电下拉标志位  每半小时下拉一次
u16 BattLowDiffer[DCDC_NUM] = {0};											 // 双向DCDC自动开机压差
u16 Recover_Time = 0;														 // 母线电压>母排下限时，延迟5分钟再給双向DCDC充电,初始化为0目的系统刚上电不用在充电逻辑处等5分钟再开机
u8 Alarm_Flag[DCDC_NUM] = {0};							   // 告警标志位  如果告警恢复了充放电优先级都从1开始检测
// u8 Soc_Delay[DCDC_NUM] = {30, 30, 30, 30, 30, 30, 30, 30}; // 满足满电条件后要维持30S才让SOC变成100%
u8 OverLimt_Flag = 0;									   // 超限流值标志位  （超当前优先级+Pri_Num）
u8 Pri_Num = 0;											   // 在超限流值时同时开启两个优先级电池   开启：（当前优先级+Pri_Num）
u8 Overtime = 0;										   // 超限流延时
u8 ShutDown_Delay = PowerOutageTime;									   // 在充电逻辑下1分钟还是放电模式 则认为停电	   第三重保障

u8 delayStart_Flag = 0;
u8 ChargeFUll[DCDC_NUM] = {0};
u32 Current_DisCap[DCDC_NUM] = {0};
u32 Current_ChargeCap[DCDC_NUM] = {0};

u16 UplimitV = 0;
u16 Cur_BusV = 0;
u8 ModeSwitch_Flag = 0;
u8 CurrentVGet_FLag = 0;
u8 setFromYdtFlag = 0;		//上行协议单点设置核容

extern u16 Total_SOC;
u32 Remain_Cap = 0;

u8 Recover_flag = 1;

u8 standby_flag = 0;
u8 Charge_flag = 0;
u8 DownAcFlag=0;
u8 GetBattv_Flag[DCDC_NUM] = {0};
u32 BattCapacity[DCDC_NUM] = {0};

u8 PullDown_Flag = 0;

u16 debugControlBattMinV = 0;
u8 DischargeStart = 0;
u8 isPeriodReached = 0;

extern u8 Pho_ExcessPower_Charge_Flag;

u8 Pre_RecNum = 0;
extern u8 DCDCLightFlag;
// 位操作辅助函数
bool isLightFlagSet(u8 physicalId){
    return (DCDCLightFlag & (1 << physicalId)) != 0;
}

void setLightFlag(u8 physicalId) {
    DCDCLightFlag |= (1 << physicalId);
}

void clearLightFlag(u8 physicalId) {
    DCDCLightFlag &= ~(1 << physicalId);
}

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

/*status : MODULE_0N 0 / MODULE_0FF 1
  type : 0 board / 1 num
*/
bool battco::RecControl(u8 status, u8 type)
{
	u8 *typedata = (u8 *)pModuledata->GetDataAddr(MODULETYPE);
	u8 *REConoff = (u8 *)pModuledata->GetDataAddr(ONOFF);

	// 判断整流数是否发生变化
	if(pModule->m_smrCount != Pre_RecNum)
	{
		if(pModule->m_smrCount > Pre_RecNum)
		{
			DownAcFlag = 0;
			ShutDown_Delay = PowerOutageTime;
		}
		Pre_RecNum = pModule->m_smrCount;
	}
	
	if(pModule->m_smrCount == 0)
	{
		return true;
	}

	u8 rec_count = 0;
	for(u8 i=0; i< pcanruleln->m_MoudleAccCount; i++)
	{
		if (typedata[i] == ACDC)
		{
			if(REConoff[i] != status)
			{
				pcanruleln->GetDCDC_Para(BROADCAST, GET_STATUS, ACDC);
				pcanruleln->SetModuleOnOff(type, status); // 打开所有整流模块
				break;
			}
			else
			{
				rec_count++;
				if(rec_count == pModule->m_smrCount)
				{
					return true;
				}
			}
		}
	}

	return false;
}

// 设置放电模式
bool battco::SetDisCharge()
{
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC); // 电池电压
	s16 *BattI = (s16 *)pModuledata->GetDataAddr(CURRENT_AC); // 电池电流
	u8 *plimitdat = ((u8 *)pModuledata->GetDataAddr(LIMIT_CURR_STATUS)); // 电池限流状态
	u8 *DCDConoff = (u8 *)pModuledata->GetDataAddr(ONOFF);				 // 0开机  1关机
	u16 Lim_Itmp = 0;													 // 当前优先级下的总放电限流值
	u16 Prilimit = 0;
	u16 LowPrilimit = 0;
	u8 Nu_OverLimitflag = 0;
	u32 NuTotal_limit = 0;
	u32 PriNu_limit = 0;
	u8 dcdcRightStatusNum = 0;
	if (gCoBattPara.DisCharge_Mode == 1)
	{
		// 超放电限流值处理
		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i_num = Deal_OnlineFun(j_num);
			if (i_num == 0xff)
			{
				continue;
			}

			if ((gCoBattPara.gCoBattId[i_num].DisCharge_priority <= DisChargePri_Now + Pri_Num) && (BattV[DCbuf[i_num]] * 10 > gDCDC_para[i_num].BatMin_V && DCDConoff[DCbuf[i_num]] == 0))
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
			
			if (gCoBattPara.gCoBattId[i_num].DisCharge_priority == DisChargePri_Now && BattNuFlag[i_num]==1) // 当前优先级下可核容的电池总放电限流值
			{
				PriNu_limit += gCoBattPara.gCoBattId[i_num].Dis_LimitI;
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

		if ((*(u16 *)&gpSysData[USER_CURR]) * 10 > Prilimit && *(u16 *)&gpSysData[USER_CURR] < 15000) // 负载电流超过当前优先级+prinum放电限流值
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

	/*if(DischargeStart == 1)//周期核容 
	{
		if(gCoBattPara.DisCharge_Mode==0 )//共放模式
		{
			for(u8 j_num=0;j_num<pModule->m_batdcCount;j_num++)
			{
				u8 i_num=Deal_OnlineFun(j_num);
				if(i_num==0xff)
				{
					continue;
				}
				
				if(BattNuFlag[i_num]==1)  //兼容周期核容中动环手动核容
				{
					// 核容限流值计算
					NuTotal_limit+=gCoBattPara.gCoBattId[i_num].Dis_LimitI;
				}
			}

			// 判断核容时是否超限流
			if((*(u16*)&gpSysData[USER_CURR])*10>NuTotal_limit)
			{
				Nu_OverLimitflag=1;
			}
			else
			{
				Nu_OverLimitflag=0;
			}
					
			for(u8 id = 0; id < pModule->m_batdcCount; id++)
			{
				u8 i=Deal_OnlineFun(id);
				if(i==0xff)
				{
					continue;
				}
				if(BattNuFlag[i] == 1)//核容启动标志位=1
				{
					if(gCoBattPara.gCoBattId[i].DCMode != RunningMode_Discharge)//不是放电模式的话继续设置
					{
						//设置放电模式
						pcanruleln->SetDCDC_Para(DCbuf[i]+1,0,SET_DISCHARGE);
						pcanruleln->GetDCDC_Para(0,GET_DCMODE);
					}
					
					if(BattI[DCbuf[i]] > -500)  //5A放电电流不满足
					{
						if(gu8_Itime[i]<1)
						{
							if(capCalPara.SetDCDCStatus!=0 && gAcFlag==1)//主动核容 &&有市电 
							{
								if(gCoBattPara.gCoBattId[i].Charge_LimitI != 50)//充电限流设置成0.5A
								{
									pcanruleln->SetDCDC_Para(DCbuf[i]+1,50,SET_LIM_I);
									gCoBattPara.gCoBattId[i].Charge_LimitI = 50;
								}
								
								if(gCoBattPara.gCoBattId[i].DCMode != RunningMode_Charge)//设置充电模式
								{
									pcanruleln->SetDCDC_Para(DCbuf[i]+1, 0, SET_CHARGE); 
									pcanruleln->GetDCDC_Para(BROADCAST,GET_DCMODE);	
								}

								capCalPara.ActualValue &= (~ ((u8)1 << i));
								BattNuFlag[i] = 0;
								//出核容失败告警
								if(((capCalPara.AlarmStatus >> i) & 0x01) == 0)
								{
									capCalPara.AlarmStatus |= (1<<i);
									addAlarm(CAPCAL,i+1,FAIL);
								}
							}
						}
					}
					else
					{
						gu8_Itime[i]=60;
					}
				}
				else	
				{
					if(Nu_OverLimitflag==1)        //如果在周期共放核容的时候超限流，则共放
					{
						if(gCoBattPara.gCoBattId[i].DCMode != RunningMode_Discharge)//不是放电模式的话继续设置
						{
							//设置放电模式
							pcanruleln->SetDCDC_Para(BROADCAST,0,SET_DISCHARGE);
							pcanruleln->GetDCDC_Para(BROADCAST,GET_DCMODE);
						}
					}
					else
					{
						if(gCoBattPara.gCoBattId[i].Charge_LimitI != 50)//充电限流设置成0.5A
						{
							pcanruleln->SetDCDC_Para(DCbuf[i]+1,50,SET_LIM_I);
							gCoBattPara.gCoBattId[i].Charge_LimitI = 50;        

						}
						
						if(gCoBattPara.gCoBattId[i].DCMode != RunningMode_Charge)//设置充电模式
						{
							pcanruleln->SetDCDC_Para(DCbuf[i]+1, 0, SET_CHARGE); 
							pcanruleln->GetDCDC_Para(BROADCAST,GET_DCMODE);        
						}
					}
				}
			}
		}
		else if(gCoBattPara.DisCharge_Mode == 1)	//优先级
		{
			for(u8 k_num=0;k_num<pModule->m_batdcCount;k_num++)
			{
				u8 i=Deal_OnlineFun(k_num);
				if(i==0xff)
				{
					continue;
				}
				if(gCoBattPara.gCoBattId[i].DisCharge_priority == DisChargePri_Now)//优先级
				{
					if(BattNuFlag[i]==1)
					{
						//设置放电模式
						if(gCoBattPara.gCoBattId[i].DCMode != RunningMode_Discharge)//不是放电模式的话继续设置
						{
							pcanruleln->SetDCDC_Para(DCbuf[i]+1, 0, SET_DISCHARGE);
							pcanruleln->GetDCDC_Para(BROADCAST, GET_DCMODE);	
						}
			
						if(BattI[DCbuf[i]] > -500)  //5A放电电流不满足
						{
							if(gu8_Itime[i] < 1)
							{
								if(capCalPara.SetDCDCStatus != 0 && gAcFlag == 1)//主动核容 &&有市电 
								{
									DChange_FLAG[i] = 1;
									if(gCoBattPara.gCoBattId[i].Charge_LimitI != 50)//充电限流设置成0.5A
									{
										pcanruleln->SetDCDC_Para(DCbuf[i]+1,50,SET_LIM_I);
										gCoBattPara.gCoBattId[i].Charge_LimitI = 50;
									}
									
									if(gCoBattPara.gCoBattId[i].DCMode != RunningMode_Charge)//设置充电模式
									{
										pcanruleln->SetDCDC_Para(DCbuf[i]+1, 0, SET_CHARGE); 
										pcanruleln->GetDCDC_Para(BROADCAST, GET_DCMODE);	
									}

									capCalPara.ActualValue &= (~ ((u8)1 << i));
									BattNuFlag[i] = 0;
									//出核容失败告警
									if(((capCalPara.AlarmStatus >> i) & 0x01) == 0)
									{
										capCalPara.AlarmStatus |= (1<<i);
										addAlarm(CAPCAL,i+1,FAIL);
									}
								}
							}	
						}
						else
						{
							gu8_Itime[i]=60;
						}
					}
					else
					{
						if((*(u16*)&gpSysData[USER_CURR])*10 > PriNu_limit && PriNu_limit > 15000)	//若同一优先级下，有两个相同优先级的电池，一个满足核容,一个不满足核容，超限流
						{
							if(gCoBattPara.gCoBattId[i].DCMode != RunningMode_Discharge)//不是放电模式的话继续设置
							{	
								pcanruleln->SetDCDC_Para(DCbuf[i]+1, 0, SET_DISCHARGE);
								pcanruleln->GetDCDC_Para(BROADCAST, GET_DCMODE);	
							}
						}
						else
						{
							//不满足核容条件
							if(gCoBattPara.gCoBattId[i].Charge_LimitI != 50)//充电限流设置成0.5A
							{
								pcanruleln->SetDCDC_Para(DCbuf[i]+1,50,SET_LIM_I);
								gCoBattPara.gCoBattId[i].Charge_LimitI = 50;
							}
							
							if(gCoBattPara.gCoBattId[i].DCMode != RunningMode_Charge)//设置充电模式
							{
								pcanruleln->SetDCDC_Para(DCbuf[i]+1, 0, SET_CHARGE); 
								pcanruleln->GetDCDC_Para(BROADCAST, GET_DCMODE);	
							}
							DChange_FLAG[i] = 1;
						}
					}
				}
			}

			for(u8 k_num=0;k_num<pModule->m_batdcCount;k_num++)		//目的：两个For函数是为了先开后关。 若核容完后将电池先关再开下一优先级电池核容，并且此时无市电，会引起自动放电
			{
				u8 i=Deal_OnlineFun(k_num);
				if(i==0xff)
				{
					continue;
				}
			
				if((*(u16*)&gpSysData[USER_CURR])*10 > Lim_Itmp)	//超放电限流值 核容逻辑 可能出现优先级1没放完 由优先级2来放电  所以要加判断
				{
					if(gCoBattPara.gCoBattId[i].DisCharge_priority>DisChargePri_Now+Pri_Num)//大于优先级+pri的电池  充电0.5A
					{
						if(gCoBattPara.gCoBattId[i].Charge_LimitI != 50)//充电限流设置成0.5A		
						{							
							pcanruleln->SetDCDC_Para(DCbuf[i]+1,50,SET_LIM_I);
							pcanruleln->GetDCDC_Para(BROADCAST,SET_LIM_I);
						}
						
						if(gCoBattPara.gCoBattId[i].DCMode != RunningMode_Charge)//设置充电模式
						{
							pcanruleln->SetDCDC_Para( DCbuf[i]+1,0,SET_CHARGE); 
							pcanruleln->GetDCDC_Para(BROADCAST,GET_DCMODE);	
						}
					}
					else if(gCoBattPara.gCoBattId[i].DisCharge_priority<=DisChargePri_Now+Pri_Num)	//小于优先级+pri电池 放电
					{
						//设置放电模式
						if(gCoBattPara.gCoBattId[i].DCMode != RunningMode_Discharge)
						{	
							pcanruleln->SetDCDC_Para(DCbuf[i]+1,0,SET_DISCHARGE);
							pcanruleln->GetDCDC_Para(BROADCAST,GET_DCMODE);	
							break ;
						}
							
						// if(BattV[DCbuf[i]]*10>=gDCDC_para[i].BatMin_V+5000 && DCDConoff[DCbuf[i]] != 0)//关机就开机  增加压差指令的问题： 会出现未到截止电压电池也开不起来
						// {
						// 	pcanruleln->SetDCDC_Para(DCbuf[i]+1,0,SET_ONOFF);
						// 	pcanruleln->GetDCDC_Para(0,GET_STATUS);
						// }
					}
				}
				else	//未超放电限流值
				{
					if(gCoBattPara.gCoBattId[i].DisCharge_priority != DisChargePri_Now)
					{
						if(gCoBattPara.gCoBattId[i].Charge_LimitI != 50)//充电限流设置成0.5A		
						{
							pcanruleln->SetDCDC_Para(DCbuf[i]+1, 50, SET_LIM_I);
							pcanruleln->GetDCDC_Para(BROADCAST, SET_LIM_I);
						}
						if(gCoBattPara.gCoBattId[i].DCMode != RunningMode_Charge)//设置充电模式
						{
							pcanruleln->SetDCDC_Para(DCbuf[i]+1, 0, SET_CHARGE); 
							pcanruleln->GetDCDC_Para(BROADCAST, GET_DCMODE);	
						}
					}
				}
			}
		}
	}
	else*/ 
	{
		if(gCoBattPara.DisCharge_Mode == 0)
		{
			u8 Charge_num = 0;
			for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			{
				u8 i = Deal_OnlineFun(j_num);
				if (i == 0xff)
				{
					continue;
				}

				if (gCoBattPara.gCoBattId[i].DCMode != RunningMode_Discharge) // 不是放电模式的话继续设置
				{
					pcanruleln->SetDCDC_Para(BROADCAST, 0, SET_DISCHARGE);				
					pcanruleln->GetDCDC_Para(BROADCAST, GET_DCMODE);
				}
				if(gCoBattPara.gCoBattId[i].DCMode == RunningMode_Discharge)
				{
					Charge_num++;
					if(Charge_num == pModule->m_batdcCount)
					{
						if(ModeSwitch_Flag == 0 && Pho_ExcessPower_Charge_Flag == 0)
						{
							Cur_BusV = UplimitV;
							ModeSwitch_Flag = 1;
						}
						return true;
					}
					

					// if (BattV[DCbuf[i]] * 10 >= (gDCDC_para[i].BatMin_V + 5000) && DCDConoff[DCbuf[i]] != 0) // 关机&&电池电压>电池下限值加压差 才能开机
					// {
					// 	pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_ONOFF);
					// 	pcanruleln->GetDCDC_Para(0, GET_STATUS);
					// }
				}
			}
		}
		else if (gCoBattPara.DisCharge_Mode == 1) // 优先放电模式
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
					if (gCoBattPara.gCoBattId[i].DCMode != RunningMode_Discharge)
					{
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_DISCHARGE);
						pcanruleln->GetDCDC_Para(BROADCAST, GET_DCMODE);
					}
					else
					{
						dcdcRightStatusNum++;
					}

					if(gCoBattPara.gCoBattId[i].DCMode == RunningMode_Discharge)
					{
						if(ModeSwitch_Flag == 0 && Pho_ExcessPower_Charge_Flag == 0)
						{
							Cur_BusV = UplimitV;
							ModeSwitch_Flag = 1;
						}
						// if (BattV[DCbuf[i]] * 10 >= (gDCDC_para[i].BatMin_V + 5000) && DCDConoff[DCbuf[i]] != RunningMode_Charge) // 关机就开机  增加压差指令的问题： 会出现未到截止电压电池也开不起来
						// {
						// 	pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_ONOFF);
						// 	pcanruleln->GetDCDC_Para(0, GET_STATUS);
						// }
					}
				}
				else // 非该优先级下的模块
				{
					if (gCoBattPara.gCoBattId[i].DisCharge_priority > DisChargePri_Now + Pri_Num)
					{
						if (gCoBattPara.gCoBattId[i].Charge_LimitI != 50 || gCoBattPara.gCoBattId[i].DCMode != RunningMode_Charge) // 充电限流设置成0.5A
						{
							if(gCoBattPara.gCoBattId[i].Charge_LimitI != 50)
							{
								pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 50, SET_LIM_I);
								pcanruleln->GetDCDC_Para(BROADCAST, SET_LIM_I);
							}
							if (gCoBattPara.gCoBattId[i].DCMode != RunningMode_Charge) // 设置充电模式
							{
								pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_CHARGE);
								pcanruleln->GetDCDC_Para(BROADCAST, GET_DCMODE);
							}
						}
						else
						{
							dcdcRightStatusNum++;
						}
					}

					if (gCoBattPara.gCoBattId[i].DisCharge_priority <= DisChargePri_Now + Pri_Num)
					{
						// 设置放电模式
						if (gCoBattPara.gCoBattId[i].DCMode != RunningMode_Discharge)
						{
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_DISCHARGE);
							pcanruleln->GetDCDC_Para(BROADCAST, GET_DCMODE);
							break;
						}
						else
						{
							dcdcRightStatusNum++;
						}
					}

					if(dcdcRightStatusNum == pModule->m_batdcCount)
					{
						return true;
					}

					// if (BattV[DCbuf[i]] * 10 >= (gDCDC_para[i].BatMin_V + 5000) && DCDConoff[DCbuf[i]] != 0) // 关机就开机  增加压差指令的问题： 会出现未到截止电压电池也开不起来
					// {
					// 	pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_ONOFF);
					// 	pcanruleln->GetDCDC_Para(0, GET_STATUS);
					// }
				}
			}
		}
	}
	return true;
}

// 计算相关充电数据SOC
void battco::DealCharge()
{
	s16 *BattI = (s16 *)pModuledata->GetDataAddr(CURRENT_AC); // 电池电流
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC); // 电池电压
	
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
		if (gCoBattPara.gCoBattId[i].Batt_SOC < 1000) // 是在线数都小于80 而不是DCDC_NUM
		{
			ALLT_FLag = 0;
			break;
		}
		if (j_num == pModule->m_batdcCount - 1)
		{
			if (ALLT_FLag == 0)
			{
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
				if(!priorityThatWarning.IsEmpty())
				{
					DisChargePri_Now = priorityThatWarning.top();
					priorityThatWarning.pop();
				}
				else
				{
					DisChargePri_Now++;
				}

				if (DisChargePri_Now > DisMinPri)
				{
					DisChargePri_Now = 1;
				}
			}
		}

		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (gCoBattPara.gCoBattId[i].DisCharge_priority == DisChargePri_Now)
			{
				break;
			}
			if (j_num == pModule->m_batdcCount - 1) // 若当前优先级下的DCDC没有该放电优先级
			{
				DisChargePri_Now++;
				if (DisChargePri_Now > DisMinPri)
				{
					DisChargePri_Now = 1;
				}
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

				if(!priorityThatWarning.IsEmpty())
				{
					ChargePri_Now = priorityThatWarning.top();
					priorityThatWarning.pop();
				}
				else
				{
					ChargePri_Now++;
				}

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
			if (j_num == pModule->m_batdcCount - 1) // 若当前优先级下的DCDC没有该充电优先级
			{
				ChargePri_Now++;
				if (ChargePri_Now > MinPri)
				{
					ChargePri_Now = 1;
				}
			}
		}
	}
}

u16 static_busV = 0;
extern u8 changeflag;
void battco::Set_UpLimitBus()
{
	// if(CurrentVGet_FLag == 0)
	// {
	// 	u16 BusV = *(u16 *)&gpSysData[DCVOLTAGE]; // 母线电压
	// 	if (BusV != 0 && BusV > 4000 && BusV < 6000)
	// 	{
	// 		static_busV = BusV;
	// 		CurrentVGet_FLag = 1;
	// 	}
	// }

	if(gs16_totalBatI > 0 && *(u16*)&gpSysData[SOLAR_CURR] == 0)
	{
		u16 BusV = *(u16 *)&gpSysData[DCVOLTAGE]; // 母线电压
		if (BusV != 0 && BusV > 4000 && BusV < 6000)
		{
			if(static_busV == 0)
			{
				static_busV = BusV;
			}
		}
	}
	else
	{
		static_busV = 0;
	}
	
	if(static_busV != 0)
	{
		u16 tmpUpLimitBusV = (static_busV + syspara_setting.Dis_Vol_Diff * 10); //100
		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (i == 0xff)
			{
				continue;
			}

			if (tmpUpLimitBusV <= syspara_setting.MAXDV && tmpUpLimitBusV >= syspara_setting.MINDV + 100)
			{
				UplimitV = tmpUpLimitBusV * 10;
			}
			else if (tmpUpLimitBusV > syspara_setting.MAXDV)
			{
				UplimitV = syspara_setting.MAXDV * 10;
			}
			else if (tmpUpLimitBusV < syspara_setting.MINDV)
			{
				UplimitV = syspara_setting.MAXDV * 10 + 1000;
			}

			if (UplimitV != gDCDC_para[i].BusMax_V || changeflag)
			{
				pcanruleln->SetDCDC_Para(BROADCAST, UplimitV, SET_MAX_V);
				pcanruleln->GetDCDC_Para(BROADCAST, SET_MAX_V);
				changeflag = 0;
				break;
			}
		}
	}
}

void battco::Batt_DisChargeCo()
{
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC); // 电池电压
	u8 *DCDConoff = (u8 *)pModuledata->GetDataAddr(ONOFF);
	u16 *lu16p_BusV = ((u16 *)pModuledata->GetDataAddr(VOLTAGE)); // 母线电压

	// memset(Soc_Delay, 30, sizeof(Soc_Delay));
	memset(Change_FLAG, 0, sizeof(Change_FLAG));
	ShutDown_Delay = PowerOutageTime;
	ChargePri_Now = 1;

	// 计算相关数据SOC
	//this->DealDisCharge();

	if(gAcFlag == 1 && capCalPara.ActualValue == 0)
	{
		if(1000 - Total_SOC > syspara_setting.DisCAP_Coe * 10 || 
			Total_SOC < syspara_setting.SafeCap_Coe * 10)
		{
			standby_flag = 1;
			return;
		}
	}

	if (DownFlag == 0)
	{
		// if(DischargeStart != 1)
		// {
		// 	this->Set_UpLimitBus();
		// }
		this->Set_UpLimitBus();
	}

	if (this->SetDisCharge() == true) // 设置放电
	{
		RecControl(MODULE_0FF, BROADCAST);
		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (i == 0xff)
			{
				continue;
			}
			
			if((BattV[DCbuf[i]]*10)<=gDCDC_para[i].BatMin_V+200)//电池电压小于电池测下限电压+0.2V 则保存
			{
				gu16_E2Ptime=0;        //保存I2C
			}

//			if(capCalPara.SetDCDCStatus==0) //没有核容
//			{
				if (gCoBattPara.gCoBattId[i].DisCharge_priority == DisChargePri_Now && (gCoBattPara.DisCharge_Mode == 1)) // 该优先级下的电池  并且小于放电优先级才Change
				{
					if ((BattV[DCbuf[i]] * 10) <= gDCDC_para[i].BatMin_V + debugControlBattMinV + 500 && DisChargePri_Now < DisMinPri) // 低于下限电压+0.5V开启下一优先级    最低优先级要放空了才能切换下一优先级
					{
						DChange_FLAG[i] = 1;
					}
					else if (Alarm_Flag[i] == 1) // 有告警
					{
						priorityThatWarning.push(DisChargePri_Now);
						DChange_FLAG[i] = 1;
					}
				}
//			}
		}

		this->Deal_PriSwit(1); // 判断是否需要切换下一优先级
	}
}
extern u8 Pho_ExcessPower_Charge_Flag;
extern s8 Pho_ExcessPower_ChargeCur[32];
extern u32 gtimeCount1s;
void battco::SetCharge()
{
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC);			 // 电池电压
	s16 *BattI = (s16 *)pModuledata->GetDataAddr(CURRENT_AC);			 // 电池电流
	u16 I_tmp = 0;
	static u32 pre_sectime = 0;
	static u16 pre_busv = 0;
	u16 cur_busv = 0;
/*
	if(capCalPara.SetDCDCStatus != 0)//周期核容 
	{
		if(gCoBattPara.Charge_Mode == 0) // 共充
		{
			for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			{
				u8 i = Deal_OnlineFun(j_num);
				if (i == 0xff)
				{
					continue;
				}
				
				if((capCalPara.SetDCDCStatus >> i) & 0x01 == 1)
				{
					I_tmp = gCoBattPara.gCoBattId[i].Charge_Count * gCoBattPara.gCoBattId[i].BattEle / 10 * 10; // 协议只能保存到一位小数，所以/10舍去末尾，再放大10倍
				
					if (I_tmp > 10000 && gCoBattPara.gCoBattId[i].Charge_LimitI != 10000)
					{
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 10000, SET_LIM_I);
						pcanruleln->GetDCDC_Para(0, SET_LIM_I);
					}
					else if (gCoBattPara.gCoBattId[i].Charge_LimitI != I_tmp && I_tmp <= 10000 && I_tmp != 0)
					{
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, I_tmp, SET_LIM_I);
						pcanruleln->GetDCDC_Para(0, SET_LIM_I);
					}
				}
				else
				{
					if (gCoBattPara.gCoBattId[i].Charge_LimitI != 50) // 充电限流设置成0.5A
					{
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 50, SET_LIM_I);
						pcanruleln->GetDCDC_Para(0, SET_LIM_I);
					}
				}
			}
		}
		else if(gCoBattPara.Charge_Mode == 1)
		{
			for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			{
				u8 i = Deal_OnlineFun(j_num);
				if (i == 0xff)
				{
					continue;
				}
				if (gCoBattPara.gCoBattId[i].Charge_priority == ChargePri_Now) // 该充电优先级下的电池
				{
					if((capCalPara.ActualValue >> i) & 0x01 == 1)
					{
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
							priorityThatWarning.push(ChargePri_Now);
						}
						
						if ((BattV[DCbuf[i]] * 10) < gDCDC_para[i].BatMax_V) // 小于电池测上限电压才设置充电
						{
							I_tmp = gCoBattPara.gCoBattId[i].Charge_Count * gCoBattPara.gCoBattId[i].BattEle / 10 * 10; // 协议只能保存到一位小数，所以/10舍去末尾，再放大10倍
							if (I_tmp > 10000 && gCoBattPara.gCoBattId[i].Charge_LimitI != 10000)
							{
								pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 10000, SET_LIM_I);
								pcanruleln->GetDCDC_Para(BROADCAST, SET_LIM_I);
							}
							else if (gCoBattPara.gCoBattId[i].Charge_LimitI != I_tmp && I_tmp != 0)
							{
								pcanruleln->SetDCDC_Para(DCbuf[i] + 1, I_tmp, SET_LIM_I);
								pcanruleln->GetDCDC_Para(BROADCAST, SET_LIM_I);
							}
						}
					}
					else
					{
						Change_FLAG[i] = 1;
					}
				}
				else // 不是该优先级下
				{
					if (gCoBattPara.gCoBattId[i].Charge_LimitI != 50) // 充电限流设置成0.5A
					{
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 50, SET_LIM_I);
						pcanruleln->GetDCDC_Para(BROADCAST, SET_LIM_I);
					}
				}
			}
		}
	}
	else*/
	{
		if(gCoBattPara.Charge_Mode == 0) // 共充
		{
			u8 Charge_num = 0;
			for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			{
				u8 i = Deal_OnlineFun(j_num);
				if (i == 0xff)
				{
					continue;
				}

				I_tmp = gCoBattPara.gCoBattId[i].Charge_Count * gCoBattPara.gCoBattId[i].BattEle / 10 * 10; // 协议只能保存到一位小数，所以/10舍去末尾，再放大10倍
				
				if (I_tmp > 10000 && gCoBattPara.gCoBattId[i].Charge_LimitI != 10000)
				{
					pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 10000, SET_LIM_I);
					pcanruleln->GetDCDC_Para(BROADCAST, SET_LIM_I);
				}
				else if (gCoBattPara.gCoBattId[i].Charge_LimitI != I_tmp && I_tmp <= 10000 && I_tmp != 0)
				{
					pcanruleln->SetDCDC_Para(DCbuf[i] + 1, I_tmp, SET_LIM_I);
					pcanruleln->GetDCDC_Para(BROADCAST, SET_LIM_I);
				}
				
				Charge_num++;
				if(ModeSwitch_Flag == 0 && Charge_num == pModule->m_batdcCount && Pho_ExcessPower_Charge_Flag == 0)
				{
					if(gtimeCount1s - pre_sectime > 1)
					{
						pre_sectime = gtimeCount1s;
						cur_busv = *(u16 *)&gpSysData[DCVOLTAGE];
						if(cur_busv - pre_busv < 5)
						{
							static u8 count = 2;
							if(count-- != 0)
							{
								pre_busv = cur_busv;
							}
							else
							{
								Cur_BusV = *(u16 *)&gpSysData[DCVOLTAGE];
								ModeSwitch_Flag = 1;
								pre_busv = 0;
								count = 2;
							}
						}
						else
						{
							pre_busv = cur_busv;
						}
					}
				}
			}
		}
		else if (gCoBattPara.Charge_Mode == 1) // 优先充
		{
			u8 Charge_num = 0;
			for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			{
				u8 i = Deal_OnlineFun(j_num);
				if (i == 0xff)
				{
					continue;
				}
				if (gCoBattPara.gCoBattId[i].Charge_priority == ChargePri_Now) // 该充电优先级下的电池
				{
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
						priorityThatWarning.push(ChargePri_Now);
						Change_FLAG[i] = 1;
					}
					
					if (((Pho_ExcessPower_Charge_Flag == INCREASE_CHARGE_CUR) ||
						(Pho_ExcessPower_Charge_Flag == RETURN_BACK) ||
						(Pho_ExcessPower_Charge_Flag == KEEP_NOW_CUR)))
					{
						if(Pho_ExcessPower_ChargeCur[i] > 0 && Pho_ExcessPower_ChargeCur[i] != gCoBattPara.gCoBattId[i].Charge_LimitI  / 100)
						{
							I_tmp = Pho_ExcessPower_ChargeCur[i] * 100;
						}
						else if(Pho_ExcessPower_ChargeCur[i] == 0)
						{
							
							if(gCoBattPara.gCoBattId[i].Charge_LimitI != 50)
							{
								I_tmp = 50;
							}
							else
							{
								continue;
							}
						}
						
					}
					else
					{
						I_tmp = gCoBattPara.gCoBattId[i].Charge_Count * gCoBattPara.gCoBattId[i].BattEle / 10 * 10; // 协议只能保存到一位小数，所以/10舍去末尾，再放大10倍
					}
	
					if (I_tmp > 10000 && gCoBattPara.gCoBattId[i].Charge_LimitI != 10000)
					{
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 10000, SET_LIM_I);
						pcanruleln->GetDCDC_Para(0, SET_LIM_I);
					}
					else if (gCoBattPara.gCoBattId[i].Charge_LimitI != I_tmp && I_tmp != 0)
					{
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, I_tmp, SET_LIM_I);
						pcanruleln->GetDCDC_Para(0, SET_LIM_I);
					}

					Charge_num++;
					if(ModeSwitch_Flag == 0 && Charge_num == pModule->m_batdcCount && Pho_ExcessPower_Charge_Flag == 0)
					{
						if(gtimeCount1s - pre_sectime > 1)
						{
							pre_sectime = gtimeCount1s;
							cur_busv = *(u16 *)&gpSysData[DCVOLTAGE];
							if(cur_busv - pre_busv < 5)
							{
								static u8 count = 2;
								if(count-- != 0)
								{
									pre_busv = cur_busv;
								}
								else
								{
									Cur_BusV = *(u16 *)&gpSysData[DCVOLTAGE];
									ModeSwitch_Flag = 1;
									pre_busv = 0;
									count = 2;
								}
							}
							else
							{
								pre_busv = cur_busv;
							}
						}
					}
				}
				else // 不是该优先级下
				{
					if (gCoBattPara.gCoBattId[i].Charge_LimitI != 50) // 充电限流设置成0.5A
					{
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 50, SET_LIM_I);
						pcanruleln->GetDCDC_Para(BROADCAST, SET_LIM_I);
					}
				}
			}
		}
	} 
}

void battco::SetStandby()
{
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC);			 // 电池电压
	u16 I_tmp = 50;
	static u32 pre_Sectime = 0;
	static u16 pre_Busv = 0;
	u16 cur_busv = 0;
	u8 Charge_num = 0;

	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
	{
		u8 i = Deal_OnlineFun(j_num);
		if (i == 0xff)
		{
			continue;
		}
		
		if(gCoBattPara.gCoBattId[i].Charge_LimitI != I_tmp)
		{
			pcanruleln->SetDCDC_Para(DCbuf[i] + 1, I_tmp, SET_LIM_I);
			gCoBattPara.gCoBattId[i].Charge_LimitI = I_tmp;
		}

		Charge_num++;
		if(ModeSwitch_Flag == 0 && Charge_num == pModule->m_batdcCount && Pho_ExcessPower_Charge_Flag == 0)
		{
			if(gtimeCount1s - pre_Sectime > 1)
			{
				pre_Sectime = gtimeCount1s;
				cur_busv = *(u16 *)&gpSysData[DCVOLTAGE];
				if(cur_busv - pre_Busv < 5)
				{
					static u8 Count = 2;
					if(Count-- != 0)
					{
						pre_Busv = cur_busv;
					}
					else
					{
						Cur_BusV = *(u16 *)&gpSysData[DCVOLTAGE];
						ModeSwitch_Flag = 1;
						pre_Busv = 0;
						Count = 2;
					}
				}
				else
				{
					pre_Busv = cur_busv;
				}
			}
		}
	}
}

void battco::Batt_ChargeCo()
{
	u16 *lu16p_BusV = ((u16 *)pModuledata->GetDataAddr(VOLTAGE)); // 母线电压
	u8 *DCDConoff = (u8 *)pModuledata->GetDataAddr(ONOFF);
	u8 *plimitdat = ((u8 *)pModuledata->GetDataAddr(LIMIT_CURR_STATUS));

	memset(DChange_FLAG, 0, sizeof(DChange_FLAG));
	DisChargePri_Now = 1;
	Downtime = PullDownTime; // 半小时

	u8 count = 0;
	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
	{
		u8 i = Deal_OnlineFun(j_num);
		if (i == 0xFF)
		{
			continue;
		}

		// Open RecModule
		if(RecControl(MODULE_0N, BROADCAST) == true)
		{
			if (lu16p_BusV[DCbuf[i]] >= syspara_setting.MINDV && gCoBattPara.gCoBattId[i].DCMode != RunningMode_Charge) // 不是充电模式的话继续设置
			{
				if(gCoBattPara.gCoBattId[i].Charge_LimitI != 50)
				{
					pcanruleln->SetDCDC_Para(BROADCAST, 50, SET_LIM_I);
				}
				pcanruleln->SetDCDC_Para(BROADCAST, 0, SET_CHARGE); // 广播设置充电模式，避免出现在充电逻辑下有放电模式
				pcanruleln->GetDCDC_Para(BROADCAST, GET_DCMODE);
				return;
			}
		}
		else
		{
			return;
		}

		// 设置充电模式
		if (gCoBattPara.gCoBattId[i].DCMode == RunningMode_Charge) // 母线电压高于转充电电压 才能设置充电模式 充电限流值   目的：避免在开机的情况下母线电压在母排下限临界值设充电又放电
		{
			count++;
			if(count == pModule->m_batdcCount)
			{
				ShutDown_Delay = PowerOutageTime;
				if(Charge_flag == 1 && capCalPara.SetDCDCStatus == 0)
				{
					this->SetCharge(); // 设置充电
				}
				else
				{
					if(SysCurState_para.cur_typeAndclr.st_type == Charge_mode)
					{
						this->SetCharge(); // 设置充电
					}
					else if(SysCurState_para.cur_typeAndclr.st_type == Discharge_mode && standby_flag)
					{
						this->SetStandby(); // 设置待机
					}
					else if(SysCurState_para.cur_typeAndclr.st_type == Standby_mode)
					{
						this->SetStandby(); // 设置待机
					}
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
extern u8 Delayboot_Flag;

void battco::Batt_CoPara()
{
	s16 *BattI = (s16 *)pModuledata->GetDataAddr(CURRENT_AC); // 电池电流
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC); // 电池电压
	u8 *typedata = (u8 *)pModuledata->GetDataAddr(MODULETYPE);
	u8 *phyaddr = ((u8 *)pModuledata->GetDataAddr(PHASEPOSITION)); // 模块物理地址
	s16 *BUSI = (s16 *)pModuledata->GetDataAddr(CURRENT);		  // 母线电流
	u16 *lu16p_BusV = ((u16 *)pModuledata->GetDataAddr(VOLTAGE)); // 母线电压
	u8 *DCDConoff = (u8 *)pModuledata->GetDataAddr(ONOFF);
	u8 dcdc_addr = 0;

	u8 lu8_Onladdr = 0;
	DisMinPri = 0;
	MinPri = 0;
	pModule->m_ModuleCommStatus = ((CanRuleLn *)pcanruleln)->m_ModuleAddrlistOK;
	gs16_totalI = 0;
	u16 lu16_TmpData = 0;
	u16 totalcap_tmp = 0;
	s16 totalbatI_tmp = 0;
	s16 totalbusI_tmp = 0;
	
	Remain_Cap = 0;

	memset(Online_addr, 0xFE, sizeof(Online_addr));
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
	}

	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
	{
		u8 i = Deal_OnlineFun(j_num);
		if (i == 0xFF)
		{
			continue;
		}
		// 应该在更新的时候才刷新一次，can获取的数据是相对较慢的
		Remain_Cap += gCoBattPara.gCoBattId[i].Batt_SOC*gCoBattPara.gCoBattId[i].BattEle;
		totalbusI_tmp += BUSI[DCbuf[i]] / 100;
		totalbatI_tmp += BattI[DCbuf[i]];
		// 应该在设置的时候才刷一次
		totalcap_tmp += gCoBattPara.gCoBattId[i].BattEle;
		if(j_num == pModule->m_batdcCount - 1)
		{
			gs16_totalI = totalbusI_tmp;
			gs16_totalBatI = totalbatI_tmp;
			if(gCoBattPara.Total_Bat_Cap != totalcap_tmp)
			{
				gCoBattPara.Total_Bat_Cap = totalcap_tmp;
			}
			u16 new_soc = (u16)(Remain_Cap / gCoBattPara.Total_Bat_Cap);
			if (Total_SOC != new_soc)
			{
				Total_SOC = new_soc;
			}
		}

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
			pcanruleln->GetDCDC_Para(BROADCAST, SET_BATT_MAXV);
		}

		if (gDCDC_para[i].BatMin_V != gCoBattPara.gCoBattId[i].DisCharge_cutoffV) // 电池测下限电压
		{
			pcanruleln->SetDCDC_Para(DCbuf[i] + 1, gCoBattPara.gCoBattId[i].DisCharge_cutoffV, SET_BATT_MINV);
			pcanruleln->GetDCDC_Para(BROADCAST, SET_BATT_MINV);
		}

		if(BattLowDiffer[i] != 200)//电池压差  
		{
			pcanruleln->SetDCDC_Para(DCbuf[i]+1, 200 ,SET_BATTLOWDIFFER);
			pcanruleln->GetDCDC_Para(BROADCAST,SET_BATTLOWDIFFER);	
		}

		if (gDCDC_para[i].BusMin_V != syspara_setting.MINDV * 10) // 母线侧下限电压
		{
			pcanruleln->SetDCDC_Para(BROADCAST, syspara_setting.MINDV * 10, SET_MIN_V);
			pcanruleln->GetDCDC_Para(BROADCAST, SET_MIN_V);
		}

		if (gCoBattPara.DisCharge_Mode <= 1) // 自动共放0，自动优先级放电模式1
		{
			u8 shareValue = (gCoBattPara.gCoBattId[i].BattEle * 1.0 / gCoBattPara.Total_Bat_Cap + 0.005) * 100;
			if(shareValue < 1)
			{
				shareValue = 1;
			}
			if(gCoBattPara.gCoBattId[i].DisEquI != shareValue)
			{
				pcanruleln->SetDCDC_Para(DCbuf[i] + 1, shareValue, SET_SHAREI); // 设置均流值
				pcanruleln->GetDCDC_Para(BROADCAST, SET_SHAREI);
			}
		}

		//放电限流值
		lu16_TmpData = gCoBattPara.gCoBattId[i].Batt_CAP * gCoBattPara.gCoBattId[i].DisCharge_Count; // 放电限流值
		if(lu16_TmpData != gCoBattPara.gCoBattId[i].Dis_LimitI)
		{
			if (lu16_TmpData >= 10900)
			{
				if (gCoBattPara.gCoBattId[i].Dis_LimitI != 10900)
				{
					pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 10900, SET_CURRENT_LIMIT);
					pcanruleln->GetDCDC_Para(BROADCAST, SET_CURRENT_LIMIT);
				}
			}
			else if (gCoBattPara.gCoBattId[i].Dis_LimitI != lu16_TmpData)
			{
				pcanruleln->SetDCDC_Para(DCbuf[i] + 1, lu16_TmpData, SET_CURRENT_LIMIT);
				pcanruleln->GetDCDC_Para(BROADCAST, SET_CURRENT_LIMIT);
			}
		}

		if (lu16p_BusV[DCbuf[i]] < syspara_setting.MINDV) // 母线电压<母排下限值则重置五分钟
		{
			Recover_Time = syspara_setting.Delayed_boot*60;
		}

		if (lu16p_BusV[DCbuf[i]] >= syspara_setting.MINDV && Recover_Time==0) // 母线电压>母排下限 && 维持5分钟  才能开机
		{
			if (DCDConoff[DCbuf[i]] != 0)
			{
				pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_ONOFF);
				pcanruleln->GetDCDC_Para(BROADCAST, GET_STATUS);
			}

			if (BattLowVFlag[i] == 1) // 双向DCDC电池欠压
			{
				pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 1, SET_ACT_BATT);
				pcanruleln->GetDCDC_Para(BROADCAST, GET_STATUS);
			}
		}
	}

	if(Total_SOC < syspara_setting.SafeCap_Coe * 10)
	{
		if(Charge_flag == 0)
		{
			Charge_flag = 1;
		}
	}
	else
	{
		if(Charge_flag == 1)
		{
			Charge_flag = 0;
		}
	}

	//退出待机
	if(standby_flag == 1)
	{
		if(1000 - Total_SOC > syspara_setting.DisCAP_Coe * 10 || 
			Total_SOC < syspara_setting.SafeCap_Coe * 10)
		{
		}
		else
		{
			standby_flag = 0;
		}
	}

	// 每隔六分写入EEPROM中
	if (gu16_E2Ptime == 0)
	{
		gu16_E2Ptime = 360;
		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = Deal_OnlineFun(j_num);
			if (i == 0xFF)
			{
				continue;
			}
			pgh52c0->writeI2C2(COMGPARA_START + DCDCpara_array + i * DCDC_Para_LEN + BattSOC, (u8 *)&gCoBattPara.gCoBattId[i].Batt_SOC, 2);
		}
	}
}

void battco::SOC_cal()
{
	s16 *BattI = (s16 *)pModuledata->GetDataAddr(CURRENT_AC); // 电池电流
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC); // 电池电压

	u32 CAPdiffer[DCDC_NUM] = {0};
	u32 ls32_DischargeDiffer[DCDC_NUM] = {0};
	static bool isFirstExecution = true; // 静态局部变量确保作用域安全


	for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
	{
		u8 i = Deal_OnlineFun(j_num);

		// 提前过滤无效情况
        if (i == 0xFF || !CAPinit_flag[i] || !DisCAPinit_flag[i] || !GetBattv_Flag[i]) 
        {
            continue;
        }

		// 首次执行初始化逻辑
        if (isFirstExecution) {
            for (uint8_t k = 0; k < pModule->m_batdcCount; k++) {
                if (gCoBattPara.gCoBattId[k].BattEle == 0) {
                    gCoBattPara.gCoBattId[k].BattEle = 1; // 避免除零
                }
                gu16_SOCtmp[k] = gCoBattPara.gCoBattId[k].BattEle 
                               * gCoBattPara.gCoBattId[k].Batt_SOC / 1000;
            }
            isFirstExecution = false;
        }

		// SOC容量边界保护（0.1Ah单位）
        gu16_SOCtmp[i] = (gu16_SOCtmp[i] > gCoBattPara.gCoBattId[i].BattEle) ? 
                        gCoBattPara.gCoBattId[i].BattEle : 
                        (gu16_SOCtmp[i] < 1) ? 0 : gu16_SOCtmp[i];

		if((BattV[DCbuf[i]] * 10 >= gDCDC_para[i].BatMax_V && BattI[DCbuf[i]] < 100) )//非跳闸情况
		{
			gu16_SOCtmp[i] = gCoBattPara.gCoBattId[i].BattEle;
			BattCapacity[i] = 0;
			// 重置充放电累计值，防止后续误判
            ChargeFirstEle[i] = gCoBattPara.gCoBattId[i].DCDC_ChargeCAP;
            DisChargeFirstEle[i] = gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP;
		}
		else if (BattV[DCbuf[i]] * 10 <= gDCDC_para[i].BatMin_V)
		{	
			gu16_SOCtmp[i] = 0;
			// 重置充放电累计值，防止后续误判
            ChargeFirstEle[i] = gCoBattPara.gCoBattId[i].DCDC_ChargeCAP;
            DisChargeFirstEle[i] = gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP;
			// SAVE_EEPROM(COMGPARA_START, Co_BattPara, gCoBattId[i].Batt_SOC, &gCoBattPara.gCoBattId[i].Batt_SOC, 2);

			// 开启核容才计算SOH
			if(((capCalPara.SetDCDCStatus >> i) & 0x01) != 0)
			{
				if(BattNuFlag[i] == 1)
				{
					//电池放空，计算SOH
					if(BattCapacity[i] <= gCoBattPara.gCoBattId[i].Batt_CAP)
					{
						gCoBattPara.gCoBattId[i].BattEle = (u16)BattCapacity[i];
						gCoBattPara.gCoBattId[i].BattEle = std::max(
							gCoBattPara.gCoBattId[i].BattEle, 
							(u16)(gCoBattPara.gCoBattId[i].Batt_CAP * 0.5));
					}
					else if(BattCapacity[i] > gCoBattPara.gCoBattId[i].Batt_CAP)
					{
						gCoBattPara.gCoBattId[i].BattEle = gCoBattPara.gCoBattId[i].Batt_CAP;
					}
					
					gCoBattPara.gCoBattId[i].Batt_SOH = (gCoBattPara.gCoBattId[i].BattEle * 1000) / gCoBattPara.gCoBattId[i].Batt_CAP; //在soh基础上加5%
					BattCapacity[i] = 0;
					capCalPara.ActualValue &= ~(1 << i);
					capCalPara.SetDCDCStatus &= ~(1 << i);
					if(capCalPara.ActualValue == 0 && capCalPara.SetDCDCStatus == 0)
					{
						pgh52c0->savePara(&capCalPara.SetDCDCStatus, 1);
						if(capCalPara.CapCalMode == CAPCALMODE_CYCLE)
						{
							DischargeStart = 0;
							isPeriodReached = 0;
						}
						
						//消除告警
						for(u8 j=0;j < pModule->m_batdcCount;j++)
						{
							u8 i = Deal_OnlineFun(j);
							if(((capCalPara.AlarmStatus >> i) & 0x01) == 1)
							{
								minusAlarm(CAPCAL,i+1,FAIL);
								capCalPara.AlarmStatus &= ~(1 << i);
							}
						}
					}
					addAlarm(CAPCAL,i+1,SUCCESSFUL,1);	//不写实时告警，但写告警记录	
					BattNuFlag[i] = 0;

					pgh52c0->writeI2C2(COMGPARA_START + DCDCpara_array + i * DCDC_Para_LEN + Battele, (u8 *)&gCoBattPara.gCoBattId[i].BattEle, 2);   
					pgh52c0->savePara(&capCalPara.ActualValue, 1);
					pgh52c0->writeI2C2(COMGPARA_START + DCDCpara_array + i * DCDC_Para_LEN + BattSOH, (u8 *)&gCoBattPara.gCoBattId[i].Batt_SOH, 2);                  
				
				}
			}
		}
		else
		{
			// 获取当前充放电累计值
            u32 current_charge = gCoBattPara.gCoBattId[i].DCDC_ChargeCAP;
            u32 current_discharge = gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP;

            // 计算自上次以来的充放电差值
            u32 charge_diff = (current_charge > ChargeFirstEle[i]) ? (current_charge - ChargeFirstEle[i]) : 0;
            u32 discharge_diff = (current_discharge > DisChargeFirstEle[i]) ? (current_discharge - DisChargeFirstEle[i]) : 0;

            // 净变化量 = 充电量 - 放电量（单位：0.1Ah）
            int32_t net_diff = (int32_t)(charge_diff - discharge_diff) / 36;

            if (net_diff != 0)
            {
                // 更新SOC容量值，处理溢出/下溢
                if (net_diff > 0)
                {
                    if (gu16_SOCtmp[i] + net_diff > gCoBattPara.gCoBattId[i].BattEle)
                    {
                        gu16_SOCtmp[i] = gCoBattPara.gCoBattId[i].BattEle; // 充满
                    }
                    else
                    {
                        gu16_SOCtmp[i] += net_diff;
                    }
                }
                else
                {
                    if (gu16_SOCtmp[i] < (u32)(-net_diff))
                    {
                        gu16_SOCtmp[i] = 0; // 放空
                    }
                    else
                    {
                        gu16_SOCtmp[i] -= (u32)(-net_diff);
                    }
                }

				// 开启核容才计算SOH
				if(((capCalPara.SetDCDCStatus >> i) & 0x01) != 0)
				{
					if(BattNuFlag[i] == 1)
					{
						if(net_diff < 0)
							BattCapacity[i] = BattCapacity[i] + (-net_diff);
					}
					else
					{
						if(BattCapacity[i] != 0)
						{
							BattCapacity[i] = 0;
						}
					}
				}

                // 更新充放电累计基准值
                ChargeFirstEle[i] = current_charge;
                DisChargeFirstEle[i] = current_discharge;
            }
		}

		if (gCoBattPara.gCoBattId[i].BattEle > 0) 
        {
			// 计算SOC百分比（0~1000对应0.0%~100.0%）
			gCoBattPara.gCoBattId[i].Batt_SOC = (gu16_SOCtmp[i] * 1000) / gCoBattPara.gCoBattId[i].BattEle;

			// 确保SOC百分比在有效范围
			if (gCoBattPara.gCoBattId[i].Batt_SOC > 1000)
			{
				gCoBattPara.gCoBattId[i].Batt_SOC = 1000;
			}
			else if (gCoBattPara.gCoBattId[i].Batt_SOC < 0)
			{
				gCoBattPara.gCoBattId[i].Batt_SOC = 0;
			}
		}
	}
}

u8 checkCurrentExceed(u16 totalLimit)
{
    const u16 userCurrent = *(u16*)&gpSysData[USER_CURR];
    u16 MAX_CURRENT = 15000;

    return (userCurrent * 10 > totalLimit) && 
           (userCurrent < MAX_CURRENT) && 
           (totalLimit != 0);
}

u8 OverCurLimitI()
{
	u16 totalDischargeLimit = 0;

	const u8 moduleCount = pModule->m_batdcCount;
	for (u8 moduleIdx = 0; moduleIdx < moduleCount; ++moduleIdx)
	{
		const u8 batteryId = gbattco.Deal_OnlineFun(moduleIdx);
		if (batteryId == INVALID_SLOT_ID)
		{
			continue;
		}
		if(((capCalPara.SetDCDCStatus >> batteryId) & 0x01) == 1)
		{
			//开启核容且符合核容条件的电池计算放电限流值
			if(BattStatusFlag[batteryId] == 1 || ((capCalPara.ActualValue >> batteryId) & 0x01) == 1)
			{
				totalDischargeLimit += gCoBattPara.gCoBattId[batteryId].Dis_LimitI; // 要先加完再判断
			}
		}
	}

	return checkCurrentExceed(totalDischargeLimit);	
}

void battco::CalBattCap()
{
	u8 overLimitI = 0;
	for(u8 j_num=0;j_num<pModule->m_batdcCount;j_num++)
	{
		u8 i=Deal_OnlineFun(j_num);
		if(i==0xFF)
		{
			continue;
		}

		if(((capCalPara.SetDCDCStatus >> i) & 0x01) == 1)
		{
			if(BattNuFlag[i] == 0 && BattStatusFlag[i] == 1)
			{
				BattNuFlag[i] = 1;//可以核容
				gu8_Itime[i] = 60;
			}
		}
		else
		{
			if(BattNuFlag[i] == 1)
			{
				BattNuFlag[i] = 0;
				gu8_Itime[i] = 0;
			}

			if(((capCalPara.ActualValue >> i) & 0x01) == 1)
			{
				capCalPara.ActualValue &= (~ ((u8)1 << i));
			}
		}

		if(gCoBattPara.gCoBattId[i].DCMode != RunningMode_Discharge)
		{
			if((capCalPara.ActualValue >> i) & 0x01 == 1)
			{
				//出核容失败告警
				if(((capCalPara.AlarmStatus >> i) & 0x01) == 0)
				{
					capCalPara.AlarmStatus |= (1<<i);
					addAlarm(CAPCAL,i+1,FAIL);
					capCalPara.ActualValue &= (~ ((u8)1 << i));
					capCalPara.SetDCDCStatus &= (~ ((u8)1 << i));
				}
			}
		}
	}

	if(capCalPara.CapCalMode == CAPCALMODE_MANNUAL || setFromYdtFlag == 1)
	{
		overLimitI = OverCurLimitI();

		if(overLimitI == 1)
		{
			for(u8 j=0; j<pModule->m_batdcCount; j++)
			{
				u8 i = Deal_OnlineFun(j);
				if(gCoBattPara.gCoBattId[i].DCMode != RunningMode_Discharge)
				{
					//超限流设置 广播放电
					Set_UpLimitBus();
					pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_DISCHARGE);
					pcanruleln->GetDCDC_Para(BROADCAST, GET_DCMODE);
				}
				else
				{
					if(((capCalPara.SetDCDCStatus >> i) & 0x01) == 1)
					{
						if(BattNuFlag[i] == 1)
						{
							capCalPara.ActualValue |= (u8)1 << i;
						}
						else
						{
							//出核容失败告警
							if(((capCalPara.AlarmStatus >> i) & 0x01) == 0)
							{
								capCalPara.AlarmStatus |= (1<<i);
								addAlarm(CAPCAL,i+1,FAIL);
								capCalPara.SetDCDCStatus &= (~ ((u8)1 << i));
							}
						}
					}
				}
			}
		}
		else
		{
			for(u8 j=0; j<pModule->m_batdcCount; j++)
			{
				u8 i = Deal_OnlineFun(j);
				if(((capCalPara.SetDCDCStatus >> i) & 0x01) == 1)
				{
					if(BattNuFlag[i] == 1)		//未超限流，处于满电  最开始设置核容
					{
						//设置放电，开始核容
						// Current_DisCap[i] = gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP;
						// Current_ChargeCap[i] = gCoBattPara.gCoBattId[i].DCDC_ChargeCAP;
						if(gCoBattPara.gCoBattId[i].DCMode != RunningMode_Discharge)
						{
							Set_UpLimitBus();
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_DISCHARGE);	
							pcanruleln->GetDCDC_Para(BROADCAST, GET_DCMODE);
						}
						else
						{
							capCalPara.ActualValue |= (u8)1 << i;
						}
					}
					else
					{
						//出核容失败告警
						if(((capCalPara.AlarmStatus >> i) & 0x01) == 0)
						{
							capCalPara.AlarmStatus |= (1<<i);
							addAlarm(CAPCAL,i+1,FAIL);
							capCalPara.SetDCDCStatus &= (~ ((u8)1 << i));
						}
						
						//设置待机
						if(gCoBattPara.gCoBattId[i].DCMode != RunningMode_Charge)
						{
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_CHARGE);
							pcanruleln->GetDCDC_Para(BROADCAST, GET_DCMODE);
						}
						if(gCoBattPara.gCoBattId[i].Charge_LimitI != 50)
						{
							pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 50, SET_LIM_I);
							gCoBattPara.gCoBattId[i].Charge_LimitI = 50;
						}
					}						
				}
				else
				{
					// capCalPara.AlarmStatus &= ~(1<<i);
					//设置待机
					if(gCoBattPara.gCoBattId[i].DCMode != RunningMode_Charge)
					{
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 0, SET_CHARGE);
						pcanruleln->GetDCDC_Para(BROADCAST, GET_DCMODE);
					}
					if(gCoBattPara.gCoBattId[i].Charge_LimitI != 50)
					{
						pcanruleln->SetDCDC_Para(DCbuf[i] + 1, 50, SET_LIM_I);
						gCoBattPara.gCoBattId[i].Charge_LimitI = 50;
					}
				}
			}
		}
	}
	else if(capCalPara.CapCalMode == CAPCALMODE_CYCLE)
	{
		for(u8 j=0; j<pModule->m_batdcCount; j++)
		{
			u8 i = Deal_OnlineFun(j);
			if(gCoBattPara.gCoBattId[i].DCMode == RunningMode_Discharge && BattNuFlag[i] == 1)
			{
				capCalPara.ActualValue |= (u8)1 << i;
			}
		}

		if(SysCurState_para.cur_typeAndclr.st_type != Discharge_mode && DischargeStart == 0)
		{
			Batt_ChargeCo();
		}
		else if(SysCurState_para.cur_typeAndclr.st_type == Discharge_mode || DischargeStart == 1)
		{
			u8 fullChargeNum = 0;
			u8 setNum = 0;
			for(u8 j_num=0;j_num<pModule->m_batdcCount;j_num++)
			{
				u8 i=Deal_OnlineFun(j_num);
				if(i==0xFF)
				{
					continue;
				}
				
				if(BattNuFlag[i] == 1)
				{
					fullChargeNum++;
				}
				
				if(((capCalPara.SetDCDCStatus >> i) & 0x01) == 1)
				{
					setNum++;
				}
			}

			if(fullChargeNum == setNum)
			{
				if(DischargeStart == 0)
				{
					// Set_UpLimitBus();
					DischargeStart = 1;
				}
				Batt_DisChargeCo();
			}
			else
			{
				if(DischargeStart == 1)
				{
					DischargeStart = 0;
				}

				if(RecControl(MODULE_0N, BROADCAST) == true)
				{
					this->SetStandby(); // 设置待机
				}
				else
				{
					return;
				}
			}
		}		
	}
}

s32 timeControl = 0;
void battco::cycleCapCalJudge()
{
	// 周期核容模式使能检查
    if (capCalPara.CapCalMode != CAPCALMODE_CYCLE || capCalPara.CycleEnableStaus != 1) {
        isPeriodReached = 0;  // 非周期模式重置计时
		StartTime = 0;
        return;
    }

	//周期到达时
	if(!isPeriodReached)
	{
		//开始计时
		if(StartTime == 0)
		{
			StartTime = gtimeCount1s;
		}

		if(capCalPara.CycleTime * DAY_SECOND <= (gtimeCount1s + timeControl - StartTime) && 
		SysCurState_para.cur_typeAndclr.st_type != Discharge_mode)
		{
			for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			{
				u8 i = Deal_OnlineFun(j_num);
				if (i == 0xFF)
				{
					continue;
				}
				capCalPara.SetDCDCStatus |= (1 << i);
				// capCalPara.ActualValue |= (1 << i);
			}
			pgh52c0->savePara(&capCalPara.SetDCDCStatus);
			// pgh52c0->savePara(&capCalPara.ActualValue);
			StartTime = 0;
			isPeriodReached = 1;
		}
		else
		{
			capCalPara.SetDCDCStatus = 0;
		}
	}
}	

u8 lightCount[DCDC_NUM] = {0};
const s16 CURRENT_THRESHOLD = 100;
const u8 LED_FLASH_DELAY_CYCLES = 4;

void battco::resetFlashCounter(u8 moduleIdx) 
{
    lightCount[moduleIdx] = LED_FLASH_DELAY_CYCLES;
}

void battco::triggerLedFlash(u8 moduleIdx, u8 physicalId)
{
    const u8 canAddress = Online_addr[moduleIdx] + 1;
    pcanruleln->SetDCDC_Para(canAddress, 2, SET__LED_FLASH);
    setLightFlag(physicalId);
}

void battco::stopLedFlash(u8 moduleIdx, u8 physicalId)
{
    const u8 canAddress = Online_addr[moduleIdx] + 1;
    pcanruleln->SetDCDC_Para(canAddress, 0, SET__LED_FLASH);
    clearLightFlag(physicalId);
}

void battco::manageFlashDelay(u8 moduleIdx, u8 physicalId)
{
    if (lightCount[moduleIdx] > 0) {
        lightCount[moduleIdx]--;
    } else {
        resetFlashCounter(moduleIdx);
    }

    if (lightCount[moduleIdx] == 0) {
        triggerLedFlash(moduleIdx, physicalId);
    }
}

void battco::handleUnstableCurrent(u8 moduleIdx, u8 physicalId)
{
    if (isLightFlagSet(physicalId)) {
        stopLedFlash(moduleIdx, physicalId);
    }
}

void battco::handleStableCurrent(u8 moduleIdx, u8 physicalId)
{
    if (!isLightFlagSet(physicalId)) {
        manageFlashDelay(moduleIdx, physicalId);
    }
}

bool battco::isCurrentStable(s16 current)
{
    return current > -CURRENT_THRESHOLD && current < CURRENT_THRESHOLD;
}

void battco::handleModuleLight(u8 moduleIdx, u8 physicalId, s16 current) 
{
    if (isCurrentStable(current)) {
        handleStableCurrent(moduleIdx, physicalId);
    } else {
        handleUnstableCurrent(moduleIdx, physicalId);
    }
}

void battco::processNormalMode(const s16* battCurrents, u8 moduleCount) 
{
    for (u8 moduleIdx = 0; moduleIdx < moduleCount; ++moduleIdx) {
        const u8 physicalId = Deal_OnlineFun(moduleIdx);
		if (DCbuf[moduleIdx] == INVALID_SLOT_ID) return;

        const s16 current = battCurrents[Online_addr[moduleIdx]];
        handleModuleLight(moduleIdx, physicalId, current);
    }
}

void battco::Light_Control()
{
	const s16 *battCurrents = (s16 *)pModuledata->GetDataAddr(CURRENT_AC); // 电池电流
	const u8 moduleCount = pModule->m_batdcCount;
	/*非模块信息页面*/
	if(((DCDCLightFlag >> 8)&0X0F) == 0) //闪灯频率为1s一次，不设置闪灯
	{
		processNormalMode(battCurrents, moduleCount);
	}
}

bool battco::isAlarmActive(u8 batteryIdx)
{
    u8 ALARM_BIT_MASK = 0x01;
    return (capCalPara.AlarmStatus >> batteryIdx) & ALARM_BIT_MASK;
}

void battco::clearSingleAlarm(u8 batteryIdx)
{
    u8 ALARM_CLEAR_MASK = ~(1 << batteryIdx);
    minusAlarm(CAPCAL, batteryIdx + 1, FAIL);
    capCalPara.AlarmStatus &= ALARM_CLEAR_MASK;
}

// 核容测量逻辑
void battco::handleCapacityMeasurement() 
{
    CalBattCap();
    // 可扩展其他测量结束后的操作
}

// 报警清除逻辑
void battco::clearCapacityAlarms()
{
    const u8 moduleCount = pModule->m_batdcCount;
    for (u8 moduleIdx = 0; moduleIdx < moduleCount; ++moduleIdx) 
	{
        const u8 batteryIdx = Deal_OnlineFun(moduleIdx);
        if (isAlarmActive(batteryIdx)) 
		{
            clearSingleAlarm(batteryIdx);
        }
    }
}

// 核容结束处理
void battco::finalizeCapacityCalibration() 
{
    capCalPara.ActualValue = 0;
    pgh52c0->savePara(&capCalPara.ActualValue, 1);
    
}

void battco::calCapJudge() 
{
    if (capCalPara.SetDCDCStatus != off) 
	{
        handleCapacityMeasurement();
		if(capCalPara.SetDCDCStatus == off)
		{
			clearCapacityAlarms();
		}
        return;
    }

    if (capCalPara.ActualValue != off) 
	{
        clearCapacityAlarms();
        finalizeCapacityCalibration();
    }
}

void battco::PowerJudge()
{
	u16 *lu16p_BusV = ((u16 *)pModuledata->GetDataAddr(VOLTAGE)); // 母线电压

	/*判断来电*/
	if(DownAcFlag == on)
	{
		if (DownFlag == on)
		{
			pcanruleln->GetDCDC_Para(BROADCAST, GET_OUT_V);

			if (gu16_DownTime == 0) // 下拉gu16_DownTime后再检测母线电压
			{
				DownFlag = off;
				for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
				{
					u8 i = Deal_OnlineFun(j_num);
					if (lu16p_BusV[DCbuf[i]] * 10 > 53000) // 只要有一个母线电压>53V就认为有市电   主界面的直流电压有误差所以使用模块母线电压
					{
						DownFlag = off;
						DownAcFlag = off;
						break;
					}
				}
				pcanruleln->SetModuleOnOff(BROADCAST, MODULE_0N, DCDC); //下拉完之后继续保证光伏开机
				return;
			}
		}

		if (Downtime == 0)
		{
			Downtime = PullDownTime;
			DownFlag = on;

			for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
			{
				u8 i = Deal_OnlineFun(j_num);

				if (gDCDC_para[i].BusMax_V > 53500)
				{
					/*等待新版升级*/
					if (gDCDC_para[i].BusMin_V > 52000) // 母排下限可与母排上限一直
					{
						pcanruleln->SetDCDC_Para(BROADCAST, 52000, SET_MIN_V);
						pcanruleln->GetDCDC_Para(BROADCAST, SET_MIN_V);
					}

					pcanruleln->SetDCDC_Para(BROADCAST, 52000, SET_MAX_V); // 整流模块默认值53.5V，普通负载输出电压或重要负载输出电压设置
					pcanruleln->GetDCDC_Para(BROADCAST, SET_MAX_V);

					pcanruleln->SetModuleOnOff(BROADCAST, MODULE_0FF, DCDC); //关机为了防止光伏存在而不能下拉电压，认为停电恢复

					break; // 广播后就可以退出了，避免不断下发广播
				}
			}
			gu16_DownTime = 10; // 下拉10s后再检测母线电压
		}
	}
}

bool isNuclearCapacityMode()
{
    return !(capCalPara.SetDCDCStatus == off && capCalPara.ActualValue == off);
}

bool shouldDischarge()
{
    return SysCurState_para.cur_typeAndclr.st_type == Discharge_mode 
           && standby_flag == off;
}

void battco::handleChargeDischarge()
{
    if (gAcFlag == off) // 无市电模式
	{
		Pho_ExcessPower_Charge_Flag == NORMAL_MODEL ? 
			Batt_DisChargeCo() : Batt_ChargeCo();
		return;
	}

	if (isNuclearCapacityMode()) 
	{
		calCapJudge();
		return;
	}

	if (Charge_flag == on || !shouldDischarge()) 
	{
		Batt_ChargeCo();
	} else 
	{
		Batt_DisChargeCo();
	}
}

void battco::executePreOperations()
{
	Batt_CoPara();
	SOC_cal();
	Light_Control();
	PowerJudge();
	cycleCapCalJudge();
}

void battco::Batt_Co()
{
	if (pModule->m_batdcCount == 0) return;

	// 双向DCDC在线数>0
	executePreOperations();
	handleChargeDischarge();
}

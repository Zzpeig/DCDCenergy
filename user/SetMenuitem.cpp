#include "SetMenuitem.h"
#include "Staggeredpeak.h"
#include "LiBattery.h"

u8 setPeakKey0 = 1;
u8 setPeakKey1 = 1;

// 门禁 水浸 烟雾 防雷 风机 空调 市电输入 油机输入 防雷开关 电池熔丝 负载熔丝1 负载熔丝2
u8 bitAlarmTypeList[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}; // 输入告警DI 分警表 ，表中不同元素表示不同告警（顺序如上）。元素中各位表示同一种告警的序号（1表示该号告安警存在，0表示不存在），同一类告警最多有8个序号
extern u8 LocalInPutNb[2];

extern u8 downModle;
extern u8 timeDownEnable;
extern s8 UserDownSetItem[3];

extern u8 starDownTime[2];
extern u8 stopDownTime[2];
extern u8 pre_VolOffset;
extern u16 passWord;

extern u16 battdeletectcount;
extern s16 preAlarmCount;
extern s16 preDayCount;
extern s16 preBattTestCount;
extern Item *pSysParaSetMenu;
extern SysCurState SysCurState_para;
extern s32 RealTimeBatcur;

s16 RecordOrderNumToGetAddr(RecordInfo *pRecord, u16 ReLen)
{
	s16 getaddr;
	if (*(pRecord->_pOrder) == 0)
		*(pRecord->_pOrder) = 1; // 强制指向第一第记录
	if (*(pRecord->_pOrder) > *(pRecord->_pReMax))
		*(pRecord->_pOrder) = *(pRecord->_pReMax);

	*(pRecord->_pOrder + 1) = *(pRecord->_pReMax);

	getaddr = *(pRecord->_pReTotal) - *(pRecord->_pOrder);

	if (getaddr < 0)
	{
		if (*(pRecord->_pReMax) < ReLen)
		{
			getaddr = 0;
			*(pRecord->_pOrder) = *(pRecord->_pReTotal);
		}
		else
		{
			getaddr = *(pRecord->_pReMax) + getaddr;
		}
	}

	return getaddr;
}

u8 CheckParaBoundary(u16 *para, s16 l, s16 h)
{

	if (*(s16 *)para > h)
	{
		*(s16 *)para = h;
		return 1;
	} // 上限
	if (*(s16 *)para < l)
	{
		*(s16 *)para = l;
		return 2;
	} // 下限
	return 0;
}

u8 CheckParaBoundary8(u8 *para, u8 l, u8 h)
{

	if (*para > h)
	{
		*para = h;
		return 1;
	} // 上限
	if (*para < l)
	{
		*para = l;
		return 2;
	} // 下限
	return 0;
}

extern u8 char_error_flag;
extern u16 Load_Current;
void SetDCDMenu(Screen *pCurrentScreen) // 直流屏更瓣
{
	u16 test1 = 0, test2 = 0;
	pdisDisPlayData[0] = gcourrentWorkStatus;
	if (gWorkShiftMode == 1)
		pdisDisPlayData[1] = ACRunMode;
	else if (gWorkShiftMode == 0)
		pdisDisPlayData[1] = 0;
	pdisDisPlayData[2] = gPeakShaveOnoff; // 削峰
	pdisDisPlayData[3] = glimitflag;
	pdisDisPlayData[4] = gsleepSucceedFlag; // 休眠

	// 只有在市电存在，放电模式和时段电量用完后的不充不放模式时才显示放电电量
	if (((SysCurState_para.cur_typeAndclr.st_type == 2 && AHUsedOutFlag == 0) || (AHUsedOutFlag == 1 && SysCurState_para.cur_typeAndclr.st_type == 3)) && char_error_flag == 0)
	{
		test1 = disCap * 10;
		test2 = UsedPowerAH * 10;
		*(u16 *)&pdisDisPlayData[26] = test1; // 为了显示小数点才*10
		*(u16 *)&pdisDisPlayData[28] = test2; // 为了显示小数点才*10
	}
	else
	{
		*(u16 *)&pdisDisPlayData[26] = 0;
		*(u16 *)&pdisDisPlayData[28] = 0;
	}

	// 锂电池BUS电流累加
	(*(u32 *)&pdisDisPlayData[20]) = RealTimeBatcur;

	// 负载电流 = 模块电流（光伏＋整流） - 锂电BUS电流 - 铅酸电流
	//*(u16*)&pdisDisPlayData[24] = (*(u16*)&gpSysData[LOADCURR])-((u16)(RealTimeBatcur/10))-(*(u16*)&gpSysData[TOTAL_BATTI]);//RealTimeBatcur/100.0为实际锂电的BUS电流 但是这里为了显示均放大10倍
	*(u16 *)&pdisDisPlayData[24] = Load_Current;

	float *paraf = (float *)&pdisDisPlayData[5];
	paraf[1] = (float)(*(u16 *)&gpSysData[USER_CURR]) / 10;
	paraf[2] = 60 * (float)(*(u16 *)&gpSysData[BATT_SOC]) / 10000 * gSetBattC / paraf[1];
	u16 *buckt = (u16 *)(&pdisDisPlayData[13]);
	if (paraf[2] < 1440)
		buckt[0] = paraf[2] * 10;
	else
		buckt[0] = 14400;
}

extern u8 ChargeCoe;
extern u16 PowerIN_Timer;
void overHaulFlag()
{
	if (char_error_flag != 0)
	{
		SysCurState_para.cur_typeAndclr.st_clr = ChargeCoe; // 需要将回充系数显示出来，而不是此时用户所设的系数
	}
	pdisDisPlayData[2] = char_error_flag;						  // 回充标志
	pdisDisPlayData[4] = SysCurState_para.cur_typeAndclr.st_type; // 当前充放电模式
	pdisDisPlayData[6] = SysCurState_para.cur_typeAndclr.st_clr;  // 当前充放电系数
	pdisDisPlayData[8] = AHUsedOutFlag;							  // 时段电量用完
	pdisDisPlayData[10] = SafePowerFlag;						  // 达到安全电量
	*(u16 *)&pdisDisPlayData[24] = PowerIN_Timer;

	*(u32 *)&pdisDisPlayData[12] = TOT_PhoPower; // 光伏的输入电能
	*(u32 *)&pdisDisPlayData[18] = TOT_RecPower; // 整流的输入电能
}

u8 setTP = 0;
void SetModuleTP(Screen *pCurrentScreen) // 设置模块防盗解绑
{
	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[14]) && (genterflag == 1))
	{
		genterflag = 0;
		setTP = 1;
		Fun_UbindModule(&pdisDisPlayData[14], gsSN);
	}

	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[30]) && (genterflag == 1))
	{
		genterflag = 0;
		setTP = 2;
		if ((pdisDisPlayData[30] > 0) && (pdisDisPlayData[30] < 25))
			glockDelayTime = pdisDisPlayData[30];
	}
}

void setSMRONOFF(Screen *pCurrentScreen) // 设置模块开关机
{
	// 消除由于第一行产生意外产生的确认标志
	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &ModuleOnlineMessage[4]) && (genterflag == 1))
	{
		genterflag = 0;
	}
	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[12]) && (genterflag == 1))
	{
		genterflag = 0;

		pdisDisPlayData[13] = 1; // 开关机电动标志，由第6条菜单触发
	}
}

void SetBootMenu(Screen *pCurrentScreen) // 均充设置
{

	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[9]) && (genterflag == 1))
	{

		gAutoBootEnable = pdisDisPlayData[9];
		pgh52c0->savePara(&gAutoBootEnable);

		genterflag = 0;
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[0])
	{
		CheckParaBoundary8(&pdisDisPlayData[0], 1, 185);

		if (genterflag == 1)
		{
			pMonitor->m_Autobootcount = 86400 * gAutoPeriod; // 按秒计算
			pgh52c0->savePara(&gAutoPeriod);
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[7])
	{
		CheckParaBoundary8(&pdisDisPlayData[7], 1, 18);

		if (genterflag == 1)
		{
			gequalTimeMax = pdisDisPlayData[7];
			pgh52c0->savePara(&gequalTimeMax);

			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gSetStartBRI)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[3], 0, 100);
		if (genterflag == 1)
		{

			pgh52c0->savePara(&gSetStartBRI);
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gSetEndBRI)
	{

		CheckParaBoundary((u16 *)&pdisDisPlayData[5], 0, 100);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gSetEndBRI);
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gstartdelay)
	{

		CheckParaBoundary8(&pdisDisPlayData[1], 0, 180);
		if (genterflag == 1)
		{
			gstartdelay = pdisDisPlayData[1];
			pgh52c0->savePara(&gstartdelay);

			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&genddelay)
	{
		CheckParaBoundary8(&pdisDisPlayData[2], 0, 180);
		if (genterflag == 1)
		{
			genddelay = pdisDisPlayData[2];
			pgh52c0->savePara(&genddelay);

			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[10])
	{

		CheckParaBoundary8(&pdisDisPlayData[10], 10, 120);
		if (genterflag == 1)
		{
			gbootBattCap = pdisDisPlayData[10];
			pgh52c0->savePara(&gbootBattCap);
		}

		genterflag = 0;
	}
	if (pCurrentScreen->m_EnterStatus != 3)
	{

		pdisDisPlayData[0] = gAutoPeriod;
		pdisDisPlayData[1] = gstartdelay;
		pdisDisPlayData[2] = genddelay;

		(*(u16 *)&pdisDisPlayData[3]) = gSetStartBRI;
		(*(u16 *)(&pdisDisPlayData[5])) = gSetEndBRI;
		pdisDisPlayData[7] = gequalTimeMax;
		pdisDisPlayData[9] = gAutoBootEnable;
		pdisDisPlayData[10] = gbootBattCap;
	}
}

void SetBattTestMenu(Screen *pCurrentScreen) // 电池测试设置
{

	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[0]) && (genterflag == 1))
	{

		gtestPeriodEnable = pdisDisPlayData[0];

		pgh52c0->savePara(&gtestPeriodEnable);
		genterflag = 0;
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[1])
	{
		CheckParaBoundary8(&pdisDisPlayData[1], 1, 185);
		if (genterflag == 1)
		{
			gtestPeriod = pdisDisPlayData[1];
			pMonitor->m_testPeriodCount = gtestPeriod * 86400;
			pgh52c0->savePara(&gtestPeriod);
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[2])
	{
		CheckParaBoundary8(&pdisDisPlayData[2], 1, 18);
		if (genterflag == 1)
		{
			gtestTimeout = pdisDisPlayData[2];
			pgh52c0->savePara(&gtestTimeout);
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[3])
	{

		CheckParaBoundary((u16 *)&pdisDisPlayData[3], 4800, 5000);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gtestV);
			genterflag = 0;
		}
	}

	if (pCurrentScreen->m_EnterStatus != 3)
	{
		pdisDisPlayData[0] = gtestPeriodEnable;
		pdisDisPlayData[1] = gtestPeriod;
		pdisDisPlayData[2] = gtestTimeout;
		(*(u16 *)(&pdisDisPlayData[3])) = gtestV;
	}
}

void SetBattDownPara(Screen *pCurrentScreen) // 电池下电参数设置
{

	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[0]) && (genterflag == 1))
	{

		gbattDownMod = pdisDisPlayData[0];
		pgh52c0->savePara(&gbattDownMod);
		genterflag = 0;
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gdownV)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[1], 3800, recoverbat - 50);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gdownV);
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&recoverbat)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[5], gdownV + 50, 5400);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&recoverbat);
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gbattDownTime)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[3], 1, 1440);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gbattDownTime);
			genterflag = 0;
		}
	}

	if (pCurrentScreen->m_EnterStatus != 3)
	{
		pdisDisPlayData[0] = gbattDownMod;
		*((u16 *)(&pdisDisPlayData[1])) = gdownV;
		*((u16 *)(&pdisDisPlayData[3])) = gbattDownTime;
		*((u16 *)(&pdisDisPlayData[5])) = recoverbat;
	}
}

void SetUserDownPara(Screen *pCurrentScreen) // 设置用户下电
{
	u16 *precoverV = &recoverV1;
	u16 *precoverSOC = &RecoverySOC;

	//	      if(pCurrentScreen->m_EnterStatus==3)
	//				{
	//					if(pdisDisPlayData[0]>1) pdisDisPlayData[0]=1;
	//					if(pdisDisPlayData[0]==0) pdisDisPlayData[0]=0;
	//				}

	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[1]) && (genterflag == 1))
	{

		gDcParam0[pdisDisPlayData[0]].st_downModle = pdisDisPlayData[1];

		pgh52c0->savePara((u16 *)&gDcParam0[pdisDisPlayData[0]] + 0); // 指向st_downModle位置
		genterflag = 0;
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[2])
	{

		CheckParaBoundary((u16 *)&pdisDisPlayData[2], 4000, precoverV[pdisDisPlayData[0]] - 50); // 下电电压在 40V — 恢复电压-0.5V
		if (genterflag == 1)
		{
			gDcParam0[pdisDisPlayData[0]].st_LDVoltage = (*(u16 *)(&pdisDisPlayData[2]));
			pgh52c0->savePara((u16 *)&gDcParam0[pdisDisPlayData[0]] + 2);
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[4])
	{

		CheckParaBoundary((u16 *)&pdisDisPlayData[4], 10, 14400);

		if (genterflag == 1)
		{
			gDcParam1[pdisDisPlayData[0]].st_LDDelay = (*(u16 *)(&pdisDisPlayData[4]));
			pgh52c0->savePara((u16 *)&gDcParam1[pdisDisPlayData[0]] + 2);

			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[24])
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[24], 1, 32000); // 放电容量10-3000
		if (genterflag == 1)
		{
			gDcParam0[pdisDisPlayData[0]].st_LDAh = (*(u16 *)(&pdisDisPlayData[24]));
			pgh52c0->savePara((u16 *)&gDcParam0[pdisDisPlayData[0]] + 3);
			genterflag = 0;
		}
	}
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[6]) && (genterflag == 1))
	{

		gDcParam1[pdisDisPlayData[0]].st_LDEnergy = (*(u16 *)(&pdisDisPlayData[6]));
		pgh52c0->savePara((u16 *)&gDcParam1[pdisDisPlayData[0]] + 3); // 指st_LDEnergy位置

		genterflag = 0;
	}
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[8]) && (genterflag == 1))
	{

		gDcParam2[pdisDisPlayData[0]].st_TimingDownElecEnable = pdisDisPlayData[8];
		pgh52c0->savePara(&gDcParam2[pdisDisPlayData[0]].st_TimingDownElecEnable);
		genterflag = 0;
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[9])
	{
		if ((pdisDisPlayData[9] > 23) && (pdisDisPlayData[9] < 128))
			pdisDisPlayData[9] = 23;
		if (pdisDisPlayData[10] > 59 && (pdisDisPlayData[10] < 128))
			pdisDisPlayData[10] = 59;
		if (pdisDisPlayData[9] > 128)
			pdisDisPlayData[9] = 0;
		if (pdisDisPlayData[10] > 128)
			pdisDisPlayData[10] = 0;

		if (genterflag == 1)
		{
			gDcParam2[pdisDisPlayData[0]].st_TimingDownElecStarHour = pdisDisPlayData[9];
			gDcParam2[pdisDisPlayData[0]].st_TimingDownElecStarMin = pdisDisPlayData[10];
			pgh52c0->savePara(&gDcParam2[pdisDisPlayData[0]].st_TimingDownElecStarHour);
			pgh52c0->savePara(&gDcParam2[pdisDisPlayData[0]].st_TimingDownElecStarMin);

			genterflag = 0;
		}
	}

	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[11])
	{

		if ((pdisDisPlayData[11] > 23) && (pdisDisPlayData[11] < 128))
			pdisDisPlayData[11] = 23;
		if (pdisDisPlayData[12] > 59 && (pdisDisPlayData[12] < 128))
			pdisDisPlayData[12] = 59;
		if (pdisDisPlayData[11] > 128)
			pdisDisPlayData[11] = 0;
		if (pdisDisPlayData[12] > 128)
			pdisDisPlayData[12] = 0;

		if (genterflag == 1)
		{
			gDcParam2[pdisDisPlayData[0]].st_TimingDownElecStopHour = pdisDisPlayData[11];
			gDcParam2[pdisDisPlayData[0]].st_TimingDownElecStopMin = pdisDisPlayData[12];
			pgh52c0->savePara(&gDcParam2[pdisDisPlayData[0]].st_TimingDownElecStopHour);
			pgh52c0->savePara(&gDcParam2[pdisDisPlayData[0]].st_TimingDownElecStopMin);

			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[13])
	{

		CheckParaBoundary((u16 *)&pdisDisPlayData[13], gDcParam0[pdisDisPlayData[0]].st_LDVoltage + 50, 5400); // 恢复电压范围 下电电压+0.5v 到54V

		if (genterflag == 1)
		{
			precoverV[pdisDisPlayData[0]] = (*(u16 *)(&pdisDisPlayData[13]));
			pgh52c0->savePara(&precoverV[pdisDisPlayData[0]]);

			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[20])
	{

		CheckParaBoundary((u16 *)&pdisDisPlayData[20], 0, precoverSOC[pdisDisPlayData[0]] - 1000); // 下电SOC在 0% — 恢复SOC-10%
		if (genterflag == 1)
		{
			gDcParam0[pdisDisPlayData[0]].st_LDSoc = (*(u16 *)(&pdisDisPlayData[20]));
			pgh52c0->savePara((u16 *)&gDcParam0[pdisDisPlayData[0]] + 1); //
			genterflag = 0;
		}
	}

	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[22])
	{

		CheckParaBoundary((u16 *)&pdisDisPlayData[22], gDcParam0[pdisDisPlayData[0]].st_LDSoc + 1000, 10000); // 恢复SOC范围  下电soc+10% - 100%

		if (genterflag == 1)
		{
			precoverSOC[pdisDisPlayData[0]] = (*(u16 *)(&pdisDisPlayData[22]));
			pgh52c0->savePara(&precoverSOC[pdisDisPlayData[0]]);
			genterflag = 0;
		}
	}

	if ((pCurrentScreen->m_EnterStatus != 3) ||																															 // 在非设置参数时可赋值
		(((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[0]) && (pCurrentScreen->m_EnterStatus == 3))) // 在设置参数,且参数为模块号时可赋值
	{
		if (pdisDisPlayData[0] > 1)
			pdisDisPlayData[0] = 1;
		if (pdisDisPlayData[0] == 0)
			pdisDisPlayData[0] = 0;

		pdisDisPlayData[1] = gDcParam0[pdisDisPlayData[0]].st_downModle;
		(*(u16 *)(&pdisDisPlayData[2])) = gDcParam0[pdisDisPlayData[0]].st_LDVoltage;
		(*(u16 *)(&pdisDisPlayData[4])) = gDcParam1[pdisDisPlayData[0]].st_LDDelay;
		(*(u16 *)(&pdisDisPlayData[6])) = gDcParam1[pdisDisPlayData[0]].st_LDEnergy;
		(*(u16 *)(&pdisDisPlayData[13])) = precoverV[pdisDisPlayData[0]];
		(*(u16 *)(&pdisDisPlayData[20])) = gDcParam0[pdisDisPlayData[0]].st_LDSoc;
		(*(u16 *)(&pdisDisPlayData[24])) = gDcParam0[pdisDisPlayData[0]].st_LDAh;
		(*(u16 *)(&pdisDisPlayData[22])) = precoverSOC[pdisDisPlayData[0]];
		pdisDisPlayData[8] = gDcParam2[pdisDisPlayData[0] - 1].st_TimingDownElecEnable;
		pdisDisPlayData[9] = gDcParam2[pdisDisPlayData[0] - 1].st_TimingDownElecStarHour;
		pdisDisPlayData[10] = gDcParam2[pdisDisPlayData[0] - 1].st_TimingDownElecStarMin;

		pdisDisPlayData[11] = gDcParam2[pdisDisPlayData[0] - 1].st_TimingDownElecStopHour;
		pdisDisPlayData[12] = gDcParam2[pdisDisPlayData[0] - 1].st_TimingDownElecStopMin;

		genterflag = 0;
	}
}

void SetSleepPara(Screen *pCurrentScreen) // 休眠参数
{

	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[0]) && (genterflag == 1))
	{
		genterflag = 0;
		gSleepOnoff = pdisDisPlayData[0];
		pgh52c0->savePara(&gSleepOnoff);
	}

	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[1]) && (genterflag == 1))
	{
		genterflag = 0;
		sleepWait = pdisDisPlayData[1];
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gsleepMinCount)
	{

		CheckParaBoundary8(&pdisDisPlayData[2], 1, 30);

		if (genterflag == 1)
		{
			genterflag = 0;
			pgh52c0->savePara(&gsleepMinCount);
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gsleepLoadRate)
	{
		CheckParaBoundary8(&pdisDisPlayData[3], 10, 70);

		if (genterflag == 1)
		{
			genterflag = 0;
			pgh52c0->savePara(&gsleepLoadRate);
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gsleepWakeupLoadRate)
	{
		CheckParaBoundary8(&pdisDisPlayData[4], 15, 90);

		if (genterflag == 1)
		{
			genterflag = 0;
			pgh52c0->savePara(&gsleepWakeupLoadRate);
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gsleepTurnPeriod)
	{

		CheckParaBoundary8(&pdisDisPlayData[5], 1, 72);

		if (genterflag == 1)
		{
			genterflag = 0;

			pMonitor->m_sleepTurnPeriodCount = gsleepTurnPeriod * TURN_TIME;

			pgh52c0->savePara(&gsleepTurnPeriod);
		}
	}
	//							 else  if((pCurrentScreen->m_pItem[pCurrentScreen->m_head+pCurrentScreen->m_coursItem]).st_pParalist==(u8*)&gsleepBattTestTime)
	//							 {
	//								         CheckParaBoundary8(&pdisDisPlayData[6],1,180);
	//
	//												 if(genterflag==1)
	//											  {
	//							                genterflag=0;
	//								               pgh52c0->savePara(&gsleepBattTestTime);
	//												}
	//
	//							 }
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gsleepBattTestPeriod)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[7], 60, 3000);

		if (genterflag == 1)
		{
			genterflag = 0;
			pgh52c0->savePara(&gsleepBattTestPeriod);
		}
	}

	if (pCurrentScreen->m_EnterStatus != 3)
	{
		pdisDisPlayData[0] = gSleepOnoff;
		pdisDisPlayData[1] = sleepWait;
		pdisDisPlayData[2] = gsleepMinCount;
		pdisDisPlayData[3] = gsleepLoadRate;
		pdisDisPlayData[4] = gsleepWakeupLoadRate;
		pdisDisPlayData[5] = gsleepTurnPeriod;
		// pdisDisPlayData[6]=gsleepBattTestTime;
		*((u16 *)(&pdisDisPlayData[7])) = gsleepBattTestPeriod;
	}
}

void SetPeakShiftPara(Screen *pCurrentScreen) // 错峰设置
{
	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[0]) && (genterflag == 1))
	{
		genterflag = 0;
		gWorkShiftMode = pdisDisPlayData[0];
		pgh52c0->savePara(&gWorkShiftMode);
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gsafedisV)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[1], 4200, 5200);
		if (genterflag == 1)
		{
			genterflag = 0;

			pgh52c0->savePara(&gsafedisV);
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gdisDeep)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[3], 0, 10000);
		if (genterflag == 1)
		{
			genterflag = 0;

			pgh52c0->savePara(&gdisDeep);
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gSetBattLimitPerCTrough)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[5], 0, 500);
		if (genterflag == 1)
		{
			genterflag = 0;

			pgh52c0->savePara(&gSetBattLimitPerCTrough);
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gSetBattLimitPerCPeak)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[7], -100, 100);
		if (genterflag == 1)
		{
			genterflag = 0;

			pgh52c0->savePara(&gSetBattLimitPerCPeak);
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gSetBattLimitPerCSpike)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[9], -500, 100);
		if (genterflag == 1)
		{
			genterflag = 0;

			pgh52c0->savePara(&gSetBattLimitPerCSpike);
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gSetBattLimitPerCNormal)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[11], 0, 100);
		if (genterflag == 1)
		{
			genterflag = 0;

			pgh52c0->savePara(&gSetBattLimitPerCNormal);
		}
	}
	if (pCurrentScreen->m_EnterStatus != 3)
	{
		pdisDisPlayData[0] = gWorkShiftMode;
		*((u16 *)(&pdisDisPlayData[1])) = gsafedisV;
		*((u16 *)(&pdisDisPlayData[3])) = gdisDeep;
		*((u16 *)(&pdisDisPlayData[5])) = gSetBattLimitPerCTrough;
		*((u16 *)(&pdisDisPlayData[7])) = gSetBattLimitPerCPeak;
		*((u16 *)(&pdisDisPlayData[9])) = gSetBattLimitPerCSpike;
		*((u16 *)(&pdisDisPlayData[11])) = gSetBattLimitPerCNormal;
	}
}
/*
void SetPeakPara(Screen *pCurrentScreen)//错峰时段设置
{


								 if(pdisDisPlayData[0]>5)   pdisDisPlayData[0]=1;//取1~5
									 if(pdisDisPlayData[1]>12)  pdisDisPlayData[1]=1;//取1~12
									 if(pdisDisPlayData[0]==0)  pdisDisPlayData[0]=5;//取1~5
									 if(pdisDisPlayData[1]==0)  pdisDisPlayData[1]=12;//取1~12






					 setPeakKey0=pdisDisPlayData[0];
				   setPeakKey1=pdisDisPlayData[1];
								//日期  月 日
								 if((pCurrentScreen->m_pItem[pCurrentScreen->m_head+pCurrentScreen->m_coursItem]).st_plink==(u8*)&pdisDisPlayData[2])
								{

														  if (pdisDisPlayData[2]>12) pdisDisPlayData[2]=12;
																				if (pdisDisPlayData[2]==0) pdisDisPlayData[2]=1;

																				if (pdisDisPlayData[3]>31) pdisDisPlayData[3]=31;
																				if (pdisDisPlayData[3]==0) pdisDisPlayData[3]=1;
//									                       SetSPeakData(pdisDisPlayData[0]-1,pdisDisPlayData[2],pdisDisPlayData[3]);
//									                        u16 tmp16=gsPeakTimeInteval[pdisDisPlayData[0]-1].st_yday;
//							                             YeardayToDate(tmp16,&pdisDisPlayData[2],0);

														   if(genterflag==1)
																				 {

																					 genterflag=0;
																					 SetSPeakData(pdisDisPlayData[0]-1,pdisDisPlayData[2],pdisDisPlayData[3]);
																					 pgh52c0->savePara(&gsPeakTimeInteval[pdisDisPlayData[0]-1].st_yday);
																				 }
								}
								//时间  时 分
								 if((pCurrentScreen->m_pItem[pCurrentScreen->m_head+pCurrentScreen->m_coursItem]).st_plink==(u8*)&pdisDisPlayData[6])
								{

														 if ((pdisDisPlayData[6]>24)&&(pdisDisPlayData[6]<128)) pdisDisPlayData[6]=23;
																			 if (pdisDisPlayData[6]>128) pdisDisPlayData[6]=0;

																			 if ((pdisDisPlayData[7]>59)&&(pdisDisPlayData[6]<128)) pdisDisPlayData[7]=59;
																			 if (pdisDisPlayData[7]>128) pdisDisPlayData[7]=0;

														 SetIimeInteval(pdisDisPlayData[0]-1,pdisDisPlayData[1]-1,pdisDisPlayData[6],pdisDisPlayData[7]);

														  if(genterflag==1)
																				 {
																					 genterflag=0;

																				   pgh52c0->savePara(&gsPeakTimeInteval[pdisDisPlayData[0]-1].st_time[pdisDisPlayData[1]-1]);
																				 }

								}
									//错峰模式
								 if((pCurrentScreen->m_pItem[pCurrentScreen->m_head+pCurrentScreen->m_coursItem]).st_pParalist==(u8*)&pdisDisPlayData[10])
								{

									CheckParaBoundary((u16 *)&pdisDisPlayData[10],1,4);
									if(genterflag==1)
									{
											 genterflag=0;
										 SetSpeakFlag(pdisDisPlayData[0]-1,pdisDisPlayData[1]-1,(SpeakFlag)pdisDisPlayData[10]);
										 pgh52c0->savePara(&gSpeakFlag[(pdisDisPlayData[0]-1)*6+(pdisDisPlayData[1]-1)/2]);
									}


								}
								//充放模式
								else if((pCurrentScreen->m_pItem[pCurrentScreen->m_head+pCurrentScreen->m_coursItem]).st_pParalist==(u8*)&pdisDisPlayData[18])
								{
												u8 tmp1_b,tmp1_s;
												tmp1_b =pdisDisPlayData[0]-1;
												tmp1_s=pdisDisPlayData[1]-1;


												CheckParaBoundary((u16 *)&pdisDisPlayData[18],1,3);//1：充电 2：放电 3：不充不放
												if(genterflag==1)
												{
													genterflag=0;
													gsPeakTimeInteval[tmp1_b].st_tyclr[tmp1_s].st_type = pdisDisPlayData[18];
													pgh52c0->savePara(&gsPeakTimeInteval[tmp1_b].st_tyclr[tmp1_s].st_type);
												}


								}
								//充放系数
								else if((pCurrentScreen->m_pItem[pCurrentScreen->m_head+pCurrentScreen->m_coursItem]).st_plink==(u8*)&pdisDisPlayData[14])
								{
												u8 tmp2_b=pdisDisPlayData[0]-1;
												u8 tmp2_s=pdisDisPlayData[1]-1;

												CheckParaBoundary((u16 *)&pdisDisPlayData[14],0,100); //范围 0-1C

												if(genterflag==1)
												{
													genterflag=0;
													gsPeakTimeInteval[tmp2_b].st_tyclr[tmp2_s].st_clr = pdisDisPlayData[14];
													pgh52c0->savePara(&gsPeakTimeInteval[tmp2_b].st_tyclr[tmp2_s].st_clr);
												}





								}

								 else if((pCurrentScreen->m_EnterStatus!=3)||((pCurrentScreen->m_EnterStatus==3)&&(pCurrentScreen->m_coursItem==0)))
						   {

											 u8 tmp8=pdisDisPlayData[0];

											 u16 tmp16=gsPeakTimeInteval[tmp8-1].st_yday;
												 YeardayToDate(tmp16,&pdisDisPlayData[2],0);

													if(tmp8==5)tmp8=0;
													tmp16=gsPeakTimeInteval[tmp8].st_yday;//取下一个日期
													 tmp16--;//取前一天
												 if( YeardayToDate(tmp16,&pdisDisPlayData[4],0)!=1)//处理日期为0的问题（若日期为0，则认为是前一年的最后一天）
												 {
													 pdisDisPlayData[4]=12;
													 pdisDisPlayData[5]=31;
												 }

													 tmp8=pdisDisPlayData[1];
												 tmp16=gsPeakTimeInteval[pdisDisPlayData[0]-1].st_time[tmp8-1];
													GetTimeInMin(tmp16, &pdisDisPlayData[6],0);
														 if(tmp8==12)tmp8=0;
													tmp16=gsPeakTimeInteval[pdisDisPlayData[0]-1].st_time[tmp8];//取下一个时间点
															tmp16--;//取前一分钟
												 if( GetTimeInMin(tmp16, &pdisDisPlayData[8],0)!=1) //处理分钟数为0时减1的问题
												 {
													 pdisDisPlayData[8]=23;
													 pdisDisPlayData[9]=59;
												 }

													 *(u16*)&pdisDisPlayData[10]=GetSpeakFlag(pdisDisPlayData[0]-1,pdisDisPlayData[1]-1);

												 *(u16*)&pdisDisPlayData[18]=gsPeakTimeInteval[setPeakKey0-1].st_tyclr[setPeakKey1-1].st_type;  //充放模式
												 *(u16*)&pdisDisPlayData[14]=gsPeakTimeInteval[setPeakKey0-1].st_tyclr[setPeakKey1-1].st_clr;  //充放系数

					 }

}
*/

void SetPeakPara(Screen *pCurrentScreen) // 错峰时段设置
{

	if (pdisDisPlayData[0] > 5)
		pdisDisPlayData[0] = 1; // 取1~5
	if (pdisDisPlayData[1] > 12)
		pdisDisPlayData[1] = 1; // 取1~12
	if (pdisDisPlayData[0] == 0)
		pdisDisPlayData[0] = 5; // 取1~5
	if (pdisDisPlayData[1] == 0)
		pdisDisPlayData[1] = 12; // 取1~12

	setPeakKey0 = pdisDisPlayData[0];
	setPeakKey1 = pdisDisPlayData[1];

	// 日期  月 日
	if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == (u8 *)&pdisDisPlayData[2])
	{
		// 设置月份
		if (pdisDisPlayData[2] > 12)
			pdisDisPlayData[2] = 1;
		if (pdisDisPlayData[2] <= 0)
			pdisDisPlayData[2] = 12;

		if (pdisDisPlayData[3] > 31)
			pdisDisPlayData[3] = 1;
		if (pdisDisPlayData[3] <= 0)
			pdisDisPlayData[3] = 1;

		if (genterflag == 1)
		{

			genterflag = 0;
			SetSPeakData(pdisDisPlayData[0] - 1, pdisDisPlayData[2], pdisDisPlayData[3]);
			// checkTimetable(pdisDisPlayData[0]-1,CHECK_DATE);
			pgh52c0->savePara(&gsPeakTimeInteval[pdisDisPlayData[0] - 1].st_yday);
		}
	}
	// 时间  时 分
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == (u8 *)&pdisDisPlayData[8])
	{

		if ((pdisDisPlayData[8] > 24) && (pdisDisPlayData[8] < 128))
			pdisDisPlayData[8] = 23;
		if (pdisDisPlayData[8] > 128)
			pdisDisPlayData[8] = 0;

		if (pdisDisPlayData[9] > 128)
		{
			pdisDisPlayData[8]--;
			pdisDisPlayData[9] = 59;
		}

		if ((pdisDisPlayData[9] > 59) && (pdisDisPlayData[8] < 128))
		{
			pdisDisPlayData[8]++;
			pdisDisPlayData[9] = 0;
		}

		if (genterflag == 1)
		{
			genterflag = 0;
			SetIimeInteval(pdisDisPlayData[0] - 1, pdisDisPlayData[1] - 1, pdisDisPlayData[8], pdisDisPlayData[9]);
			{
				u8 tmp8 = pdisDisPlayData[1]; // 小时段
				u16 tmp16 = gsPeakTimeInteval[pdisDisPlayData[0] - 1].st_time[tmp8 - 1];
				GetTimeInMin(tmp16, &pdisDisPlayData[6], 0); // 开始时间
				if (tmp8 == 12)
					tmp8 = 0;
				tmp16 = gsPeakTimeInteval[pdisDisPlayData[0] - 1].st_time[tmp8]; // 取下一个时间点
				// tmp16--;//取前一分钟

				if (GetTimeInMin(tmp16, &pdisDisPlayData[8], 0) != 1) // 拆分时 分
				{
					pdisDisPlayData[8] = 23;
					pdisDisPlayData[9] = 59;
				}
			}
			// checkTimetable(pdisDisPlayData[0]-1,CHECK_TIME);
			pgh52c0->savePara(&gsPeakTimeInteval[pdisDisPlayData[0] - 1].st_time[pdisDisPlayData[1]]);
		}
	}
	// 错峰模式
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&pdisDisPlayData[10])
	{

		CheckParaBoundary((u16 *)&pdisDisPlayData[10], 1, 5);
		if (genterflag == 1)
		{
			genterflag = 0;
			SetSpeakFlag(pdisDisPlayData[0] - 1, pdisDisPlayData[1] - 1, (SpeakFlag)pdisDisPlayData[10]);
			// checkTimetable(pdisDisPlayData[0]-1,CHECK_TYPE);
			pgh52c0->savePara(&gSpeakFlag[(pdisDisPlayData[0] - 1) * 6 + (pdisDisPlayData[1] - 1) / 2]);
		}
	}
	// 充放模式
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&pdisDisPlayData[18])
	{
		u8 tmp1_b, tmp1_s;
		tmp1_b = pdisDisPlayData[0] - 1;
		tmp1_s = pdisDisPlayData[1] - 1;

		CheckParaBoundary((u16 *)&pdisDisPlayData[18], 1, 3); // 1：充电 2：放电 3：不充不放
		if (genterflag == 1)
		{
			genterflag = 0;
			gsPeakTimeInteval[tmp1_b].st_tyclr[tmp1_s].st_type = pdisDisPlayData[18];
			// checkTimetable(pdisDisPlayData[0]-1,CHECK_TYPE);
			pgh52c0->savePara(&gsPeakTimeInteval[tmp1_b].st_tyclr[tmp1_s].st_type);
		}
	}
	// 充放系数
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == (u8 *)&pdisDisPlayData[14])
	{
		u8 tmp2_b = pdisDisPlayData[0] - 1;
		u8 tmp2_s = pdisDisPlayData[1] - 1;

		CheckParaBoundary((u16 *)&pdisDisPlayData[14], 0, 100); // 范围 0-1C

		if (genterflag == 1)
		{
			genterflag = 0;
			gsPeakTimeInteval[tmp2_b].st_tyclr[tmp2_s].st_clr = pdisDisPlayData[14];
			// checkTimetable(pdisDisPlayData[0]-1,CHECK_TYPE);
			pgh52c0->savePara(&gsPeakTimeInteval[tmp2_b].st_tyclr[tmp2_s].st_clr);
		}
	}

	if ((pCurrentScreen->m_EnterStatus != 3) || (pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == (u8 *)&pdisDisPlayData[0]) // if((pCurrentScreen->m_EnterStatus!=3)||((pCurrentScreen->m_EnterStatus==3)&&(pCurrentScreen->m_coursItem==0)))
	{

		u8 tmp8 = pdisDisPlayData[0];

		u16 tmp16 = gsPeakTimeInteval[tmp8 - 1].st_yday;
		YeardayToDate(tmp16, &pdisDisPlayData[2], 0);

		if (tmp8 == 5)
			tmp8 = 0;
		tmp16 = gsPeakTimeInteval[tmp8].st_yday;			   // 取下一个日期
		tmp16--;											   // 取前一天
		if (YeardayToDate(tmp16, &pdisDisPlayData[4], 0) != 1) // 处理日期为0的问题（若日期为0，则认为是前一年的最后一天）
		{
			pdisDisPlayData[4] = 12;
			pdisDisPlayData[5] = 31;
		}

		tmp8 = pdisDisPlayData[1];
		tmp16 = gsPeakTimeInteval[pdisDisPlayData[0] - 1].st_time[tmp8 - 1];
		GetTimeInMin(tmp16, &pdisDisPlayData[6], 0);
		if (tmp8 == 12)
			tmp8 = 0;
		tmp16 = gsPeakTimeInteval[pdisDisPlayData[0] - 1].st_time[tmp8]; // 取下一个时间点
		--tmp16;														 // 取前一分钟
		if (GetTimeInMin(tmp16, &pdisDisPlayData[8], 0) != 1)			 // 处理分钟数为0时减1的问题
		{
			pdisDisPlayData[8] = 23;
			pdisDisPlayData[9] = 59;
		}

		*(u16 *)&pdisDisPlayData[10] = GetSpeakFlag(pdisDisPlayData[0] - 1, pdisDisPlayData[1] - 1);

		*(u16 *)&pdisDisPlayData[18] = gsPeakTimeInteval[setPeakKey0 - 1].st_tyclr[setPeakKey1 - 1].st_type; // 充放模式
		*(u16 *)&pdisDisPlayData[14] = gsPeakTimeInteval[setPeakKey0 - 1].st_tyclr[setPeakKey1 - 1].st_clr;	 // 充放系数
	}
}

void SetPeakShavePara(Screen *pCurrentScreen) // 削峰设置
{
	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[0]) && (genterflag == 1))
	{

		gPeakShaveOnoff = pdisDisPlayData[0];
		pgh52c0->savePara(&gPeakShaveOnoff);
		genterflag = 0;
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gPeakShavePowerSpike)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[1], 0, 20000);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gPeakShavePowerSpike);
			genterflag = 0; //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gPeakShavePowerPeak)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[3], 0, 20000);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gPeakShavePowerPeak);
			genterflag = 0; //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gPeakShavePowerNormal)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[5], 0, 20000);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gPeakShavePowerNormal);
			genterflag = 0; //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gPeakShavePowerTrough)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[7], 0, 20000);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gPeakShavePowerTrough);
			genterflag = 0; //
		}
	}
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[11]) && (genterflag == 1))
	{

		gAcPhase = pdisDisPlayData[11];
		pgh52c0->savePara(&gAcPhase);
		genterflag = 0; //
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gAcRateP)
	{

		CheckParaBoundary((u16 *)&pdisDisPlayData[9], 0, 2000);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gAcRateP);
			genterflag = 0; //
		}
	}

	if (pCurrentScreen->m_EnterStatus != 3)
	{
		pdisDisPlayData[0] = gPeakShaveOnoff;
		*((u16 *)(&pdisDisPlayData[1])) = gPeakShavePowerSpike;
		*((u16 *)(&pdisDisPlayData[3])) = gPeakShavePowerPeak;
		*((u16 *)(&pdisDisPlayData[5])) = gPeakShavePowerNormal;
		*((u16 *)(&pdisDisPlayData[7])) = gPeakShavePowerTrough;
		*((u16 *)(&pdisDisPlayData[9])) = gAcRateP;
		pdisDisPlayData[11] = gAcPhase;
	}
}

/*void SetCalibrationBattI(Screen *pCurrentScreen)//校准电池电流
{  u8 ch=pdisDisPlayData[7];

		if(((pCurrentScreen->m_pItem[pCurrentScreen->m_head+pCurrentScreen->m_coursItem]).st_pParalist==&pdisDisPlayData[0])&&(genterflag==1))
		{
			 genterflag=0;
		}

		  if(ch!=pdisDisPlayData[3])
			{
		   if(pdisDisPlayData[3]==0)
					{

						  ch=0;
						  pdisDisPlayData[6]=chenble.use1;
					}
					else if(pdisDisPlayData[3]==1)
					{

						  ch=1;
						  pdisDisPlayData[6]=chenble.use2;
					}

			}

			pdisDisPlayData[7]=ch;

			if(ch==0)
			{
				 *((u16 *)(&pdisDisPlayData[4]))=*((u16*)(&gpSysData[USER_CURR1]));
			}
	  else if(ch==1)
			{
				 *((u16 *)(&pdisDisPlayData[4]))=*((u16*)(&gpSysData[USER_CURR2]));
			}




	if(((pCurrentScreen->m_pItem[pCurrentScreen->m_head+pCurrentScreen->m_coursItem]).st_plink==&pdisDisPlayData[1])&&(genterflag==1)) //当确认输入时将值写入
					{ genterflag=0;



						 u8 adflag[2]={0};
						pgh52c0->readI2C(AD_PARA, adflag, 2);
						if(*((u16 *)adflag)!=0xa5a5)
													{
														   adflag[0]=0xa5;
														   adflag[1]=0xa5;
														 pgh52c0->writeI2C(AD_PARA,adflag,2);//写入读写标志位

													}

						pgh52c0->readI2C(AD_PARA0, adflag, 2);
						if(*((u16 *)adflag)!=0xa5a5)
													{
														   adflag[0]=0xa5;
														   adflag[1]=0xa5;
														 pgh52c0->writeI2C(AD_PARA0,adflag,2);//写入读写标志位

													}

									   if(pdisDisPlayData[0]==1)
													 {


																 gyh[ch]= *((u16 *)(&pdisDisPlayData[1]));
																 gxh[ch]=AD_channel[ch];

																 pgh52c0->writeI2C(AD_PARA+2+ch*12, (u8 *)& gyh[ch], 2);
																 pgh52c0->writeI2C(AD_PARA+4+ch*12, (u8 *)& gxh[ch], 4);




													 }
													 else if(pdisDisPlayData[0]==0)
													 {


																 gyl[ch]=*((u16 *)(&pdisDisPlayData[1]));
																 gxl[ch]=AD_channel[ch];


																pgh52c0->writeI2C(AD_PARA+8+ch*12,(u8 *)&gyl[ch], 2);
																pgh52c0->writeI2C(AD_PARA+10+ch*12,(u8 *)&gxl[ch], 4);


													 }
					}

  if(((pCurrentScreen->m_pItem[pCurrentScreen->m_head+pCurrentScreen->m_coursItem]).st_pParalist==&pdisDisPlayData[6])&&(genterflag==1)) //当确认输入时将值写入
	{   genterflag=0;

			   if(ch==0)
						{
							 chenble.use1=pdisDisPlayData[6];
						}
						else if(ch==1)
						{
							  chenble.use2=pdisDisPlayData[6];
						}
						else if(ch==2)
						{
								 chenble.battI=pdisDisPlayData[6];
						}

						 pgh52c0->savePara(&chenble);
	}


}
*/

void SetCalibrationBattV(Screen *pCurrentScreen) // 校准电池电压
{

	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[0]) && (genterflag == 1))
	{
		genterflag = 0;
	}
	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[1]) && (genterflag == 1)) // 当确认输入时将值写入
	{
		genterflag = 0;

		gyh[3] = *((u16 *)(&pdisDisPlayData[1]));
		gxh[3] = AD_channel[3];
		gyl[3] = 0;
		gxl[3] = 0;

		pgh52c0->SaveAdcData();
	}
}

void ShowALARM(Screen *pCurrentScreen) // 告警显示
{
	// u8 *para8=(u8 *)tmpPara;

	if (alarmCount[1] == 101)
		alarmCount[1] = 100;
	if (alarmCount[1] > alarmCount[2])
		alarmCount[1] = 1;
	if (alarmCount[1] == 0)
		alarmCount[1] = alarmCount[2];

	if (alarmCount[1] != 0)
	{
		alarmdisplay[0] = ((WarnStruct *)&palarmtable[alarmCount[1] - 1])->wtype;
		alarmdisplay[1] = ((WarnStruct *)&palarmtable[alarmCount[1] - 1])->nb;
		alarmdisplay[2] = ((WarnStruct *)&palarmtable[alarmCount[1] - 1])->behavior;

		if (alarmdisplay[0] == MODULE)
		{
			pdisDisPlayData[0] = 1;
		}
		else
		{
			pdisDisPlayData[0] = 0;
		}
	}
	else
	{
		alarmdisplay[0] = 0;
		alarmdisplay[1] = 0;
		alarmdisplay[2] = 0;
	}

	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == pdisDisPlayData) && (genterflag == 1)) // 光标在“清除行"，可进行清除操作
	{

		if (genterflag == 1)
		{
			genterflag = 0;
			if (pdisDisPlayData[0] == 1)
			{
				pdisDisPlayData[0] = 0;
				if (alarmdisplay[0] == MODULE)
					removeModule(alarmdisplay[1]);
			}
		}
	}
}

void setDiPara(Screen *pCurrentScreen) // DI设置
{
	if (LocalInPutNb[0] > 12)
		LocalInPutNb[0] = 1;
	if (LocalInPutNb[0] < 1)
		LocalInPutNb[0] = 12;
	if (pdisDisPlayData[2] > 5)
		pdisDisPlayData[2] = 1;

	u16 diMask = 1;
	if ((gDiInPutFlag & (diMask << (LocalInPutNb[0] - 1))) == 0) // 之前未发生该告警,才充许修改
	{
		LocalInPutNb[1] = 0;
	}
	else
	{
		LocalInPutNb[1] = 1;
	}

	if (genterflag == 1) // 修改状态
	{

		gInPutAlarm[LocalInPutNb[0] - 1].st_AlarmTrigger = pdisDisPlayData[1];
		if (LocalInPutNb[1] == 0) // 之前未发生该告警,才充许修改
		{

			if ((bitAlarmTypeList[pdisDisPlayData[0]] == 0xFF) || pdisDisPlayData[0] > 11) // 该告警类型数据已达最大值，不能该置
			{
				pdisDisPlayData[0] = 0x0C;
				genterflag = 0;
				return; // 返回不进行操作
			}

			bitAlarmTypeList[gInPutAlarm[LocalInPutNb[0] - 1].st_AlarmType] &= (~((u8)1 << (gInPutAlarm[LocalInPutNb[0] - 1].st_InputNb % 8))); // 将原对应告警位置清零

			gInPutAlarm[LocalInPutNb[0] - 1].st_AlarmType = pdisDisPlayData[0];

			u8 i;
			for (i = 0; i < 8; i++)
			{
				if (((1 << i) & bitAlarmTypeList[pdisDisPlayData[0]]) == 0)
				{
					break;
				}
			}

			gInPutAlarm[LocalInPutNb[0] - 1].st_InputNb = i;
			gInPutAlarm[LocalInPutNb[0] - 1].st_behavior = pdisDisPlayData[3];
			bitAlarmTypeList[gInPutAlarm[LocalInPutNb[0] - 1].st_AlarmType] |= 1 << (gInPutAlarm[LocalInPutNb[0] - 1].st_InputNb % 8);

			pgh52c0->savePara(&gInPutAlarm[LocalInPutNb[0] - 1]);
			pdisDisPlayData[2] = gInPutAlarm[LocalInPutNb[0] - 1].st_InputNb;
		}
		genterflag = 0;
	}

	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == LocalInPutNb) || (pCurrentScreen->m_EnterStatus != 3))
	{
		pdisDisPlayData[0] = gInPutAlarm[LocalInPutNb[0] - 1].st_AlarmType;
		pdisDisPlayData[1] = gInPutAlarm[LocalInPutNb[0] - 1].st_AlarmTrigger;
		pdisDisPlayData[2] = gInPutAlarm[LocalInPutNb[0] - 1].st_InputNb;
		pdisDisPlayData[3] = gInPutAlarm[LocalInPutNb[0] - 1].st_behavior;
	}
}

void setDoPara(Screen *pCurrentScreen) // DO设置
{

	if (pdisDisPlayData[0] == 0)
		pdisDisPlayData[0] = 1;
	if (pdisDisPlayData[0] > 9)
		pdisDisPlayData[0] = 9;

	if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[1]) // 光标在“清除行"，可进行清除操作
	{

		if (genterflag == 1)
		{
			gInPutAlarm[pdisDisPlayData[0] - 1].st_behavior = pdisDisPlayData[1];

			pgh52c0->savePara(&gInPutAlarm[pdisDisPlayData[0] - 1]);
			genterflag = 0;
		}
	}
	//					 else
	//	         {
	//
	//					    pdisDisPlayData[1]=gInPutAlarm[pdisDisPlayData[0]-1].st_behavior;
	//					 }

	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[0]) || (pCurrentScreen->m_EnterStatus != 3))
	{
		pdisDisPlayData[1] = gInPutAlarm[pdisDisPlayData[0] - 1].st_behavior;
	}
}

void SetTimePara(Screen *pCurrentScreen) // 时间设置
{

	if (genterflag == 0)
	{
		if (pCurrentScreen->m_EnterStatus != 3) // 处于非编辑状态时
		{
			*((u16 *)(&pdisDisPlayData[0])) = gTimer.year;
			*((u16 *)(&pdisDisPlayData[2])) = gTimer.mon;
			*((u16 *)(&pdisDisPlayData[4])) = gTimer.day;

			*((u16 *)(&pdisDisPlayData[6])) = gTimer.hour;
			*((u16 *)(&pdisDisPlayData[8])) = gTimer.min;
			*((u16 *)(&pdisDisPlayData[10])) = gTimer.sec;
		}
		else
		{
			if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[0])
			{
				CheckParaBoundary((u16 *)&pdisDisPlayData[0], 2021, 3000);
				CheckParaBoundary((u16 *)&pdisDisPlayData[2], 1, 12);
				CheckParaBoundary((u16 *)&pdisDisPlayData[4], 1, 31);
			}
			else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[6])
			{
				CheckParaBoundary((u16 *)&pdisDisPlayData[6], 0, 23);
				CheckParaBoundary((u16 *)&pdisDisPlayData[8], 0, 59);
				CheckParaBoundary((u16 *)&pdisDisPlayData[10], 0, 59);
			}
		}
	}
	else
	{

		RTC_Set(*((u16 *)(&pdisDisPlayData[0])),
				*((u16 *)(&pdisDisPlayData[2])),
				*((u16 *)(&pdisDisPlayData[4])),
				*((u16 *)(&pdisDisPlayData[6])),
				*((u16 *)(&pdisDisPlayData[8])),
				*((u16 *)(&pdisDisPlayData[10])));
		genterflag = 0;
	}
}

void SetAlarmPara(Screen *pCurrentScreen) // 告警设置
{

	if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gInOwrVLimit)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[0], 14000, 20000);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gInOwrVLimit);
			genterflag = 0; //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gInOverVLimit)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[2], 26000, 31000);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gInOverVLimit);
			genterflag = 0; //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gInOverILimit)
	{

		CheckParaBoundary((u16 *)&pdisDisPlayData[4], 0, 30000);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gInOverILimit);
			genterflag = 0; //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gOutOwrVLimit) // 电池低压
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[6], 4200, 5300);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gOutOwrVLimit);
			genterflag = 0; //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&goutPutOwrV) // 输出欠压
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[18], 4200, 5300);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&goutPutOwrV);
			genterflag = 0; //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gOutOverVLimit) // 输出过压
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[8], 5600, 6100);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gOutOverVLimit);
			genterflag = 0; //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gOverFLimit)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[10], 5000, 7000);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gOverFLimit);
			genterflag = 0; //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gOwrFLimit)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[12], 4000, 5000);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gOwrFLimit);
			genterflag = 0; //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&ghtemp)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[14], 3000, 9000);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&ghtemp);
			genterflag = 0; //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gltemp)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[16], -3000, 2000);
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gltemp);
			genterflag = 0; //
		}
	}
	if (pCurrentScreen->m_EnterStatus != 3)
	{
		(*(u16 *)&pdisDisPlayData[0]) = gInOwrVLimit;
		(*(u16 *)&pdisDisPlayData[2]) = gInOverVLimit;
		(*(u16 *)&pdisDisPlayData[4]) = gInOverILimit;
		(*(u16 *)&pdisDisPlayData[6]) = gOutOwrVLimit;
		(*(u16 *)&pdisDisPlayData[8]) = gOutOverVLimit;
		(*(u16 *)&pdisDisPlayData[10]) = gOverFLimit;
		(*(u16 *)&pdisDisPlayData[12]) = gOwrFLimit;
		(*(u16 *)&pdisDisPlayData[14]) = ghtemp;
		(*(u16 *)&pdisDisPlayData[16]) = gltemp;
		(*(u16 *)&pdisDisPlayData[18]) = goutPutOwrV;
	}
}

void SetOter(Screen *pCurrentScreen) // 工厂设置
{

	if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[0])
	{
		CheckParaBoundary8(&pdisDisPlayData[0], 1, 28);
		if (genterflag == 1)
		{
			gGetEnergyDay = pdisDisPlayData[0];
			pgh52c0->savePara(&gGetEnergyDay);
			genterflag = 0; //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[1])
	{
		CheckParaBoundary8(&pdisDisPlayData[1], 1, 128);
		if (genterflag == 1)
		{
			monitor_addr = pdisDisPlayData[1];
			pgh52c0->savePara(&monitor_addr);
			genterflag = 0; //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[2])
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[2], 10, 150); // 超限时回写显存
		if (genterflag == 1)
		{
			gRateCurr = pdisDisPlayData[2];
			pgh52c0->savePara(&gRateCurr);
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[4])
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[4], 50, 3000); // 超限时回写显存
		if (genterflag == 1)
		{
			// gdiverter=pdisDisPlayData[4];
			gdiverter = (*(u16 *)&pdisDisPlayData[4]);
			pgh52c0->savePara(&gdiverter);
			genterflag = 0;
		}
	}
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[6]) && (genterflag == 1))
	{

		gbeeEnable = pdisDisPlayData[6];
		pgh52c0->savePara(&gbeeEnable);
		genterflag = 0; //
	}

	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[7]) && (genterflag == 1))
	{

		gSinglePhase = pdisDisPlayData[7];
		pgh52c0->savePara(&gSinglePhase);
		genterflag = 0; //
	}

	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[8]) && (genterflag == 1))
	{

		gcheckBatt = pdisDisPlayData[8];
		pgh52c0->savePara(&gcheckBatt);
		battdeletectcount = 0;
		genterflag = 0; //
	}
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[9]) && (genterflag == 1))
	{

		pgh52c0->writeI2C(SYS_INFO_START + 40, gIP, 4);
		gnetwork.OsRest();

		genterflag = 0;
	}
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[13]) && (genterflag == 1))
	{

		pgh52c0->writeI2C(SYS_INFO_START + 44, gGW, 4);
		gnetwork.OsRest();

		genterflag = 0;
	}

	// else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[17]) && (genterflag == 1))
	// {

	// 	pgh52c0->writeI2C(SYS_INFO_START + 48, gMask, 4);
	// 	gnetwork.OsRest();

	// 	genterflag = 0;
	// }
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[17]) && (genterflag == 1))
	{
		if (genableTP == 0)
		{
			genableTP = pdisDisPlayData[17];
			pgh52c0->savePara(&genableTP);
		}
		genterflag = 0; //
	}
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[18]) && (genterflag == 1))
	{

		gsetEn = pdisDisPlayData[18];
		pgh52c0->savePara(&gsetEn);
		genterflag = 0; //
		setMenu(&pSysParaSetMenu);
	}
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[21]) && (genterflag == 1))
	{

		pgh52c0->writeI2C(SYS_INFO_START + 52, gDNS, 4);
		gnetwork.OsRest();

		genterflag = 0;
	}
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[25]) && (genterflag == 1))
	{

		ipPort = (*(u16 *)&pdisDisPlayData[25]);
		pgh52c0->savePara(&ipPort);
		gnetwork.OsRest();

		genterflag = 0;
	} // 新加有无模块选项
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[30]) && (genterflag == 1))
	{

		ExistModuleType = 1 - pdisDisPlayData[30];
		pgh52c0->savePara(&ExistModuleType);
		genterflag = 0;
	}

	if (pCurrentScreen->m_EnterStatus != 3)
	{
		pdisDisPlayData[0] = gGetEnergyDay;
		pdisDisPlayData[1] = monitor_addr;
		(*(u16 *)&pdisDisPlayData[2]) = gRateCurr;
		(*(u16 *)&pdisDisPlayData[4]) = gdiverter;
		pdisDisPlayData[6] = gbeeEnable;
		pdisDisPlayData[7] = gSinglePhase;
		pdisDisPlayData[8] = gcheckBatt;
		(*(u16 *)&pdisDisPlayData[25]) = ipPort;
		pdisDisPlayData[30] = 1 - ExistModuleType;

		// for (u8 i = 0; i < 4; i++)
		// {
		// 	pdisDisPlayData[9 + i] = gIP[i];
		// 	pdisDisPlayData[13 + i] = gGW[i];
		// 	pdisDisPlayData[17 + i] = gMask[i];
		// 	pdisDisPlayData[21 + i] = gDNS[i];
		// }
	}
}

void SetBattParaSetMenu(Screen *pCurrentScreen) // 电池参数设置
{
	u16 *para16 = (u16 *)pdisDisPlayData;

	u8 *para8 = (u8 *)&para16[5];

	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &para8[0]) && (genterflag == 1))
	{

		pMonitor->m_workMode = para8[0];
		genterflag = 0;
	}

	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gSetfloatV)
	{
		CheckParaBoundary(&para16[0], 4000, gSetequalV - 10); // 浮充电压限制

		if (genterflag == 1)
		{

			pgh52c0->savePara(&gSetfloatV);
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gSetequalV)
	{
		CheckParaBoundary(&para16[1], gSetfloatV + 10, 5900); // 均充电压限制
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gSetequalV);
			genterflag = 0;
		}
	}
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &para8[1]) && (genterflag == 1))
	{

		gtmpCompEn = para8[1];
		pgh52c0->savePara(&gtmpCompEn);
		genterflag = 0;
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gtmpFactor16)
	{

		CheckParaBoundary(&para16[2], 0, 500); // 温度系数限制
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gtmpFactor16);
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gSetBattC)
	{
		CheckParaBoundary(&para16[3], 0, 10000); // 电池容量限制
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gSetBattC);
			pbattCap->ReSetCap(); // 重置SOC为百分一百,清空放电总时长
			genterflag = 0;		  //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&gSetBattLimitPerC)
	{
		CheckParaBoundary(&para16[4], 0, 100); // 限流系数限制
		if (genterflag == 1)
		{
			pgh52c0->savePara(&gSetBattLimitPerC);
			genterflag = 0; //
		}
	}

	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&battGroud)
	{

		CheckParaBoundary8(&para8[2], 1, 2); // 限流系数限制
		if (genterflag == 1)
		{
			pgh52c0->savePara(&battGroud);
			genterflag = 0; //
		}
	}

	if (pCurrentScreen->m_EnterStatus != 3)
	{

		para16[0] = gSetfloatV;
		para16[1] = gSetequalV;
		para16[2] = gtmpFactor16;
		para16[3] = gSetBattC;
		para16[4] = gSetBattLimitPerC;

		para8[0] = pMonitor->m_workMode;
		para8[1] = gtmpCompEn;
		para8[2] = battGroud;
	}
}

void GetAlarmRecordMenu(Screen *pCurrentScreen) // 获取告警记录
{

	uTIME tTimer;
	u16 *para16 = (u16 *)pdisDisPlayData;
	u16 *recordTime = &para16[2];
	u8 *alarmRecordType = (u8 *)&recordTime[6];
	s16 getaddr = 0;

	RecordInfo Record = {&recordAlarmCount, &galarmRecordMax, &para16[0]};

	getaddr = RecordOrderNumToGetAddr(&Record, ALARM_RECORD_LEN);

	if (recordAlarmCount == 0) // 记录为空
	{
		alarmRecordType[0] = 0;
		alarmRecordType[1] = 0;
		alarmRecordType[2] = 0;
		alarmRecordType[3] = 0;
		return; // 记录为零时不作任何操作
	}

	if (preAlarmCount != getaddr)
	{
		pgh52c0->readI2C(ALARM_DATA_STAR + 12 * getaddr, (u8 *)&tTimer, 6); // 非第一次记录，读取存储记录数
		recordTime[0] = tTimer.year;
		recordTime[1] = tTimer.mon;
		recordTime[2] = tTimer.day;
		recordTime[3] = tTimer.hour;
		recordTime[4] = tTimer.min;
		recordTime[5] = tTimer.sec;

		u16 tmpalarmRecord = 0;
		pgh52c0->readI2C(ALARM_DATA_STAR + 6 + 12 * getaddr, (u8 *)&tmpalarmRecord, 2); // 非第一次记录，读取存储记录数

		preAlarmCount = getaddr;

		alarmRecordType[0] = ((WarnStruct *)&tmpalarmRecord)->wtype;
		alarmRecordType[1] = ((WarnStruct *)&tmpalarmRecord)->nb;
		alarmRecordType[2] = ((WarnStruct *)&tmpalarmRecord)->behavior;
		alarmRecordType[3] = ((WarnStruct *)&tmpalarmRecord)->wstatus;

		if (alarmRecordType[0] >= MAX_TYPE)
			alarmRecordType[0] = 0;
		if (alarmRecordType[1] >= 14)
			alarmRecordType[1] = 0;
		if (alarmRecordType[2] >= MAX_BEH)
			alarmRecordType[2] = 0;
		if (alarmRecordType[3] > 1)
			alarmRecordType[3] = 0;
	}
}

void GetEenergyRecordMenu(Screen *pCurrentScreen) // 获取电量记录  整流+光伏
{

	u16 *para16 = (u16 *)pdisDisPlayData;
	s16 getaddr = 0;

	RecordInfo Record = {&EnergyDataWriteConunt, &genergyDateRecordMax, &para16[0]};

	getaddr = RecordOrderNumToGetAddr(&Record, ENERGY_DATE_RECORD_LEN);

	if (EnergyDataWriteConunt == 0)
	{
		for (u8 i = 0; i < 27; i++)
		{
			pdisDisPlayData[4 + i] = 0;
		}
		return;
	}

	if (preDayCount != getaddr)
	{
		uTIME tTimer;
		pgh52c0->readI2C(ENERGY_DATA_STAR + 50 * getaddr, (u8 *)&tTimer, 6);

		*((u16 *)&pdisDisPlayData[4]) = tTimer.year;
		pdisDisPlayData[6] = tTimer.mon;
		pdisDisPlayData[7] = tTimer.day;
		pdisDisPlayData[8] = tTimer.hour;
		pdisDisPlayData[9] = tTimer.min;
		pdisDisPlayData[10] = tTimer.sec;

		pgh52c0->readI2C(ENERGY_DATA_STAR + 6 + 50 * getaddr, (u8 *)&pdisDisPlayData[11], 4);

		/*
		//					   pgh52c0->readI2C(ENERGY_DATA_STAR+6+50*getaddr,(u8*)&pdisDisPlayData[11],4);
		//					   pgh52c0->readI2C(ENERGY_DATA_STAR+10+50*getaddr,(u8*)&pdisDisPlayData[15],4);
		//					   pgh52c0->readI2C(ENERGY_DATA_STAR+14+50*getaddr,(u8*)&pdisDisPlayData[23],4);
		//
		//					 //设算百分比
		//					 if(*((u32 *) &pdisDisPlayData[15])>4000000)
		//					  *((u32 *) &pdisDisPlayData[19])= *((u32 *) &pdisDisPlayData[15])/(((*((u32 *) &pdisDisPlayData[15]))+(*((u32 *) &pdisDisPlayData[23])))/1000);
		//				 else
		//						*((u32 *) &pdisDisPlayData[19])= (*((u32 *) &pdisDisPlayData[15])*1000)/((*((u32 *) &pdisDisPlayData[15]))+(*((u32 *) &pdisDisPlayData[23])));
		//
		//
		//					  if(*((u32 *) &pdisDisPlayData[23])>4000000)
		//					  *((u32 *) &pdisDisPlayData[27])= *((u32 *) &pdisDisPlayData[23])/(((*((u32 *) &pdisDisPlayData[15]))+(*((u32 *) &pdisDisPlayData[23])))/1000);
		//					   else
		//					  *((u32 *) &pdisDisPlayData[27])= (*((u32 *) &pdisDisPlayData[23])*1000)/((*((u32 *) &pdisDisPlayData[15]))+(*((u32 *) &pdisDisPlayData[23])));
		*/
		preDayCount = getaddr;
	}
}

void GetBattTestRecordMenu(Screen *pCurrentScreen) // 获取电池测试记录
{

	u16 *para16 = (u16 *)pdisDisPlayData;
	s16 getaddr = 0;

	RecordInfo Record = {&gbattTestCount, &gdisBattRecordMax, &para16[0]};

	getaddr = RecordOrderNumToGetAddr(&Record, DIS_BATT_RECORD_LEN);

	if (gbattTestCount == 0)
	{
		for (u8 i = 0; i < 16; i++)
		{
			pdisDisPlayData[4 + i] = 0;
		}
		return;
	}

	if (preBattTestCount != getaddr)
	{
		uTIME tmpTime;
		//	                 pgh52c0->readI2C(BATT_TEST_DATA_FLAG,(u8 *)&flag,2);
		//	                 if(flag!=0xA5A5) return;

		pgh52c0->readI2C(BATT_TEST_DATA_STAR + 0 + getaddr * 14, (u8 *)&tmpTime, 6);

		*((u16 *)&pdisDisPlayData[4]) = tmpTime.year;
		pdisDisPlayData[6] = tmpTime.mon;
		pdisDisPlayData[7] = tmpTime.day;
		pdisDisPlayData[8] = tmpTime.hour;
		pdisDisPlayData[9] = tmpTime.min;
		pdisDisPlayData[10] = tmpTime.sec;

		pgh52c0->readI2C(BATT_TEST_DATA_STAR + 6 + getaddr * 14, (u8 *)&tmpTime, 6);

		*((u16 *)&pdisDisPlayData[11]) = tmpTime.year;
		pdisDisPlayData[13] = tmpTime.mon;
		pdisDisPlayData[14] = tmpTime.day;
		pdisDisPlayData[15] = tmpTime.hour;
		pdisDisPlayData[16] = tmpTime.min;
		pdisDisPlayData[17] = tmpTime.sec;

		pgh52c0->readI2C(BATT_TEST_DATA_STAR + 12 + getaddr * 14, (u8 *)&pdisDisPlayData[18], 2);

		preBattTestCount = getaddr;
	}
}

void ComparaPassWord(Screen *pCurrentScreen)
{
	if (passwordshow[0] > 9 && passwordshow[0] < 11)
		passwordshow[0] = 0;
	if (passwordshow[1] > 9 && passwordshow[1] < 11)
		passwordshow[1] = 0;
	if (passwordshow[2] > 9 && passwordshow[2] < 11)
		passwordshow[2] = 0;
	if (passwordshow[3] > 9 && passwordshow[3] < 11)
		passwordshow[3] = 0;

	if (genterflag == 1) // 修改状态
	{
		u16 PassWord = 0;
		PassWord = password[0] * 1000 + password[1] * 100 + password[2] * 10 + password[3];
		if (PassWord == passWord)
		{
			delayPassWord = 180;
			if (passWordToChange != NULL)
			{
				if (setMenu(passWordToChange) != 0)
				{
					pCurrentScreen->m_layer[pCurrentScreen->m_LayerCount].st_ppItem = passWordToChange; // 保存本次更新屏的指针地址

					pCurrentScreen->reSet(*passWordToChange, 0); // 切换到下一层指针
				}
			}
		}

		genterflag = 0;
	}
}

void FactorySettingPara(Screen *pCurrentScreen) // 工厂设置（恢复默认参数，删除告警记录）
{

	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[0]) && (genterflag == 1))
	{
		// 恢复默认值
		if (pdisDisPlayData[0] == 1)
		{
			u16 _flag = 0;
			pgh52c0->writeI2C(SYS_PARA_FLAG, (u8 *)&_flag, 2);
		}
		pdisDisPlayData[0] = 0;
		genterflag = 0;
	}
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[1]) && (genterflag == 1))
	{
		// 清告警记录
		if (pdisDisPlayData[1] == 1)
		{
			u16 _flag = 0;
			pgh52c0->writeI2C(ALARM_DATA_FlAG, (u8 *)&_flag, 2); // 读取记录位置
			recordAlarmCount = 0;
			galarmRecordMax = 0;
			pgh52c0->savePara(&galarmRecordMax);
		}
		pdisDisPlayData[1] = 0;
		genterflag = 0;
	}
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[2]) && (genterflag == 1))
	{

		if (pdisDisPlayData[2] == 1)
		{
			/*
			 gpEnergy_100Wh[0]=0;
			 gpEnergy_100Wh[1]=0;
			 u16 *ptmp= (u16*)(&gpEnergy_100Wh[0]);
		 bkp_data_write(BKP_DATA_11,ptmp[0]);
		 bkp_data_write(BKP_DATA_12,ptmp[1]);


		 ptmp= (u16*)(&gpEnergy_100Wh[1]);
		 bkp_data_write(BKP_DATA_13,ptmp[0]);
		 bkp_data_write(BKP_DATA_14,ptmp[1]);
			*/

			TOT_Spike_Cost = 0;
			TOT_Peak_Cost = 0;
			TOT_Normal_Cost = 0;
			TOT_Trough_Cost = 0;
			TOT_DeepTrough_Cost = 0;

			TOT_Pho_Cost = 0; // 清除光伏收益

			pgh52c0->savePara(&TOT_Spike_Cost, 4);		// 尖峰收益清除
			pgh52c0->savePara(&TOT_Peak_Cost, 4);		// 高峰收益清除
			pgh52c0->savePara(&TOT_Normal_Cost, 4);		// 平时收益清除
			pgh52c0->savePara(&TOT_Trough_Cost, 4);		// 低谷收益清除
			pgh52c0->savePara(&TOT_DeepTrough_Cost, 4); // 深谷收益清除

			pgh52c0->savePara(&TOT_Pho_Cost, 4); // 光伏收益清除
		}
		pdisDisPlayData[2] = 0;
		genterflag = 0;
	}
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[4]) && (genterflag == 1))
	{

		if (pdisDisPlayData[4] == 1)
		{

			TOT_Spike_Power = 0;
			TOT_Peak_Power = 0;
			TOT_Normal_Power = 0;
			TOT_Trough_Power = 0;
			TOT_DeepTrough_Power = 0;
			PhModule_Total_OutELectricity = 0;

			pgh52c0->savePara(&TOT_Spike_Power, 4);
			pgh52c0->savePara(&TOT_Peak_Power, 4);
			pgh52c0->savePara(&TOT_Normal_Power, 4);
			pgh52c0->savePara(&TOT_Trough_Power, 4);
			pgh52c0->savePara(&TOT_DeepTrough_Power, 4);
			pgh52c0->savePara(&PhModule_Total_OutELectricity, 4);
		}
		pdisDisPlayData[4] = 0;
		genterflag = 0;
	}
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[3]) && (genterflag == 1))
	{

		if (pdisDisPlayData[3] == 1)
		{

			u16 _flag = 0;
			pgh52c0->writeI2C(ENERGY_DATA_FLAG, (u8 *)&_flag, 2); // 读取记录位置
			EnergyDataWriteConunt = 0;
			genergyDateRecordMax = 0;
			pgh52c0->savePara(&genergyDateRecordMax);
		}
		pdisDisPlayData[3] = 0;
		genterflag = 0;
	}
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[4]) && (genterflag == 1))
	{

		if (pdisDisPlayData[4] == 1)
		{
		}
		pdisDisPlayData[4] = 0;
		genterflag = 0;
	}
	else if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[5]) && (genterflag == 1))
	{

		if (pdisDisPlayData[5] == 1)
		{
			u16 _flag = 0;
			pgh52c0->writeI2C(BATT_TEST_DATA_FLAG, (u8 *)&_flag, 2); // 读取记录位置

			gbattTestCount = 0;
			gdisBattRecordMax = 0;
			pgh52c0->savePara(&gdisBattRecordMax);
		}
		pdisDisPlayData[5] = 0;
		genterflag = 0;
	}
}

void SetBranchDownParaMenu(Screen *pCurrentScreen)
{
	for (u8 i = 0; i < 24; i++)
	{
		if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[i])
		{
			pdisDisPlayData[25] = pdisDisPlayData[i];
		}
	}
}

void SetBranchBroadMenu(Screen *pCurrentScreen)
{

	if (pdisDisPlayData[0] < 1)
		pdisDisPlayData[0] = 8;
	if (pdisDisPlayData[0] > 8)
		pdisDisPlayData[0] = 1;

	if (pdisDisPlayData[1] > 3 && pdisDisPlayData[1] < 10)
		pdisDisPlayData[1] = 0;
	if (pdisDisPlayData[1] > 10)
		pdisDisPlayData[1] = 3;

	if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&pdisDisPlayData[1])
	{
		if (genterflag == 1) // 修改状态
		{
			branch[pdisDisPlayData[0] - 1] = pdisDisPlayData[1];

			pgh52c0->savePara(&branch[pdisDisPlayData[0] - 1]);

			genterflag = 0;
		}
	}

	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&pdisDisPlayData[0]) || (pCurrentScreen->m_EnterStatus != 3))
	{
		pdisDisPlayData[1] = branch[pdisDisPlayData[0] - 1];
	}
}

void SetBranchParaMenu(Screen *pCurrentScreen)
{
	if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[31])
	{
		if (genterflag == 1)
		{
			if (pdisDisPlayData[31] == 1)
			{
				gDcmStatus[pdisDisPlayData[1] - 1] = 4;
				pdisDisPlayData[31] = 0;
			}
			genterflag = 0;
		}
	}
}
void SetUSRPara(Screen *pCurrentScreen)
{

	u32 totalEng = 0;
	if (pdisDisPlayData[2] == 0)
		pdisDisPlayData[2] = pdisDisPlayData[3];
	if (pdisDisPlayData[2] > pdisDisPlayData[3])
		pdisDisPlayData[2] = 1;

	for (u8 i = 0; i < pdisDisPlayData[3]; i++)
		totalEng += gpEnergy_100Wh[i];

	if (gpEnergy_100Wh[pdisDisPlayData[2] - 1] < 4294967)
		*((u16 *)&pdisDisPlayData[0]) = gpEnergy_100Wh[pdisDisPlayData[2] - 1] * 1000 / totalEng;
	else
		*((u16 *)&pdisDisPlayData[0]) = gpEnergy_100Wh[pdisDisPlayData[2] - 1] / (totalEng / 1000);

	*((u16 *)&pdisDisPlayData[4]) = gDCdistribution.pst_I[pdisDisPlayData[2] - 1];
	*((u32 *)&pdisDisPlayData[6]) = gpEnergy_100Wh[pdisDisPlayData[2] - 1];
}

void SetBttCalibration(Screen *pCurrentScreen) // 校准电池电流
{

	if (pdisDisPlayData[3] == 0)
	{
		*((u16 *)(&pdisDisPlayData[5])) = *((u16 *)(&gpSysData[BATT_CURR1]));

		*((u16 *)(&pdisDisPlayData[7])) = ((u16)(AD_channel[2] >> 6)) * 0.805;
		*((u16 *)(&pdisDisPlayData[9])) = (u16)((*(u32 *)&gxl[2]) >> 6) * 0.805;
	}
	else if (pdisDisPlayData[3] == 1)
	{
		*((u16 *)(&pdisDisPlayData[5])) = *((u16 *)(&gpSysData[BATT_CURR2]));

		*((u16 *)(&pdisDisPlayData[7])) = ((u16)(AD_channel[4] >> 6)) * 0.805;
		*((u16 *)(&pdisDisPlayData[9])) = (u16)((*(u32 *)&gxl[4]) >> 6) * 0.805;
	}

	if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[0]) // 设置零点
	{
		if (genterflag == 1)
		{

			if (pdisDisPlayData[0] == 1)
			{
				if (pdisDisPlayData[3] == 0)
				{
					gxl[2] = AD_channel[2];
					// pgh52c0->writeI2C(AD_PARA+10+2*12,(u8 *)&gxl[2], 4);
				}
				else if (pdisDisPlayData[3] == 1)
				{
					gxl[4] = AD_channel[4];
					// pgh52c0->writeI2C(AD_PARA+10+4*12,(u8 *)&gxl[4], 4);
				}
				pdisDisPlayData[0] = 0;
			}
			pgh52c0->SaveAdcData();
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[1]) // 增益设置
	{
		if (genterflag == 1)
		{

			u8 ch = 2;

			if (pdisDisPlayData[3] == 1)
			{
				ch = 4;
			}

			gyl[ch] = pdisDisPlayData[1]; // 增益设置
			pgh52c0->SaveAdcData();		  // writeI2C(AD_PARA+8+ch*12,(u8 *)&gyl[ch],2);

			genterflag = 0; //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[4]) // 量程设置
	{

		if (genterflag == 1)
		{

			u8 ch = 2;

			if (pdisDisPlayData[3] == 1)
			{
				ch = 4;
			}

			gyh[ch] = pdisDisPlayData[4]; // 量程的100倍计算到增益中
			pgh52c0->SaveAdcData();		  // writeI2C(AD_PARA+2+ch*12,(u8 *)&gyh[ch],2);

			genterflag = 0; //
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[11]) // 实测电流
	{

		if (genterflag == 1)
		{

			if (pdisDisPlayData[3] == 0)
			{
				gxl[2] = pgh52c0->setIvalue(*(s16 *)&pdisDisPlayData[11], 2);
				// pgh52c0->writeI2C(AD_PARA+10+2*12,(u8 *)&gxl[2], 4);
			}
			else if (pdisDisPlayData[3] == 1)
			{
				gxl[4] = pgh52c0->setIvalue(*(s16 *)&pdisDisPlayData[11], 4);
				// pgh52c0->writeI2C(AD_PARA+10+4*12,(u8 *)&gxl[4], 4);
			}
			pgh52c0->SaveAdcData();
			genterflag = 0; //
		}
	}
	else
	{
		u8 ch = 2;

		if (pdisDisPlayData[3] == 1)
		{
			ch = 4;
		}
		pdisDisPlayData[4] = gyh[ch];

		pdisDisPlayData[1] = gyl[ch];
	}
}
extern u8 eleType;
void Libatt_TotalElectricity_CharOrDis(void)
{
	if (eleType != 1 || eleType != 0)
	{
		eleType = 0;
	}

	if (eleType == 0) // 总充页面
	{
		// 保留两位小数，四舍五入
		(*(s32 *)&pdisDisPlayData[0]) = (((int)(TOT_Spike_CharPower * 100 + 0.5) / 100.0) * 100);
		(*(s32 *)&pdisDisPlayData[4]) = (((int)(TOT_Peak_CharPower * 100 + 0.5) / 100.0) * 100);
		(*(s32 *)&pdisDisPlayData[8]) = (((int)(TOT_Normal_CharPower * 100 + 0.5) / 100.0) * 100);
		(*(s32 *)&pdisDisPlayData[12]) = (((int)(TOT_Trough_CharPower * 100 + 0.5) / 100.0) * 100);
		(*(s32 *)&pdisDisPlayData[16]) = (((int)(TOT_DeepTrough_CharPower * 100 + 0.5) / 100.0) * 100);
	}
	else if (eleType == 1) // 总放页面
	{
		// 保留两位小数，四舍五入
		(*(s32 *)&pdisDisPlayData[0]) = (((int)(TOT_Spike_Power * 100 + 0.5) / 100.0) * 100);
		(*(s32 *)&pdisDisPlayData[4]) = (((int)(TOT_Peak_Power * 100 + 0.5) / 100.0) * 100);
		(*(s32 *)&pdisDisPlayData[8]) = (((int)(TOT_Normal_Power * 100 + 0.5) / 100.0) * 100);
		(*(s32 *)&pdisDisPlayData[12]) = (((int)(TOT_Trough_Power * 100 + 0.5) / 100.0) * 100);
		(*(s32 *)&pdisDisPlayData[16]) = (((int)(TOT_DeepTrough_Power * 100 + 0.5) / 100.0) * 100);
	}
}

void Update_BattData(void)
{

	u16 arr_temp[16] = {0};

	if (battID[1] == 0 || battID[1] > 32) // 8个电池为一个系统，最多可以并4个系统
	{
		battID[0] = 8;
	}

	// qpz：锂电信息
	(*(u16 *)&pdisDisPlayData[0]) = Power_Monitoring_Para_Bat[battID[0] - 1].Vbus;			// 总线电压
	(*(u16 *)&pdisDisPlayData[2]) = Power_Monitoring_Para_Bat[battID[0] - 1].Ibus;			// 放电电流（放电BUS电流）总线电流
	(*(u16 *)&pdisDisPlayData[4]) = Power_Monitoring_Para_Bat[battID[0] - 1].Vbat;			// 电池电压
	(*(u16 *)&pdisDisPlayData[6]) = Power_Monitoring_Para_Bat[battID[0] - 1].Ibat;			// 电池电流
	(*(u16 *)&pdisDisPlayData[8]) = AD_Quan_Data[battID[0] - 1].BMS_Running_state & 0x00ff; // 充放状态

	(*(u16 *)&pdisDisPlayData[22]) = AD_Quan_Data[battID[0] - 1].Mono_Tempt_Min;		// 单体温度最低
	(*(u16 *)&pdisDisPlayData[24]) = AD_Quan_Data[battID[0] - 1].Mono_Tempt_Max;		// 单体温度最高
	(*(u16 *)&pdisDisPlayData[12]) = AD_Quan_Data[battID[0] - 1].SOC;					// SOC
	(*(u16 *)&pdisDisPlayData[14]) = AD_Quan_Data[battID[0] - 1].SOH;					// SOH
	(*(u16 *)&pdisDisPlayData[16]) = batt_cap;											// 额定容量
	(*(u16 *)&pdisDisPlayData[20]) = Power_Monitoring_Para_Bat[battID[0] - 1].MOS_temp; // MOS温度

	(*(u16 *)&pdisDisPlayData[26]) = Power_Monitoring_Para_Bat[battID[0] - 1].Vbus_set;			// bus电压设定值
	(*(u16 *)&pdisDisPlayData[28]) = Power_Monitoring_Para_Bat[battID[0] - 1].Ibat_set;			// bat电流设定值
	(*(u16 *)&pdisDisPlayData[30]) = (AD_Quan_Data[battID[0] - 1].State_BMS[1] & 0x1000) >> 12; // 充电MOS管闭合  0导通 1关闭
	(*(u16 *)&pdisDisPlayData[32]) = (AD_Quan_Data[battID[0] - 1].State_BMS[1] & 0x2000) >> 13; // 放电MOS管闭合		0导通 1关闭

	// 获取单体最高和最低电压
	for (u8 i = 0; i < 16; i++)
	{
		arr_temp[i] = AD_Quan_Data[battID[0] - 1].Monomer_Voltage[i];
	}
	Bubble_sort(arr_temp, 16);

	for (u8 j = 0; j < 16; j++)
	{
		if (arr_temp[j] != 0)
		{
			(*(u16 *)&pdisDisPlayData[34]) = arr_temp[j] / 100; // 单体电压最低
			break;
		}
	}

	(*(u16 *)&pdisDisPlayData[36]) = arr_temp[15] / 100; // 单体电压最高
}

extern u8 AllSend;
extern u8 *bat_NO;
extern u8 *cmd_NO;
extern u8 cir_num;
u8 offsetChangeFlag = 0; // 0x10 已下发设置 0x01监控修改放电压差
void SetBrainBatt(Screen *pCurrentScreen)
{
	if (battID[1] == 0 || battID[1] > 32) // 电池组数,8个电池为一个系统，最多可以并4个系统
	{
		battID[1] = 8;
	}

	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == (u8 *)&battID[1]) && (genterflag == 1))
	{
		pgh52c0->savePara(&battID); // 保存电池容量
		genterflag = 0;
	}

	if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&batt_cap)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[16], 0, 500); // 单个锂电池容量0-500之间

		if (genterflag == 1)
		{
			batt_cap = (*(u16 *)&pdisDisPlayData[16]);
			pgh52c0->savePara(&batt_cap); // 保存电池容量
			genterflag = 0;
		}
	}
	//	 else if((pCurrentScreen->m_pItem[pCurrentScreen->m_head+pCurrentScreen->m_coursItem]).st_pParalist==(u8*)&NonstaggeredClr)
	//	 {
	//		 CheckParaBoundary((u16 *) &pdisDisPlayData[1],10,30);//非错峰系数 0.1C - 0.3C
	//		 if(genterflag==1)
	//				{
	//					pgh52c0->savePara(&NonstaggeredClr);		//保存非错峰系数
	//					genterflag=0;
	//
	//				}
	//	 }
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&RechargePower)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[3], SafeDischargePower + 50, 1000); // 停电回充百分比 安全电量+5% - 100%
		if (genterflag == 1)
		{
			pgh52c0->savePara(&RechargePower); // 保存回充电量
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&SafeDischargePower)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[5], 100, RechargePower - 50); // 安全放电量百分比 10% - 回充电量-5%
		if (genterflag == 1)
		{
			pgh52c0->savePara(&SafeDischargePower); // 保存安全放电电量
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&BattMaxDV)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[7], BattMinDV, 6000); // MAXDV MinDV-60v
		if (genterflag == 1)
		{
			pgh52c0->savePara(&BattMaxDV);
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&BattMinDV)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[9], 4000, BattMaxDV); // MinDV 40v-MaxDV
		if (genterflag == 1)
		{
			pgh52c0->savePara(&BattMinDV);
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&VolOffset)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[24], 1, 50); // VolOffset 0.1v-5v
		if (genterflag == 1)
		{
			if (VolOffset != pre_VolOffset)
			{
				pgh52c0->savePara(&VolOffset);
				offsetChangeFlag |= 0x01;
				genterflag = 0;
			}
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&PHO_EXCESS_CHARGE_VOL)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[12], 4000, 6000); // 光伏开启电压 40v-60v
		if (genterflag == 1)
		{
			pgh52c0->savePara(&PHO_EXCESS_CHARGE_VOL); // 光伏开启电压
			genterflag = 0;
		}
	}
}

void SetStaggerPeak(Screen *pCurrentScreen) // 错峰设置
{
	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[0]) && (genterflag == 1))
	{
		genterflag = 0;
		gWorkShiftMode = pdisDisPlayData[0];
		pgh52c0->savePara(&gWorkShiftMode);
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&eleRate[TroughMode])
	{
		if (*(u16 *)&pdisDisPlayData[2] > 55000)
		{
			*(u16 *)&pdisDisPlayData[2] = 55000;
		}

		if (genterflag == 1)
		{

			genterflag = 0;

			pgh52c0->savePara(&eleRate[TroughMode]);
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&eleRate[DeepTroughMode])
	{
		if (*(u16 *)&pdisDisPlayData[10] > 55000)
		{
			*(u16 *)&pdisDisPlayData[10] = 55000;
		}

		if (genterflag == 1)
		{

			genterflag = 0;

			pgh52c0->savePara(&eleRate[DeepTroughMode]);
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&eleRate[PeakMode])
	{
		if (*(u16 *)&pdisDisPlayData[4] > 55000)
		{
			*(u16 *)&pdisDisPlayData[4] = 55000;
		}

		if (genterflag == 1)
		{
			genterflag = 0;

			pgh52c0->savePara(&eleRate[PeakMode]);
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&eleRate[SpikeMode])
	{
		if (*(u16 *)&pdisDisPlayData[6] > 55000)
		{
			*(u16 *)&pdisDisPlayData[6] = 55000;
		}

		if (genterflag == 1)
		{
			genterflag = 0;

			pgh52c0->savePara(&eleRate[SpikeMode]);
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == (u8 *)&eleRate[NormalMode])
	{
		if (*(u16 *)&pdisDisPlayData[8] > 55000)
		{
			*(u16 *)&pdisDisPlayData[8] = 55000;
		}

		if (genterflag == 1)
		{
			genterflag = 0;

			eleRate[RUNNULL] = eleRate[NormalMode];

			pgh52c0->savePara(&eleRate[RUNNULL]); // 未定义段电价，取平段的电价
			pgh52c0->savePara(&eleRate[NormalMode]);
		}
	}

	//							 if(pCurrentScreen->m_EnterStatus!=3)
	//								{
	//									 pdisDisPlayData[0]=gWorkShiftMode;
	//									*((u16 *)(&pdisDisPlayData[2]))= eleRate[TroughMode];
	//									*((u16 *)(&pdisDisPlayData[4]))= eleRate[PeakMode];
	//									*((u16 *)(&pdisDisPlayData[6]))= eleRate[SpikeMode];
	//									*((u16 *)(&pdisDisPlayData[8]))= eleRate[NormalMode];
	//								}
}

void SetBADCDC(Screen *pCurrentScreen)
{

	u16 I_tmp = 0;
	u16 Avr_tmp = 0; // 均流值

	// 消除由于第一行产生意外产生的确认标志
	if (((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &DCDC_List) && (genterflag == 1))
	{
		genterflag = 0;
	}

	//		if((pCurrentScreen->m_pItem[pCurrentScreen->m_head+pCurrentScreen->m_coursItem]).st_pParalist==&pdisDisPlayData[19])
	//		{
	//
	//			DCDC_List[0]=pdisDisPlayData[19];
	//		}

	if (DCDC_List[0] <= 0)
	{
		DCDC_List[0] = 1;
	}
	else if (DCDC_List[0] > DCDC_NUM)
	{
		DCDC_List[0] = 1;
	}
	u8 Addr_tmp = DCDC_List[0] - 1; // 选择即对应物理地址

	if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[0] && genterflag == 1) // 电池类型 Li
	{
		Save_Flag = 1;
		gCoBattPara.gCoBattId[Addr_tmp].Batt_Mode = pdisDisPlayData[0];

		genterflag = 0;
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[1]) // 电池额定容量
	{

		CheckParaBoundary((u16 *)&pdisDisPlayData[1], 0, 10000);
		if (genterflag == 1)
		{
			Save_Flag = 1;
			gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP = *(u16 *)&pdisDisPlayData[1];

			gCoBattPara.gCoBattId[Addr_tmp].Batt_SOH = 1000;
			gCoBattPara.gCoBattId[Addr_tmp].Batt_SOC = 0;
			gCoBattPara.gCoBattId[Addr_tmp].BattEle = 0;
			NuFinshFlag[Addr_tmp] = 0; // 若修改额定容量则认为没核容过
			gCoBattPara.gCoBattId[Addr_tmp].Nu_Year = 0;
			gCoBattPara.gCoBattId[Addr_tmp].Nu_Mon = 0;
			gCoBattPara.gCoBattId[Addr_tmp].Nu_Day = 0;
			gCoBattPara.gCoBattId[Addr_tmp].Nu_Hour = 0;
			gCoBattPara.gCoBattId[Addr_tmp].Nu_Min = 0;
			gCoBattPara.gCoBattId[Addr_tmp].Nu_Sec = 0;

			genterflag = 0;

			Avr_tmp = gCoBattPara.gCoBattId[Addr_tmp].DisCAP_Count * gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP / 10;
			Avr_tmp = (Avr_tmp / 1000) * 10 + ((Avr_tmp % 1000) / 100);
			pcanruleln->SetDCDC_Para(DCbuf[Addr_tmp] + 1, Avr_tmp, SET_SHAREI); // 设置均流

			Avr_tmp = gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP * gCoBattPara.gCoBattId[Addr_tmp].DisCharge_Count / 10 * 10;
			if (Avr_tmp > 10900)
			{
				pcanruleln->SetDCDC_Para(DCbuf[Addr_tmp] + 1, 10900, SET_CURRENT_LIMIT); // 设置放电限流值
			}
			else
			{
				pcanruleln->SetDCDC_Para(DCbuf[Addr_tmp] + 1, Avr_tmp, SET_CURRENT_LIMIT);
			}

			I_tmp = gCoBattPara.gCoBattId[Addr_tmp].Charge_Count * gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP / 10; // 只能保留一位小数
			if (I_tmp * 10 > 10000)
			{
				pcanruleln->SetDCDC_Para(DCbuf[Addr_tmp] + 1, 10000, SET_LIM_I); // 设置充电限流值
			}
			else
			{
				pcanruleln->SetDCDC_Para(DCbuf[Addr_tmp] + 1, I_tmp * 10, SET_LIM_I);
			}
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[3]) // 充电优先级
	{
		// CheckParaBoundary(pdisDisPlayData[3],1,DCDC_NUM);
		if (genterflag == 1)
		{
			Save_Flag = 1;
			gCoBattPara.gCoBattId[Addr_tmp].Charge_priority = pdisDisPlayData[3];
			if (gCoBattPara.gCoBattId[Addr_tmp].Charge_priority > CPrior_Num) // 大于优先级
			{
				gCoBattPara.gCoBattId[Addr_tmp].Charge_priority = CPrior_Num;
			}

			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[5]) // 充电系数
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[5], 1, 10);
		if (genterflag == 1)
		{
			Save_Flag = 1;
			gCoBattPara.gCoBattId[Addr_tmp].Charge_Count = *(u16 *)&pdisDisPlayData[5];
			genterflag = 0;

			if (NuFinshFlag[Addr_tmp] == 1) // 有核容完成 则用实际容量
			{
				I_tmp = gCoBattPara.gCoBattId[Addr_tmp].Charge_Count * gCoBattPara.gCoBattId[Addr_tmp].BattEle / 10; // 避免超过u16
				if (I_tmp * 10 > 10000)
				{
					pcanruleln->SetDCDC_Para(DCbuf[Addr_tmp] + 1, 10000, SET_LIM_I);
				}
				else
				{
					pcanruleln->SetDCDC_Para(DCbuf[Addr_tmp] + 1, I_tmp * 10, SET_LIM_I);
				}
			}
			else // 没核容过用额定容量
			{
				I_tmp = gCoBattPara.gCoBattId[Addr_tmp].Charge_Count * gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP / 10; // 避免超过u16
				if (I_tmp * 10 > 10000)
				{
					pcanruleln->SetDCDC_Para(DCbuf[Addr_tmp] + 1, 10000, SET_LIM_I);
				}
				else
				{
					pcanruleln->SetDCDC_Para(DCbuf[Addr_tmp] + 1, I_tmp * 10, SET_LIM_I);
				}
			}
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[4]) // 放电优先级
	{
		// CheckParaBoundary(pdisDisPlayData[6],1,DCDC_NUM);
		if (genterflag == 1)
		{
			Save_Flag = 1;
			gCoBattPara.gCoBattId[Addr_tmp].DisCharge_priority = pdisDisPlayData[4];

			if (gCoBattPara.gCoBattId[Addr_tmp].DisCharge_priority > DisCPrior_Num) // 大于优先级
			{
				gCoBattPara.gCoBattId[Addr_tmp].DisCharge_priority = DisCPrior_Num;
			}

			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[7]) // 放电限流系数
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[7], 1, 10);
		//		u16 Tmp_Data=0;
		//		u16 Count_tmp=0;
		//		Count_tmp=*(u16*)&pdisDisPlayData[7];
		//		Tmp_Data=gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP*Count_tmp;
		//		for(u8 itmp=0;itmp<DCDC_NUM;itmp++)
		//		{
		//			//大容量的电池放电限流值要大于小容量的电池放电限流值
		//			if(gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP<gCoBattPara.gCoBattId[itmp].Batt_CAP && Tmp_Data>gCoBattPara.gCoBattId[itmp].Batt_CAP*gCoBattPara.gCoBattId[itmp].DisCharge_Count)
		//			{
		//				genterflag=0;
		//				break;
		//			}
		//			else if(gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP>gCoBattPara.gCoBattId[itmp].Batt_CAP&& Tmp_Data<gCoBattPara.gCoBattId[itmp].Batt_CAP*gCoBattPara.gCoBattId[itmp].DisCharge_Count)
		//			{
		//				genterflag=0;
		//				break;
		//			}
		//		}

		if (genterflag == 1)
		{
			Save_Flag = 1;
			gCoBattPara.gCoBattId[Addr_tmp].DisCharge_Count = *(u16 *)&pdisDisPlayData[7];
			genterflag = 0;

			// 用额定容量

			Avr_tmp = gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP * gCoBattPara.gCoBattId[Addr_tmp].DisCharge_Count / 10 * 10;

			if (Avr_tmp > 10900)
			{
				pcanruleln->SetDCDC_Para(DCbuf[Addr_tmp] + 1, 10900, SET_CURRENT_LIMIT);
			}
			else
			{
				pcanruleln->SetDCDC_Para(DCbuf[Addr_tmp] + 1, Avr_tmp, SET_CURRENT_LIMIT);
			}
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[9]) // 核容放电限流系数
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[9], 1, 10);
		//		u16 Tmp_Data=0;
		//		u16 Count_tmp=0;
		//		Count_tmp=*(u16*)&pdisDisPlayData[9];
		//		Tmp_Data=gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP*Count_tmp;		//放电限流值
		//
		//		for(u8 itmp=0;itmp<DCDC_NUM;itmp++)
		//		{
		//			//大容量的电池放电限流值要大于小容量的电池放电限流值
		//			if(gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP<gCoBattPara.gCoBattId[itmp].Batt_CAP && Tmp_Data>gCoBattPara.gCoBattId[itmp].Batt_CAP*gCoBattPara.gCoBattId[itmp].DisCharge_Count)
		//			{
		//				genterflag=0;
		//				break;
		//			}
		//			else if(gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP>gCoBattPara.gCoBattId[itmp].Batt_CAP && Tmp_Data<gCoBattPara.gCoBattId[itmp].Batt_CAP*gCoBattPara.gCoBattId[itmp].DisCharge_Count)
		//			{
		//				genterflag=0;
		//				break;
		//			}
		//		}

		if (genterflag == 1)
		{
			Save_Flag = 1;
			gCoBattPara.gCoBattId[Addr_tmp].NuDisCharge_Count = *(u16 *)&pdisDisPlayData[9];
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[11]) // 放电容量系数
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[11], 1, 10);

		//		u16 Tmp_Data=0;
		//		u16 Count_tmp=0;
		//		Count_tmp=*(u16*)&pdisDisPlayData[11];
		//		Tmp_Data=gCoBattPara.gCoBattId[Addr_tmp].DisCAP_Count*gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP*Count_tmp/10;
		//		for(u8 itmp=0;itmp<DCDC_NUM;itmp++)
		//		{
		//			//大容量的电池放电限流值要大于小容量的电池放电限流值
		//			if(gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP*gCoBattPara.gCoBattId[Addr_tmp].DisCAP_Count<gCoBattPara.gCoBattId[itmp].Batt_CAP*gCoBattPara.gCoBattId[itmp].DisCAP_Count  && Tmp_Data>gCoBattPara.gCoBattId[itmp].DisCAP_Count*gCoBattPara.gCoBattId[itmp].Batt_CAP*gCoBattPara.gCoBattId[itmp].DisCharge_Count/10)
		//			{
		//				genterflag=0;
		//				break;
		//			}
		//			else if(gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP*gCoBattPara.gCoBattId[Addr_tmp].DisCAP_Count>gCoBattPara.gCoBattId[itmp].Batt_CAP*gCoBattPara.gCoBattId[itmp].DisCAP_Count&& Tmp_Data<gCoBattPara.gCoBattId[itmp].DisCAP_Count*gCoBattPara.gCoBattId[itmp].Batt_CAP*gCoBattPara.gCoBattId[itmp].DisCharge_Count/10)
		//			{
		//				genterflag=0;
		//				break;
		//			}
		//		}

		if (genterflag == 1)
		{
			Save_Flag = 1;
			gCoBattPara.gCoBattId[Addr_tmp].DisCAP_Count = *(u16 *)&pdisDisPlayData[11];
			genterflag = 0;

			if (gCoBattPara.DisCharge_Mode == 0 || gCoBattPara.DisCharge_Mode == 2) // 自动共放，自动优先放
			{
				if (NuFinshFlag[Addr_tmp] == 1) // 有核容完成 则用实际容量
				{
					Avr_tmp = gCoBattPara.gCoBattId[Addr_tmp].DisCAP_Count * gCoBattPara.gCoBattId[Addr_tmp].BattEle / 10;
					Avr_tmp = (Avr_tmp / 1000) * 10 + ((Avr_tmp % 1000) / 100);
					pcanruleln->SetDCDC_Para(DCbuf[Addr_tmp] + 1, Avr_tmp, SET_SHAREI); // 设置均流值
				}
				else // 没核容过用额定容量
				{
					Avr_tmp = gCoBattPara.gCoBattId[Addr_tmp].DisCAP_Count * gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP / 10;
					Avr_tmp = (Avr_tmp / 1000) * 10 + ((Avr_tmp % 1000) / 100);
					pcanruleln->SetDCDC_Para(DCbuf[Addr_tmp] + 1, Avr_tmp, SET_SHAREI);
				}
			}
			else if (gCoBattPara.DisCharge_Mode == 1 || gCoBattPara.DisCharge_Mode == 3) // 手动共放，手动优先放
			{
				Avr_tmp = gCoBattPara.gCoBattId[Addr_tmp].DisCAP_Count * gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP / 10;
				Avr_tmp = (Avr_tmp / 1000) * 10 + ((Avr_tmp % 1000) / 100);
				pcanruleln->SetDCDC_Para(DCbuf[Addr_tmp] + 1, Avr_tmp, SET_SHAREI);
			}
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[13]) // 放电截止电压(电池测下限电压)
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[13], 400, 480);
		if (genterflag == 1)
		{
			Save_Flag = 1;
			gCoBattPara.gCoBattId[Addr_tmp].DisCharge_cutoffV = *(u16 *)&pdisDisPlayData[13] * 100;

			pcanruleln->SetDCDC_Para(DCbuf[Addr_tmp] + 1, gCoBattPara.gCoBattId[Addr_tmp].DisCharge_cutoffV, SET_BATT_MINV);
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[15]) // 均充电压（电池测上限电压）
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[15], 540, 576);
		if (genterflag == 1)
		{
			Save_Flag = 1;
			gCoBattPara.gCoBattId[Addr_tmp].Batt_EquChargeV = *(u16 *)&pdisDisPlayData[15] * 100;
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[17]) // 电池侧压差
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[17], 0, 100);
		if (genterflag == 1)
		{
			Save_Flag = 1;
			gCoBattPara.gCoBattId[Addr_tmp].Batt_LowDiffer = *(u16 *)&pdisDisPlayData[17] * 100; //*100目的时兼母排侧下限值1000倍
			// pcanruleln->SetDCDC_Para(DCbuf[Addr_tmp]+1,gCoBattPara.gCoBattId[Addr_tmp].Batt_LowDiffer,SET_BATTLOWDIFFER);
			genterflag = 0;
		}
	}

	if (pCurrentScreen->m_EnterStatus != 3)
	{
		pdisDisPlayData[0] = gCoBattPara.gCoBattId[Addr_tmp].Batt_Mode;							// 电池类型
		*(u16 *)&pdisDisPlayData[1] = gCoBattPara.gCoBattId[Addr_tmp].Batt_CAP;					// 电池额定容量
		pdisDisPlayData[3] = gCoBattPara.gCoBattId[Addr_tmp].Charge_priority;					// 充电优先级
		*(u16 *)&pdisDisPlayData[5] = gCoBattPara.gCoBattId[Addr_tmp].Charge_Count;				// 充电限流系数
		pdisDisPlayData[4] = gCoBattPara.gCoBattId[Addr_tmp].DisCharge_priority;				// 放电优先级
		*(u16 *)&pdisDisPlayData[7] = gCoBattPara.gCoBattId[Addr_tmp].DisCharge_Count;			// 放电限流系数
		*(u16 *)&pdisDisPlayData[11] = gCoBattPara.gCoBattId[Addr_tmp].DisCAP_Count;			// 放电容量系数
		*(u16 *)&pdisDisPlayData[13] = gCoBattPara.gCoBattId[Addr_tmp].DisCharge_cutoffV / 100; // 放电截止电压
		*(u16 *)&pdisDisPlayData[15] = gCoBattPara.gCoBattId[Addr_tmp].Batt_EquChargeV / 100;	// 均充电压（电池测上限电压）

		*(u16 *)&pdisDisPlayData[9] = gCoBattPara.gCoBattId[Addr_tmp].NuDisCharge_Count; // 核容放电限流系数

		*(u16 *)&pdisDisPlayData[17] = gCoBattPara.gCoBattId[Addr_tmp].Batt_LowDiffer / 100; // 电池侧压差
	}
}

// 共管设置
void SetBattCoMenu(Screen *pCurrentScreen)
{

	if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[0] && genterflag == 1) // 充电模式： 共充 优先充
	{
		Save_Flag = 1;
		gCoBattPara.Charge_Mode = pdisDisPlayData[0];
		genterflag = 0;
		memset(gu8_SetChargeNum, 0, sizeof(gu8_SetChargeNum));
		ChargePri_Now = 1;
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[1] && genterflag == 1) // 放电模式：自动共放，手动共放，自动优先放，手动优先放
	{
		Save_Flag = 1;
		gCoBattPara.DisCharge_Mode = pdisDisPlayData[1];
		DisChargePri_Now = 1; // 避免对共放有影响
		genterflag = 0;
		// memset(gu8_SetDischargeNum,0,sizeof(gu8_SetDischargeNum));
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[2] && genterflag == 1) // 核容使能
	{
		Save_Flag = 1;
		gCoBattPara.Nuclear_onff = pdisDisPlayData[2];
		genterflag = 0;
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[3]) // 重要负载预留容量
	{

		if (genterflag == 1)
		{
			Save_Flag = 1;
			gCoBattPara.Import_CapCount = pdisDisPlayData[3];
			if (gCoBattPara.Import_CapCount > 100)
			{
				gCoBattPara.Import_CapCount = 100;
			}
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[4]) // 普通负载输出电压
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[4], 480, 576); //
		if (genterflag == 1)
		{
			/*
			版本升级
			if(*(u16*)&pdisDisPlayData[4]*100< gCoBattPara.TurnDCharge_BusV)  //小于母排下限值则不可设置
			{
				genterflag=0;
			}
			*/
			if (*(u16 *)&pdisDisPlayData[4] * 100 < gDCDC_para[0].BusMin_V + 1000) // 小于母排下限值+1V则不可设置
			{
				genterflag = 0;
			}
			else
			{
				Save_Flag = 1;
				gCoBattPara.Normal_V = *(u16 *)&pdisDisPlayData[4] * 100;

				genterflag = 0;
			}
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[6]) // 重要负载输出电压
	{
		CheckParaBoundary((u16 *)&pdisDisPlayData[6], 432, 480); //
		if (genterflag == 1)
		{
			Save_Flag = 1;
			gCoBattPara.Import_V = *(u16 *)&pdisDisPlayData[6] * 100;

			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[8] && genterflag == 1) // 核容周期
	{
		Save_Flag = 1;
		gCoBattPara.Nuclear_T = *(u32 *)&pdisDisPlayData[8];
		gCoBattPara.Nu_Time = gCoBattPara.Nuclear_T * 3600; // 重新计时
		genterflag = 0;
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_pParalist == &pdisDisPlayData[22] && genterflag == 1) // 是否有铅酸电池
	{
		Save_Flag = 1;
		gCoBattPara.pb_onff = pdisDisPlayData[22]; // 0 否   1 有

		genterflag = 0;
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[23]) // 转放电电压
	{

		// CheckParaBoundary((u16*)&pdisDisPlayData[23],0,530);

		if (genterflag == 1)
		{
			// 要小于等于核容电压
			if (*(u16 *)&pdisDisPlayData[23] * 100 > gCoBattPara.Nu_BusV || *(u16 *)&pdisDisPlayData[23] * 100 > gCoBattPara.Normal_V) // 下限值要小于核容电压 、普通负载输出电压
			{
				genterflag = 0;
			}
			else
			{

				Save_Flag = 1;

				gCoBattPara.TurnDCharge_BusV = *(u16 *)&pdisDisPlayData[23] * 100;
				genterflag = 0;
			}
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[29]) // 转充电电压
	{

		if (*(u16 *)&pdisDisPlayData[29] * 100 < gCoBattPara.TurnDCharge_BusV + 1000) // 转充电要大于转放电电压+1V以上
		{
			gCoBattPara.TurnCharge_BusV = gCoBattPara.TurnDCharge_BusV + 1000;
			*(u16 *)&pdisDisPlayData[29] = gCoBattPara.TurnCharge_BusV / 100;
		}

		if (genterflag == 1)
		{

			Save_Flag = 1;

			gCoBattPara.TurnCharge_BusV = *(u16 *)&pdisDisPlayData[29] * 100;
			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[25]) // 核容失败电流
	{

		CheckParaBoundary((u16 *)&pdisDisPlayData[25], -10000, 0); //
		if (genterflag == 1)
		{
			Save_Flag = 1;
			gCoBattPara.gs16_FailI = *(u16 *)&pdisDisPlayData[25];

			genterflag = 0;
		}
	}
	else if ((pCurrentScreen->m_pItem[pCurrentScreen->m_head + pCurrentScreen->m_coursItem]).st_plink == &pdisDisPlayData[27]) // 核容电压
	{

		CheckParaBoundary((u16 *)&pdisDisPlayData[27], 5000, 6000); //

		if (genterflag == 1)
		{
			if (*(u16 *)&pdisDisPlayData[27] * 10 < gCoBattPara.TurnDCharge_BusV)
			{
				genterflag = 0;
			}
			else
			{
				Save_Flag = 1;
				gCoBattPara.Nu_BusV = *(u16 *)&pdisDisPlayData[27] * 10;

				genterflag = 0;
			}
		}
	}
	//	else if((pCurrentScreen->m_pItem[pCurrentScreen->m_head+pCurrentScreen->m_coursItem]).st_pParalist==&pdisDisPlayData[16]&&genterflag==1)//防盗
	//	{
	//			Save_Flag=1;
	//			gCoBattPara.battgenableTP=pdisDisPlayData[16];	//0 否   1 是

	//
	//			genterflag=0;
	//
	//	}
	if (pCurrentScreen->m_EnterStatus != 3)
	{
		pdisDisPlayData[0] = gCoBattPara.Charge_Mode;			  // 充电模式： 共充 优先充
		pdisDisPlayData[1] = gCoBattPara.DisCharge_Mode;		  // 放电模式：自动共放，手动共放，优先放
		pdisDisPlayData[2] = gCoBattPara.Nuclear_onff;			  // 核容使能
		pdisDisPlayData[3] = gCoBattPara.Import_CapCount;		  // 重要负载预留容量
		*(u16 *)&pdisDisPlayData[4] = gCoBattPara.Normal_V / 100; // 普通负载输出电压
		*(u16 *)&pdisDisPlayData[6] = gCoBattPara.Import_V / 100; // 重要负载输出电压
		*(u32 *)&pdisDisPlayData[8] = gCoBattPara.Nuclear_T;	  // 核容周期
		*(u32 *)&pdisDisPlayData[12] = gCoBattPara.Nu_Time;

		pdisDisPlayData[22] = gCoBattPara.pb_onff;
		*(u16 *)&pdisDisPlayData[23] = gCoBattPara.TurnDCharge_BusV / 100;
		*(u16 *)&pdisDisPlayData[25] = gCoBattPara.gs16_FailI;
		*(u16 *)&pdisDisPlayData[27] = gCoBattPara.Nu_BusV / 10;
		*(u16 *)&pdisDisPlayData[29] = gCoBattPara.TurnCharge_BusV / 100;
	}
}
/*
void SaveE2D3(void)
{
		  saveE2D3=0;
		   u16 offset=pgh52c0->GetOffSet(gDcParam0);
			pgh52c0->writeI2C(SYS_PARA+offset,(u8 *)&gDcParam0[0],32);
			   offset=pgh52c0->GetOffSet(gDcParam1);
			pgh52c0->writeI2C(SYS_PARA+offset,(u8 *)&gDcParam1[0],32);
			   offset=pgh52c0->GetOffSet(gDcParam2);
			pgh52c0->writeI2C(SYS_PARA+offset,(u8 *)&gDcParam2[0],24);
}



void SaveE1D3(void)
{
		  saveE1D3=0;
		   u16 offset=pgh52c0->GetOffSet(gInPutAlarm);
			pgh52c0->writeI2C(SYS_PARA+offset,(u8 *)&gInPutAlarm[0],12);

}

void Save40D7(void)
{
			save40D7=0;
			u16 offset=pgh52c0->GetOffSet(gsPeakTimeInteval);
					pgh52c0->writeI2C(SYS_PARA+offset,(u8 *)&gsPeakTimeInteval[0],130);//读取错峰参数到内存
					 offset=pgh52c0->GetOffSet(gSpeakFlag);
				pgh52c0->writeI2C(SYS_PARA+offset+130,(u8 *)&gSpeakFlag[0],30);//读取错峰参数到内存
}

u8 CalibrationI_ch=0;
u32 CalibrationI_val;
void SetCalibrationI(void)
{
	float val_F;
	val_F=*(float *)&CalibrationI_val;

	 u8 adflag[2]={0};
	pgh52c0->readI2C(AD_PARA, adflag, 2);
						if(*((u16 *)adflag)!=0xa5a5)
													{
														   adflag[0]=0xa5;
														   adflag[1]=0xa5;
														 pgh52c0->writeI2C(AD_PARA,adflag,2);//写入读写标志位

													}

						pgh52c0->readI2C(AD_PARA0, adflag, 2);
						if(*((u16 *)adflag)!=0xa5a5)
													{
														   adflag[0]=0xa5;
														   adflag[1]=0xa5;
														 pgh52c0->writeI2C(AD_PARA0,adflag,2);//写入读写标志位

													}



	   if((CalibrationI_ch==2)||(CalibrationI_ch==4))
		 {

			 if(val_F>=0)//充电时
			 {
		  if(((AD_channel[CalibrationI_ch]/64)>2171)&&((AD_channel[CalibrationI_ch]/64)<2543))//取低点（1.9V+0.15V）的AD值作为分界线
				{
										   gyl[CalibrationI_ch]=val_F*10;			//若校准电流为10.5A 则写入值应为105
																																																																																																																																																																																																																																																																																																																																																																									 gxl[CalibrationI_ch]=AD_channel[CalibrationI_ch];


																pgh52c0->writeI2C(AD_PARA+8+CalibrationI_ch*12,(u8 *)&gyl[CalibrationI_ch], 2);
																pgh52c0->writeI2C(AD_PARA+10+CalibrationI_ch*12,(u8 *)&gxl[CalibrationI_ch], 4);
				}
				else //取高点
				{
										   gyh[CalibrationI_ch]=val_F*10;			//若校准电流为10.5A 则写入值应为105
																 gxh[CalibrationI_ch]=AD_channel[CalibrationI_ch];


																pgh52c0->writeI2C(AD_PARA+2+CalibrationI_ch*12,(u8 *)&gyh[CalibrationI_ch], 2);
																pgh52c0->writeI2C(AD_PARA+4+CalibrationI_ch*12,(u8 *)&gxh[CalibrationI_ch], 4);
				}
				}
			}
		 else if((CalibrationI_ch==0)||(CalibrationI_ch==1))
		 {

			 if(val_F>=0)//充电时
			 {
		  if((AD_channel[CalibrationI_ch]/64)<2730)//取低点（2V+0.2V）的AD值作为分界线
				{
										   gyl[CalibrationI_ch]=val_F*10;			//若校准电流为10.5A 则写入值应为105
																 gxl[CalibrationI_ch]=AD_channel[CalibrationI_ch];


																pgh52c0->writeI2C(AD_PARA+8+CalibrationI_ch*12,(u8 *)&gyl[CalibrationI_ch], 2);
																pgh52c0->writeI2C(AD_PARA+10+CalibrationI_ch*12,(u8 *)&gxl[CalibrationI_ch], 4);
				}
				else //取高点
				{
										   gyh[CalibrationI_ch]=val_F*10;			//若校准电流为10.5A 则写入值应为105
																 gxh[CalibrationI_ch]=AD_channel[CalibrationI_ch];


																pgh52c0->writeI2C(AD_PARA+2+CalibrationI_ch*12,(u8 *)&gyh[CalibrationI_ch], 2);
																pgh52c0->writeI2C(AD_PARA+4+CalibrationI_ch*12,(u8 *)&gxh[CalibrationI_ch], 4);
				}
				}
			}

}

void SetCalibrationV(void)
{
	float val_F;
	val_F=*(float *)&CalibrationI_val;

	 u8 adflag[2]={0};
	pgh52c0->readI2C(AD_PARA, adflag, 2);
						if(*((u16 *)adflag)!=0xa5a5)
													{
														   adflag[0]=0xa5;
														   adflag[1]=0xa5;
														 pgh52c0->writeI2C(AD_PARA,adflag,2);//写入读写标志位

													}



	   if((CalibrationI_ch==3)||(CalibrationI_ch==5))
		 {

			 if(val_F>=0)
			 {
		  if((AD_channel[CalibrationI_ch]/64)<2777)//取低点（43.5V）的AD值作为分界线
				{
										   gyl[CalibrationI_ch]=val_F*100;			//若校准电流为10.5A 则写入值应为105
																 gxl[CalibrationI_ch]=AD_channel[CalibrationI_ch];


																pgh52c0->writeI2C(AD_PARA+8+CalibrationI_ch*12,(u8 *)&gyl[CalibrationI_ch], 2);
																pgh52c0->writeI2C(AD_PARA+10+CalibrationI_ch*12,(u8 *)&gxl[CalibrationI_ch], 4);
				}
				else //取高点
				{
										   gyh[CalibrationI_ch]=val_F*100;			//若校准电流为10.5A 则写入值应为105
																 gxh[CalibrationI_ch]=AD_channel[CalibrationI_ch];


																pgh52c0->writeI2C(AD_PARA+2+CalibrationI_ch*12,(u8 *)&gyh[CalibrationI_ch], 2);
																pgh52c0->writeI2C(AD_PARA+4+CalibrationI_ch*12,(u8 *)&gxh[CalibrationI_ch], 4);
				}
				}
			}

}
*/

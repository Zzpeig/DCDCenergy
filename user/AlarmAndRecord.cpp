// 告警历史记录
#include "globalval.h"
#include "LiBattery.h"

u16 gDiInPutFlag = 0;
Alarmbit *gpAlarmbit = (Alarmbit *)&gWarnbit;

u16 recordAlarmCount = 0; // 第一个表示当显示告警记示位置，第二个表示E2ROM中，告警最大记示数
u8 alarmdisplay[3] = {0, 0, 0};
u8 alarmCount[] = {0, 0, 0};
u8 outAlarm[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

u8 acAlarmV[8], AlarmVolitage, ACstopflag, mod, galram = 0, downflag, battbreak, locdDownFlag;
u32 moduleBreakFlag = 0, moduleCommBreakFlag = 0 /*,moduleOutputVolUnderFlag=0,moduleOutputVolOverFlag=0 ,modulecomm=0,*/;
u8 moduleCommAlarm[8] = {0}; // 表达模块通讯故障 48V光电储最多8个模块

u8 gledtimer;
u8 ation[] = {NO, UNNOMAL, UNNOMAL, BROKEN, BROKEN, BROKEN, BREAK, BREAK, BREAK, BREAK, BREAK, BREAK};
u8 shift[] = {28, 26, 27, 20, 22, 23, 21, 22, 19, 29, 30, 31};

extern u32 LiBatcomm;
extern u8 LiBWarnFlag;
extern u8 gAcOnLineFlag;
extern u8 usart3ConnetTimeOut;
u8 ctrl_bee = 0;
s8 Alarmcount = 0;

u8 module_type[32] = {0};

u32 DcdcAlarmFlag[DCDC_NUM] = {0};

void removeModule(u8 nb) // 从1号开始
{
	u8 i, beh[2] = {COMM_BROKEN, BROKEN};
	u8 moduletype[3] = {RECMODULE, PHOMODULE, DCDCMODULE};
	// 清除告警显示
	u16 Altype;

	for(u8 k = 0; k < 3; k++)
	{
		((WarnStruct *)&Altype)->wtype = moduletype[k];
		for (u8 j = 0; j < 2; j++)
		{
			((WarnStruct *)&Altype)->wstatus = 0;
			((WarnStruct *)&Altype)->nb = nb;
			((WarnStruct *)&Altype)->behavior = beh[j]; // 查找模块故障及通信故障

			i = 0;
			for (i = 0; i < alarmCount[0]; i++)
			{
				if (palarmtable[i] == Altype)

					break;
			}

			if (i != alarmCount[0]) // 找到模块故障或通信故障
			{
				for (; i < alarmCount[0]; i++)
				{
					palarmtable[i] = palarmtable[i + 1];
				}

				alarmCount[2]--;
				alarmCount[0]--;
				alarmCount[1] = alarmCount[2];
			}
		}
	}

	romveModuleMasklist &= (~((u32)1 << (nb - 1))); // 设置屏敝位，忽略该位对应的告警
}

//NoRecord 0:写入告警历史 1：不写入告警历史
void minusAlarm(AlarmType type, u8 nb, AlarmBehavior behavior ,u8 NoRecord)
{
	u8 i;

	u16 Altype;
	((WarnStruct *)&Altype)->wtype = type;
	((WarnStruct *)&Altype)->wstatus = 0;
	((WarnStruct *)&Altype)->nb = nb;
	((WarnStruct *)&Altype)->behavior = behavior;
	// palarmtable[alarmCount[0]]=Altype;

	for (i = 0; i < alarmCount[0]; i++)
	{
		if (palarmtable[i] == Altype)

			break;
	}

	if (i == alarmCount[0])
		return; // 没有要去掉的告警

	for (; i < alarmCount[0]; i++)
	{
		palarmtable[i] = palarmtable[i + 1]; // 后面的告警往前面移
	}

	alarmCount[2]--;
	alarmCount[0]--;
	alarmCount[1] = alarmCount[2];
	
	if(NoRecord == 0)
	{
			u16 count = 0;

			((WarnStruct *)&Altype)->wstatus = 1; // 设置告警恢复标志

			u8 tmpSave[12];
			*((uTIME *)&tmpSave[0]) = gTimer; // 保存时间
			*((u16 *)&tmpSave[6]) = Altype;	  // 保存告警信息
			*((u32 *)&tmpSave[8]) = 0;		  // addIndexForAlarm(type,count);////取得索引并对上一条“同类型”记录的后前索引写入当前记录的位置
			RecordInfo Record = {&recordAlarmCount, &galarmRecordMax, NULL};

			count = pgh52c0->SaveRecordInfo(ALARM_DATA_FlAG, &Record, ALARM_RECORD_LEN);
			pgh52c0->writeI2C(ALARM_DATA_STAR + 12 * count, tmpSave, 12);
			count++; // 指向下一条记录位置（可看作当前记录数）

			if (count >= ALARM_RECORD_LEN)
				count = 0;

			pgh52c0->writeI2C(ALARM_DATA_LEN, (u8 *)&count, 2); // 写入存储记录数
	}

	
}

void addAlarm(AlarmType type, u8 nb, AlarmBehavior behavior,u8 NoShow)
{
	u16 Altype;
	u16 count = 0;
	((WarnStruct *)&Altype)->wtype = type;
	((WarnStruct *)&Altype)->wstatus = 0;
	((WarnStruct *)&Altype)->nb = nb;
	((WarnStruct *)&Altype)->behavior = behavior;
	
	//不加入实时告警
	if(NoShow == 1)
	{
		

		palarmtable[alarmCount[0]] = Altype;
		alarmCount[0]++;
		if (alarmCount[0] > 99)
			alarmCount[0] = 0;
		if (alarmCount[2] < 100)
			alarmCount[2]++;
		alarmCount[1] = alarmCount[2];
	}

	u8 tmpSave[12];
	*((uTIME *)&tmpSave[0]) = gTimer; // 保存时间
	*((u16 *)&tmpSave[6]) = Altype;	  // 保存告警信息
	*((u32 *)&tmpSave[8]) = 0;		  // addIndexForAlarm(type,count);////取得索引并对上一条“同类型”记录的后前索引写入当前记录的位置
	RecordInfo Record = {&recordAlarmCount, &galarmRecordMax, NULL};

	count = pgh52c0->SaveRecordInfo(ALARM_DATA_FlAG, &Record, ALARM_RECORD_LEN);
	pgh52c0->writeI2C(ALARM_DATA_STAR + 12 * count, tmpSave, 12);
	count++; // 指向下一条记录位置（可看作当前记录数）

	if (count >= ALARM_RECORD_LEN)
		count = 0;

	pgh52c0->writeI2C(ALARM_DATA_LEN, (u8 *)&count, 2); // 写入存储记录数
}

void ledFlash(u8 ledflsah)
{

	if ((ledflsah & 0x01) == 0x01)
	{
		if (gledtimer == 1)
		{

			pgh52c0->m_io.set(WARN_LED, LED_ON);
		}
		else
		{

			pgh52c0->m_io.set(WARN_LED, LED_OFF);
		}
	}
	else
	{

		pgh52c0->m_io.set(WARN_LED, LED_OFF);
	}

	if ((ledflsah & 0x02) == 0x02)
	{
		if (gledtimer == 1)
		{
			if (gbeeEnable == 0)
			{
				pgh52c0->m_io.set(BEE, BEE_ON);
			}
		}
		else
		{

			pgh52c0->m_io.set(BEE, BEE_OFF);
		}
	}
	else
	{

		pgh52c0->m_io.set(BEE, BEE_OFF);
	}
}

extern u32 OnlineLiBatt;
extern u8 rectPhase;
void OnTickAlarm(void)
{

	if (genableTimeFlag == 0)
		return;

	// 默认上拉高电平，低电平触发
	{ // DI输入告警 包括 门禁 水浸 烟雾 防雷 风机 空调 市电输入 油机输入 防雷开关 电池熔丝 负载熔丝1 负载熔丝2
		for (u8 i = 0; i < 12; i++)
		{
			u16 diMask = 1;
			u8 distatus = 0;
			u8 *pDC8data = gDCdistribution.pst_status; //(u8 *)gpDCdistribution->GetDataAddr(WRANNING);
			if ((pgh52c0->m_di._diData & (diMask << i)) != 0)
			{
				distatus = 1; // 默认状态
			}

			if (gInPutAlarm[i].st_AlarmTrigger == 2) // 不产生告警
			{
				if ((gDiInPutFlag & (diMask << i)) != 0) // 之前已发生该告警
				{
					minusAlarm((AlarmType)(gInPutAlarm[i].st_AlarmType + 16), gInPutAlarm[i].st_InputNb, (AlarmBehavior)ation[gInPutAlarm[i].st_AlarmType]);

					gWarnbit &= ~((u32)1 << shift[gInPutAlarm[i].st_AlarmType]);
					gDiInPutFlag &= ~(diMask << i); // 清除告警标志
				}
				continue;
			}

			if (distatus == gInPutAlarm[i].st_AlarmTrigger)
			{

				if ((gDiInPutFlag & (diMask << i)) == 0) // 之前未发生该告警
				{

					addAlarm((AlarmType)(gInPutAlarm[i].st_AlarmType + 16), gInPutAlarm[i].st_InputNb, (AlarmBehavior)ation[gInPutAlarm[i].st_AlarmType]);

					// gWarnbit|=((u32)1<<(gInPutAlarm[i].st_AlarmType+20));//设置告警标志
					gWarnbit |= (u32)1 << shift[gInPutAlarm[i].st_AlarmType]; // 设置告警标志(用在闪灯和蜂鸣器开关判断)

					gDiInPutFlag |= (diMask << i); // 设置告警标志

					if ((gInPutAlarm[i].st_AlarmType + 20) == LOAD_FUSE1) // 设置配电1熔丝告警
					{
						// tuserfues[0]=1;
						pDC8data[0] |= 0x80;
					}

					if ((gInPutAlarm[i].st_AlarmType + 20) == LOAD_FUSE2) // 设置配电2熔丝告警
					{
						// tuserfues[1]=1;
						pDC8data[1] |= 0x80;
					}
				}
			}
			else
			{

				if ((gDiInPutFlag & (diMask << i)) != 0) // 之前已发生该告警
				{
					minusAlarm((AlarmType)(gInPutAlarm[i].st_AlarmType + 16), gInPutAlarm[i].st_InputNb, (AlarmBehavior)ation[gInPutAlarm[i].st_AlarmType]);

					// gWarnbit&=~((u32)1<<(gInPutAlarm[i].st_AlarmType+20));//清除告警标志
					gWarnbit &= ~((u32)1 << shift[gInPutAlarm[i].st_AlarmType]);
					gDiInPutFlag &= ~(diMask << i); // 清除告警标志

					if ((gInPutAlarm[i].st_AlarmType + 28) == LOAD_FUSE1) // 设置配电1熔丝告警
					{
						// tuserfues[0]=0;
						pDC8data[0] &= 0x7F;
					}

					if ((gInPutAlarm[i].st_AlarmType + 28 == LOAD_FUSE2)) // 设置配电2熔丝告警
					{
						// tuserfues[1]=0;
						pDC8data[1] &= 0x7F;
					}
				}
			}
		}
	}

	{ // 直流母线电压（电池电压）
		AlarmVolitage = 0;
		if (*((u16 *)&gpSysData[DCVOLTAGE]) > gOutOverVLimit) // 过压
		{
			if (gpAlarmbit->bit_OVER_V == 0)
				addAlarm(OUT_V, 0, HIGH_);
			gpAlarmbit->bit_OVER_V = 1;

			AlarmVolitage = 2;
		}
		else
		{
			if (gpAlarmbit->bit_OVER_V == 1)
				minusAlarm(OUT_V, 0, HIGH_);
			gpAlarmbit->bit_OVER_V = 0;
		}
	}
	//

	if (ExistModuleType == 1)
	{ // 三相交流输入告警

		acAlarmV[0] = 0;
		acAlarmV[1] = 0;
		acAlarmV[2] = 0;
		acAlarmV[3] = 0;

		if (pgACmointor->st_Ua > gInOverVLimit) // A相过压
		{
			if (gpAlarmbit->bit_IN_OVER_VA == 0)
				addAlarm(IN_VA, 0, HIGH_);
			gpAlarmbit->bit_IN_OVER_VA = 1;
			acAlarmV[0] = 2;
		}
		else
		{
			if (gpAlarmbit->bit_IN_OVER_VA == 1)
				minusAlarm(IN_VA, 0, HIGH_);
			gpAlarmbit->bit_IN_OVER_VA = 0;
		}

		if (pgACmointor->st_Ia > gInOverILimit) // A相过流
		{
			if (gpAlarmbit->bit_IN_OVER_IA == 0)
				addAlarm(IN_IA, 0, HIGH_);
			gpAlarmbit->bit_IN_OVER_IA = 1;
		}
		else
		{
			if (gpAlarmbit->bit_IN_OVER_IA == 1)
				minusAlarm(IN_IA, 0, HIGH_);
			gpAlarmbit->bit_IN_OVER_IA = 0;
		}

		if (pgACmointor->st_Frq > gOverFLimit / 10) // 频率过高
		{
			if (gpAlarmbit->bit_OVER_FRQ == 0)
				addAlarm(FRQ, 0, HIGH_);
			gpAlarmbit->bit_OVER_FRQ = 1;
			acAlarmV[3] = 2;
		}
		else
		{
			if (gpAlarmbit->bit_OVER_FRQ == 1)

				minusAlarm(FRQ, 0, HIGH_);
			gpAlarmbit->bit_OVER_FRQ = 0;
			// acAlarmV[3]=0;
		}

		if (gSinglePhase == 0)
		{

			// 三相

			if (pgACmointor->st_Ub > gInOverVLimit) // B相过压
			{
				if (gpAlarmbit->bit_IN_OVER_VB == 0)
					addAlarm(IN_VB, 0, HIGH_);
				gpAlarmbit->bit_IN_OVER_VB = 1;
				acAlarmV[1] = 2;
			}
			else
			{
				if (gpAlarmbit->bit_IN_OVER_VB == 1)
					minusAlarm(IN_VB, 0, HIGH_);
				gpAlarmbit->bit_IN_OVER_VB = 0;
			}

			if (pgACmointor->st_Uc > gInOverVLimit) // C相过压
			{
				if (gpAlarmbit->bit_IN_OVER_VC == 0)
					addAlarm(IN_VC, 0, HIGH_);
				gpAlarmbit->bit_IN_OVER_VC = 1;
				acAlarmV[2] = 2;
			}
			else
			{
				if (gpAlarmbit->bit_IN_OVER_VC == 1)
					minusAlarm(IN_VC, 0, HIGH_);
				gpAlarmbit->bit_IN_OVER_VC = 0;
			}

			if (pgACmointor->st_Ib > gInOverILimit) // B相过流
			{
				if (gpAlarmbit->bit_IN_OVER_IB == 0)
					addAlarm(IN_IB, 0, HIGH_);
				gpAlarmbit->bit_IN_OVER_IB = 1;
			}
			else
			{
				if (gpAlarmbit->bit_IN_OVER_IB == 1)
					minusAlarm(IN_IB, 0, HIGH_);
				gpAlarmbit->bit_IN_OVER_IB = 0;
			}

			if (pgACmointor->st_Ic > gInOverILimit) // C相过流
			{
				if (gpAlarmbit->bit_IN_OVER_IC == 0)
					addAlarm(IN_IC, 0, HIGH_);
				gpAlarmbit->bit_IN_OVER_IC = 1;
			}
			else
			{
				if (gpAlarmbit->bit_IN_OVER_IC == 1)
					minusAlarm(IN_IC, 0, HIGH_);
				gpAlarmbit->bit_IN_OVER_IC = 0;
			}
			
			//三相电压过低 市电停电 模块返回低压告警
			if ( gAcFlag == 0 || gmoduleInputLowV == 7 )											    
			{
				// 三相交流停电状态
				if (ACstopflag == 0)
				{
					ACstopflag = 1;
					acAlarmV[7] = 0xE0; // 交流停电
					mod = 2;			// 电池供电
					addAlarm(ACINPUT, 0, STOP_SUPPLY);
				}


				// if(*((u16 *)&gpSysData[DCVOLTAGE])>goutPutOwrV)//输出欠压恢复
				{
					if (gpAlarmbit->bit_OWR_V2 == 1)
						minusAlarm(OUT_V, 0, LOW_VOLT);
					gpAlarmbit->bit_OWR_V2 = 0;
				}
				
				if (gpAlarmbit->bit_OWR_PHA == 1 && (rectPhase & 0x01) == 1)
				{
					if(ShutDownFlag == 0)
					{
						minusAlarm(OWR_PHA, 0, NO);		//写入告警记录
					}
					else
					{
						minusAlarm(OWR_PHA, 0, NO,1);   //不写入告警记录
					}
				}
				
				if (gpAlarmbit->bit_OWR_PHB == 1 && ((rectPhase >> 1) & 0x01) == 1)
				{
					if(ShutDownFlag == 0)
					{
						minusAlarm(OWR_PHB, 0, NO);
					}
					else
					{
						minusAlarm(OWR_PHB, 0, NO,1);
					}
				}
				
				if (gpAlarmbit->bit_OWR_PHC == 1 && ((rectPhase >> 2) & 0x01) == 1 )
				{
					if(ShutDownFlag == 0)
					{
						minusAlarm(OWR_PHC, 0, NO);
					}
					else
					{
						minusAlarm(OWR_PHC, 0, NO,1);
					}
				}
				
			}
			else
			{ // 三相交流非停电状态
				if (ACstopflag == 1)
				{
					ACstopflag = 0;
					minusAlarm(ACINPUT, 0, STOP_SUPPLY);
					acAlarmV[7] = 0;
					mod = 0;
				}


				if (*((u16 *)&gpSysData[DCVOLTAGE]) < goutPutOwrV) // 输出欠压
				{
					if (gpAlarmbit->bit_OWR_V2 == 0)
						addAlarm(OUT_V, 0, LOW_VOLT);
					gpAlarmbit->bit_OWR_V2 = 1;
					AlarmVolitage = 1;
				}
				else
				{
					if (gpAlarmbit->bit_OWR_V2 == 1)
						minusAlarm(OUT_V, 0, LOW_VOLT);
					gpAlarmbit->bit_OWR_V2 = 0;
				}
				
				//在有市电的情况下，才出缺相告警
				//有交流检测板且低压  无交流检测板且模块返回低压告警
				if (((pgACmointor->st_Ua < 5000) && ((gAcOnLineFlag == 1) || (usart3ConnetTimeOut == 1))) || // A相缺相
					((gAcOnLineFlag == 0) && (usart3ConnetTimeOut == 0) && (pgACmointor->st_Ua < 5000) && ShutDownFlag == 0  && (rectPhase & 0x01) == 1))
				{
					if (gpAlarmbit->bit_OWR_PHA == 0)
						addAlarm(OWR_PHA, 0, NO);
					gpAlarmbit->bit_OWR_PHA = 1;
					acAlarmV[0] = 3;
					
				}
				else
				{
					if (gpAlarmbit->bit_OWR_PHA == 1)
					{
						if(ShutDownFlag == 0)
						{
							minusAlarm(OWR_PHA, 0, NO);		//写入告警记录
						}
						else
						{
							minusAlarm(OWR_PHA, 0, NO,1);   //不写入告警记录
						}
					}
						
					gpAlarmbit->bit_OWR_PHA = 0;
				}

				if ((pgACmointor->st_Ua < gInOwrVLimit) && (gpAlarmbit->bit_OWR_PHA == 0) && (rectPhase & 0x01) == 1) // A相欠压//在对应相位不缺相时，才能产生欠压告警
				{
					if (gpAlarmbit->bit_IN_OWR_VA == 0)
						addAlarm(IN_VA, 0, LOW_);
					gpAlarmbit->bit_IN_OWR_VA = 1;
					acAlarmV[0] = 1;
					
				}
				else
				{
					if (gpAlarmbit->bit_IN_OWR_VA == 1 && (rectPhase & 0x01) == 1)
					{
						if(ShutDownFlag == 0)
						{
							minusAlarm(IN_VA, 0, LOW_);		//写入告警记录
						}
						else
						{
							minusAlarm(IN_VA, 0, NO,1);   //不写入告警记录
						}
					}
						
					gpAlarmbit->bit_IN_OWR_VA = 0;
				}

				if (((pgACmointor->st_Ub < 5000) && ((gAcOnLineFlag == 1) || (usart3ConnetTimeOut == 1))) || // B相缺相
					((gAcOnLineFlag == 0) && (usart3ConnetTimeOut == 0) && (pgACmointor->st_Ub < 5000) && ShutDownFlag == 0 && ((rectPhase >> 1) & 0x01) == 1))
				{
					if (gpAlarmbit->bit_OWR_PHB == 0 )
						addAlarm(OWR_PHB, 0, NO);
					gpAlarmbit->bit_OWR_PHB = 1;
					acAlarmV[1] = 3;
				}
				else
				{
					if (gpAlarmbit->bit_OWR_PHB == 1)
					{
						if(ShutDownFlag == 0)
						{
							minusAlarm(OWR_PHB, 0, NO);
						}
						else
						{
							minusAlarm(OWR_PHB, 0, NO,1);
						}
					}
						
					gpAlarmbit->bit_OWR_PHB = 0;
				}

				if ((pgACmointor->st_Ub < gInOwrVLimit) && (gpAlarmbit->bit_OWR_PHB == 0) && ((rectPhase>>1) & 0x01) == 1) // B相欠压，在对应相位不缺相时，才能产生欠压告警
				{
					if (gpAlarmbit->bit_IN_OWR_VB == 0)
						addAlarm(IN_VB, 0, LOW_);
					gpAlarmbit->bit_IN_OWR_VB = 1;
					acAlarmV[1] = 1;
				}
				else
				{
					if (gpAlarmbit->bit_IN_OWR_VB == 1)
					{
						if(ShutDownFlag == 0)
						{
							minusAlarm(IN_VB, 0, LOW_);
						}
						else
						{
							minusAlarm(IN_VB, 0, NO,1);
						}
					}
						
					gpAlarmbit->bit_IN_OWR_VB = 0;
				}

				if (((pgACmointor->st_Uc < 5000) && ((gAcOnLineFlag == 1) || (usart3ConnetTimeOut == 1))) || // C相缺相
					((gAcOnLineFlag == 0) && (usart3ConnetTimeOut == 0) && (pgACmointor->st_Uc < 5000) && ShutDownFlag == 0 && ((rectPhase >> 2) & 0x01) == 1))
				{

					if (gpAlarmbit->bit_OWR_PHC == 0)
						addAlarm(OWR_PHC, 0, NO);
					gpAlarmbit->bit_OWR_PHC = 1;
					acAlarmV[2] = 3;
				}
				else
				{
					if (gpAlarmbit->bit_OWR_PHC == 1)
					{
						if(ShutDownFlag == 0)
						{
							minusAlarm(OWR_PHC, 0, NO);
						}
						else
						{
							minusAlarm(OWR_PHC, 0, NO,1);
						}
					}
						
					gpAlarmbit->bit_OWR_PHC = 0;
				}

				if ((pgACmointor->st_Uc < gInOwrVLimit) && (gpAlarmbit->bit_OWR_PHC == 0) && ((rectPhase>>2) & 0x01) == 1) // C相欠压，在对应相位不缺相时，才能产生欠压告警
				{
					if (gpAlarmbit->bit_IN_OWR_VC == 0)
						addAlarm(IN_VC, 0, LOW_);
					gpAlarmbit->bit_IN_OWR_VC = 1;
					acAlarmV[2] = 1;
				}
				else
				{
					if (gpAlarmbit->bit_IN_OWR_VC == 1)
					{
						if(ShutDownFlag == 0)
						{
							minusAlarm(IN_VC, 0, LOW_);
						}
						else
						{
							minusAlarm(IN_VC, 0, NO,1);
						}
					}
						
					gpAlarmbit->bit_IN_OWR_VC = 0;
				}

//				if (pgACmointor->st_Frq < gOwrFLimit / 10) // 频率过低
//				{
//					if (gpAlarmbit->bit_OWR_FRQ == 0)

//						addAlarm(FRQ, 0, LOW_);
//					gpAlarmbit->bit_OWR_FRQ = 1;
//					acAlarmV[3] = 1;
//				}
//				else
//				{
//					if (gpAlarmbit->bit_OWR_FRQ == 1)

//						minusAlarm(FRQ, 0, LOW_);
//					gpAlarmbit->bit_OWR_FRQ = 0;
//					// acAlarmV[3]=0;
//				}
			}
		}
		else
		{

			// if(pgACmointor->st_Ua<5000)//A相缺相
			if ((gAcFlag == 0) || (gmoduleInputLowV == 1)) //(gmoduleInputLowV==1)
			{
				// 单相停电状态
				if (gpAlarmbit->bit_OWR_PHA == 0)
				{
					gpAlarmbit->bit_OWR_PHA = 1;
					acAlarmV[7] = 0xE0; // 交流停电
					mod = 2;			// 电池供电
					addAlarm(ACINPUT, 0, STOP_SUPPLY);
				}

				// if(*((u16 *)&gpSysData[DCVOLTAGE])>goutPutOwrV)//输出欠压恢复
				{
					if (gpAlarmbit->bit_OWR_V2 == 1)
						minusAlarm(OUT_V, 0, LOW_VOLT);
					gpAlarmbit->bit_OWR_V2 = 0;
				}
			}
			else
			{
				// 单相非停电状态

				if (*((u16 *)&gpSysData[DCVOLTAGE]) < goutPutOwrV) // 输出欠压
				{
					if (gpAlarmbit->bit_OWR_V2 == 0)
						addAlarm(OUT_V, 0, LOW_VOLT);
					gpAlarmbit->bit_OWR_V2 = 1;
					AlarmVolitage = 1;
				}
				else
				{
					if (gpAlarmbit->bit_OWR_V2 == 1)
						minusAlarm(OUT_V, 0, LOW_VOLT);
					gpAlarmbit->bit_OWR_V2 = 0;
				}

				if (pgACmointor->st_Ua < gInOwrVLimit) // A相欠压
				{
					if (gpAlarmbit->bit_IN_OWR_VA == 0)
						addAlarm(IN_VA, 0, LOW_);
					gpAlarmbit->bit_IN_OWR_VA = 1;
					acAlarmV[0] = 1;
				}
				else
				{
					if (gpAlarmbit->bit_IN_OWR_VA == 1)
						minusAlarm(IN_VA, 0, LOW_);
					gpAlarmbit->bit_IN_OWR_VA = 0;
				}

				if (gpAlarmbit->bit_OWR_PHA == 1)
				{
					gpAlarmbit->bit_OWR_PHA = 0;
					minusAlarm(ACINPUT, 0, STOP_SUPPLY);
					acAlarmV[7] = 0;
					mod = 0;
				}

				if (pgACmointor->st_Frq < gOwrFLimit / 10) // 频率过低
				{
					if (gpAlarmbit->bit_OWR_FRQ == 0)
						addAlarm(FRQ, 0, LOW_);
					gpAlarmbit->bit_OWR_FRQ = 1;
					acAlarmV[3] = 1;
				}
				else
				{
					if (gpAlarmbit->bit_OWR_FRQ == 1)
						minusAlarm(FRQ, 0, LOW_);
					gpAlarmbit->bit_OWR_FRQ = 0;
					// acAlarmV[3]=0;
				}
			}
		}
	}
	//

	if (ExistModuleType == 1)
	{ // 模块告警
		u8 *moduleAlarm = (u8 *)pModuledata->GetDataAddr(WRANNING);
		u8 *moduleph = (u8 *)pModuledata->GetDataAddr(PHASEPOSITION);
		u8 *moduleType = ((u8 *)pModuledata->GetDataAddr(MODULETYPE));
		u8 *moduleUnderVol = (u8 *)pModuledata->GetDataAddr(OUTPUTUNDERVOLTAGE);
		u8 *moduleOverVol = (u8 *)pModuledata->GetDataAddr(OUTPUTOVERVOLTAGE);
		u32 tmp = 1; // tmp的每一位用来对应同一告警下的不同模块 标志哪一个模块的告警

		if (ACstopflag == 0)
		{ // 只有不停电时、选择系统有模块模式才产生模块告警
			for (u8 i = 0; i < ModuleOnlineMessage[2]; i++)
			{

				if ((moduleph[i] % 3 == 0x01) && ((gmoduleInputLowV & 0x01) == 0x01))
				{
					tmp <<= 1;
					continue; // 跳过相应相位缺相的模块产生告警
				}

				if ((moduleph[i] % 3 == 0x02) && ((gmoduleInputLowV & 0x02) == 0x02))
				{
					tmp <<= 1;
					continue; // 跳过相应相位缺相的模块产生告警
				}

				if ((moduleph[i] % 3 == 0) && (moduleph[i] != 0) && ((gmoduleInputLowV & 0x04) == 0x04))
				{
					tmp <<= 1;
					continue; // 跳过相应相位缺相的模块产生告警
				}

				if (moduleAlarm[i] == 1) // 模块故障
				{
					if (moduleType[i] == ACDC)
					{
						if ((moduleBreakFlag & tmp) == 0)
							addAlarm(RECMODULE, i + 1, BROKEN);
						moduleBreakFlag |= tmp;
					}
					else if(moduleType[i] == DCDC)
					{
						if ((moduleBreakFlag & tmp) == 0)
							addAlarm(PHOMODULE, i + 1, BROKEN);
						moduleBreakFlag |= tmp;
					}
					else if(moduleType[i] == BATTDCDC)
					{
						if ((moduleBreakFlag & tmp) == 0)
						{
							for(u8 j_num=0;j_num<DCDC_NUM;j_num++)
							{
								if(DCbuf[j_num]==i)	//找到几号模块
								{
									addAlarm(DCDCMODULE, j_num + 1, BROKEN);
									moduleBreakFlag |= tmp;
									break;
								}
							}
						}
						
					}
				}
				else
				{
					if(moduleType[i] == ACDC)
					{
						if ((moduleBreakFlag & tmp) != 0)
							minusAlarm(RECMODULE, i + 1, BROKEN); // 模块故障恢复
						moduleBreakFlag &= ~tmp;
					}
					else if(moduleType[i] == DCDC)
					{
						if ((moduleBreakFlag & tmp) != 0)
							minusAlarm(PHOMODULE, i + 1, BROKEN); // 模块故障恢复
						moduleBreakFlag &= ~tmp;
					}
					else if(moduleType[i] == BATTDCDC)
					{
						if ((moduleBreakFlag & tmp) != 0)
						{
							for(u8 j_num=0;j_num<DCDC_NUM;j_num++)
							{
								if(DCbuf[j_num]==i)	//找到几号模块
								{
									minusAlarm(DCDCMODULE, j_num + 1, BROKEN); // 模块故障恢复
									moduleBreakFlag &= ~tmp;
									break;
								}
							}
						}
						
					}
				}

				if ((pModule->m_ModuleCommStatus & tmp) == 0) // 通信断开
				{
					if ((moduleCommBreakFlag & tmp) == 0)
					{	
						if(module_type[i] == ACDC)
						{
							addAlarm(RECMODULE, i + 1, COMM_BROKEN);
							moduleCommBreakFlag |= tmp;
						}
						else if(module_type[i] == DCDC)
						{
							addAlarm(PHOMODULE, i + 1, COMM_BROKEN);
							moduleCommBreakFlag |= tmp;
						}
						else if(module_type[i] == BATTDCDC)
						{
							for(u8 j_num=0;j_num<DCDC_NUM;j_num++)
							{
								if(DCbuf[j_num]==i)	//找到几号模块
								{
									addAlarm(DCDCMODULE, j_num + 1, COMM_BROKEN);
									moduleCommBreakFlag |= tmp;
									break;
								}
							}
							
						}
					}
				}
				else // 通信连接上
				{
					module_type[i] = moduleType[i];
					if ((moduleCommBreakFlag & tmp) != 0)
					{
						if (moduleType[i] == ACDC)
						{
							minusAlarm(RECMODULE, i + 1, COMM_BROKEN); // 通信故障恢复
							module_type[i] = ACDC;
							moduleCommBreakFlag &= ~tmp;
						}
						else if(moduleType[i] == DCDC)
						{
							minusAlarm(PHOMODULE, i + 1, COMM_BROKEN); // 通信故障恢复
							module_type[i] = DCDC;
							moduleCommBreakFlag &= ~tmp;
						}
						else if(moduleType[i] == BATTDCDC)
						{
							for(u8 j_num=0;j_num<DCDC_NUM;j_num++)
							{
								if(DCbuf[j_num]==i)	//找到几号模块
								{
									minusAlarm(DCDCMODULE, j_num + 1, COMM_BROKEN); // 通信故障恢复
									module_type[i] = BATTDCDC;
									moduleCommBreakFlag &= ~tmp;
								}
							}
						}
						
					}
				}
				tmp <<= 1;
			}
		}
	}

	u32 dcdc_tmp = 1;
	//DCDC模块告警
	{
		for (u8 i = 0; i < pModule->m_batdcCount; i++) // 在获取模块数中找到双向DCDC
		{
			if (gu32_DCDCstatu[i] & dcdc_tmp) // 断路器跳匝
			{
				if(!(DcdcAlarmFlag[i] & dcdc_tmp))
				{
					addAlarm(RELAY, i+1, BREAK);
					DcdcAlarmFlag[i] |= dcdc_tmp;
				}
			}
			else
			{
				if(DcdcAlarmFlag[i] & dcdc_tmp)
				{
					minusAlarm(RELAY, i+1, BREAK);
					DcdcAlarmFlag[i] &= ~dcdc_tmp;
				}
			}
			if ((gu32_DCDCstatu[i] >> 1) & dcdc_tmp) // 母线过压
			{
				if(!((DcdcAlarmFlag[i] >> 1) & dcdc_tmp))
				{
					addAlarm(BUS_SIDE, i+1, HIGH_VOLT);
					DcdcAlarmFlag[i] |= (dcdc_tmp << 1);
				}
			}
			else
			{
				if((DcdcAlarmFlag[i] >> 1) & dcdc_tmp)
				{
					minusAlarm(BUS_SIDE, i+1, HIGH_VOLT);
					DcdcAlarmFlag[i] &= ~(dcdc_tmp << 1);
				}
				
			}
			
			if (gu32_DCDCstatu[i] >> 2 & dcdc_tmp) // 母线欠压
			{
				if(!((DcdcAlarmFlag[i] >> 2) & dcdc_tmp))
				{
					addAlarm(BUS_SIDE, i+1, LOW_VOLT);
					DcdcAlarmFlag[i] |= dcdc_tmp << 2;
				}
				
			}
			else
			{
				if((DcdcAlarmFlag[i] >> 2) & dcdc_tmp)
				{
					minusAlarm(BUS_SIDE, i+1, LOW_VOLT);
					DcdcAlarmFlag[i] &= ~(dcdc_tmp << 2);
				}
				
			}

			if ((gu32_DCDCstatu[i] >> 3) & dcdc_tmp) // 电池过压
			{
				if(!((DcdcAlarmFlag[i] >> 3) & dcdc_tmp))
				{
					addAlarm(BATTERY_REVERSE, i+1, HIGH_VOLT);
					DcdcAlarmFlag[i] |= dcdc_tmp << 3;
				}
			}
			else
			{
				if((DcdcAlarmFlag[i] >> 3) & dcdc_tmp)
				{
					minusAlarm(BATTERY_REVERSE, i+1, HIGH_VOLT);
					DcdcAlarmFlag[i] &= ~(dcdc_tmp << 3);
				}
				
			}
			
			if (gu32_DCDCstatu[i] >> 4 & dcdc_tmp) // 电池欠压
			{
				if(!((DcdcAlarmFlag[i] >> 4) & dcdc_tmp))
				{
					addAlarm(BATTERY_REVERSE, i+1, LOW_VOLT);
					DcdcAlarmFlag[i] |= dcdc_tmp << 4;
				}
			}
			else
			{
				if((DcdcAlarmFlag[i] >> 4) & dcdc_tmp)
				{
					minusAlarm(BATTERY_REVERSE, i+1, LOW_VOLT);
					DcdcAlarmFlag[i] &= ~(dcdc_tmp << 4);
				}
			}

			if (gu32_DCDCstatu[i] >> 5 & 0x00000003) // 风扇故障
			{
				if(!((DcdcAlarmFlag[i] >> 5) & dcdc_tmp))
				{
					addAlarm(MODULE_FAN, i+1, BROKEN);
					DcdcAlarmFlag[i] |= dcdc_tmp << 5;
				}
				
			}
			else
			{
				if((DcdcAlarmFlag[i] >> 5) & dcdc_tmp)
				{
					minusAlarm(MODULE_FAN, i+1, BROKEN);
					DcdcAlarmFlag[i] &= ~(dcdc_tmp << 5);
				}
				
			}

			if ((gu32_DCDCstatu[i] >> 7) & 0x0000000B) // 温度异常
			{
				if(!((DcdcAlarmFlag[i] >> 7) & dcdc_tmp))
				{
					addAlarm(MODULE_TEMP, i+1, UNNOMAL);
					DcdcAlarmFlag[i] |= dcdc_tmp << 7;
				}
				
			}
			else
			{
				if((DcdcAlarmFlag[i] >> 7) & dcdc_tmp)
				{
					minusAlarm(MODULE_TEMP, i+1, UNNOMAL);
					DcdcAlarmFlag[i] &= ~(dcdc_tmp << 7);
				}
				
			}

			if (gu32_DCDCstatu[i] >> 9 & dcdc_tmp) // 电池反接告警
			{
				if(!((DcdcAlarmFlag[i] >> 9) & dcdc_tmp))
				{
					addAlarm(BATTERY_REVERSE, i+1, UNNOMAL);
					DcdcAlarmFlag[i] |= dcdc_tmp << 9;
				}
			}
			else
			{
				if((DcdcAlarmFlag[i] >> 9) & dcdc_tmp)
				{
					minusAlarm(BATTERY_REVERSE, i+1, UNNOMAL);
					DcdcAlarmFlag[i] &= ~(dcdc_tmp << 9);
				}
			}

			if ((gu32_DCDCstatu[i] >> 12) & dcdc_tmp) // DC-E2 故障
			{
				if(!((DcdcAlarmFlag[i] >> 12) & dcdc_tmp))
				{
					addAlarm(DC_E2, i+1, BROKEN);
					DcdcAlarmFlag[i] |= dcdc_tmp << 12;
				}
			}
			else
			{
				if((DcdcAlarmFlag[i] >> 12) & dcdc_tmp)
				{
					minusAlarm(DC_E2, i+1, BROKEN);
					DcdcAlarmFlag[i] &= ~(dcdc_tmp << 12);
				}
			}

			if ((gu32_DCDCstatu[i] >> 15) & dcdc_tmp) // 均流故障
			{
				if(!((DcdcAlarmFlag[i] >> 15) & dcdc_tmp))
				{
					addAlarm(FLOW_EQUAL, i+1, BROKEN);
					DcdcAlarmFlag[i] |= dcdc_tmp << 15;
				}
			}
			else
			{
				if((DcdcAlarmFlag[i] >> 15) & dcdc_tmp)
				{
					minusAlarm(FLOW_EQUAL, i+1, BROKEN);
					DcdcAlarmFlag[i] &= ~(dcdc_tmp << 15);
				}
			}

			// if (((gu32_DCDCstatu[i] >> 12) & 0x03) == 2) // 关机
			// {
			// 	addAlarm(DCDCMODULE, i+1, MODULE_OFF);
			// }
			// else
			// {
			// 	minusAlarm(DCDCMODULE, i+1, MODULE_OFF);
			// }
			// if (((gu32_DCDCstatu[i] >> 12) & 0x03) == 2) // 关机
			// {
			// 	addAlarm(DCDCMODULE, i+1, MODULE_OFF);
			// }
			// else
			// {
			// 	minusAlarm(DCDCMODULE, i+1, MODULE_OFF);
			// }

			if ((gu32_DCDCstatu[i] >> 19) & dcdc_tmp) // 电池过流
			{
				if(!((DcdcAlarmFlag[i] >> 19) & dcdc_tmp))
				{
					addAlarm(BATTERY_SIDE, i+1, OVERCUR);
					DcdcAlarmFlag[i] |= dcdc_tmp << 19;
				}
			}
			else
			{
				if((DcdcAlarmFlag[i] >> 19) & dcdc_tmp)
				{
					minusAlarm(BATTERY_SIDE, i+1, OVERCUR);
					DcdcAlarmFlag[i] &= ~(dcdc_tmp << 19);
				}
			}

			if((gu32_DCDCstatu[i] >> 20) & dcdc_tmp) // 母线过流
			{
				if(!((DcdcAlarmFlag[i] >> 20) & dcdc_tmp))
				{
					addAlarm(BUS_SIDE, i+1, OVERCUR);
					DcdcAlarmFlag[i] |= dcdc_tmp << 20;
				}
			}
			else
			{
				if((DcdcAlarmFlag[i] >> 20) & dcdc_tmp)
				{
					minusAlarm(BUS_SIDE, i+1, OVERCUR);
					DcdcAlarmFlag[i] &= ~(dcdc_tmp << 20);
				}
			}

			if ((gu32_DCDCstatu[i] >> 21) & dcdc_tmp) // 电池短路
			{
				if(!((DcdcAlarmFlag[i] >> 21) & dcdc_tmp))
				{
					addAlarm(BATTERY_SIDE, i+1, SHORT_CIRCUIT);
					DcdcAlarmFlag[i] |= dcdc_tmp << 21;
				}
			}
			else
			{
				if((DcdcAlarmFlag[i] >> 21) & dcdc_tmp)
				{
					minusAlarm(BATTERY_SIDE, i+1, SHORT_CIRCUIT);
					DcdcAlarmFlag[i] &= ~(dcdc_tmp << 21);
				}
			}

			if ((gu32_DCDCstatu[i] >> 22) & dcdc_tmp) //母线短路
			{
				if(!((DcdcAlarmFlag[i] >> 22) & dcdc_tmp))
				{
					addAlarm(BUS_SIDE, i+1, SHORT_CIRCUIT);
					DcdcAlarmFlag[i] |= dcdc_tmp << 22;
				}
			}
			else
			{
				if((DcdcAlarmFlag[i] >> 22) & dcdc_tmp)
				{
					minusAlarm(BUS_SIDE, i+1, SHORT_CIRCUIT);
					DcdcAlarmFlag[i] &= ~(dcdc_tmp << 22);
				}
			}

			if((gu32_DCDCstatu[i] >> 29) & dcdc_tmp) //风扇故障
			{
				if(!((DcdcAlarmFlag[i] >> 29) & dcdc_tmp))
				{
					addAlarm(MODULE_FAN, i+1, BROKEN);
					DcdcAlarmFlag[i] |= dcdc_tmp << 29;
				}
			}
			else
			{
				if((DcdcAlarmFlag[i] >> 29) & dcdc_tmp)
				{
					minusAlarm(MODULE_FAN, i+1, BROKEN);
					DcdcAlarmFlag[i] &= ~(dcdc_tmp << 29);
				}
			}
		}
	}


//	{ // 电池下电及告警

//		if (gbattDownMod == 1)
//		{
//			if (*((u16 *)&gpSysData[DCVOLTAGE]) < gdownV)
//			{

//				downflag = 0x80;
//				if (gpAlarmbit->bit_BATTDOWN_ALARM == 0)
//				{
//					addAlarm(BATTDOWN_ALARM, 0, NO);
//					gpAlarmbit->bit_BATTDOWN_ALARM = 1;
//					// gsecondtimer2=0;
//				}
//				if (gbattDownDelay == 0)
//					pgh52c0->m_do._doBit.output2 = 1; // DO b2对于应OC11 电池下电
//			}
//			else
//			{
//				if (*((u16 *)&gpSysData[DCVOLTAGE]) > (recoverbat))
//				{
//					pgh52c0->m_do._doBit.output2 = 0; // DO对于应DO11
//					downflag = 0;

//					if (gpAlarmbit->bit_BATTDOWN_ALARM == 1)
//					{
//						minusAlarm(BATTDOWN_ALARM, 0, NO);
//						gbattDownDelay = 30;
//					}
//					gpAlarmbit->bit_BATTDOWN_ALARM = 0;
//				}
//			}
//		}
//		else if (gbattDownMod == 2)
//		{
//			if (gbattDownCount == 0)
//			{
//				pgh52c0->m_do._doBit.output2 = 1; // DO b2对于应DO11 电池下电
//				downflag = 0x80;
//				if (gpAlarmbit->bit_BATTDOWN_ALARM == 0)
//					addAlarm(BATTDOWN_ALARM, 0, NO);
//				gpAlarmbit->bit_BATTDOWN_ALARM = 1;
//			}
//			else
//			{
//				pgh52c0->m_do._doBit.output2 = 0; // DO b2对于应DO11
//				downflag = 0;
//				if (gpAlarmbit->bit_BATTDOWN_ALARM == 1)
//					minusAlarm(BATTDOWN_ALARM, 0, NO);
//				gpAlarmbit->bit_BATTDOWN_ALARM = 0;
//			}
//		}
//		else
//		{
//			pgh52c0->m_do._doBit.output2 = 0; // DO b2对于应DO10
//			downflag = 0;

//			if (gpAlarmbit->bit_BATTDOWN_ALARM == 1)
//				minusAlarm(BATTDOWN_ALARM, 0, NO);
//			gpAlarmbit->bit_BATTDOWN_ALARM = 0;
//		}

//		// 电池供电故障
//		if (ghadbattflag == 0)
//		{
//			if (battbreak == 0)
//			{
//				addAlarm(BATTSUPPLY_ALARM, 0, BROKEN);
//				battbreak = 1;
//			}
//		}
//		else
//		{
//			if (battbreak == 1)
//			{
//				minusAlarm(BATTSUPPLY_ALARM, 0, BROKEN);
//				battbreak = 0;
//			}
//		}
//	}

	// { // 锂电告警 qpz
	// 	Process_BMS_AlarmAndProtection();
	// }

	// if ((gWarnbit & 0x007fffE0) != 0) // 检查输入告警
	// 	outAlarm[0] = 1;
	// else
	// 	outAlarm[0] = 0;

	// if ((gWarnbit & 0x00000017) != 0) // 检查输出告警
	// 	outAlarm[1] = 1;
	// else
	// 	outAlarm[1] = 0;

	// if (((moduleBreakFlag & romveModuleMasklist) | (moduleCommBreakFlag & romveModuleMasklist)) != 0) // 模块告警
	// {
	// 	outAlarm[2] = 1;
	// }
	// else
	// {
	// 	outAlarm[2] = 0;
	// }

	// if ((gWarnbit & 0xE0000000) != 0) // 熔丝告警
	// 	outAlarm[3] = 1;
	// else
	// 	outAlarm[3] = 0;

	// if ((gWarnbit & 0x0f800000) != 0) // 环境
	// 	outAlarm[4] = 1;
	// else
	// 	outAlarm[4] = 0;

	// if ((outAlarm[0] + outAlarm[1] + outAlarm[2] + outAlarm[3] + outAlarm[4]) > 0) // 共公告警
	// {
	// 	outAlarm[5] = 1;
	// }
	// else
	// {
	// 	outAlarm[5] = 0;
	// }
	// if (locdDownFlag != 0) // 负载下电
	// {
	// 	outAlarm[10] = 1;
	// }
	// else
	// {
	// 	outAlarm[10] = 0;
	// }
	// if ((gWarnbit & 0x00000008) != 0) // 电池下电
	// {
	// 	outAlarm[11] = 1;
	// }
	// else
	// {
	// 	outAlarm[11] = 0;
	// }

	for (u8 i = 0; i < 9; i++)
	{
		if (gInPutAlarm[i].st_behavior > 0)
		{
			if (outAlarm[gInPutAlarm[i].st_behavior - 1] != 0)
			{
				// 动作继电器
				pgh52c0->setdo(13 - i); // output13对应于实际硬件的 端口1     output8 对应于实际硬件的 端口5
			}
			else
			{
				// 关闭继电器
				pgh52c0->clrdo(13 - i);
			}
		}
		else
		{
			// 关闭继电器
			pgh52c0->clrdo(13 - i);
		}
	}
}

void BeeAndLed(void)
{
	u8 BmsWarnFlag = 0, OtherWarnFlag = 0;

	// 原有实时告警
	if ((gWarnbit != *((u32 *)&pwarnRecored[0])) || ((moduleBreakFlag & romveModuleMasklist) != *((u32 *)&pwarnRecored[4])) ||
		((moduleCommBreakFlag & romveModuleMasklist) != *((u32 *)&pwarnRecored[8])) ||
		(gDiInPutFlag != *((u16 *)&pwarnRecored[12])) ||
		(ACstopflag != pwarnRecored[14]) ||
		(locdDownFlag != pwarnRecored[15]) ||
		(battbreak != pwarnRecored[16]))
	{

		// LiBWarnFlag锂电实时告警新添
		if ((gWarnbit != 0) || (LiBWarnFlag != 0) || (LiBatcomm != 0) || ((moduleBreakFlag & romveModuleMasklist) != 0) ||
			((moduleCommBreakFlag & romveModuleMasklist) != 0) ||
			(gDiInPutFlag != 0) ||
			(ACstopflag != 0) ||
			(locdDownFlag != 0) ||
			(battbreak != 0))

		{
			OtherWarnFlag = 1;
		}
		else
		{
			OtherWarnFlag = 0;
		}

		*((u32 *)&pwarnRecored[0]) = gWarnbit;
		*((u32 *)&pwarnRecored[4]) = (moduleBreakFlag & romveModuleMasklist);
		*((u32 *)&pwarnRecored[8]) = (moduleCommBreakFlag & romveModuleMasklist);
		*((u16 *)&pwarnRecored[12]) = gDiInPutFlag;

		pwarnRecored[14] = ACstopflag;
		pwarnRecored[15] = locdDownFlag;
		pwarnRecored[16] = battbreak;
	}
	/*
	 AlarmAndProtectionFlag[i].bms_warnType1.warn1.NTC_Break!=0
			||AlarmAndProtectionFlag[i].bms_warnType1.warn1.ADC_Break!=0
		  ||AlarmAndProtectionFlag[i].bms_warnType1.warn1.BatterReserveConnect!=0
		  ||AlarmAndProtectionFlag[i].bms_warnType1.warn1.MonoLowVolFault!=0
			||AlarmAndProtectionFlag[i].bms_warnType1.warn1.VolSamplingBreak!=0
		  ||AlarmAndProtectionFlag[i].bms_warnType1.warn1.VolSamplingEleBreak!=0


		||AlarmAndProtectionFlag[i].bms_warnType2.warn2_value!=0
			||AlarmAndProtectionFlag[i].bms_warnType3.warn3_value!=0
		  ||AlarmAndProtectionFlag[i].bms_warnType4.warn4_value!=0
			||AlarmAndProtectionFlag[i].bms_warnType5.warn5_value!=0
	*/

	// 锂电BMS告警
	if (LiBMSWarnNums > 0)
	{
		BmsWarnFlag = 1; // 当出现有告警时就亮
	}
	else
	{
		BmsWarnFlag = 0;
	}

	// 控制告警红灯
	if (BmsWarnFlag == 1 || OtherWarnFlag == 1)
	{
		ctrl_bee = 3; // 鸣叫
	}
	else
	{
		ctrl_bee = 0;
	}

	ledFlash(ctrl_bee);
}

#include "Staggeredpeak.h"

extern u8 cur_s; // 当前所处的小时段
extern u8 cur_b; // 当前所处的大时段
extern s32 RealTimeBatcur;
extern u32 totalBreamin;
u8 Speakenable;
u8 keepstagflag=0xFF;
// SpeakFlag ACRunMode=RUNNULL;

/*****************************************
//将具体日期转为日计数（1~366）
//mon取1~12
//day取1~31
*******************************************/
s16 DateToYearday(u8 mon, u8 day)
{

	if (mon < 1 || mon > 12)
		return -1;
	// if(day<1||day>31) return -1;
	s16 sday = 0;

	for (u8 i = 0; i < mon - 1; i++) // 从1月加到当前月
	{
		sday += mon_table[i];
		if (Is_Leap_Year(gTimer.year) && i == 1) // 润年国加1日
		{
			sday += 1;
		}
	}
	sday += day; // 加日
	return sday;
}
/******************************************
将一个中的某一天变为其体日期
yday 1~366
pdata 用来存月日的指针
rtu 1 交换日月的存储位置 0不交换
返回 -1 输入参数不在范围内（1~366）,1正确
******************************************/
s8 YeardayToDate(u16 yday, u8 *pdate, u8 rtu)
{
	s8 result;
	pdate[0] = 0;
	if ((yday > 366) || (yday == 0)) // 返回前一年最后一天
	{
		pdate[0] = 12;
		pdate[1] = 31;
		result = -1;
	}
	else
	{
		yday--;
		while (yday >= 28) // 超过了一个月
		{
			if (Is_Leap_Year(gTimer.year) && pdate[0] == 1) // 当年是不是闰年/2月份
			{
				if (yday >= 29)
					yday -= 29; // 闰年的秒钟数
				else
					break;
			}
			else
			{
				if (yday >= mon_table[pdate[0]])
					yday -= mon_table[pdate[0]]; // 平年
				else
					break;
			}
			pdate[0]++;
		}
		pdate[0]++;
		pdate[1] = yday + 1;
	}
	if (rtu == 1) // 将月日储存位置对调
	{
		u8 tmp = pdate[0];
		pdate[0] = pdate[1];
		pdate[1] = tmp;
	}
	result = 1;
	return result;
}

s8 GetTimeInMin(u16 min, u8 *ptime, u8 rtu)
{
	s8 result;
	if (min > 1440) // 若输入参数少于0，则指向前一天的最后一分
	{
		ptime[0] = 23;
		ptime[1] = 59;
		result = -1;
	}
	else
	{
		ptime[0] = min / 60;
		ptime[1] = min % 60;
		result = 1;
	}

	if (rtu == 1) // 将时分储存位置对调
	{
		u8 tmp = ptime[0];
		ptime[0] = ptime[1];
		ptime[1] = tmp;
	}
	result = 1;
	return result;
}

/**********************************************
检查错峰，存在未设满情况强制铺满
btime 大时段
type 1:检查日期 2：检查时间
************************************************/
void checkTimetable(u8 btime, u8 type)
{
	s16 bf_time = 0, af_time = 0;
	//	if(type == CHECK_DATE)
	//	{
	//		//当出现时段未设满，强制将后续时段设满。(防止最后一天没有固定的错峰模式与状态)
	//		for(u8 i = 0;i<4;i++)
	//		{
	//			bf_day = gsPeakTimeInteval[i].st_yday;		//前一个日期
	//			af_day = gsPeakTimeInteval[i+1].st_yday;	//后一个日期
	//			if(bf_day > af_day)
	//			{
	//				gsPeakTimeInteval[i+1].st_yday = gsPeakTimeInteval[i].st_yday;
	//			}
	//		}
	//	}
	//	else
	if (type == CHECK_TIME)
	{
		// 当出现时段未设满，强制将后续时段设满。(防止最后一分钟没有固定的错峰模式与状态)
		for (u8 i = 1; i < 11; i++) // i 对应时段
		{
			bf_time = gsPeakTimeInteval[btime].st_time[i];	   // 前一个时间
			af_time = gsPeakTimeInteval[btime].st_time[i + 1]; // 后一个时间
			if (bf_time > af_time)							   // 后设置的时间小于前面设置的时间，那么改成后一个小时段时间跟前一个相等
			{
				gsPeakTimeInteval[btime].st_time[i + 1] = gsPeakTimeInteval[btime].st_time[i];
				gsPeakTimeInteval[btime].st_tyclr[11].st_clr = gsPeakTimeInteval[btime].st_tyclr[i - 1].st_clr;	  // 设置系数  前一个正常数据
				gsPeakTimeInteval[btime].st_tyclr[11].st_type = gsPeakTimeInteval[btime].st_tyclr[i - 1].st_type; // 设置充放模式  前一个正常数据
			}
		}
	}
	else if (type == CHECK_TYPE)
	{
		for (u8 i = 1; i < 11; i++)
		{
			bf_time = gsPeakTimeInteval[btime].st_time[i];	   // 前一个时间
			af_time = gsPeakTimeInteval[btime].st_time[i + 1]; // 后一个时间

			if (bf_time == af_time) // 前后时间相等
			{
				SetSpeakFlag(btime, 11, (SpeakFlag)GetSpeakFlag(btime, i - 1));									  // 设置错峰
				gsPeakTimeInteval[btime].st_tyclr[11].st_clr = gsPeakTimeInteval[btime].st_tyclr[i - 1].st_clr;	  // 设置系数
				gsPeakTimeInteval[btime].st_tyclr[11].st_type = gsPeakTimeInteval[btime].st_tyclr[i - 1].st_type; // 设置充放模式
				return;
			}
			else
			{
				continue;
			}
		}
	}
}

/**********************************************
错峰大时段日期设置
//设置时段日期
mon取1~12
day取1~31
返回，成功返回1，失败返回-1(新设置日期少于前一个日期,或日期错误)
************************************************/
s8 SetSPeakData(u8 n, u8 mon, u8 day)
{
	s16 tmp = 0;

	tmp = DateToYearday(mon, day);
	if (tmp <= 0)
		return -1;
	if (n > 0) // 从第二个日期开始，要与前一个日期比较。
	{
		if (gsPeakTimeInteval[n - 1].st_yday == tmp) // 新设置日期小于前一个日期,或日期错误
		{

			return -1; // 返回错误标志
		}
	}
	gsPeakTimeInteval[n].st_yday = tmp; // 设错误，恢复之前
	return 1;
}

/**********************************************
错峰大时段日期设置
//设置时段日期
mon取1~12
day取1~31
返回，成功返回1，失败返回-1(新设置日期少于前一个日期,或日期错误)
************************************************/
// s8 SetSPeakData(u8 n,u8 mon,u8 day)
//{  s16 tmp=0,bf_day = 0,af_day = 0;
//
//	  tmp= DateToYearday(mon ,day);
//	if(tmp<=0) return -1;
//	if(n>0)//从第二个日期开始，要与前一个日期比较。
//	{
//		if(gsPeakTimeInteval[n-1].st_yday>=tmp)//新设置日期小于前一个日期,或日期错误
//		{
//
//			return -1;//返回错误标志
//		}
//	}
//	gsPeakTimeInteval[n].st_yday=tmp;//设错误，恢复之前
//
////	//当出现时段未设满，强制将后续时段设满。(防止最后一天没有固定的错峰模式与状态)
////	for(u8 i = 0;i<4;i++)
////	{
////		bf_day = gsPeakTimeInteval[i].st_yday;		//前一个时间
////		af_day = gsPeakTimeInteval[i+1].st_yday;	//后一个时间
////		if(bf_day > af_day)
////		{
////			gsPeakTimeInteval[i+1].st_yday = gsPeakTimeInteval[i].st_yday;
////		}
////	}
//	return 1;
//
//}

/*********************************************
错峰小时段设置
n：大时段 取0~4
m：小时段 取0~11
hour：小时 0~24
min:分钟   0~59
返回：-1 设置无效 ，1设置正确
**********************************************/

s8 SetIimeInteval(u8 n, u8 m, u8 hour, u8 min)
{
	u16 tmp;
	//	s16 af_time=0,bf_time=0;
	if (hour > 24)
		return -1;
	if (min > 59)
		return -1;
	if (n > 4 || m >= 11)
		return -1;

	if (hour == 24)
		min = 0;
	tmp = hour * 60 + min;
	if (m > 0) // 从第二个日期开始，要与前一个日期比较。
	{
		if (gsPeakTimeInteval[n].st_time[m - 1] >= tmp) // 新设置时间(m)小于前一个时间（m-1）
		{

			return -1; // 返回错误标志
		}
	}

	gsPeakTimeInteval[n].st_time[m + 1] = tmp; // 当前设置时间为后一个的开始
	//			//当出现时段未设满，强制将后续时段设满。(防止最后一分钟没有固定的错峰模式与状态)
	//			for(u8 i = 0;i<11;i++)
	//			{
	//				bf_time = gsPeakTimeInteval[n].st_time[i];		//前一个时间
	//				af_time = gsPeakTimeInteval[n].st_time[i+1];	//后一个时间
	//				if(bf_time > af_time)
	//				{
	//					gsPeakTimeInteval[n].st_time[i+1] = gsPeakTimeInteval[n].st_time[i];
	//				}
	//			}
	return 1;
}

/*********************************************
错峰小时段设置
n：大时段 取0~4
m：小时段 取0~11
hour：小时 0~24
min:分钟   0~59 不进行前后数据大小验证
返回：-1 设置无效 ，1设置正确
**********************************************/

s8 SetIimeIntevalEx(u8 n, u8 m, u8 hour, u8 min)
{
	u16 tmp;
	if (hour > 24)
		return -1;
	if (min > 59)
		return -1;
	if (n > 4 || m > 11)
		return -1;

	if (hour == 24)
		min = 0;
	tmp = hour * 60 + min;
	gsPeakTimeInteval[n].st_time[m] = tmp;
	return 1;
}

/*********************************************
错峰状态设置
n：大时段 取0~4
m：小时段 取0~11
flag:错峰状态设置 类型为SpeakFlag
返回：无
**********************************************/

void SetSpeakFlag(u8 n, u8 m, SpeakFlag flag)
{
	u8 tmp = 0;

	if (m > 11)
		return;

	u8 *pSPeakFlag = (u8 *)(&gSpeakFlag[6 * n]); // 取得目标时间段（n）的首条记录地址
	tmp = pSPeakFlag[m / 2];					 // 查找时间分段m记录位置，（注一个位置储存两个时间分段的记录）
	tmp &= (~(0x0F << ((m % 2) * 4)));			 // 将对应目位清零
	tmp |= (flag << ((m % 2) * 4));				 // 将数据写入目标分段位置（一个节中，用4bit存一个分段记录）
	pSPeakFlag[m / 2] = tmp;					 // 回写相关记录
}

/*********************************************
错峰状态获取
n：大时段 取0~4
m：小时段 取0~11
返回：大小时段下所对应的错峰状态
**********************************************/
SpeakFlag GetSpeakFlag(u8 n, u8 m)
{
	u8 tmp = 0;
	u8 *pSPeakFlag = (u8 *)(&gSpeakFlag[6 * n]); // 取得目标时间段（n）的首条记录地址
	tmp = pSPeakFlag[m / 2];					 // 查找时间分段m记录位置，（注一个位置储存两个时间分段的记录）

	return (SpeakFlag)((tmp >> ((m % 2) * 4)) & 0x0F); // 读出目标分段位置记录（一个节中，用4bit存一个分段记录）
}
/*********************************************
错峰状态获取
n：大时段 取0~4
返回当前时间所在大时段下的错峰状态
**********************************************/
SpeakFlag FindOnSolt(u8 n)
{
	u16 cu_min;
	cu_min = gTimer.hour * 60 + gTimer.min;
	if ((cu_min >= gsPeakTimeInteval[n].st_time[0]) && (cu_min < gsPeakTimeInteval[n].st_time[1]))
	{
		cur_s = 0;
		return GetSpeakFlag(n, 0);
	}
	else if ((cu_min >= gsPeakTimeInteval[n].st_time[1]) && (cu_min < gsPeakTimeInteval[n].st_time[2]))
	{
		cur_s = 1;
		return GetSpeakFlag(n, 1);
	}
	else if ((cu_min >= gsPeakTimeInteval[n].st_time[2]) && (cu_min < gsPeakTimeInteval[n].st_time[3]))
	{
		cur_s = 2;
		return GetSpeakFlag(n, 2);
	}
	else if ((cu_min >= gsPeakTimeInteval[n].st_time[3]) && (cu_min < gsPeakTimeInteval[n].st_time[4]))
	{
		cur_s = 3;
		return GetSpeakFlag(n, 3);
	}
	else if ((cu_min >= gsPeakTimeInteval[n].st_time[4]) && (cu_min < gsPeakTimeInteval[n].st_time[5]))
	{
		cur_s = 4;
		return GetSpeakFlag(n, 4);
	}
	else if ((cu_min >= gsPeakTimeInteval[n].st_time[5]) && (cu_min < gsPeakTimeInteval[n].st_time[6]))
	{
		cur_s = 5;
		return GetSpeakFlag(n, 5);
	}
	else if ((cu_min >= gsPeakTimeInteval[n].st_time[6]) && (cu_min < gsPeakTimeInteval[n].st_time[7]))
	{
		cur_s = 6;
		return GetSpeakFlag(n, 6);
	}
	else if ((cu_min >= gsPeakTimeInteval[n].st_time[7]) && (cu_min < gsPeakTimeInteval[n].st_time[8]))
	{
		cur_s = 7;
		return GetSpeakFlag(n, 7);
	}
	else if ((cu_min >= gsPeakTimeInteval[n].st_time[8]) && (cu_min < gsPeakTimeInteval[n].st_time[9]))
	{
		cur_s = 8;
		return GetSpeakFlag(n, 8);
	}
	else if ((cu_min >= gsPeakTimeInteval[n].st_time[9]) && (cu_min < gsPeakTimeInteval[n].st_time[10]))
	{
		cur_s = 9;
		return GetSpeakFlag(n, 9);
	}
	else if ((cu_min >= gsPeakTimeInteval[n].st_time[10]) && (cu_min < gsPeakTimeInteval[n].st_time[11]))
	{
		cur_s = 10;
		return GetSpeakFlag(n, 10);
	}
	else if (((cu_min >= gsPeakTimeInteval[n].st_time[11]) && (cu_min <= 1439)) || (cu_min < gsPeakTimeInteval[n].st_time[0])) // 允许第一个时段不是从0：00开始
	{
		cur_s = 11;
		return GetSpeakFlag(n, 11);
	}
	return RUNNULL;
}

//获取电价高所需要的容量
void getPeakCapacity(u8 currLongPeriod,u8 currShortPeriod)
{
	u8 shortperiod=currShortPeriod+1;  //从下一个时段开始计算容量
	u8 CurrspeakMode=0;		//当前错峰模式
	u8 speakModetmp=0;		//该段错峰模式
	u16 TotalTime=0;		//总放电时间
	u32 ReqPower=0;			//所需电量 
	u32 ReaminAH=0;
	u32 Saferemain=0;//预留安全电量
	CurrspeakMode=GetSpeakFlag(currLongPeriod,currShortPeriod);//当前错峰模式
	
	
	
		for(u8 i=0;i<12;i++)
		{
			if(shortperiod>12)
			{
				shortperiod=0;
			}
			
			if( gsPeakTimeInteval[currLongPeriod].st_tyclr[shortperiod].st_type == 1) // 找到充电模式就截止
			{
				break;
			}
			//错峰模式
			speakModetmp=GetSpeakFlag(currLongPeriod,shortperiod);
			
			
			if(eleRate[speakModetmp]>eleRate[CurrspeakMode]  && gsPeakTimeInteval[currLongPeriod].st_tyclr[shortperiod].st_type==2)	//只找放电模式,并且电价比当前高的
			{
				//总放电时间
				TotalTime+= gsPeakTimeInteval[currLongPeriod].st_time[shortperiod+1]-gsPeakTimeInteval[currLongPeriod].st_time[shortperiod];
				
			}
			shortperiod++;
		}	
		Saferemain=gCoBattPara.Total_Bat_Cap * syspara_setting.SafeCap_Coe;  //放大1000倍
		ReaminAH=totalBreamin/100;//本身就是放大100倍 等于单位AH 放大1000倍
		ReqPower=((*(u16 *)&gpSysData[USER_CURR]) * 10 *(u32)TotalTime)/6;//放大1000倍  转换AH 放大1000倍
		
		
		
		
		if(ReaminAH-Saferemain<=ReqPower && battID[1]>0 && gCoBattPara.Total_Bat_Cap>0)//电池剩余容量-安全预留容量=可用容量<=电价高所需容量
		{
			SysCurState_para.cur_typeAndclr.st_type=3;
			//标记当前时段固定为3，除非切换模式
			keepstagflag=currShortPeriod;  // 
		}
		else 
		{
			if(currShortPeriod!=keepstagflag && keepstagflag!=0xFF)//切换下一个时段的时候 重置状态标志位
			{
				keepstagflag=0xFF;
			}
		
			if(keepstagflag==0xFF)
			{
				SysCurState_para.cur_typeAndclr.st_type = gsPeakTimeInteval[currLongPeriod].st_tyclr[currShortPeriod].st_type; // 当前充放模式
			}
		}
		
}
/***************************************************
主函数执行错锋逻辑
设置ACRunMode在不同时该的错峰状态
****************************************************/
extern u8 cur_b;
extern u8 cur_s;
extern u8 CLR_Now;
extern u8 char_error_flag;
extern SysCurState SysCurState_para;
extern u8 SafePowerFlag;
extern u8 AHUsedOutFlag;
extern u8 battID[3];
extern s8 Pho_ExcessPower_ChargeCur[32];
void SpeakOnTick(void)
{
	u8 hasPhoCharge_flag = 0, confirmFlag = 0;
	if (gWorkShiftMode == 0)
	{
		SysCurState_para.cur_typeAndclr.st_type = 1;
		SysCurState_para.cur_typeAndclr.st_clr = 0x0A;
		return;
	}

	
	for (u8 k = 0; k < battID[2]; k++)
	{
		if (Pho_ExcessPower_ChargeCur[k] != 0)
		{
			hasPhoCharge_flag = 1;
			break;
		}
	}
	u16 cu_day;

	cu_day = DateToYearday(gTimer.mon, gTimer.day);

	// 设置上要加限制两个时间节点不能相等

	// 第一段
	if ((gsPeakTimeInteval[0].st_yday > gsPeakTimeInteval[1].st_yday) && confirmFlag == 0) // 跨年
	{
		if (((cu_day >= gsPeakTimeInteval[0].st_yday) && ((cu_day <= 365) || (cu_day <= 366))) ||
			((cu_day < gsPeakTimeInteval[1].st_yday) && (cu_day >= 1)))
		{
			cur_b = 0;
			ACRunMode = FindOnSolt(0);
			confirmFlag = 1; // 置1表示有匹配的模式
		}
	}
	else
	{
		if ((cu_day >= gsPeakTimeInteval[0].st_yday) && (cu_day < gsPeakTimeInteval[1].st_yday) && confirmFlag == 0) // 第一时段间
		{
			cur_b = 0;
			ACRunMode = FindOnSolt(0);
			confirmFlag = 1;
		}
	}

	// 第二段
	if ((gsPeakTimeInteval[1].st_yday > gsPeakTimeInteval[2].st_yday) && confirmFlag == 0)
	{
		if (((cu_day >= gsPeakTimeInteval[1].st_yday) && ((cu_day <= 365) || (cu_day <= 366))) ||
			((cu_day < gsPeakTimeInteval[2].st_yday) && (cu_day >= 1)))
		{
			cur_b = 1;
			ACRunMode = FindOnSolt(1);
			confirmFlag = 1;
		}
	}
	else
	{
		if ((cu_day >= gsPeakTimeInteval[1].st_yday) && (cu_day < gsPeakTimeInteval[2].st_yday) && confirmFlag == 0) // 第一时段间
		{
			cur_b = 1;
			ACRunMode = FindOnSolt(1);
			confirmFlag = 1;
		}
	}

	// 第三段
	if ((gsPeakTimeInteval[2].st_yday > gsPeakTimeInteval[3].st_yday) && confirmFlag == 0)
	{
		if (((cu_day >= gsPeakTimeInteval[2].st_yday) && ((cu_day <= 365) || (cu_day <= 366))) ||
			((cu_day < gsPeakTimeInteval[3].st_yday) && (cu_day >= 1)))
		{
			cur_b = 2;
			ACRunMode = FindOnSolt(2);
			confirmFlag = 1;
		}
	}
	else
	{
		if ((cu_day >= gsPeakTimeInteval[2].st_yday) && (cu_day < gsPeakTimeInteval[3].st_yday) && confirmFlag == 0) // 第一时段间
		{
			cur_b = 2;
			ACRunMode = FindOnSolt(2);
			confirmFlag = 1;
		}
	}

	// 第四段
	if ((gsPeakTimeInteval[3].st_yday > gsPeakTimeInteval[4].st_yday) && confirmFlag == 0)
	{
		if (((cu_day >= gsPeakTimeInteval[3].st_yday) && ((cu_day <= 365) || (cu_day <= 366))) ||
			((cu_day < gsPeakTimeInteval[4].st_yday) && (cu_day >= 1)))
		{
			cur_b = 3;
			ACRunMode = FindOnSolt(3);
			confirmFlag = 1;
		}
	}
	else
	{
		if ((cu_day >= gsPeakTimeInteval[3].st_yday) && (cu_day < gsPeakTimeInteval[4].st_yday) && confirmFlag == 0) // 第一时段间
		{
			cur_b = 3;
			ACRunMode = FindOnSolt(3);
			confirmFlag = 1;
		}
	}

	// 第五段
	if ((((cu_day >= gsPeakTimeInteval[4].st_yday) && ((cu_day <= 365) || (cu_day <= 366))) || // 第五时段间
		 ((cu_day < gsPeakTimeInteval[0].st_yday) && (cu_day >= 1))) &&
		confirmFlag == 0)
	{
		cur_b = 4;
		ACRunMode = FindOnSolt(4);
		confirmFlag = 1;
	}

	// 其他情况
	if (confirmFlag == 0)
	{
		// 异常情况，默认处于第一大段，第一小段，错峰模式为低谷
		cur_b = 0;
		cur_s = 0;
		ACRunMode = TroughMode;
	}
	
	confirmFlag = 0;
	SysCurState_para.cur_stagger = ACRunMode;														  // 当前错峰模式
	if (!(char_error_flag > 0 || AHUsedOutFlag == 1 || hasPhoCharge_flag == 1 || SafePowerFlag == 1)) // 没有特殊情况才读取用户所设模式
	{
//		SysCurState_para.cur_typeAndclr.st_type = gsPeakTimeInteval[cur_b].st_tyclr[cur_s].st_type; // 当前充放模式
		
		getPeakCapacity(cur_b,cur_s);//决定充放模式
		
		
	}

	SysCurState_para.cur_typeAndclr.st_clr = gsPeakTimeInteval[cur_b].st_tyclr[cur_s].st_clr; // 当前充放系数

	CLR_Now = gsPeakTimeInteval[cur_b].st_tyclr[cur_s].st_clr;
}

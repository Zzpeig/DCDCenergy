#ifndef GLOBAL_VAL_H
#define GLOBAL_VAL_H

#include "Tqueue.h"
#include <stdio.h>

// 系统头文件

#include "task.h"
#include "queue.h"
#include "timers.h"
#include "rtc.h"
#include "screen.h"
#include "battery.h"

// 外设并头文件
#include "CAN.h"
#include "USART.h"
#include "oled_display.h"
#include "E2PROM.h"
#include "adc.h"
#include "network.h"
#include "gpio.h"
#include "h52c0.h"
#include "tcp.h"

#include "database.h"
// 协议头文件
#include "canruleln.h"
#include "module.h"
#include "monitor.h"
#include "BattCoManage.h"

#define AD_PARA0 0x80
#define AD_PARA 0x0100
#define SYS_PARA_FLAG 0x014A  // 参数已写入标志
#define SYS_PARA_LEN8 0x014C  // 单字节数据长
#define SYS_PARA_LEN16 0x014E // 双字节数据长
#define SYS_PARA 0x0150		  // 参数首地址
#define USER_DOWN_PARA 0x0600
#define USER_DOWN_STAMP USER_DOWN_PARA + 280 // 单用户为 8+8+6+6=28 总共10个 280/512

#define ALARM_DATA_FlAG 0x0800				  // 告警标志    单个告警 6字节时间+2字节信息 8字
#define ALARM_DATA_LEN ALARM_DATA_FlAG + 2	  // 0x0802//告警长度
#define ALARM_DATA_STAR ALARM_DATA_LEN + 2	  // 0x0804//第一条告警
#define ALARM_DATA_HEAD 0x0804 + 12 * 2000	  // 各告警的实指针
#define ALARM_DATA_TAIL ALARM_DATA_HEAD + 12  // 各告警的尾指针
#define ENERGY_DATA_FLAG ALARM_DATA_TAIL + 12 // 电量存取标志
#define ENERGY_DATA_LEN ENERGY_DATA_FLAG + 2
#define ENERGY_DATA_STAR ENERGY_DATA_LEN + 2 // 电量存放起始位置 //48条电量抄表记录
#define BATT_TEST_DATA_FLAG ENERGY_DATA_STAR + 50 * 48
#define BATT_TEST_DATA_LEN BATT_TEST_DATA_FLAG + 2
#define BATT_TEST_DATA_STAR BATT_TEST_DATA_LEN + 2

#define SYS_EarningsAndPower_DAY BATT_TEST_DATA_STAR + 14 * 10 + 2			// 上一个是电池测试数据有140条 间隔2后开始保存收益和电量  这个地址开始（已保存天数 收益和电量）
#define SYS_EarningsAndPower_DAYSTAR SYS_EarningsAndPower_DAY + 2			// 日记录数据开始(已保存天数用两个字节保存)
#define SYS_EarningsAndPower_MON SYS_EarningsAndPower_DAYSTAR + 36 * 31 + 2 // 一个日记录占用36个字节 一个月31天
#define SYS_EarningsAndPower_MONSTAR SYS_EarningsAndPower_MON + 2			// 月记录数据开始（已保存月份数用两个字节保存)

// 电池共管21K
#define COMGPARA_FLAG 21504				 // 电池共管标志位位置
#define COMGPARA_START COMGPARA_FLAG + 2 // 电池共管参数起始位置

#define SYS_INFO_FLAG 63 * 1024 // 监控序列号，系统序列号，MAC,
#define SYS_INFO_START SYS_INFO_FLAG + 2

// modbus addr = 0x0000 24个寄存器
#define DCVOLTAGE 0		// 系统电压          2字节
#define LOADCURR 2		// 总模块电流        2字节
#define BATT_CURR1 4	// 电池电流1         2字节
#define BATT_CURR2 6	// 电池电流2         2字节
#define TOTAL_BATTI 8	// 总电池电流        2字节
#define USER_CURR 10	// 负载电流          2字节
#define ENV_TEMP 12		// 环境温度          2字节
#define HUMIDITY 14		// 湿度              2字节
#define BATT_SOC 16		// 电池容量           2字节
#define RECT_CURR 18	// 整流模块总电流     2字节
#define SOLAR_CURR 20	// 光伏模块总电流     2字节
#define INC_CURR 22		// C相电流        2字节
#define INA_CURR 24		// A相电流        2字节
#define INB_CURR 26		// B相电流        2字节
#define PHA_VOLTAGE 28	// A相电压
#define PHB_VOLTAGE 30	// B相电压
#define PHC_VOLTAGE 32	// C相电压
#define FREQ 34			// 频率
#define WIND_CURR 36	// 风机电流       2字节
#define USER_CURR1 38	// 用户电流1      2字节
#define USER_CURR2 40	// 用户电流2      2字节
#define USER_VOLTAGE 42 // 用户电压       2字节
#define WORK_STATUS 44	// 工作状态       1字节
#define BATT_FUSE 45	// 电池熔丝       1字节
#define LOAD_FUSE 46	// 负载熔丝       1字节
#define NC_1 47			// 保留           1字节

#define LD_NONE 0
#define LD_VOL 1
#define LD_STOP_V_TIM 2
// #define LD_ENR  3
// #define LD_TIM  4
// #define LD_EXEMPTION 5
#define LD_STOP_POWER 3
#define LD_SOC 4
#define LD_AH 5
#define ALARM_RECORD_LEN 2000
#define ENERGY_DATE_RECORD_LEN 48
#define DIS_BATT_RECORD_LEN 10
#define PARA_FLAG 0x5A5A
#define TURN_TIME 3600

#define SOI 0x7E
#define EOI 0x0D

#define cNew(p, t)                    \
	p = (t *)pvPortMalloc(sizeof(t)); \
	p->Init();

#define vNew(p, t, x)                 \
	p = (t *)pvPortMalloc(sizeof(t)); \
	p->Init(x);

#define dNew(p, t, x, y)              \
	p = (t *)pvPortMalloc(sizeof(t)); \
	p->Init(x, y);

typedef struct
{
	u16 *_pReTotal;
	u16 *_pReMax;
	u16 *_pOrder;
} RecordInfo;

typedef struct
{
	u8 use1 : 1;
	u8 use2 : 1;
	u8 battI : 1;
	u8 voltage : 1;
	u8 battI2 : 1;
	u8 battI3 : 1;
	u8 battI4 : 1;
	u8 battI5 : 1;

} ChEnable;

typedef enum
{
	RUNNULL = 0,   // 未定义
	SpikeMode,	   // 尖峰模式
	PeakMode,	   // 高峰模式
	NormalMode,	   // 正常模式
	TroughMode,	   // 低谷模式
	DeepTroughMode // 深谷模式（跟低谷一样，价格不同）

} SpeakFlag;

// 错峰可调结构体
typedef struct
{
	u8 st_type; // 充放电模式选择  1：充电模式 2:放电模式 3:不充不放 4:错峰可调不可用
	u8 st_clr;	// 充放电系数 100 -> 1C
} TypeAndClr;

typedef struct
{
	s16 st_yday;			 // 1~366 一年中的第几天,从1月1日开始，1月1日为第1日
	s16 st_time[12];		 // 0~1439 一天内的所有分钟数
	TypeAndClr st_tyclr[12]; // 12个小时段的充放模式与系数
} SPeakTimeInteval;

// 系统当前模式
typedef struct
{
	SpeakFlag cur_stagger;	   // 当前错峰模式（只与收益有关）
	TypeAndClr cur_typeAndclr; // 当前充放模式和系数
} SysCurState;

// 收益
typedef struct
{
	u16 sy_year;
	u8 sy_mon;
	u8 sy_day;
	float sys_power[5]; // 顺序：尖 高 平 谷 深谷
	float sys_cost[5];
} SysProfit;

typedef struct
{
	u16 st_Ua;			// 0
	u16 st_Ub;			// 1
	u16 st_Uc;			// 2
	u16 st_Frq;			// 3
	u32 st_energy1;		// 4,5
	u32 st_energy2;		// 6,7
	u32 st_energy3;		// 8,9
	u16 st_Ia;			// 10//A电流
	u16 st_Ib;			// 11//B电流
	u16 st_Ic;			// 12//C电流
	u16 st_Pa;			// 13
	u16 st_Pb;			// 14
	u16 st_Pc;			// 15
	u32 st_totalenergy; // 16,17
} ACdistribution;

typedef struct
{
	u16 *pst_I;
	u8 *pst_status;
	u32 *pst_enerqy;

} DCdistribution;

enum AlarmType
{
	ON_ARARM = 0,

	OUT_V,	// 输出电压 1
	BATT_I, // 电池电流 2
	IN_VA,	// A相电压 3
	IN_VB,	// B相电压 4
	IN_VC,	// C相电压 5

	IN_IA, // A相电流   6
	IN_IB, // B相电流   7
	IN_IC, // C相电流   8

	FRQ, // 交流频率    9

	OWR_PHA, // A相缺相 10
	OWR_PHB, // B相缺相 11
	OWR_PHC, // C相缺相 12

	USER_BREAK, // 分路熔丝  13
	USER_DOWN,	// 分路下电  14
	MODULE,		// 模块       15

	BATT_TEMP,		// 电池温度   16
	MONITOR_BRANCH, // 本地分路  17

	BATTDOWN_ALARM,	  // 电池下电   18
	BATTSUPPLY_ALARM, // 电池供电 19

	DOOR_OPEN,		// 门禁           20  //28
	WATER_INVASION, // 水侵      21  //26
	SMOKE,			// 烟雾               22  //27
	SPD,			// 防雷                 23  //20
	FAN,			// 风机                 24
	AC,				// 空调                  25  //23
	ACINPUT,		// 市电输入         26  //21
	OILINPUT,		// 油机输入        27  //22
	SPDSW,			// 防雷开关        28  //19
	BATTFUSR_BREAK, // 电池熔丝  29  //29
	LOAD_FUSE1,		// 负载熔丝1     30  //30
	LOAD_FUSE2,		// 负载熔丝1     31  //31

	// 锂电部分告警
	BATTERY_REVERSE,   // 电池反接告警																					32
	SENSOR,			   // 传感器损坏（电压采样线 电压元件 NTC断线 ADC损坏）			33
	MOS,			   // MOS损坏（充放电MOS管损坏,1:充MOS 2：放MOS）						34
	FUSES,			   // 熔丝告警																							35
	BMS_ENV_LOWTEMP,   // BMS环境低温保护																			  36
	MONOMER_OverVOL,   // 单体过压保护																					37
	TOTVOL_OverVOL,	   // 总压过压保护																					38
	Cell_OverTEMP,	   // 电芯过温保护																					39
	Cell_LowTEMP,	   // 电芯低温保护																					40
	DisOverCurrent,	   // 电芯放电过流保护																			41
	ChargeOverCurrent, // 电芯充电过流保护																			42
	MosOverTemp,	   // MOS过温保护																						43
	MosLowTemp,		   // MOS欠温保护																						44
	SOC,			   // SOC过低告警																						45
	DiffVol,		   // 压差过大告警																					46
	/*
	//锂电部分 全部告警
	//	 NTC_Break,								//NTC损坏 //32
	//	 ADC_Break,								//ADC损坏
	//	 BatterReserveConnect,			//电池反接
	//	 FanON_Fault,							//风扇开启故障
	//	 BatteryLock,							//电池锁定
	//	 Reserve_5,
	//	 Reserve_6,
	//	 EquilibriumState,					//均衡状态

	//	 Reserve_0,
	//	 Reserve_1,
	//	 Reserve_2,
	//	 MonoOverVolFault,					//单体过压故障
	//	 VolSamplingBreak,					//电压采样断线
	//	 ChargeMOSBreak,						//充电MOS损坏
	//	 DischargeMOSBreak,				//放电MOS损坏
	//	 VolSamplingEleBreak,			//电压采样元件损坏
	//
	//	 ChargeState,										//充电转态
	//	 DisChargeState,									//放电状态
	//	 ShortCirProtect,								//短路保护
	//	 Reserve_3,
	//	 OverVolProtect,									//过压保护
	//	 UderVolProtect,									//欠压保护
	//	 ChargeOverTempProtect,					//充电过温保护
	//	 DisChargeUnderTempProtect,			//放电欠温保护
	//
	//
	//	 DischargeOverTempProtect,				//放电过温保护
	//	 DischargeUnderTempProtect,			//放电欠温保护
	//	 GlobalOverVolProtect,						//总体过压保护
	//	 StartFailure,										//启动失败
	//	 ChargeMOS_ON,										//电压采样断线
	//	 DisChargeMOS_ON,								//放电MOS损坏
	//	 Reserve_16,											//保留
	//	 Reserve_7,											//保留
	//
	//	 ForceChargeMOS_ON,							//强制充电MOS开启
	//	 ForceChargeMOS_OFF,							//强制充电MOS关闭
	//	 ForceDisChargeMOS_ON,						//强制放电MOS开启
	//	 ForceDisChargeMOS_OFF,					//强制放电MOS关闭
	//	 HeatingPad_ON,									//加热垫开启
	//	 MOSFET_OverTempProtect,					//MOSFET过温保护
	//	 MOSFET_UnderTempProtect,				//MOSFET欠温保护
	//	 ChargeON_LowTemp,								//充电开启温度过低
	//
	//	 EnvHighTempProtect,							//环境高温保护
	//	 EnvLowTempProtect,							//环境低温保护
	//	 Reserve_12,
	//	 Reserve_13,
	//	 Reserve_14,
	//	 Reserve_15,
	//	 Reserve_26,
	//	 FanON,													//风扇开启
	//
	//	 Reserve_8,
	//	 VibrationAlarm,										//震动告警
	//	 DryContact1,											//干接点1
	//	 DryContact2,											//干接点2
	//	 Reserve_9,
	//	 Reserve_30,
	//	 Reserve_11,
	//	 BMS_SNRepeat,											//BMS的SN重复
	//
	//	 Reserve_10,
	//	 Reserve_21,
	//	 Reserve_22,
	//	 Reserve_23,
	//	 Reserve_24,
	//	 Reserve_25,
	//	 Reserve_36,
	//	 Reserve_27,

	//	 MonoOverVolAlarm,									//单体过压告警
	//	 MonoUnderVolAlarm,								//单体欠压告警
	//	 GlobalOverVolAlarm,								//总体过压告警
	//	 GlobalUnderVolAlarm,							//总体欠压告警
	//	 ChargeOverCurrent,								//充过流告警
	//	 DisChargeOverCurrent,							//放过流告警
	//	 BattChargeOverTempAlarm,					//电池充电过温告警
	//	 BattChargeUnderTempAlarm,					//电池充电欠温告警
	//
	//	 EnvOverTempAlarm,									//环境过温告警
	//	 EnvUnderTempAlarm,								//环境欠温告警
	//	 MOSOverTempAlarm,									//MOS过温告警
	//	 SOCLowerAlarm,										//SOC过低告警
	//	 DiffPressureHigher,								//压差过大告警
	//	 BattDisOverTempAlarm,							//电池放过温告警
	//	 BattDisUnderTempAlarm,						//电池放欠温告警
	//	 Reserve_40,												//电压采样元件损坏    112
	*/
	/*
		MonoOverVolProtect,												//单体过压保护
		 GlobalOverVolProtect2,											//总体过压保护
		 MonoUnderVolProtect,											//单体欠压保护
		 GlobalUnderVolProtect,										//总体欠压保护
		 ChargeOverCurrentProtect1,								//充过流1保护
		 ChargeOverCurrentProtect2,								//充过流1保护
		 DisChargeOverCurrentProtect1,							//放过流1保护
		 DisChargeOverCurrentProtect2,							//放过流2保护

		 Reserve_45,
		 Reserve_41,
		 Reserve_42,
		 Reserve_43,
		 Reserve_44,
		 FullChargeProtect,								//满充保护
		 Reserve_46,
		 Reserve_47,
	*/
	BMS_ENV_OVERTEMP, // BMS环境高温保护					47
	MONOMER_LowVOL,	  // 单体欠压保护						48
	TOTVOL_LowVOL,	  // 总压欠压保护						49
	BATSAFEOUT,		  // 安全电量								50
	BATOFFLINE,		  // 锂电通讯故障 						51
	MAX_TYPE

};

typedef struct
{
	u8 NC;
	u8 upcmd;
	u16 tLen;
	u16 tpcount;
	u16 _tpcount;
	u16 cpcount;
	u16 _cpcount;
} UpDateInfo;

enum
{
	UPDATE_NON = 0,
	UPDATE_INIT,
	UPDATE_START,
	UPDATE_DOING,
	UPDATE_STOP,
	UPDATE_ERR
};

enum AlarmBehavior
{
	NO = 0,			// 正常
	LOW_,			// 低
	HIGH_,			// 高
	UNNOMAL,		// 异常
	BREAK,			// 断开
	DOWNELE,		// 下电
	BROKEN,			// 故障
	COMM_BROKEN,	// 通信故障
	STOP_SUPPLY,	// 到期
	RECOVER_SUPPLY, // 恢复
	LOW_VOLT,		// 低压
	HIGH_VOLT,		// 高压
	PROTECT,		// 保护
	MAX_BEH
};

typedef struct
{

	u16 wtype : 6;
	u16 wstatus : 1;
	u16 nb : 5;
	u16 behavior : 4;

} WarnStruct;

typedef struct
{

	u16 st_AlarmType : 7;
	u16 st_AlarmTrigger : 2; // 0：常开 1：常闭 2：禁用
	u16 st_InputNb : 3;
	u16 st_behavior : 4;
} InputAlarm;

typedef struct
{

	u32 bit_OVER_V : 1;			// 过压0
	u32 bit_OWR_V : 1;			// 电池欠压1
	u32 bit_OWR_V2 : 1;			// 输出欠压2
	u32 bit_BATTDOWN_ALARM : 1; // 电池下电告警3

	u32 bit_BATTSUPPLY_ALARM : 1; // 电池放电告警4
	u32 bit_IN_OVER_VA : 1;		  // A输入过压5
	u32 bit_IN_OVER_VB : 1;		  // B输入过压6
	u32 bit_IN_OVER_VC : 1;		  // B输入过压7

	u32 bit_IN_OWR_VA : 1;	// 输入欠压8
	u32 bit_IN_OWR_VB : 1;	// 输入欠压9
	u32 bit_IN_OWR_VC : 1;	// 输入欠压10
	u32 bit_IN_OVER_IA : 1; // 输入过流11

	u32 bit_IN_OVER_IB : 1; // 输入过流12
	u32 bit_IN_OVER_IC : 1; // 输入过流13
	u32 bit_OVER_FRQ : 1;	// 输入频率过高14
	u32 bit_OWR_FRQ : 1;	// 输入频率过低15

	u32 bit_OWR_PHA : 1;	// A缺相16
	u32 bit_OWR_PHB : 1;	// B缺相17
	u32 bit_OWR_PHC : 1;	// C缺相18
	u32 bit_SPDSW_DOWN : 1; // 防雷开关19

	u32 bit_spd : 1;	  // 防雷20
	u32 bit_ACINPUT : 1;  // 交流输入21
	u32 bit_OILINPUT : 1; // 油机输入22
	u32 bit_AC : 1;		  // 空调23

	u32 bit_BATT_LTEMP : 1;	  // 电池温度低24
	u32 bit_BATT_HTEMP : 1;	  // 电池温度高25
	u32 bit_WATERIN_DOWN : 1; // 水浸26
	u32 bit_SMOKE_BREAK : 1;  // 烟雾27

	u32 bit_DOOR_BREAK : 1;		// 门禁28
	u32 bit_BATTFUSR_BREAK : 1; // 电池熔丝29
	u32 bit_USER1_BREAK : 1;	// 用户熔丝1 30
	u32 bit_USER2_BREAK : 1;	// 用户熔丝2 31

} Alarmbit;

#pragma pack(push)
#pragma pack(1)
typedef struct
{
	u32 st_sec : 6;	  // 秒
	u32 st_min : 6;	  // 分
	u32 st_hour : 5;  // 时
	u32 st_day : 5;	  // 日
	u32 st_mon : 4;	  // 月
	u32 st_year : 14; // 年

} DateTimeF33;
#pragma pack(pop)

#pragma pack(push)
#pragma pack(1)
typedef struct
{

	u32 st_day : 6;	  // 日
	u32 st_mon : 4;	  // 月
	u32 st_year : 14; // 年

} DateTimeF34; // 占3个字节空间
#pragma pack(pop)

// typedef struct
//{
//	u8 st_branchNO :6;
//	u8 st_branchType:2;
//	u8 st_warn :6;
//	u8 st_downfault:2;
//	u16 st_branchI;
//	u16 st_branchP;
//	u8  st_tmp;
//	u8  st_fuse;
//
//
// }DcmFram1;

// #pragma pack(push)
// #pragma pack(1)
// typedef struct
//{
//	u16 st_branchNO :6;
//	u16 st_branchType:2;
//	u16 st_warn:8;
//	u16 st_battV;
//	u16 st_PositiveINR;
//	u16  st_NegativeINR;
//
//
// }DcmFram2;
// #pragma pack(pop)

typedef struct
{
	u8 st_branchType; // 支路类别
	// u8 st_downModle; //下电模式
	u8 st_UserNb : 4;	 // 用户编号
	u8 st_downModle : 4; // 下电模式
	//	u16 st_RatedCurrent;      //低字节在前，高字节在后  未用
	//	u16 st_OverCurrentLimit; //低字节在前，高字节在后			未用
	u16 st_LDSoc;
	u16 st_LDVoltage;
	u16 st_LDAh;
} DCMParam0; // 占8个字节空间

typedef struct
{
	u8 st_branchType;		 // 支路类别
	DateTimeF34 st_stopDate; // 低字节在前，中字节在中间，高字节在后
	u16 st_LDDelay;			 // 低字节在前，高字节在后
	u16 st_LDEnergy;		 // 低字节在前，高字节在后
} DCMParam1;				 // 占8个字节空间

typedef struct
{
	u8 st_branchType;			  // 支路类别 0
	u8 st_TimingDownElecEnable;	  // 定时下电使能      1
	u8 st_TimingDownElecStarMin;  // 定时下电开始分钟  2
	u8 st_TimingDownElecStarHour; // 定时下电开始小时 3
	u8 st_TimingDownElecStopMin;  // 定时下电结束分钟  4
	u8 st_TimingDownElecStopHour; // 定时下电结束小时 5

} DCMParam2;

typedef struct
{
	u8 st_branchType;		   // 支路类别       0
	u8 st_OilMachineExemption; // 油机免责 1
	u8 st_ExemptionStarMin;	   // 免责开始分钟  2
	u8 st_ExemptionStarHour;   // 免责开始小时 3
	u8 st_ExemptionStopMin;	   // 免责结束分钟  4
	u8 st_ExemptionStopHour;   // 免责结束小时 5

} DCMParam3;

typedef struct
{
	/* data */
	u8 Delayed_boot;  // boot delay
	u16 Dis_Vol_Diff; // discharge voltage difference
	u16 MAXDV;
	u16 MINDV;
}SysPara;

typedef struct
{
	u16 year;
	u8 month;
	u8 day;
}Time;

typedef struct
{
	u32 BatTotalCharge;
    u32 BatTotalDischarge;
	u32 PhotTotalCharge;
	Time date_time;
}EnergyData;

typedef struct
{
	u32 Spike_Income;
	u32 Peak_Income;

}RevenueData;

extern Alarmbit *gpAlarmbit;
extern u16 gyh[6];
extern u16 gyl[6];
extern u32 gxh[6];
extern u32 gxl[6];

extern CanPort *pcan1; // CAN接口对象实例化
extern CanPort *pcan2; // CAN接口对象实例化
extern CanRuleLn *pcanruleln;
// extern UsartPort gcom4;    //COM接口对象实例化
extern UsartPort *pusart4;
// extern UsartPort *pusart3;
extern UsartPort *pusart1;
extern OLED gOled;			   // 显示屏对象实例化
extern E2PROM gEprom, gEprom1; // E2PROM对象实例化
// extern adc gadc;   //ADC对象实例化
extern adc *padc;
extern u32 AD_channel[8];
extern network gnetwork; // 网络对象实例化
extern gpio gIO;		 // IO对象实例化
extern h52c0 *pgh52c0;
extern Module *pModule;
extern Screen *pScreen;
extern Monitor *pMonitor;
extern BattCapacity *pbattCap;
extern u8 gbattDownDelay;
extern u8 InitSOC;

extern u8 *pwarnRecored;

void InitData();
u8 setMenu(Item **ppItem);
void OnTickSetPara(Screen *pCurrentScreen);
void SpeakOnTick(void); // 错峰时间切换
void removeModule(u8 nb);
void addAlarm(AlarmType type, u8 nb, AlarmBehavior behavior);
void minusAlarm(AlarmType type, u8 nb, AlarmBehavior behavior);
void SoftReset(void);
// void SetUserName(u8 user,u8 *pdat,u8 ydt);
void DownElectronicDetectAC(void);
void DownElectronicCtrl(void);
void DownElectronicCtrl2(void);
void DownElectronicOnTick(void); // 每秒调用1次
void SpeakOnTick(void);
void OnTickAlarm(void);
void ErrEscUpData();
s16 SaveRecordInfo(RecordInfo *pRecord, u16 ReLen);
s16 RecordOrderNumToGetAddr(RecordInfo *pRecord, u16 ReLen);
void ADMonlineDetect(void);
u8 *UpDateFlash(u8 *pdat, u16 *_plen, u8 ch);
void BeeAndLed(void);
u8 *ModbusDulewithData(u8 *pdat, u16 *plen);
uint8_t *Fun_UbindModule(uint8_t *UnbindPasswd, uint8_t *SerialCode);

void TIM1_Init(void);
// void TIM0_Init(void);

// 任务函数
void CAN_Task(void *pvParameters); // CAN接口任务
void SCREEN_Task(void *pvParameters);
void PORT_Task(void *pvParameters); // gpio相关功能任务
void Swtmr1_Callback(void *parameter);
void Swtmr2_Callback(void *parameter);
void Monitor_Task(void *pvParameters);
void Net_Task(void *pvParameters);
void BATTCO_Task(void *pvParameters);

// 数据对象
extern const u8 Ver[];
extern u8 ModuleOnlineMessage[6];
extern u8 gcourrentWorkStatus;
extern DATABASE *pModuledata; // 模块数据
extern Item *pdisPlayItem;
extern u8 *pdisDisPlayData;
extern u8 *gpSysData;
extern u8 isSetModule;
extern u8 genterflag;
extern u8 gAcFlag;
extern u8 gledtimer;
extern u8 locdDownFlag;

extern SpeakFlag ACRunMode;
extern u8 Speakenable;
extern SPeakTimeInteval gsPeakTimeInteval[5];
extern u8 gSpeakFlag[];
extern ACdistribution *pgACmointor;

extern InputAlarm gInPutAlarm[13];

extern u8 genableTimeCount;
extern u8 gsleepSucceedFlag;
extern u8 glimitflag;
extern u8 genableTimeFlag;
extern u8 ghadbattflag;
extern u8 gGetACEnergy;
extern u8 gGetDCEnergy;
extern u8 alarmCount[];
extern u8 alarmdisplay[3];
extern u8 gSPD;
extern u8 sleepWait;
extern u32 gWarnbit;
extern u8 gtestSaveFlag;
// extern u32 gtmpsleepTurnPeriod;
// extern u32 gtmpAutoPeriod;
extern u32 *gpEnergy_100Wh;
extern u32 romveModuleMasklist;
extern u16 *palarmtable;
extern u16 gDiInPutFlag;
extern u16 gbattDownCount; // 电池下电计时
extern u16 downDelayTimeMin;
extern u16 downVoltageLimit;
extern u8 *userName;
extern u8 bitAlarmTypeList[12];

extern u16 recordAlarmCount;

extern u8 saveE1D3;
extern u8 saveE2D3;
extern u8 save40D7;
extern u8 setCalibrationI;
extern u8 setCalibrationV;

extern u8 CalibrationI_ch;
extern u32 CalibrationI_val;

extern u8 gDcmStatus[8];

extern u16 EnergyDataWriteConunt;
extern u16 gbattTestCount;
extern uTIME gtestStarTimer, gtestStopTimer; // 保存测试起止时间 结束时间
extern u8 monitor_addr;
extern u8 gchargeStatus;
extern SysPara syspara_setting;

// 设置参数

extern u16 gInOwrVLimit;			// 输入欠压
extern u16 gInOverVLimit;			// 输入过压
extern u16 gInOverILimit;			// 输入限流
extern u16 gOutOwrVLimit;			// 输出欠压
extern u16 gOutOverVLimit;			// 输出过压
extern u16 gOverFLimit;				// 输入频率过高
extern u16 gOwrFLimit;				// 输入频率过低
extern u16 ghtemp;					// 输入温度过高
extern u16 gltemp;					// 输入温度过低
extern u16 gsleepBattTestPeriod;	// 电池测试周期
extern u16 gbattDownTime;			// 电池下电计时
extern u16 gdownV;					// 下电电压
extern u16 gtestV;					// 放电测试电压
extern u16 gsafedisV;				// 错峰安全放电电压
extern u16 gSetStartBRI;			// 均充启动电流率
extern u16 gSetEndBRI;				// 均充结束电流率
extern u16 gSetBattC;				// 电池容量
extern u16 gstartdelay;				// 均充启动延时      1
extern u16 genddelay;				// 均充结束延时
extern u16 gSetfloatV;				// 浮充电压
extern u16 gSetequalV;				// 均充电压
extern u16 gdisDeep;				// 放电深度
extern u16 gRateCurr;				// 最大输出电流
extern u16 gAcRateP;				// 单相扣除功率
extern u16 gsleepStartDelay;		// 休眠起动延时
extern u16 gSetBattLimitPerCTrough; // 谷时电池限流系数    0.25
extern u16 gSetBattLimitPerCPeak;	// 峰时电池限流系数    0.01
extern u16 gSetBattLimitPerCNormal; // 平时电池限流系数    0.1
extern u16 gSetBattLimitPerCSpike;	// 尖峰时电池限流系数    0.01
extern u16 gSetBattLimitPerC;		// 普通电池限流系数
extern u16 gPeakShavePowerSpike;	// 尖峰功率
extern u16 gPeakShavePowerPeak;		// 高峰功率
extern u16 gPeakShavePowerNormal;	// 平段功率
extern u16 gPeakShavePowerTrough;	// 低谷功率
extern u16 gAcRateI;				// 空调额定电流
extern u16 gtmpFactor16;
extern u16 galarmRecordMax;
extern u16 genergyDateRecordMax;
extern u16 gdisBattRecordMax;
extern u16 gdiverter;
extern u16 goutPutOwrV;

extern u8 gSleepOnoff;		 // 休眠使能
extern u8 gtestPeriodEnable; // 周期测试使能
extern u8 gAutoBootEnable;	 // 自动使能
extern u8 gWorkShiftMode;	 // 错峰使能
extern u8 gPeakShaveOnoff;	 // 削峰使能
extern u8 gbeeEnable;
extern u8 gtmpCompEn;		// 温度补偿使能
extern u8 gsleepTurnPeriod; // 模块休眠轮换周期
extern u8 gbattDownMod;		// 电池下电模式
extern u8 gtmpFactor;		// 温度补偿系数
extern u8 gSinglePhase;		// 单相或三相 1 单相 0 三相
extern u8 gsetEn;
extern u8 gAcPhase;				// 被限相位
extern u8 gsleepLoadRate;		// 休眠负载率
extern u8 gsleepWakeupLoadRate; // 唤醒负载率
extern u8 gsleepMinCount;		// 最小模块数
extern u8 gsleepBattTestTime;	// 休眠电池测试时间
extern u8 gAutoPeriod;			// 自动均充周期 单位为s
extern u8 gGetEnergyDay;		// 抄表日
extern u8 gtestPeriod;			// 自动测试周期 单位为s
extern u8 gequalTimeMax;		// 最长均长延时
extern u8 gtestTimeout;			// 设置测时长
extern u8 battGroud;			// 电池组数
extern ChEnable chenble;
extern u8 gbootBattCap;
extern u8 branch[8];
extern u8 ExistModuleType; // 系统是否存在模块 1 有 0 没有
extern u8 genableTP;
extern u8 gbattType;
extern u8 gRecworkmode;
extern u8 gRecMenuOutputV;

extern u8 EndParaData; //   标记参数结束位置，本位置不使用

extern DateTimeF33 SetTime, paraTimeStamp[4];

extern DCMParam0 gDcParam0[5];
extern DCMParam1 gDcParam1[5];
extern DCMParam2 gDcParam2[5];
extern DCMParam3 gDcParam3[5];

extern u8 *updatamem;
extern u8 isUpDataTimeOut;
extern u16 gMaxModuleCurr;

extern u16 gy2h; // 电池放电系高点
extern u16 gy2l; // 电池放电系低点

extern u32 gx2h;
extern u32 gx2l;

extern u16 gy4h; // 电池放电系高点
extern u16 gy4l; // 电池放电系低点

extern u32 gx4h;
extern u32 gx4l;

extern u8 password[4];
extern u8 passwordshow[4];

extern u8 gmoduleInputLowV;
extern u8 glockDelayTime;

extern u8 range[4];
extern u16 gk[4];

extern u8 gmoduleInputLowV;
extern Item **passWordToChange;

extern u16 recoverV1;
extern u16 RecoverySOC;
// extern u16 recoverV2;
// extern u16 recoverV3;
// extern u16 recoverV4;
extern u16 ipPort;
extern u16 recoverbat;

extern u8 delayPassWord;
extern u8 gcheckBatt;
extern u8 UpdateFlag;

extern u8 gmSN[17];
extern u8 gsSN[17];
extern u8 gMAC[6];
extern u8 gIP[4];
extern u8 gGW[4];
extern u8 gCustom[17];
extern u8 gDNS[4];
extern u8 gMask[4];
extern tcp *ptcp;

extern DCdistribution gDCdistribution;
extern u16 VerNB;
extern u8 acAlarmV[8];
extern u8 AlarmVolitage;
extern u8 mod;
extern u32 reInitCount;
extern u16 eleRate[6];
extern u8 VolOffset; // 10->0.1V

// 总放累计
extern float TOT_Spike_Power; // 单位均为kwh
extern float TOT_Peak_Power;
extern float TOT_Normal_Power;
extern float TOT_Trough_Power;
extern float TOT_DeepTrough_Power;
extern u32 TOT_PhoPower;
extern u32 TOT_RecPower;
extern u32 TOT_ModulePower;

// 总充累计
extern float TOT_Spike_CharPower; // 单位均为kwh
extern float TOT_Peak_CharPower;
extern float TOT_Normal_CharPower;
extern float TOT_Trough_CharPower;
extern float TOT_DeepTrough_CharPower;

// 时段收益
extern float TOT_Spike_Cost;
extern float TOT_Peak_Cost;
extern float TOT_Normal_Cost;
extern float TOT_Trough_Cost;
extern float TOT_Pho_Cost;
extern float TOT_DeepTrough_Cost;
extern float PhModule_Total_OutELectricity;
// 操作

extern UBaseType_t uxHighWaterMark;
extern SysCurState SysCurState_para;

#endif

#ifndef BATTCOMANAGE_H
#define BATTCOMANAGE_H

#include "gd32f10x.h"

typedef int8_t s8;
typedef uint8_t u8;
typedef int16_t s16;
typedef uint16_t u16;
typedef int32_t s32;
typedef uint32_t u32;
typedef int64_t s64;
typedef uint64_t u64;

#define DCDC_NUM 8		// 定义8个双向DCDC模块
#define DisCPrior_Num 8 // 定义8个放电优先级
#define CPrior_Num 8	// 定义8个充电优先级

class battco
{
public:
	void Batt_ChargeCo();
	void Batt_DisChargeCo();
	void Batt_Co();
	bool SetDisCharge();
	void SetCharge();
	void DealDisCharge();
	void DealCharge();
	void Deal_ImpCap();
	void Deal_PriSwit(u8 Dtype); // 0:充电   1：放电
	void Deal_NuJud();
	u8 Deal_OnlineFun(u8 num);

	//	Queue<CanBuf> *m_dcdcpsenddat;
};

typedef struct
{
	u16 BusMax_V; // 母排侧上限电压
	u16 BusMin_V; // 母排侧下限电压
	u16 BatMax_V; // 电池侧上限电压
	u16 BatMin_V; // 电池侧下限电压
} DCDC_Para;

typedef struct
{
	s16 Batt_SOC;		   // 当前电池SOC
	u16 Batt_SOH;		   // 当前电池SOH
	u16 BattEle;		   // 电池核容后的实际电量
	u8 Batt_Mode;		   // 电池类型
	u8 Charge_priority;	   // 充电优先级
	u8 DisCharge_priority; // 放电优先级
	u8 DisCharge_Count;	   // 放电限流系数
	u8 NuDisCharge_Count;  // 核容放电限流系数
	u8 Charge_Count;	   // 充电限流系数
	u8 DisCAP_Count;	   // 放电容量系数
	u16 DisCharge_cutoffV; // 电池放电截止电压
	u16 Batt_CAP;		   // 电池额定容量
	u16 Batt_EquChargeV;   // 均充电压
	u8 DisEquI;			   // 放电均流值
	u8 DCMode;			   // 充放电模式  0:充电   1：放电
	u32 DCDC_ChargeCAP;	   // 累计充电电量
	u32 DCDC_DisChargeCAP; // 累计放电电量
	u16 Dis_LimitI;		   // 放电限流值
	u16 Charge_LimitI;	   // 充电限流值
	u16 Batt_LowDiffer;	   // 电池侧恢复压差   防止电池没电自动开机
	// 动环
	u16 Nu_Year; // 核容年
	u8 Nu_Mon;
	u8 Nu_Day;
	u8 Nu_Hour;
	u8 Nu_Min;
	u8 Nu_Sec;
	u8 Lim_Status;
	u8 DisLim_Status;
	u8 Star_Nu; // 立刻核容

} Co_BattIDPara;

typedef struct
{
	u8 Charge_Mode;		// 充电模式 共充  单充
	u8 DisCharge_Mode;	// 放电模式 自动共放 手动共放 自动优先级放  手动优先级放电
	u8 Nuclear_onff;	// 核容开关
	u8 Import_CapCount; // 重要负载预留容量 （比例）
	u16 Normal_V;		// 普通负载输出电压
	u16 Import_V;		// 重要负载输出电压 //放电优先级低的母排侧上限电压
	u32 Nuclear_T;		// 核容周期  秒为单位
	u32 Nu_Time;		// 核容计数

	u8 pb_onff;			  // 是否有铅酸电池
	u16 TurnDCharge_BusV; // 母排下限值（转放电电压）
	u16 TurnCharge_BusV;  // （转充电电压）
	u16 Nu_BusV;		  // 核容放电电压
	s16 gs16_FailI;		  // 核容失败电流
	//	u8 battgenableTP;		//防盗
	Co_BattIDPara gCoBattId[DCDC_NUM];

} Co_BattPara;

extern battco gbattco;
// extern u8 battID[2];
extern DCDC_Para gDCDC_para[DCDC_NUM];
extern Co_BattPara gCoBattPara;
// extern Co_BattIDPara gCoBattId[DCDC_NUM];
extern u8 BattStatusFlag[DCDC_NUM]; // 电池状态  1：充满电     0：不满电
extern s8 BattNuFlag[DCDC_NUM];		// 核容完成标志位 -1:核容失败 0:未核容过  	1:核容中   2:核容完成
// extern u16 BattEle[DCDC_NUM];//电池核容后的实际电量
// extern u16 Batt_SOC[DCDC_NUM];//当前电池SOC
// extern u16 Batt_SOH[DCDC_NUM];//当前电池SOH
extern u8 DisChargePri_tmp[DCDC_NUM];	// 电池放电优先级排序 Pri_tmp[序号]=优先级
extern u8 ChargePri_tmp[DCDC_NUM];		// 电池充电优先级排序 Pri_tmp[序号]=优先级
extern u8 DisChargePri_Now;				// 当前放电优先级
extern u8 ChargePri_Now;				// 当前充电优先级
extern u32 DisChargeFirstEle[DCDC_NUM]; // 用于计算放电SOC 每计算SOC前更新此时电量
extern u32 ChargeFirstEle[DCDC_NUM];	// 用于计算充电SOC 每计算SOC前更新此时电量
extern u32 BeginEle[DCDC_NUM];			// 用于计算SOH放电前电量

// extern u32 Nu_Time; //核容计时
extern u8 Act_Flag; // 主动核容标志位
extern u8 gu8_Itime[DCDC_NUM];

// extern u8 SetDCDCflag[DCDC_ParaNum];//设置列表  标志位
// extern u8 DCDC_Find;
// extern u32 DCDC_ChargeCAP[DCDC_NUM];
// extern u32 DCDC_DisChargeCAP[DCDC_NUM];

// extern u8 DCDC_addr[DCDC_NUM];
// extern u8 FirDishCharFlag;//只查一次优先级

extern u8 NuFinshFlag[DCDC_NUM];
extern u8 DisCAPinit_flag[DCDC_NUM]; // 放电初始化标志位
extern u8 CAPinit_flag[DCDC_NUM];	 // 充电初始化标志位
extern u8 DCbuf[DCDC_NUM];
extern u8 Online_addr[DCDC_NUM];
extern u8 gu8_Dcdcstatus;
extern u8 Manual_Nu;
extern u32 gu32_DCDCstatu[DCDC_NUM]; // 告警状态
// extern u8 gu8_Chargedelay;
extern u8 gu8_SetDischargeNum[DCDC_NUM];
extern u8 gu8_SetChargeNum[DCDC_NUM];
extern u8 gu8_StatuFlag[DCDC_NUM];
// extern u8 gu8_SetOnff[DCDC_NUM];
extern u16 gu16_E2Ptime;
extern s16 gs16_SOCtmp[DCDC_NUM];
extern u8 gu8_SetPbflag;
extern u8 DCDC_List[2];
extern u8 Save_Flag;
extern u8 Time_Flag;
extern s16 gs16_totalI;
// extern u16 gu16_BusMinV;
// extern s16 gs16_FailI;
extern u8 BattLowVFlag[DCDC_NUM];
extern u16 Downtime;
// extern u8 AdjustV_time;
extern u8 ShutDownFlag;
extern u16 BattLowDiffer[DCDC_NUM];
extern u16 Recover_Time;
extern u8 gu16_DownTime;
extern u8 DownFlag;
extern u8 gu8_Act_AllowFlag;
extern u8 Alarm_Flag[DCDC_NUM];
extern u8 Soc_Delay[DCDC_NUM];
// extern u8 Rep_num[10];

#endif

#ifndef BATTCOMANAGE_H
#define BATTCOMANAGE_H

#include "gd32f10x.h"

// #define SAVE_EEPROM(struct_type, member_expr, data_ptr, data_len) \
//     pgh52c0->writeI2C2( \
//         COMGPARA_START + offsetof(struct_type, member_expr), \
//         (u8*)(data_ptr), \
//         data_len \
//     )

#define SAVE_EEPROM(base_offset, struct_type, member_expr, data_ptr, data_len) \
	pgh52c0->writeI2C2( \
		base_offset + offsetof(struct_type, member_expr), \
		(u8*)(data_ptr), \
		data_len \
	)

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

#define PowerOutageTime 30 //充电时放电10s
#define PullDownTime 300   //300s下拉一次电压

#define CAPCALMODE_MANNUAL 0		//手动核容
#define CAPCALMODE_CYCLE 1			//周期核容
#define MANNUALMODE_ALL 0				//手动模式下全选
#define MANNUALMODE_SINGLE 1		//手动模式下单点
#define ALLMODE_ON 1						//手动模式下全选开启
#define ALLMODE_OFF 0						//手动模式下全选关闭
#define BINDNUM 5 //一个DCDC最多绑定电池数
class battco
{
public:
	void Batt_Co();
	void handleChargeDischarge();
	void executePreOperations();
	void Batt_ChargeCo();
	void Batt_DisChargeCo();
	bool SetDisCharge();
	void SetCharge();
	void SetStandby();
	void DealDisCharge();
	void DealCharge();
	void Set_UpLimitBus();
	void Deal_PriSwit(u8 Dtype); // 0:充电   1：放电
	void Batt_CoPara();
	u8 Deal_OnlineFun(u8 num);
	void SOC_cal();
	void CalBattCap();

	void Light_Control();
	void processNormalMode(const s16* battCurrents, u8 moduleCount);
	void handleModuleLight(u8 moduleIdx, u8 physicalId, s16 current);
	bool isCurrentStable(s16 current);
	void handleStableCurrent(u8 moduleIdx, u8 physicalId);
	void handleUnstableCurrent(u8 moduleIdx, u8 physicalId);
	void manageFlashDelay(u8 moduleIdx, u8 physicalId);
	void stopLedFlash(u8 moduleIdx, u8 physicalId);
	void triggerLedFlash(u8 moduleIdx, u8 physicalId);
	void resetFlashCounter(u8 moduleIdx);

	void PowerJudge();
	void cycleCapCalJudge();
//	bool RecControl(u8 status, u8 type);
	
	void calCapJudge();
	void clearCapacityAlarms();
	bool isAlarmActive(u8 batteryIdx);
	void clearSingleAlarm(u8 batteryIdx);
	void finalizeCapacityCalibration();
	void handleCapacityMeasurement();
};

enum {
	off = 0,
	on = 1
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
	u16 Batt_SOC;		   // 当前电池SOC
	u16 Batt_SOH;		   // 当前电池SOH
	u16 BattEle;		   // 电池核容后的实际电量
	u8 Batt_Mode;		   // 电池类型
	u8 Charge_priority;	   // 充电优先级
	u8 DisCharge_priority; // 放电优先级
	u8 DisCharge_Count;	   // 放电限流系数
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
	u8 Safe_CapCoe;	  	   // 安全容量系数
	
	u8 BattbindID[BINDNUM];
} Co_BattIDPara;

typedef enum {
    BattSOC = 0,             // 当前电池SOC 0
    BattSOH = 2,             // 当前电池SOH 2
    Battele = 4,              // 电池核容后的实际电量 4
    BattMode = 6,            // 电池类型 6
    Chargepriority = 7,      // 充电优先级 7
    DisChargepriority = 8,   // 放电优先级 8
    DisChargeCount = 9,      // 放电限流系数 9
    ChargeCount = 10,        // 充电限流系数 10
    DisCAPCount = 11,        // 放电容量系数 11
    DisChargecutoffV = 12,   // 电池放电截止电压 12
    BattCAP = 14,            // 电池额定容量
    BattEquChargeV = 16,     // 均充电压
    Dis_EquI = 18,             // 放电均流值
    DC_Mode = 19,              // 充放电模式 0:充电 1：放电
    DCDCChargeCAP = 20,      // 累计充电电量
    DCDCDisChargeCAP = 24,   // 累计放电电量
    DisLimitI = 28,          // 放电限流值
    ChargeLimitI = 30,       // 充电限流值
    BattlowDiffer = 32,      // 电池侧恢复压差 防止电池没电自动开机
    SafeCapCoe = 34,         // 安全容量系数
	DCDC_Para_LEN = 36		  //36 
} DCDCARRAY_index;

enum DCDCPARA_index
{
	ChargeMode = 0,
	DisChargeMode = 1,
	ImportCapCount = 2,
	TurnDCharge_BusV = 4,
	TurnCharge_BusV = 6,
	Total_Bat_Cap = 8,
	DCDCgenableTP =12,
	DCDCpara_array = 16
};

enum DCDCRunningMode
{
	RunningMode_Charge = 0,
	RunningMode_Discharge,
	RunningMode_None
};

typedef struct
{
	u8 Charge_Mode;		// 充电模式 共充  单充 0
	u8 DisCharge_Mode;	// 放电模式 自动共放  自动优先级放 1
	u8 Import_CapCount; // 重要负载预留容量 （比例）2
	u16 TurnDCharge_BusV; // 母排下限值（转放电电压）4 5
	u16 TurnCharge_BusV;  // （转充电电压）6 7
	u32 Total_Bat_Cap;	  // 总电池容量 8 9 10 11
	u8 DCDCgenableTP;	  // DCDC防盗 12
	Co_BattIDPara gCoBattId[DCDC_NUM]; //16
} Co_BattPara;

extern battco gbattco;
extern DCDC_Para gDCDC_para[DCDC_NUM];
extern Co_BattPara gCoBattPara;
extern u8 BattStatusFlag[DCDC_NUM]; // 电池状态  1：充满电     0：不满电
extern s8 BattNuFlag[DCDC_NUM];		// 核容完成标志位 -1:核容失败 0:未核容过  	1:核容中   2:核容完成
extern u8 DisChargePri_Now;				// 当前放电优先级
extern u8 ChargePri_Now;				// 当前充电优先级
extern u32 DisChargeFirstEle[DCDC_NUM]; // 用于计算放电SOC 每计算SOC前更新此时电量
extern u32 ChargeFirstEle[DCDC_NUM];	// 用于计算充电SOC 每计算SOC前更新此时电量
extern u8 Act_Flag; // 主动核容标志位
extern u8 gu8_Itime[DCDC_NUM];
extern u8 NuFinshFlag[DCDC_NUM];
extern u8 DisCAPinit_flag[DCDC_NUM]; // 放电初始化标志位
extern u8 CAPinit_flag[DCDC_NUM];	 // 充电初始化标志位
extern u8 DCbuf[DCDC_NUM];
extern u8 Online_addr[DCDC_NUM];
extern u8 gu8_Dcdcstatus;
extern u8 Manual_Nu;
extern u32 gu32_DCDCstatu[DCDC_NUM]; // 告警状态
extern u8 gu8_SetDischargeNum[DCDC_NUM];
extern u8 gu8_SetChargeNum;
extern u8 gu8_StatuFlag[DCDC_NUM];
extern u16 gu16_E2Ptime;
extern u16 gu16_SOCtmp[DCDC_NUM];
extern u8 gu8_SetPbflag;
extern u8 DCDC_List[2];
extern u8 Save_Flag;
extern s16 gs16_totalI;
extern u8 BattLowVFlag[DCDC_NUM];
extern u16 Downtime;
extern u8 ShutDownFlag;
extern u16 BattLowDiffer[DCDC_NUM];
extern u16 Recover_Time;
extern u8 delayStart_Flag;
extern u8 gu16_DownTime;
extern u8 DownFlag;
extern u8 Alarm_Flag[DCDC_NUM];
// extern u8 Soc_Delay[DCDC_NUM];
extern u8 Overtime;
extern u8 OverLimt_Flag;
extern u8 ShutDown_Delay;
extern u8 Alarm_Flag[DCDC_NUM];
extern u16 Total_SOC;
extern u16 UplimitV;
extern u8 GetBattv_Flag[DCDC_NUM];
extern u8 DownAcFlag;
extern u8 DischargeStart;
extern u32 Remain_Cap;
#endif

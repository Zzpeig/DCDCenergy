#ifndef LIBATTERY_H
#define LIBATTERY_H

#include "valtype.h"
#include "globalval.h"

#define BatteryPack_Max 10
#define FloatCharge_Voltage 5400

#define t_SET 1
#define t_RESET 0
#define Set_Ibat 1	  // 设置电池电流		0001
#define Set_CMos 2	  // 设置MOS  		0010
#define ShutDown 4	  //              0100
#define Set_Domancy 8 //   			1000
#define Led_Flash 16  //				0001 0000
#define Set_Time 32	  //			0010 0000
#define Get_PCBSN 64  // PCB		0100 0000

#define NORMAL_MODEL 0
// 以下三种状态均为充电
#define INCREASE_CHARGE_CUR 1
#define RETURN_BACK 2
#define KEEP_NOW_CUR 3

#define Charge_MOS_On 0x01
#define Charge_MOS_Off 0x02
#define Dischar_MOS_On 0x03
#define Dischar_MOS_Off 0x04

#define Get_AD_Para 2	// 获取电池模拟量
#define Get_Twoway_DC 1 // 获取双向DCDC
#define Set_Vbus 3		// 设置电池电压
#define Get_Other_Mes 4 // 获取一些其他信息

#define AHUse_FLAG 0	   // 用于时段电量告警
#define AHSafe_FLAG 1	   // 用于安全电量告警
#define BATTOffline_FLAG 2 // 用于锂电掉线告警

#define Get_First_mes 1	 // 获取Vbus vbat Tmax Tmin
#define Get_Second_mes 2 // 获取16个单体温度、单体电压(一次最多获取32个寄存器)
#define Get_Third_mes 3	 // 获取vbus_set ibat_set 放电深度等信息
#define Get_Fourth_mes 4 // ibus ibat 循环次数 soc soh 告警状态 保护状态
#define Get_Fifth_mes 5	 // 充放回路控制
#define Get_Sixth_mes 6	 // 设置电压

enum StaggerMode
{
	Charge_mode = 1,
	Discharge_mode,
	Standby_mode
};

////////////////////////////// 模拟量化数据  //////////////////////////////////////////

//#define CELL_VOL 1							// 单体电压
//#define CELL_TMP 2							// 单体温度
//#define BMS_WARN_STATE 3					// BMS的告警状态
//#define BMS_RunAndProtect_STATE 4			// BMS的运行和保护状态
//#define CAP_SOC_SOH_CIRNUM 5				// 容量、SOC、SOH、循环次数
//#define TOT_ChargeOrDischarge_CAP_TIME_WH 6 // 总充放容量、时长、WH
//#define CELL_MaxAndMin_TMP 7				// 单体最大和最小温度

//////////////////////////////     DCDC    //////////////////////////////////////////

//#define Vbus_Vbat 1					 // Vbus Vbat
//#define Ibus_Ibat 2					 // Ibus Ibat
//#define SetAndQuery 3				 // 读取Vbus_set Ibus_set Pbus_set Ibat_set Vbus_set_dod 放电深度DOD 模式控制 RS485modbus地址偏移 电芯温度探头数 电芯数量设置
//#define Batt_Online_Num 4			 // 在线并机数
//#define ChargeAndDischarge_circuit 5 // 充放回路控制
//#define MOS_TMP 6					 // MOS温度
//#define Residual_Discharge_Time 7	 // 剩余放电时间

////////////////////////////////     其他信息    //////////////////////////////////////////

//#define TMP_PROBE 1			 // 温度探头个数
//#define BMS_RUN_TIME 2		 // BMS运行时间
//#define BMS_VerAndCell_Num 3 // BMS版本信息与电芯数
//#define BMS_HMS 4			 // BMS的时分秒信息
//#define BMS_PCB_BarCode 5	 // BMS的PCB条码
//#define BMS_SYS_BarCode 6	 // BMS的系统条码
//#define PMaxVbus_Sn_Ibus 7	 // 自管理Vbus最大值、sn出厂时间、并机BUS总电流

#define EX_U16 1 // 转换成u16数据格式
#define EX_U32 2 // 转换成u32数据格式

#define GET_DAY 1
#define GET_MON 2

////////////////////////////	1363版本电池数据			//////////////////////////////////////////////
//typedef struct // 获取双向DCDC数据 92H
//{
//	///  qpz新增    /////
//	u16 BattOnlineNUM;	   // qpz新增：电池在线数目

//} Power_Monitoring_Para_Type;

//////////////////////////////////////////////////////////////////////////////

typedef struct // 电池数据
{
	u16 Monomer_Voltage[16]; // 01H		单体电压16   
	u16 SOC;					// 03H
	s16 TemP[16];				// 05H	
//	u16 State_BMS[5];			// 06H
	u16 Cycles;					// 07H				
	u16 SOH;					// 09H
//	u16 BMS_Running_state;		// BMS运行状态
//	u16 BMS_Protect_state;		// BMS保护状态
//	u32 Total_Charge_Capacity;	// 0BH    总充容量
//	u32 Total_Dischar_Capacity; // 0CH    总放容量
//	u32 Total_Charge_Time;		// 0DH		总充时间
//	u32 Total_Dischar_Time;		// 0EH		总放时间
//	u32 Total_Charge_Wh;		// 0FH		总充WhWh
//	u32 Total_Dischar_Wh;		// 10H 		总放WhWh

	u16 Mono_Tempt_Max; // 09H  单体最大温度
	u16 Mono_Tempt_Min; // 09H  单体最低温度

	u16 BattWarning;			//告警
	u16 prBattWarning;			//是否存在告警标志位
	u16 Vbat;				//电池电压
	s16 Ibat;				//电池电流
	u16 B_capacity;		//电池满充容量
	u16 Cell_Num;			//电池芯数量
	u8 B_Status;			//电池充放电状态
	
	u16 MOS_Charg;						//充电回路控制
	u16 MOS_DisCharg;						//放电回路控制
	u16 CellVMax;   //单体电压最大值
	u16 CellVMin;   //单体电压最小值
	u16 remainCap;  //剩余容量 100倍
} Get_AD_Quantitative_Data_Type;


void BattCapBinding();
void Fun_Clear_Pho_ChargeCur();
void BMS_Task_manual();
void Bubble_sort(u16 arr[], u8 size);
s8 Fun_Get_AbleCharge_BatteryAdd();
u16 Fun_Set_CLR_Now(void);
void updateRemainCap();
void powerFailureCalDisAH(u8 tick);
void get_dayAndmonth_numb(); 
SysProfit GetProfit(u8 * curpage,u8 type);
extern u8 AHUsedOutFlag;
extern u8 SafePowerFlag;
extern u32 InDischarAH;
extern u16 CLR_Now;
extern u16 UsedPowerAH;
extern u32 OutDischarAH;
extern u8 Emerg_Flag;
extern u8 cur_b;
extern u8 cur_s;
extern u16 batt_cap;
// extern u16 NonstaggeredClr;
extern u16 RechargePower;
extern u16 SafeDischargePower;
extern u16 BattMaxDV;
extern u16 BattMinDV;
extern u16 PHO_EXCESS_CHARGE_VOL;
//extern Power_Monitoring_Para_Type Power_Monitoring_Para_Bat[BatteryPack_Max];
extern Get_AD_Quantitative_Data_Type AD_Quan_Data[BatteryPack_Max];
extern u8 battID[3];
//extern u16 TOT_SOC;
extern s16 disCap;
extern s32 RealTimeBatcur;
extern u16 LiBMSWarnNums;
extern u16 Load_Current;
extern u8 battHasComm;
#endif

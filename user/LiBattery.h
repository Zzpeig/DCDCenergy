#ifndef LIBATTERY_H
#define LIBATTERY_H

#include "valtype.h"

#define BatteryPack_Max     32
#define FloatCharge_Voltage 5400

#define t_SET   1
#define t_RESET 0
#define Set_Ibat     1    //设置电池电流		0001
#define Set_CMos     2		//设置MOS  		0010
#define ShutDown     4		//              0100
#define Set_Domancy  8		//   			1000
#define Led_Flash    16		//				0001 0000
#define Set_Time     32		//			0010 0000
#define Get_PCBSN    64    //PCB		0100 0000

#define NORMAL_MODEL 0
//以下三种状态均为充电
#define INCREASE_CHARGE_CUR 1
#define RETURN_BACK 2
#define KEEP_NOW_CUR 3

#define Charge_MOS_On 0x01
#define Charge_MOS_Off 0x02
#define Dischar_MOS_On 0x03
#define Dischar_MOS_Off 0x04

#define Get_AD_Para       2    //获取电池模拟量
#define Get_Twoway_DC     1    //获取双向DCDC
#define Set_Vbus          3		 //设置电池电压
#define Get_Other_Mes			4		 //获取一些其他信息

#define AHUse_FLAG 				0			//用于时段电量告警
#define AHSafe_FLAG				1			//用于安全电量告警
#define BATTOffline_FLAG  2			//用于锂电掉线告警

#define Get_First_mes     1    //获取Vbus vbat Tmax Tmin
#define Get_Second_mes    2    //获取16个单体温度、单体电压(一次最多获取32个寄存器)
#define Get_Third_mes    	3		 //获取vbus_set ibat_set 放电深度等信息
#define Get_Fourth_mes    4		 //ibus ibat 循环次数 soc soh 告警状态 保护状态
#define Get_Fifth_mes     5    //充放回路控制
#define Get_Sixth_mes     6    //设置电压

////////////////////////////// 模拟量化数据  //////////////////////////////////////////

#define CELL_VOL 													 1			//单体电压
#define CELL_TMP													 2			//单体温度
#define BMS_WARN_STATE										 3			//BMS的告警状态
#define BMS_RunAndProtect_STATE			  		 4			//BMS的运行和保护状态
#define CAP_SOC_SOH_CIRNUM  							 5			//容量、SOC、SOH、循环次数
#define TOT_ChargeOrDischarge_CAP_TIME_WH  6			//总充放容量、时长、WH
#define CELL_MaxAndMin_TMP  							 7			//单体最大和最小温度

//////////////////////////////     DCDC    //////////////////////////////////////////

#define Vbus_Vbat 												1			//Vbus Vbat
#define Ibus_Ibat													2			//Ibus Ibat
#define SetAndQuery												3			//读取Vbus_set Ibus_set Pbus_set Ibat_set Vbus_set_dod 放电深度DOD 模式控制 RS485modbus地址偏移 电芯温度探头数 电芯数量设置 
#define Batt_Online_Num			  						4			//在线并机数
#define ChargeAndDischarge_circuit  			5			//充放回路控制
#define MOS_TMP  													6			//MOS温度
#define Residual_Discharge_Time  					7			//剩余放电时间

//////////////////////////////     其他信息    //////////////////////////////////////////

#define TMP_PROBE 												1			//温度探头个数
#define BMS_RUN_TIME											2			//BMS运行时间
#define BMS_VerAndCell_Num								3			//BMS版本信息与电芯数
#define BMS_HMS			  										4			//BMS的时分秒信息
#define BMS_PCB_BarCode  									5			//BMS的PCB条码
#define BMS_SYS_BarCode  									6			//BMS的系统条码
#define PMaxVbus_Sn_Ibus  								7			//自管理Vbus最大值、sn出厂时间、并机BUS总电流

#define EX_U16 1		//转换成u16数据格式
#define EX_U32 2		//转换成u32数据格式



////////////////////////////	1363版本电池数据		//////////////////////////////////////////////
typedef struct // 获取双向DCDC数据 92H
{
	s16 Vbus; //[7][8]  母线电压
	s16 Ibus; // BUS电流
	s16 Vbat; // 电池电压
	s16 Ibat; // 电池电流
	u16 Vbus_set; // 放电BUS电压设置值
	u16 Ibus_set; // 放电BUS电流设置值
	u16 Pbus_set;
	u16 Vbat_set; // 充电BAT电压设置值
	u16 Ibat_set; // 均充电流值
	u16 Pbat_set;

	u16 D_Vbus_set;
///  qpz新增    /////
	u16 Battery_DOD;				//qpz新增：电池放电深度
	u16 BattOnlineNum;		//qpz新增：电池在线数目
	u16 Charge_circuit;			//充电回路控制
	u16 Discharge_circuit;	//放电回路控制
	u16 MOS_temp;						//mos温度
	u16 RemDischargeTime;		//剩余放电时长
	
	
} Power_Monitoring_Para_Type;


///////////////   告警与保护    //////////////
typedef struct
{
// 1
	u16 NTC_Break:1;								//NTC损坏    低
	u16 ADC_Break:1;								//ADC损坏
	u16 BatterReserveConnect:1;			//电池反接
	u16 FanON_Fault:1;							//风扇开启故障
	u16 BatteryLock:1;							//电池锁定
	u16 Reserve_28:1;							
	u16 Reserve_29:1;
	u16 EquilibriumState:1;					//均衡状态
	
	
	u16 Reserve_0:1;
	u16 Reserve_1:1;
	u16 Reserve_2:1;
	
	u16 MonoLowVolFault:1;					//单体过压故障
	u16 VolSamplingBreak:1;					//电压采样断线
	u16 ChargeMOSBreak:1;						//充电MOS损坏
	u16 DischargeMOSBreak:1;				//放电MOS损坏
	u16 VolSamplingEleBreak:1;			//电压采样元件损坏   高
	
	
}BMS_warn1_t;

typedef struct{
// 2
	u16 ChargeState:1;										//充电转态
	u16 DisChargeState:1;									//放电状态
	u16 ShortCirProtect:1;								//短路保护
	u16 Reserve_5:1;											
	u16 OverVolProtect:1;									//过压保护
	u16 UderVolProtect:1;									//欠压保护
	u16 ChargeOverTempProtect:1;					//充电过温保护
	u16 DisChargeUnderTempProtect:1;				//放电欠温保护
	
	
	u16 DischargeOverTempProtect:1;				//放电过温保护
	u16 DischargeUnderTempProtect:1;			//放电欠温保护
	u16 GlobalOverVolProtect:1;						//总体过压保护
	u16 StartFailure:1;										//启动失败
	u16 ChargeMOS_ON:1;										//电压采样断线
	u16 DisChargeMOS_ON:1;								//放电MOS损坏
	
	u16 Reserve_3:1;											//保留
	u16 Reserve_4:1;											//保留
	
	
}BMS_warn2_t;

typedef struct{
// 3
	u16 ForceChargeMOS_ON:1;							//强制充电MOS开启
	u16 ForceChargeMOS_OFF:1;							//强制充电MOS关闭
	u16 ForceDisChargeMOS_ON:1;						//强制放电MOS开启
	u16 ForceDisChargeMOS_OFF:1;					//强制放电MOS关闭
	u16 HeatingPad_ON:1;									//加热垫开启
	
	u16 MOSFET_OverTempProtect:1;					//MOSFET过温保护
	u16 MOSFET_UnderTempProtect:1;				//MOSFET欠温保护
	u16 ChargeON_LowTemp:1;								//充电开启温度过低
	
	u16 EnvHighTempProtect:1;							//环境高温保护
	u16 EnvLowTempProtect:1;							//环境低温保护
	u16 Reserve_6:1;
	u16 Reserve_7:1;
	u16 Reserve_8:1;
	u16 Reserve_9:1;
	u16 Reserve_10:1;
	u16 FanON:1;													//风扇开启
	
	
}BMS_warn3_t;

typedef struct{
// 4
	u16 Reserve_19:1;								
	u16 VibrationAlarm:1;										//震动告警
	u16 DryContact1:1;											//干接点1
	u16 DryContact2:1;											//干接点2
	u16 Reserve_20:1;												//熔丝告警											
	u16 Reserve_21:1;							
	u16 Reserve_22:1;
	u16 BMS_SNRepeat:1;											//BMS的SN重复
	
	
	u16 Reserve_11:1;
	u16 Reserve_12:1;
	u16 Reserve_13:1;
	u16 Reserve_14:1;
	u16 Reserve_15:1;
	u16 Reserve_16:1;
	u16 Reserve_17:1;
	u16 Reserve_18:1;

	
}BMS_warn4_t;

typedef struct{
//  5
	u16 MonoOverVolAlarm:1;									//单体过压告警   
	u16 MonoUnderVolAlarm:1;								//单体欠压告警
	u16 GlobalOverVolAlarm:1;								//总体过压告警
	u16 GlobalUnderVolAlarm:1;							//总体欠压告警
	u16 ChargeOverCurrent:1;								//充过流告警
	u16 DisChargeOverCurrent:1;							//放过流告警
	u16 BattChargeOverTempAlarm:1;					//电池充电过温告警
	u16 BattChargeUnderTempAlarm:1;					//电池充电欠温告警
	
	u16 EnvOverTempAlarm:1;									//环境过温告警
	u16 EnvUnderTempAlarm:1;								//环境欠温告警
	u16 MOSOverTempAlarm:1;									//MOS过温告警
	u16 SOCLowerAlarm:1;										//SOC过低告警
	u16 DiffPressureHigher:1;								//压差过大告警
	u16 BattDisOverTempAlarm:1;							//电池放过温告警
	u16 BattDisUnderTempAlarm:1;						//电池放欠温告警
	u16 Reserve_23:1;												//电压采样元件损坏
	
	
}BMS_warn5_t;

typedef struct
{
	u16 MonoOverVolProtect:1;												//单体过压保护
	u16 GlobalOverVolProtect:1;											//总体过压保护
	u16 MonoUnderVolProtect:1;											//单体欠压保护
	u16 GlobalUnderVolProtect:1;										//总体欠压保护
	u16 ChargeOverCurrentProtect1:1;								//充过流1保护
	u16 ChargeOverCurrentProtect2:1;								//充过流1保护
	u16 DisChargeOverCurrentProtect1:1;							//放过流1保护
	u16 DisChargeOverCurrentProtect2:1;							//放过流2保护
	
	u16 Reserve_0:1;
	u16 Reserve_1:1;
	u16 Reserve_2:1;
	u16 Reserve_3:1;
	u16 Reserve_4:1;
	u16 FullChargeProtect:1;								//满充保护
	u16 Reserve_6:1;
	u16 Reserve_7:1;
	
}BMS_Protection_t;

		union warn1_un
		{
			BMS_warn1_t warn1;
			u16 warn1_value;
		};
		
		union warn2_un
		{
			BMS_warn2_t warn2;
			u16 warn2_value;
		};
		
		union warn3_un
		{
			BMS_warn3_t warn3;
			u16 warn3_value;
		};
		
		union warn4_un
		{
			BMS_warn4_t warn4;
			u16 warn4_value;
		};
		
		union warn5_un
		{
			BMS_warn5_t warn5;
			u16 warn5_value;
		};
		
		union protection_un
		{
			BMS_Protection_t protection;
			u16 protection_value;
		};

typedef struct
{
	warn1_un bms_warnType1;
	warn2_un bms_warnType2;
	warn3_un bms_warnType3;
	warn4_un bms_warnType4;
	warn5_un bms_warnType5;
	protection_un bms_protType;

}BMS_WARNandPROTECTION_t;



//////////////////////////////////////////////////////////////////////////////

typedef struct // 获取模拟量化数据  01H
{
	u16 Monomer_Voltage[16];		// 01H		qpz：u32 Monomer_Voltage[32]
	//u16 Total_I;				// 02H
	u16 SOC;					// 03H
	u16 Total_Battery_Capacity; // 04H
	s16 TemP[16];				// 05H						qpz修改：原来是u8 TemP[24]
	u16 State_BMS[5];			// 06H					qpz修改: 原来是u8 State_BMS[10];
	u16 Cycles;					// 07H
	//s16 Total_V;				// 08H
	u16 SOH;					// 09H
	u16 BMS_Running_state;		//qpz新增： BMS运行状态
	u16 BMS_Protect_state;		//qpz新增： BMS保护状态
	u32 Total_Charge_Capacity;	// 0BH    总充容量
	u32 Total_Dischar_Capacity; // 0CH    总放容量
	u32 Total_Charge_Time;		// 0DH		总充时间
	u32 Total_Dischar_Time;		// 0EH		总放时间
	u32 Total_Charge_Wh;		// 0FH		总充Wh
	u32 Total_Dischar_Wh;		// 10H 		总放Wh
	
	u16 Mono_Tempt_Max;					// 09H  单体最大温度
	u16 Mono_Tempt_Min;					// 09H  单体最低温度


} Get_AD_Quantitative_Data_Type;

typedef struct // 运行状态
{
	u8 power_management_mode : 1;
	u8 bat_charact_mode : 1;
	u8 self_supervisory_mode : 1;

	u8 precharge : 1;
	u8 direct_charge : 1;
	u8 direct_discharge : 1;
	u8 BUCK_charge : 1;
	u8 BOOST_charge : 1;
	u8 BUCK_discharge : 1;
	u8 BOOST_discharge : 1;
	u8 await : 1;
	u8 alarm_dc : 1;
	u8 protect_shutdown : 1;
	u8 fault_shutdown : 1;
	u8 maintenance_mode : 1;
	u8 test_mode : 1;
	u8 dormancy : 1;
} Run_State_Type;

typedef struct // BMS状态
{
	u8 stay_1 : 1; // DATA0
	u8 stay_2 : 1;
	u8 stay_3 : 1;
	u8 monomer_voltage_low : 1;
	u8 voltage_sampl_broken : 1;
	u8 charge_MOS_broken : 1;
	u8 dischar_MOS_broken : 1;
	u8 voltage_sampl_element_broken : 1;

	u8 NTC_broken : 1; // DATA1
	u8 ADC_broken : 1;
	u8 bat_connect_reverse : 1;
	u8 fan_opening_fault : 1;
	u8 bat_locked : 1;
	u8 stay_4 : 1;
	u8 stay_5 : 1;
	u8 stay_6 : 1;

	u8 dischar_over_tempr : 1; // DATA2
	u8 dischar_owe_tempr : 1;
	u8 stay_7 : 1;
	u8 boot_failure : 1;
	u8 charge_MOS_conduct : 1;	  // 为1时，为关断状态
	u8 discharge_MOS_conduct : 1; // 为0时，为导通状态
	u8 stay_8 : 1;
	u8 stay_9 : 1;

	u8 charging : 1; // DATA3
	u8 discharging : 1;
	u8 short_circuit : 1;
	u8 stay_10 : 1;
	u8 over_voltage_protect : 1;
	u8 owe_voltage_protect : 1;
	u8 charge_over_tempr : 1;
	u8 charge_owe_tempr : 1;

	u8 envir_over_tempr_protect : 1; // DATA4
	u8 envir_owe_tempr_protect : 1;
	u8 stay_11 : 1;
	u8 stay_12 : 1;
	u8 stay_13 : 1;
	u8 stay_14 : 1;
	u8 stay_15 : 1;
	u8 fan_opening : 1;

	u8 compel_charge_MOS_open : 1; // DATA5
	u8 compel_charge_MOS_close : 1;
	u8 compel_dischar_MOS_open : 1;
	u8 compel_dischar_MOS_close : 1;
	u8 heat_pad_opening : 1;
	u8 MOSFET_over_tempr_protect : 1;
	u8 MOSFET_owe_tempr_protect : 1;
	u8 charge_open_owe_tempr : 1;

	u8 stay_16 : 1; // DATA7
	u8 vibration_alarm : 1;
	u8 contact_1 : 1;
	u8 contact_2 : 1;
	u8 fuse_warnig : 1;
	u8 stay_18 : 1;
	u8 stay_19 : 1;
	u8 stay_20 : 1;

	u8 envir_over_tempr_alarm : 1; // DATA8
	u8 envir_owe_tempr_alarm : 1;
	u8 MOS_over_tempr_alarm : 1;
	u8 SOC_low_alarm : 1;
	u8 differential_pressure_over_alarm : 1;
	u8 bat_dischar_over_tempr_alarm : 1;
	u8 bat_dischar_owe_tempr_alarm : 1;
	u8 stay_21 : 1;

	u8 monomer_over_voltage_alarm : 1; // DATA9
	u8 monomer_owe_voltage_alarm : 1;
	u8 over_voltage_alarm : 1;
	u8 owe_voltage_alarm : 1;
	u8 charge_over_current_alarm : 1;
	u8 dischar_over_current_alarm : 1;
	u8 bat_charge_over_tempr_alarm : 1;
	u8 bat_charge_owe_tempr_alarm : 1;

} State_BMS_Type;

typedef struct // BMS告警
{
	u8 battery_group;
	u8 BMSAlarmStr_Numb[80];

} BMS_Alarm_Now_Type;
typedef struct // BMS告警数量
{
	u8 Alarm_count;
	u8 BMS_Alarm_Numb[51]; //由50改为51

} BMS_Alarm_Numb_Count_Type;

typedef struct // 电池状态
{ 
	u8 online_time;
	u8 tmpt_fault_time;
	u8 check_time;
	///状态////
	u8 online : 1;
	u8 shut_down : 1;
	u8 tmpt_fault : 1;
	u8 domancy : 1;
	u8 stay : 4;

} Battery_State_Now_Type;
typedef struct
{
	u8 bat_online_count;
	u8 bat_online_numb[32];

} Bat_Online_Mess_Type;


void *DuleWithData1363(u8 *pdat,u16 *plen);
u8 BMSData_01H(u8 *bms_buf);
u8 BMSData_92H(u8 *bms_buf);
void BMSData_Deal(u8 *pbuf);
void Set_Ibat_BMS(void);
void Set_Vbus_BMS(void);
u8 check_vbus_manual();
u8 check_clr_manual();
u8 check_mos_manual();
void Set_Emerg_Flag(u8 ftype, u8 act);
void Set_ChargeMos_BMS(u8 in_addr, u8 in_act);
void Set_GroupCharge_BMS();
void Get_TwoWay_DC_Data_92H(u8 bat_addr);
void Get_AD_Para_01H(u8 bat_addr);
void Usart0_SendString(u8 *pbuf, u8 len);
void Set_BMS_Time(u8 year1, u8 month1, u8 day1, u8 hour1, u8 min1, u8 sec1);
void South_Comct_Task(void);
void South_Comct_TaskF();		
void Fun_Clear_Pho_ChargeCur();
void BMS_Task_manual();
void AHUsedJudge();
void Bubble_sort(u16 arr[], u8 size);
void LiBattOnlineJudge(void);
s8 Fun_Get_AbleCharge_BatteryAdd();
u16 Fun_Set_CLR_Now(void);
void *DuleWithDataBattery(u8 *pdat,u16 *plen);
void *DuleWithDataBatteryF(u8 *pdat,u16 *plen);
void Process_BMS_AlarmAndProtection();
void calc_TOT_SOC();
void Set_Data_06H(u8 bat_addr, u16 reg_addr,u16 set_data);
void updateLoadCur();
void powerFailureCalDisAH(u8 tick);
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
//extern u16 NonstaggeredClr;
extern u16 RechargePower;
extern u16 SafeDischargePower;
extern u16 BattMaxDV;
extern u16 BattMinDV;
extern u16 PHO_EXCESS_CHARGE_VOL;
extern Power_Monitoring_Para_Type    Power_Monitoring_Para_Bat[BatteryPack_Max]; 
extern Get_AD_Quantitative_Data_Type AD_Quan_Data[BatteryPack_Max];
extern BMS_WARNandPROTECTION_t AlarmAndProtectionFlag[BatteryPack_Max];
extern u8 battID[2];
extern u16 TOT_SOC;
extern s16 disCap;
extern s32 RealTimeBatcur;
extern u16 LiBMSWarnNums;
extern u16 Load_Current;	



#endif


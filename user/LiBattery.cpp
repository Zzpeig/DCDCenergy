#include "LiBattery.h"
#include "globalval.h"
#include "linkstack.h"
#include "monitor.h"
#include "h52c0.h"
#include <math.h>
#include <stdlib.h>
#include "BattCoManage.h"

Power_Monitoring_Para_Type Power_Monitoring_Para_Bat[BatteryPack_Max]; // 电池设置参数
Get_AD_Quantitative_Data_Type AD_Quan_Data[BatteryPack_Max];		   // 电池设置信息
// State_BMS_Type 								State_BMS[BatteryPack_Max];                //BMS状态
// BMS_Alarm_Now_Type 						BMSAlarmStr[BatteryPack_Max];               //BMS告警
// BMS_Alarm_Numb_Count_Type 		alarm_numb_count[BatteryPack_Max];              //告警数量		//保存实际发生的告警和告警总数
// Run_State_Type 								Run_State_Data[BatteryPack_Max];                //BMS的运行状态
// Battery_State_Now_Type        Battery_State_Now[BatteryPack_Max] = {0};             //电池状态
// Bat_Online_Mess_Type          Bat_Online_Mess;                   //电池在线状态
BMS_WARNandPROTECTION_t AlarmAndProtectionFlag[BatteryPack_Max];
SysCurState SysCurState_para;

u32 OnlineLiBatt = 0;
u32 LiBatcomm = 0;							   // 标志那个电池已出通讯告警
u8 OnlineLiBattCounter[BatteryPack_Max] = {0}; // 32位对应32个电池
u8 cir_num = 1;
u8 ydt1363_readOthers = 0;
u8 temp1 = 1, temp2 = 1; // 1号电池，第一条指令
u8 *bat_NO = &temp1;
u8 *cmd_NO = &temp2;

u8 cur_b = 0, cur_s = 0; // cur_b 大时段 cur_s 小时段

u8 pre_VolOffset = 0;
u8 model_check1, model_check2, model_check3, check_charge_flag1;
u8 check_model_flag2 = 1;
u8 Get_Data_Flag_01H = 1, Get_Data_Flag_92H = 1, SendFlag_92H = 1, SendFlag_01H = 1; // 获取BMS信息
u8 tick_tock;
u8 set_vbus_flag = 0, set_vbat_flag = 0, check_charge_flag2 = 0; // 设置电压的标志位
u8 Set_MOS_Num = 0;
u8 Set_Ibat_Numb = 0, Set_MOS_Type = 0;
u8 chksum_01H = 0, chksum_rev_01H;
u8 ChargeCoe = 15;		// 停电来电后按照0.15c来充电
u8 send_addr[33] = {0}; // 前32个为需要设置的地址，第33个为需要设置的个数 用于控制某一电池MOS管的开关以及电压电流设置
// u8 recharge_flag = 0;

// 计算收益和发电量

u8 save_day_record_flag = 1; // 一天标志位
u8 Day_Record_Flag = 1;

//////////

// u8 warning_flag[800];				//用于存放告警值

// 突发指令使用
u8 Emerg_Flag = 0;

u8 LiBWarnFlag = 0;
u16 LiBMSWarnNums = 0; // 统计已经触发的锂电BMS告警与保护数  32*(16*5+16) = 3072(32组电池最多告警)
// 到达安全放电电量标志位  时段电量放完标志位
u8 SafePowerFlag = 0, AHUsedOutFlag = 0;

u32 InDischarAH = 0; // 刚进入时段时的总放

// u8 char_error_flag = 0;		//判断是否时异常状态

// u16 BattMinDV = 4950;	//系统最小电压
// u16 BattMaxDV = 5400; // 系统最大电压

u16 v_dischar2 = 5350, v_dischar = 5350;
u16 chksum_rev2 = 0;
u16 chksum_bms = 0;
u16 command_data = 0;
u16 TOT_SOC = 0, TOT_SOH = 0;
// u16 Bats_Capacity =60;

u8 AHUTimeOut = 1;

u16 CLR_Now = 0;

u8 battHasComm = 0;

// u32 test_dataTime = 0;
// u32 test_errTime = 0;
// u32 test_errTimeDCDC = 0;
u32 ydt1363_mouduleCommerr = 0;

s32 RealTimeBatcur = 0; // 统计实时电流
u16 Load_Current = 0;	// 负载电流
u16 UsedPowerAH = 0;
u32 OutDischarAH = 0;
extern u8 char_error_flag;	// 判断是否时异常状态
extern u8 loadcur_flag;		// 更新负载电流标志位
extern u8 offsetChangeFlag; // 压差偏移改变标志位

extern u16 PHO_EXCESS_CHARGE_VOL;



extern float TOT_Spike_Cost;
extern float TOT_Peak_Cost;
extern float TOT_Normal_Cost;
extern float TOT_Trough_Cost;
extern u8 locatFlag_day;	 // 已保存的天数
extern u8 dayFullFlag;	 // 30日记满
extern u8 locatFlag_mon;	//已保存月份
extern u8 monFullFlag;		//12月记满
extern u32 TOT_PhoPower; // 光伏总发电量
extern u16 PowerIN_Timer;
extern SysProfit gMOnCal;
extern u8 saveDaySu;
extern u8 saveMonSu;
extern u16 Cur_BusV;
//==================================光伏多余电量对电池充电==============================//

// 置0 -> 退出光伏多余电量对电池充电
// 置1 -> 平时/尖峰/高峰  光伏多余电量对电池开启充电/增加充电系数
// 置2 -> 平时/尖峰/高峰  回退到上一步
// 置3 -> 平时/尖峰/高峰  保持现状
u8 Pho_ExcessPower_Charge_Flag = 0;
s8 Pho_ExcessPower_ChargeCur[32] = {0}; // 保存光伏充电系数
s8 Single_ChargeBat_Add = 0;			// 符合充电条件的电池地址 0：没有 其他：电池地址

linkstack HisRecord(10); // 保存充电系数历史记录

/**
 *	冒泡排序(小 大)
 *
 */
void Bubble_sort(u16 arr[], u8 size)
{
	u8 j, i;
	u16 tem;
	for (i = 0; i < size - 1; i++)
	{
		int count = 0;
		for (j = 0; j < size - 1 - i; j++)
		{
			if (arr[j] > arr[j + 1])
			{
				tem = arr[j];
				arr[j] = arr[j + 1];
				arr[j + 1] = tem;
				count = 1;
			}
		}
		if (count == 0)
			break;
	}
}

/**
 * @Brief 	计算校验码
 * @para		addr：指令内容 num:指令字节数
 * @return 	校验码
 * @sample usage
 */
u16 count_CRC(u8 *addr, int num)
{
	u16 crc = 0xFFFF;
	int i;
	while (num--)
	{
		crc ^= *addr++;
		for (i = 0; i < 8; i++)
		{
			if (crc & 1)
			{
				crc >>= 1;
				crc ^= 0xA001;
			}
			else
			{
				crc >>= 1;
			}
		}
	}
	return crc;
}

/**
 * @Brief			读取电池信息指令
 * @para			bat_addr：锂电池地址( D6(214)-F5(245) ) regstar_addr：寄存器起始地址 reg_num：读取寄存器的数量 cir:1循环 0间隔
 * @return
 * @sample usage
 */
u8 send_dataG[] = {0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
void Libattery_03H(u8 bat_addr, u16 regstar_addr, u16 reg_num, u8 cir = 1)
{
	u16 crc = 0;
	if (cir != 1)
		return;

	send_dataG[0] = 0xD5 + bat_addr;
	send_dataG[2] = regstar_addr >> 8;
	send_dataG[3] = regstar_addr & 0X00FF;
	send_dataG[4] = reg_num >> 8;
	send_dataG[5] = reg_num & 0X00FF;

	crc = count_CRC(send_dataG, 6);
	send_dataG[6] = crc;
	send_dataG[7] = crc >> 8;
	pusart1->SendDataEx(send_dataG, 8);
}

u8 circmd = 1;
u8 AllSend = 1;
void South_Comct_TaskF()
{
	if (Emerg_Flag > 0) // 存在突发指令
	{
		if ((Emerg_Flag & Set_Ibat) != 0) // 充电电流系数指令
		{
			if (Pho_ExcessPower_Charge_Flag > 0)
			{
				// u8 ret = check_CLR();
				u8 ret = check_clr_manual();
				Set_Ibat_BMS(); // ibat设置
				if (ret == 1)
				{
					Set_Emerg_Flag(Set_Ibat, t_RESET);
				}
				return;
			}
			else
			{
				if (Set_Ibat_Numb <= battID[1])
				{
					check_clr_manual(); // 检查充电电流限制系数是否设置成功			//检查所有电池组 ibat_set
					Set_Ibat_BMS();		// 均充电流设置 		ibat设置
					return;
				}
			}
		}
		else if ((Emerg_Flag & Set_CMos) != 0) // 设置充电MOS
		{
			if (Pho_ExcessPower_Charge_Flag > 0)
			{
				check_mos_manual();
				Set_GroupCharge_BMS(); // 控制单个mos管的关断
				return;
			}
			else if (Set_MOS_Type == 0)
			{
				check_mos_manual();
				Set_ChargeMos_BMS(0, 0); // 控制整个mos管的关断
				return;
			}
			else // Set_MOS_Type>0
			{
				Set_ChargeMos_BMS(Set_MOS_Type, Charge_MOS_Off); // Set_MOS_Type不为0，充电MOS断开
				Set_MOS_Type = 0;
				Set_Emerg_Flag(Set_CMos, t_RESET);
				return;
			}
		}
		cir_num = Get_Twoway_DC;
	}
	else // 周期指令轮询
	{
		// 控制指令循环与电池循环
		if (((*bat_NO) > battID[1])) // 电池数是否超过最大在线电池数
		{
			*bat_NO = 1; // 电池数重新置1

			if (cir_num >= Get_Sixth_mes)
			{
				cir_num = Get_First_mes;
			}
			else
			{
				cir_num++; // 执行下一条大指令
			}
		}
		else // 下发指令
		{
			if (cir_num == Get_First_mes)
			{
				Libattery_03H((*bat_NO), 0x0000, 7); // 读取vbus vbat Tmax Tmin

				if (AllSend == 1) // 开机第一次需要访问全部电池  在线电池数与
				{
					*bat_NO = (*bat_NO) + 1;
				}
				else
				{
					while ((((OnlineLiBatt >> (*bat_NO)) & 0x01) == 0)) // 对于不在线的电池跳过
					{
						*bat_NO = (*bat_NO) + 1;
						if (*bat_NO > battID[1])
							break;
					}
					*bat_NO = (*bat_NO) + 1;
				}
			}
			else if (cir_num == Get_Second_mes)
			{

				Libattery_03H((*bat_NO), 0x0012, 32); // 读取16个单体温度和单体电压

				if (AllSend == 1) // 开机第一次需要访问全部电池  在线电池数与
				{
					*bat_NO = (*bat_NO) + 1;
				}
				else
				{
					while ((((OnlineLiBatt >> (*bat_NO)) & 0x01) == 0)) // 对于不在线的电池跳过
					{
						*bat_NO = (*bat_NO) + 1;
						if (*bat_NO > battID[1])
							break;
					}
					*bat_NO = (*bat_NO) + 1;
				}
			}
			else if (cir_num == Get_Third_mes)
			{

				Libattery_03H((*bat_NO), 0x1010, 10); // 读取vbus_set ibat_set 放电深度 电芯数量

				if (AllSend == 1) // 开机第一次需要访问全部电池  在线电池数与
				{
					*bat_NO = (*bat_NO) + 1;
				}
				else
				{
					while ((((OnlineLiBatt >> (*bat_NO)) & 0x01) == 0)) // 对于不在线的电池跳过
					{
						*bat_NO = (*bat_NO) + 1;
						if (*bat_NO > battID[1])
							break;
					}
					*bat_NO = (*bat_NO) + 1;
				}
			}
			else if (cir_num == Get_Fourth_mes)
			{

				Libattery_03H((*bat_NO), 0x1030, 29); // ibus ibat 循环次数 soc soh 告警状态 保护状态

				if (AllSend == 1) // 开机第一次需要访问全部电池  在线电池数与
				{
					*bat_NO = (*bat_NO) + 1;
				}
				else
				{
					while ((((OnlineLiBatt >> (*bat_NO)) & 0x01) == 0)) // 对于不在线的电池跳过
					{
						*bat_NO = (*bat_NO) + 1;
						if (*bat_NO > battID[1])
							break;
					}
					*bat_NO = (*bat_NO) + 1;
				}
			}
			else if (cir_num == Get_Fifth_mes)
			{

				Libattery_03H((*bat_NO), 0x107D, 2); // 充放回路控制 剩余放电时间

				if (AllSend == 1) // 开机第一次需要访问全部电池  在线电池数与
				{
					*bat_NO = (*bat_NO) + 1;
				}
				else
				{
					while ((((OnlineLiBatt >> (*bat_NO)) & 0x01) == 0)) // 对于不在线的电池跳过
					{
						*bat_NO = (*bat_NO) + 1;
						if (*bat_NO > battID[1])
							break;
					}
					*bat_NO = (*bat_NO) + 1;
				}
			}
			else if (cir_num == Get_Sixth_mes)
			{
				if (set_vbus_flag == 1)
				{
					Set_Vbus_BMS();
					cir_num = 1;
					return;
				}
				else
				{
					cir_num = 1;
				}
			}
		}
	}
}
// 南向通信（电池通信）
void South_Comct_Task()
{
	if (Emerg_Flag > 0) // 存在突发指令
	{
		if ((Emerg_Flag & Set_Ibat) != 0) // 充电电流系数指令
		{
			if (Pho_ExcessPower_Charge_Flag > 0)
			{
				// u8 ret = check_CLR();
				u8 ret = check_clr_manual();
				Set_Ibat_BMS(); // ibat设置
				if (ret == 1)
				{
					Set_Emerg_Flag(Set_Ibat, t_RESET);
				}
				return;
			}
			else
			{
				if (Set_Ibat_Numb <= battID[1])
				{
					check_clr_manual(); // 检查充电电流限制系数是否设置成功			//检查所有电池组 ibat_set
					Set_Ibat_BMS();		// 均充电流设置 		ibat设置
					return;
				}
			}
		}
		else if ((Emerg_Flag & Set_CMos) != 0) // 设置充电MOS
		{
			if (Pho_ExcessPower_Charge_Flag > 0)
			{
				check_mos_manual();
				Set_GroupCharge_BMS(); // 控制单个mos管的关断
				return;
			}
			else if (Set_MOS_Type == 0)
			{
				check_mos_manual();
				Set_ChargeMos_BMS(0, 0); // 控制整个mos管的关断
				return;
			}
			else // Set_MOS_Type>0
			{
				Set_ChargeMos_BMS(Set_MOS_Type, Charge_MOS_Off); // Set_MOS_Type不为0，充电MOS断开
				Set_MOS_Type = 0;
				Set_Emerg_Flag(Set_CMos, t_RESET);
				return;
			}
		}
		cir_num = Get_Twoway_DC;
	}
	else // 周期指令
	{

		// 所有电池执行完一条指令在进行下一个指令
		if (((*bat_NO) > battID[1])) // 电池数是否超过最大在线电池数
		{
			*bat_NO = 1;	   // 电池数重新置1
			if ((*cmd_NO) > 7) // 一条大指令是否被执行完 1条大指令包含7条小指令
			{

				*cmd_NO = 1; // 小指令置1
				if (cir_num >= 3)
				{
					cir_num = 1;
				}
				else
				{
					cir_num++; // 执行下一条大指令
				}
			}
			else
			{
				*cmd_NO = (*cmd_NO) + 1; // 发下一条小指令
			}
		}
		else
		{
			if (cir_num == Get_AD_Para) // 获取模拟量
			{
				switch ((*cmd_NO))
				{
				case CELL_VOL:
					Libattery_03H((*bat_NO), 0x0022, 16, circmd); // 读取16个单体电压 每个单体电压占2个字节
					break;
				case CELL_TMP:
					Libattery_03H((*bat_NO), 0x0012, 16, circmd); // 读取16个单体温度 每个单体温度占2个字节
					break;
				case BMS_WARN_STATE:
					Libattery_03H((*bat_NO), 0x1037, 5); // 读取10个字节的BMS告警状态
					break;
				case BMS_RunAndProtect_STATE:
					Libattery_03H((*bat_NO), 0x103C, 2, circmd); // 读取BMS运行状态和保护状态，每个两字节
					break;
				case CAP_SOC_SOH_CIRNUM:
					Libattery_03H((*bat_NO), 0x1032, 4); // 读取容量、soc、soh、循环次数,每个占用两个字节
					break;
				case TOT_ChargeOrDischarge_CAP_TIME_WH:
					Libattery_03H((*bat_NO), 0x1040, 12); // 读取总充容量\时间\WH、总放容量\时间\WH,每个占用4个字节
					break;
				case CELL_MaxAndMin_TMP:
					Libattery_03H((*bat_NO), 0x0005, 2, circmd); // 读取单体最高温度和最低温度,每个占用2个字节
					break;
				}

				if (AllSend == 1) // 开机第一次需要访问全部电池  在线电池数与
				{
					*bat_NO = (*bat_NO) + 1;
				}
				else
				{
					while ((((OnlineLiBatt >> (*bat_NO)) & 0x01) == 0)) // 对于不在线的电池跳过
					{
						*bat_NO = (*bat_NO) + 1;
						if (*bat_NO > battID[1])
							break;
					}
					*bat_NO = (*bat_NO) + 1;
				}
			}
			else if (cir_num == Get_Twoway_DC) // 获取双向DCDC数据
			{
				switch ((*cmd_NO))
				{
				case Vbus_Vbat:
					Libattery_03H((*bat_NO), 0x0000, 2); // 读取Vbus Vbat 每个占2个字节
					break;
				case Ibus_Ibat:
					Libattery_03H((*bat_NO), 0x1030, 2); // 读取Ibus Ibat 每个占2个字节
					break;
				case SetAndQuery:
					Libattery_03H((*bat_NO), 0x1010, 10); // 读取Vbus_set Ibus_set Pbus_set Ibat_set Vbus_set_dod 放电深度DOD 模式控制 RS485modbus地址偏移 电芯温度探头数 电芯数量设置
					break;
				case Batt_Online_Num:
					Libattery_03H((*bat_NO), 0x103F, 1, circmd); // 读取并机在线个数
					break;
				case ChargeAndDischarge_circuit:
					Libattery_03H((*bat_NO), 0x107D, 2, circmd); // 读取充电回路和放电回路的状态
					break;
				case MOS_TMP:
					Libattery_03H((*bat_NO), 0x104C, 1, circmd); // 读取MOS温度
					break;
				case Residual_Discharge_Time:
					Libattery_03H((*bat_NO), 0x1080, 1, circmd); // 读取剩余放电时间
					break;
				}

				if (AllSend == 1) // 开机第一次需要访问全部电池  在线电池数与
				{
					*bat_NO = (*bat_NO) + 1;
				}
				else
				{
					while ((((OnlineLiBatt >> (*bat_NO)) & 0x01) == 0))
					{
						*bat_NO = (*bat_NO) + 1;
						if (*bat_NO > battID[1])
							break;
					}
					*bat_NO = (*bat_NO) + 1;
				}
			}
			else if (cir_num == Set_Vbus)
			{
				if (set_vbus_flag == 1)
				{
					Set_Vbus_BMS();
					cir_num = 1;
					return;
				}
				else
				{
					cir_num = 1;
				}
			}
			else if ((cir_num == Get_Other_Mes) && (ydt1363_readOthers == 1)) // 只有上位机需要时才获取这些其他信息
			{
				switch ((*cmd_NO))
				{
				case TMP_PROBE:
					Libattery_03H((*bat_NO), 0x1036, 1); // 读取电池温度探头数
				case BMS_RUN_TIME:
					Libattery_03H((*bat_NO), 0x0209, 2); // 读取BMS运行时间（H）
				case BMS_VerAndCell_Num:
					Libattery_03H((*bat_NO), 0x0101, 15); // 读取软件版本、硬件版本、电池芯数
					break;
				case BMS_HMS:
					Libattery_03H((*bat_NO), 0x1000, 6); // 读取bms的时分秒
					break;
				case BMS_PCB_BarCode:
					Libattery_03H((*bat_NO), 0x104D, 10); // 读取PCB条码（ASCII）
					break;
				case BMS_SYS_BarCode:
					Libattery_03H((*bat_NO), 0x1065, 10); // 读取系统条码(ASCII)
					break;
				case PMaxVbus_Sn_Ibus:
					Libattery_03H((*bat_NO), 0x107F, 13); // 读取自管理Vbus最大值、sn出厂时间、并机BUS总电流
					break;
				}
				*bat_NO = (*bat_NO) + 1;
			}
		}
	}
}

/**
 * @Brief		16进制转为u16 u32 Done_u16_data[32]为两字节处理结果 Done_u32_data[16]为4字节处理结果
 * @para		data:待处理的数据 len：数据长度 type：转换类型 1：u16 2：u32
 * @return
 * @sample usage
 */
u16 Done_u16_data[32] = {0}; // 根据协议，一帧数据不会超过64个字节
u32 Done_u32_data[16] = {0}; // 根据协议，一帧数据不会超过64个字节
u8 batt_rec_No = 0;
s8 HexToU16_U32(u8 *get_data, u8 type)
{
	u8 i = 0;
	u8 len = get_data[2]; // 原始数据长度
	u8 data[64] = {0};
	u8 batNO = get_data[0] - 0XD5;
	//	memset(Done_u16_data,0,sizeof(Done_u16_data));
	//	memset(Done_u32_data,0,sizeof(Done_u32_data));
	if (get_data[1] == 0x06 || get_data[1] == 0x10) // 对于设置指令的返回值不进行处理
	{
		return -1;
	}

	if (batNO >= 1 && batNO <= battID[1])
	{
		batt_rec_No = batNO;
	}
	else
	{
		return -1;
	}
	// 获取数据段
	for (u8 p = 3; p < len + 3; p++)
	{
		data[p - 3] = get_data[p];
	}

	if (len > 64 || len % 2 != 0 || len == 0)
		return -1; // 数据过长返回 数据为奇数返回 数据长度为0也返回

	if (type == EX_U16)
	{
		for (u8 j = 0; j < len; j += 2)
		{
			Done_u16_data[i] = data[j] << 8 | data[j + 1]; // 取两个字节
			i++;
		}
		return 0;
	}
	else if (type == EX_U32)
	{
		for (u8 k = 0; k < len; k += 4)
		{
			Done_u32_data[i] = data[k] << 24 | data[k + 1] << 16 | data[k + 2] << 8 | data[k + 3]; // 取四个字节
			i++;
		}
		return 0;
	}
	else
	{
		return -1;
	}
}
/**
 * @Brief  处理BMS的告警和保护信息
 * @para
 * @return
 * @sample usage
 */
void Process_BMS_AlarmAndProtection()
{
	u8 APFlag_warn = 0, APFlag_prot = 0;
	u8 temp1 = 0, temp2 = 0;
	//   告警部分

	if (TOT_SOC <= (SafeDischargePower * 10) && TOT_SOC != 0) // SafeDischarPower 2000
	{
		if (((LiBWarnFlag >> AHSafe_FLAG) & 0x01) == 0)
		{
			addAlarm(BATSAFEOUT, 0, NO);
			LiBWarnFlag |= 1 << AHSafe_FLAG;
		}
		SafePowerFlag = 1; // 小于安全电量进行保护 保护标志位为1
	}
	else
	{
		if (((LiBWarnFlag >> AHSafe_FLAG) & 0x01) == 1)
		{
			minusAlarm(BATSAFEOUT, 0, NO);
			LiBWarnFlag &= ~(1 << AHSafe_FLAG);
		}
		SafePowerFlag = 0;
	}

	for (u8 i = 0; i < battID[1]; i++) // 电池数
	{
		if (((OnlineLiBatt >> i) & 0x01) == 0)
			continue;
		for (u8 j = 0; j < 5; j++) // 共有5个告警状态
		{
			for (u8 k = 0; k < 16; k++) // 对应告警状态下的某一位
			{
				temp1 = (AD_Quan_Data[i].State_BMS[j] >> k) & 0x01; // 对读回来的告警状态每一位进行检查

				// 剔除协议中是 “保留、预留”
				if (((j == 0) && (k == 7 || k == 8 || k == 9 || k == 10)) || ((j == 1) && (k == 3 || k == 14 || k == 15)) || ((j == 2) && (k == 10 || k == 11 || k == 12 || k == 13 || k == 14)) ||
					((j == 3) && (!(k == 1 || k == 2 || k == 3 || k == 4 || k == 7))) || ((j == 4) && (k == 15)))
				{
					continue;
				}

				switch (j + 1) // j（0-4）j+1是为了跟告警和保护状态对应
				{
				case 1:																				 // 告警状态1
					APFlag_warn = (AlarmAndProtectionFlag[i].bms_warnType1.warn1_value >> k) & 0x01; // 对相应位置检查已保存的标志位
					if (temp1 == 1)																	 // 产生告警
					{
						if (APFlag_warn == 0) // 若保存的标志位为0（之前没有出现告警）
						{
							// 添加进告警队列
							switch (k)
							{
							case 2:
								addAlarm(BATTERY_REVERSE, i + 1, BROKEN);
								LiBMSWarnNums++;
								break; // 电池反接告警  i+1是为了与实际电池的排序一致

							case 0:
							case 1:
							case 12:
							case 15:
								addAlarm(SENSOR, i + 1, BROKEN);
								LiBMSWarnNums++;
								break; // 传感器失效告警 传感器（电压采样线 电压元件 NTC断线 ADC损坏）

							case 13:
							case 14:
								addAlarm(MOS, i + 1, BROKEN);
								LiBMSWarnNums++;
								break; // BMS故障 （充放电MOS管损坏）
							}
							AlarmAndProtectionFlag[i].bms_warnType1.warn1_value |= (0x01 << k); // 将标志位置1
						}
					}
					else
					{
						if (APFlag_warn == 1) // 若保存的标志位为1（之前出现告警）
						{
							// 告警队列中删除
							switch (k)
							{
							case 2:
								minusAlarm(BATTERY_REVERSE, i + 1, BROKEN);
								LiBMSWarnNums--;
								break;

							case 0:
							case 1:
							case 12:
							case 15:
								minusAlarm(SENSOR, i + 1, BROKEN);
								LiBMSWarnNums--;
								break;

							case 13:
							case 14:
								minusAlarm(MOS, i + 1, BROKEN);
								LiBMSWarnNums--;
								break;
							}
							AlarmAndProtectionFlag[i].bms_warnType1.warn1_value &= ~(0x01 << k); // 将标志位置0
						}
					}
					break;

				case 2:																				 // 告警状态2
					APFlag_warn = (AlarmAndProtectionFlag[i].bms_warnType2.warn2_value >> k) & 0x01; // 对相应位置检查已保存的标志位
					if (temp1 == 1)
					{
						if (APFlag_warn == 0) // 若标志位为0
						{
							switch (k)
							{
							case 8:
							case 6:
								addAlarm(Cell_OverTEMP, i + 1, PROTECT);
								LiBMSWarnNums++;
								break; // 电芯过温保护

							case 9:
							case 7:
								addAlarm(Cell_LowTEMP, i + 1, PROTECT);
								LiBMSWarnNums++;
								break; // 电芯欠温保护
							}
							AlarmAndProtectionFlag[i].bms_warnType2.warn2_value |= (0x01 << k); // 将标志位置1
						}
					}
					else
					{
						if (APFlag_warn == 1) // 若标志位为0
						{
							switch (k)
							{
							case 8:
							case 6:
								minusAlarm(Cell_OverTEMP, i + 1, PROTECT);
								LiBMSWarnNums--;
								break; // 电芯过温保护

							case 9:
							case 7:
								minusAlarm(Cell_LowTEMP, i + 1, PROTECT);
								LiBMSWarnNums--;
								break; // 电芯欠温保护
							}
							AlarmAndProtectionFlag[i].bms_warnType2.warn2_value &= ~(0x01 << k);
						}
					}
					break;

				case 3:																				 // 告警状态3
					APFlag_warn = (AlarmAndProtectionFlag[i].bms_warnType3.warn3_value >> k) & 0x01; // 对相应位置检查已保存的标志位
					if (temp1 == 1)
					{
						if (APFlag_warn == 0) // 若标志位为0
						{
							// 添加进告警队列
							switch (k)
							{
							case 5:
								addAlarm(MosOverTemp, i + 1, PROTECT);
								LiBMSWarnNums++;
								break; // mos过温保护
							case 6:
								addAlarm(MosLowTemp, i + 1, PROTECT);
								LiBMSWarnNums++;
								break; // mos低温保护

							case 8:
								addAlarm(BMS_ENV_OVERTEMP, i + 1, PROTECT);
								LiBMSWarnNums++;
								break; // 环境高温保护
							case 9:
								addAlarm(BMS_ENV_LOWTEMP, i + 1, PROTECT);
								LiBMSWarnNums++;
								break; // 环境低温保护
							}
							AlarmAndProtectionFlag[i].bms_warnType3.warn3_value |= (0x01 << k); // 将标志位置1
						}
					}
					else
					{
						if (APFlag_warn == 1) // 若标志位为0
						{
							switch (k)
							{
							case 5:
								minusAlarm(MosOverTemp, i + 1, PROTECT);
								LiBMSWarnNums--;
								break; // mos过温保护
							case 6:
								minusAlarm(MosLowTemp, i + 1, PROTECT);
								LiBMSWarnNums--;
								break; // mos低温保护

							case 8:
								minusAlarm(BMS_ENV_OVERTEMP, i + 1, PROTECT);
								LiBMSWarnNums--;
								break; // 环境高温保护
							case 9:
								minusAlarm(BMS_ENV_LOWTEMP, i + 1, PROTECT);
								LiBMSWarnNums--;
								break; // 环境低温保护
							}
							AlarmAndProtectionFlag[i].bms_warnType3.warn3_value &= ~(0x01 << k); // 将标志位置1
						}
					}
					break;

				case 4:																				 // 告警状态4
					APFlag_warn = (AlarmAndProtectionFlag[i].bms_warnType4.warn4_value >> k) & 0x01; // 对相应位置检查已保存的标志位
					if (temp1 == 1)
					{
						if (APFlag_warn == 0) // 若标志位为0
						{
							// 添加进告警队列
							if (k == 4)
							{
								addAlarm(FUSES, i + 1, BROKEN); // 熔丝告警
								LiBMSWarnNums++;
							}
							AlarmAndProtectionFlag[i].bms_warnType4.warn4_value |= (0x01 << k); // 将标志位置1
						}
					}
					else
					{
						if (APFlag_warn == 1) // 若标志位为1
						{
							// 添加进告警队列
							if (k == 4)
							{
								minusAlarm(FUSES, i + 1, BROKEN); // 熔丝告警
								LiBMSWarnNums--;
							}
							AlarmAndProtectionFlag[i].bms_warnType4.warn4_value &= ~(0x01 << k); // 将标志位置0
						}
					}
					break;

				case 5:																				 // 告警状态5
					APFlag_warn = (AlarmAndProtectionFlag[i].bms_warnType5.warn5_value >> k) & 0x01; // 对相应位置检查已保存的标志位
					if (temp1 == 1)
					{
						if (APFlag_warn == 0) // 若标志位为0
						{
							// 添加进告警队列
							switch (k)
							{
							case 11:
								addAlarm(SOC, i + 1, LOW_);
								LiBMSWarnNums++;
								break; // SOC低
							case 12:
								addAlarm(DiffVol, i + 1, HIGH_);
								LiBMSWarnNums++;
								break; // 压差高
							}
							AlarmAndProtectionFlag[i].bms_warnType5.warn5_value |= (0x01 << k); // 将标志位置1
						}
					}
					else
					{
						if (APFlag_warn == 1) // 若标志位为0
						{
							// 添加进告警队列
							switch (k)
							{
							case 11:
								minusAlarm(SOC, i + 1, LOW_);
								LiBMSWarnNums--;
								break; // SOC低
							case 12:
								minusAlarm(DiffVol, i + 1, HIGH_);
								LiBMSWarnNums--;
								break; // 压差高
							}
							AlarmAndProtectionFlag[i].bms_warnType5.warn5_value &= ~(0x01 << k); // 将标志位置0
						}
					}
					break;
				}
			}
		}

		// 保护部分
		for (u8 k = 0; k < 16; k++)
		{
			temp2 = (AD_Quan_Data[i].BMS_Protect_state >> k) & 0x01;							 // 获取每一位的保护信息
			APFlag_prot = (AlarmAndProtectionFlag[i].bms_protType.protection_value >> k) & 0x01; // 检查已保存的标志位
			if (temp2 == 1)
			{
				if (APFlag_prot == 0)
				{
					switch (k)
					{
					case 0:
						addAlarm(MONOMER_OverVOL, i + 1, PROTECT);
						LiBMSWarnNums++;
						break;
					case 1:
						addAlarm(TOTVOL_OverVOL, i + 1, PROTECT);
						LiBMSWarnNums++;
						break;
					case 2:
						addAlarm(MONOMER_LowVOL, i + 1, PROTECT);
						LiBMSWarnNums++;
						break;
					case 3:
						addAlarm(TOTVOL_LowVOL, i + 1, PROTECT);
						LiBMSWarnNums++;
						break;

					case 4:
					case 5:
						addAlarm(ChargeOverCurrent, i + 1, PROTECT);
						LiBMSWarnNums++;
						break;
					case 6:
					case 7:
						addAlarm(DisOverCurrent, i + 1, PROTECT);
						LiBMSWarnNums++;
						break;
					}
					AlarmAndProtectionFlag[i].bms_protType.protection_value |= (0x01 << k); // 将标志位置1
				}
			}
			else
			{
				if (APFlag_prot == 1)
				{
					switch (k)
					{
					case 0:
						minusAlarm(MONOMER_OverVOL, i + 1, PROTECT);
						LiBMSWarnNums--;
						break;
					case 1:
						minusAlarm(TOTVOL_OverVOL, i + 1, PROTECT);
						LiBMSWarnNums--;
						break;
					case 2:
						minusAlarm(MONOMER_LowVOL, i + 1, PROTECT);
						LiBMSWarnNums--;
						break;
					case 3:
						minusAlarm(TOTVOL_LowVOL, i + 1, PROTECT);
						LiBMSWarnNums--;
						break;

					case 4:
					case 5:
						minusAlarm(ChargeOverCurrent, i + 1, PROTECT);
						LiBMSWarnNums--;
						break;
					case 6:
					case 7:
						minusAlarm(DisOverCurrent, i + 1, PROTECT);
						LiBMSWarnNums--;
						break;
					}
					AlarmAndProtectionFlag[i].bms_protType.protection_value &= ~(0x01 << k); // 将标志位置1
				}
			}
		}
	}
}
void *DuleWithDataBatteryF(u8 *pdat, u16 *plen)
{
	u8 len = 0, battNumber = 0;
	u16 crc_check = 0, crc_H = 0, crc_L = 0, crc = 0;

	// 校验码计算
	if (pdat[1] == 0x03)
	{
		len = 3 + pdat[2];
	}
	else if (pdat[1] == 0x06)
	{
		len = 6;
	}
	else if (pdat[1] == 0x10)
	{
		len = 7 + pdat[6];
	}

	crc_H = pdat[len];
	crc_L = pdat[len + 1];
	crc = crc_L << 8 | crc_H;

	crc_check = count_CRC(pdat, len);
	if (crc_check != crc)
	{
		return NULL; // 校验失败，退出
	}
	
	//标记电池有协议	
	battHasComm = 1;

	// 记录在线电池编号
	battNumber = pdat[0] - 0xD6;
	if (battNumber < 32)
		OnlineLiBatt |= 0x01 << battNumber;
	OnlineLiBattCounter[battNumber] = 30; // 给对应的电池分配一个在线计数器 30s

	if (cir_num == Get_First_mes)
	{
		if (HexToU16_U32(pdat, EX_U16) == 0)
		{
			Power_Monitoring_Para_Bat[batt_rec_No - 1].Vbus = Done_u16_data[0]; // 读取Vbus
			Power_Monitoring_Para_Bat[batt_rec_No - 1].Vbat = Done_u16_data[1]; // 读取Vbat

			AD_Quan_Data[batt_rec_No - 1].Mono_Tempt_Max = Done_u16_data[5]; // 读取单体温度最大值
			AD_Quan_Data[batt_rec_No - 1].Mono_Tempt_Min = Done_u16_data[6]; // 读取单体温度最小值
		}
		memset(&Done_u16_data, 0, sizeof(Done_u16_data)); // 清空数据
	}
	else if (cir_num == Get_Second_mes)
	{
		if (HexToU16_U32(pdat, EX_U16) == 0)
		{
			for (u8 i = 0; i < 16; i++) // 根据协议最大16串电池,每个单体电压占用两个字节
			{
				AD_Quan_Data[batt_rec_No - 1].Monomer_Voltage[i] = Done_u16_data[i]; // 读取16个单体电压 每个单体电压2个字节
			}

			for (u8 j = 0; j < 16; j++) // 根据协议最大16串电池,每个单体电压占用两个字节
			{
				AD_Quan_Data[batt_rec_No - 1].Monomer_Voltage[j] = Done_u16_data[16 + j]; // 读取16个单体温度 每个单体电压2个字节
			}
		}
		memset(&Done_u16_data, 0, sizeof(Done_u16_data)); // 清空数据
	}
	else if (cir_num == Get_Third_mes)
	{
		if (HexToU16_U32(pdat, EX_U16) == 0)
		{
			Power_Monitoring_Para_Bat[batt_rec_No - 1].Vbus_set = Done_u16_data[0];	   // vbus
			Power_Monitoring_Para_Bat[batt_rec_No - 1].Ibus_set = Done_u16_data[1];	   // ibus_set
			Power_Monitoring_Para_Bat[batt_rec_No - 1].Pbus_set = Done_u16_data[2];	   // pbus_set
			Power_Monitoring_Para_Bat[batt_rec_No - 1].Ibat_set = Done_u16_data[3];	   // ibat_set
			Power_Monitoring_Para_Bat[batt_rec_No - 1].D_Vbus_set = Done_u16_data[4];  // Vbus_set_dod
			Power_Monitoring_Para_Bat[batt_rec_No - 1].Battery_DOD = Done_u16_data[5]; // 放电深度
			Power_Monitoring_Para_Bat[batt_rec_No - 1].D_Vbus_set = Done_u16_data[6];  // Vbus_set_dod
		}
		memset(&Done_u16_data, 0, sizeof(Done_u16_data)); // 清空数据
	}
	else if (cir_num == Get_Fourth_mes)
	{
		if (HexToU16_U32(pdat, EX_U16) == 0)
		{
			Power_Monitoring_Para_Bat[batt_rec_No - 1].Ibus = Done_u16_data[0]; // Ibus
			Power_Monitoring_Para_Bat[batt_rec_No - 1].Ibat = Done_u16_data[1]; // Ibat
																				// 电池满充容量2
			AD_Quan_Data[batt_rec_No - 1].Cycles = Done_u16_data[3]; // 读循环次数
			AD_Quan_Data[batt_rec_No - 1].SOC = Done_u16_data[4];	 // SOC
			AD_Quan_Data[batt_rec_No - 1].SOH = Done_u16_data[5];	 // SOH
																  // 电池温度探头数6
			for (u8 i = 0; i < 5; i++)
			{
				AD_Quan_Data[batt_rec_No - 1].State_BMS[i] = Done_u16_data[7 + i]; // 读取BMS告警状态 每个占2个字节
			}

			AD_Quan_Data[batt_rec_No - 1].BMS_Protect_state = Done_u16_data[12]; // 保护状态
			AD_Quan_Data[batt_rec_No - 1].BMS_Running_state = Done_u16_data[13]; // 运行状态
																				 // 预留14
			Power_Monitoring_Para_Bat[batt_rec_No - 1].BattOnlineNum = Done_u16_data[15];							// 在线并机数
			AD_Quan_Data[batt_rec_No - 1].Total_Charge_Capacity = ((Done_u16_data[16] << 16) & Done_u16_data[17]);	// 读取总充容量
			AD_Quan_Data[batt_rec_No - 1].Total_Dischar_Capacity = ((Done_u16_data[18] << 16) & Done_u16_data[19]); // 读取总放容量

			AD_Quan_Data[batt_rec_No - 1].Total_Charge_Time = ((Done_u16_data[20] << 16) & Done_u16_data[21]);	// 读取总充时间
			AD_Quan_Data[batt_rec_No - 1].Total_Dischar_Time = ((Done_u16_data[22] << 16) & Done_u16_data[23]); // 读取总放时间

			AD_Quan_Data[batt_rec_No - 1].Total_Charge_Wh = ((Done_u16_data[24] << 16) & Done_u16_data[25]);  // 总充WH
			AD_Quan_Data[batt_rec_No - 1].Total_Dischar_Wh = ((Done_u16_data[26] << 16) & Done_u16_data[27]); // 总放WH

			Power_Monitoring_Para_Bat[batt_rec_No - 1].MOS_temp = Done_u16_data[28]; // MOS管温度
		}
		memset(&Done_u16_data, 0, sizeof(Done_u16_data)); // 清空数据
	}
	else if (cir_num == Get_Fifth_mes)
	{
		if (HexToU16_U32(pdat, EX_U16) == 0)
		{
			Power_Monitoring_Para_Bat[batt_rec_No - 1].Charge_circuit = Done_u16_data[0];	 // 充电回路控制
			Power_Monitoring_Para_Bat[batt_rec_No - 1].Discharge_circuit = Done_u16_data[1]; // 放电回路控制
		}
		memset(&Done_u16_data, 0, sizeof(Done_u16_data)); // 清空数据
	}
}

void *DuleWithDataBattery(u8 *pdat, u16 *plen)
{
	u8 len = 0, battNumber = 0;
	u16 crc_check = 0, crc_H = 0, crc_L = 0, crc = 0;

	// 校验码计算
	if (pdat[1] == 0x03)
	{
		len = 3 + pdat[2];
	}
	else if (pdat[1] == 0x06)
	{
		len = 6;
	}
	else if (pdat[1] == 0x10)
	{
		len = 7 + pdat[6];
	}

	crc_H = pdat[len];
	crc_L = pdat[len + 1];
	crc = crc_L << 8 | crc_H;

	crc_check = count_CRC(pdat, len);
	if (crc_check != crc)
	{
		return NULL; // 校验失败，退出
	}

	// 记录在线电池编号
	battNumber = pdat[0] - 0xD6;
	if (battNumber < 32)
		OnlineLiBatt |= 0x01 << battNumber;
	OnlineLiBattCounter[battNumber] = 30; // 给对应的电池分配一个在线计数器 30s

	if (cir_num == Get_AD_Para)
	{
		switch ((*cmd_NO))
		{
		case CELL_VOL:

			if (HexToU16_U32(pdat, EX_U16) == 0)
			{
				for (u8 i = 0; i < 16; i++) // 根据协议最大16串电池,每个单体电压占用两个字节
				{
					AD_Quan_Data[batt_rec_No - 1].Monomer_Voltage[i] = Done_u16_data[i]; // 读取16个单体电压 每个单体电压2个字节
				}
			}

			break;
		case CELL_TMP:

			if (HexToU16_U32(pdat, EX_U16) == 0)
			{

				for (u8 i = 0; i < 16; i++) // 根据协议最大16串电池,每个单体温度占用两个字节
				{
					AD_Quan_Data[batt_rec_No - 1].TemP[i] = Done_u16_data[i]; // 读取16个单体温度 每个单体温度占2个字节
				}
			}
			break;
		case BMS_WARN_STATE:

			if (HexToU16_U32(pdat, EX_U16) == 0)
			{

				for (u8 i = 0; i < 5; i++)
				{
					AD_Quan_Data[batt_rec_No - 1].State_BMS[i] = Done_u16_data[i]; // 读取BMS告警状态 每个占2个字节
					if (AD_Quan_Data[batt_rec_No - 1].State_BMS[0] != 0x0080 && AD_Quan_Data[batt_rec_No - 1].State_BMS[0] != 0x0000)
					{
						// u8 abc = 1;
					}
				}
			}
			break;

		case BMS_RunAndProtect_STATE:

			if (HexToU16_U32(pdat, EX_U16) == 0)
			{ // 读取两字节的BMS运行状态和两字节的保护状态
				AD_Quan_Data[batt_rec_No - 1].BMS_Protect_state = Done_u16_data[0];
				AD_Quan_Data[batt_rec_No - 1].BMS_Running_state = Done_u16_data[1];
			}
			break;
		case CAP_SOC_SOH_CIRNUM:

			if (HexToU16_U32(pdat, EX_U16) == 0)
			{
				for (u8 i = 0; i < 4; i++) // 读取容量、循环次数、soc、soh,每个占用两个字节
				{
					if (i == 0)
					{
						AD_Quan_Data[batt_rec_No - 1].Total_Battery_Capacity = Done_u16_data[i]; // 读取容量
					}
					else if (i == 1)
					{
						AD_Quan_Data[batt_rec_No - 1].Cycles = Done_u16_data[i]; // 读循环次数
					}
					else if (i == 2)
					{
						AD_Quan_Data[batt_rec_No - 1].SOC = Done_u16_data[i]; // 读SOC
					}
					else if (i == 3)
					{
						AD_Quan_Data[batt_rec_No - 1].SOH = Done_u16_data[i]; // 读SOH
					}
				}
			}
			break;
		case TOT_ChargeOrDischarge_CAP_TIME_WH:

			if (HexToU16_U32(pdat, EX_U32) == 0)
			{
				for (u8 i = 0; i < 6; i++) // 读取总充容量\时间\WH、总放容量\时间\WH,每个占用4个字节
				{
					if (i == 0)
					{
						AD_Quan_Data[batt_rec_No - 1].Total_Charge_Capacity = Done_u32_data[i]; // 读取总充容量
					}
					else if (i == 1)
					{
						AD_Quan_Data[batt_rec_No - 1].Total_Dischar_Capacity = Done_u32_data[i]; // 读总放容量
					}
					else if (i == 2)
					{
						AD_Quan_Data[batt_rec_No - 1].Total_Charge_Time = Done_u32_data[i]; // 读总充时间
					}
					else if (i == 3)
					{
						AD_Quan_Data[batt_rec_No - 1].Total_Dischar_Time = Done_u32_data[i]; // 读总放时间
					}
					else if (i == 4)
					{
						AD_Quan_Data[batt_rec_No - 1].Total_Charge_Wh = Done_u32_data[i]; // 读总充WH
					}
					else if (i == 5)
					{
						AD_Quan_Data[batt_rec_No - 1].Total_Dischar_Wh = Done_u32_data[i]; // 读总放WH
					}
				}
			}
			break;
		case CELL_MaxAndMin_TMP:

			if (HexToU16_U32(pdat, EX_U16) == 0)
			{
				for (u8 i = 0; i < 2; i++) // 读取单体最高、最低温度
				{
					if (i == 0)
					{
						AD_Quan_Data[batt_rec_No - 1].Mono_Tempt_Max = Done_u16_data[i]; // 读取单体最高温度
					}
					else if (i == 1)
					{
						AD_Quan_Data[batt_rec_No - 1].Mono_Tempt_Min = Done_u16_data[i]; // 读取单体最低温度
					}
				}
			}
			break;
		}
	}
	else if (cir_num == Get_Twoway_DC)
	{
		switch ((*cmd_NO))
		{
		case Vbus_Vbat:

			if (HexToU16_U32(pdat, EX_U16) == 0)
			{
				Power_Monitoring_Para_Bat[batt_rec_No - 1].Vbus = Done_u16_data[0]; // 读取Vbus
				Power_Monitoring_Para_Bat[batt_rec_No - 1].Vbat = Done_u16_data[1]; // 读取Vbat
			}
			break;
		case Ibus_Ibat:

			if (HexToU16_U32(pdat, EX_U16) == 0)
			{
				Power_Monitoring_Para_Bat[batt_rec_No - 1].Ibus = Done_u16_data[0]; // 读取Ibus
				Power_Monitoring_Para_Bat[batt_rec_No - 1].Ibat = Done_u16_data[1]; // 读取Ibat
			}
			break;
		case SetAndQuery:

			if (HexToU16_U32(pdat, EX_U16) == 0)
			{
				for (u8 i = 0; i < 6; i++) // 读取Vbus_set Ibus_set Pbus_set Ibat_set Vbus_set_dod 放电深度DOD  每个占2个字节
				{
					if (i == 0)
					{
						Power_Monitoring_Para_Bat[batt_rec_No - 1].Vbus_set = Done_u16_data[i]; // 读取vbus_set
					}
					else if (i == 1)
					{
						Power_Monitoring_Para_Bat[batt_rec_No - 1].Ibus_set = Done_u16_data[i];
					}
					else if (i == 2)
					{
						Power_Monitoring_Para_Bat[batt_rec_No - 1].Pbus_set = Done_u16_data[i];
					}
					else if (i == 3)
					{
						Power_Monitoring_Para_Bat[batt_rec_No - 1].Ibat_set = Done_u16_data[i];
					}
					else if (i == 4)
					{
						Power_Monitoring_Para_Bat[batt_rec_No - 1].D_Vbus_set = Done_u16_data[i]; // Vbus电压阶梯设定值
					}
					else if (i == 5)
					{
						Power_Monitoring_Para_Bat[batt_rec_No - 1].Battery_DOD = Done_u16_data[i];
					}
				}
			}
			break;
		case Batt_Online_Num: // 读取在线电池数

			if (HexToU16_U32(pdat, EX_U16) == 0)
			{
				Power_Monitoring_Para_Bat[batt_rec_No - 1].BattOnlineNum = Done_u16_data[0];
			}
			break;
		case ChargeAndDischarge_circuit: // 充放回路控制

			if (HexToU16_U32(pdat, EX_U16) == 0)
			{
				Power_Monitoring_Para_Bat[batt_rec_No - 1].Charge_circuit = Done_u16_data[0];
				Power_Monitoring_Para_Bat[batt_rec_No - 1].Discharge_circuit = Done_u16_data[1];
			}
			break;
		case MOS_TMP: // MOS管温度

			if (HexToU16_U32(pdat, EX_U16) == 0)
			{
				Power_Monitoring_Para_Bat[batt_rec_No - 1].MOS_temp = Done_u16_data[0];
			}
			break;
		case Residual_Discharge_Time: // 剩余放电时间

			if (HexToU16_U32(pdat, EX_U16) == 0)
			{
				Power_Monitoring_Para_Bat[batt_rec_No - 1].RemDischargeTime = Done_u16_data[0];
			}
			break;
		}
	}
}

/**
 * @Brief 切换时段
 * @para
 * @return
 * @sample usage
 */
u8 pre_mode_manual = 0, pre_clr_manual = 0, pre_stagger_mode = 0, pre_onlineBatNum = 0;
extern u8 calAHFlag;
extern u8 ModeSwitch_Flag;
extern u8 CurrentVGet_FLag;
extern Queue<u8> priorityThatWarning;
u32 currentCapacity = 0;
void calc_InDischarAH_manual()
{
	u32 inah_temp = 0;
	u8 cur_battOnlineNum = 0;
	u8 cur_mode = gsPeakTimeInteval[cur_b].st_tyclr[cur_s].st_type;
	u8 cur_clr = gsPeakTimeInteval[cur_b].st_tyclr[cur_s].st_clr;
	u8 count = 0;
	u8 nextFlag = 0;

	for (u8 i = 0; i < 32; i++)
	{
		if (Power_Monitoring_Para_Bat[i].BattOnlineNum != 0)
		{
			cur_battOnlineNum = Power_Monitoring_Para_Bat[i].BattOnlineNum; // 当前在线电池数
			break;
		}
	}

	for (u8 i = 0; i < 32; i++)
	{
		if (AD_Quan_Data[i].Total_Dischar_Capacity != 0)
		{
			nextFlag = 1; // 读到锂电池总放信息
			break;
		}
	}

	if ((pre_mode_manual == cur_mode) && (pre_clr_manual == cur_clr) && (pre_stagger_mode == ACRunMode) && (pre_onlineBatNum == cur_battOnlineNum) && calAHFlag == 0)
	{
		return;
	}
	else
	{
		if (nextFlag == 0 && battHasComm == 1) // 未获取到模拟量信息不做判断
		{
			return;
		}
		else
		{

			for (int i = 0; i < battID[1]; i++)
			{
				if (AD_Quan_Data[i].Total_Dischar_Capacity != 0)
				{
					count++;
					inah_temp += AD_Quan_Data[i].Total_Dischar_Capacity;
				}
				else
				{
					continue;
				}
			}

			// 确保所有电池的总放都读取到后再参与到时段电量的计算
			if (count == cur_battOnlineNum)
			{
				InDischarAH = inah_temp;
				pre_onlineBatNum = cur_battOnlineNum;
				count = 0;
				calAHFlag = 0;
			}
			else
			{
				InDischarAH = 0;
			}
			disCap = 0;
			AHUsedOutFlag = 0;		  // 保证市电停电和切换错峰时可以正常计算总放
			if (char_error_flag == 0) // 停电后不进行错峰转换
			{
				//充放电切换才情况队列
				if(SysCurState_para.cur_typeAndclr.st_type == Discharge_mode)
				{
					currentCapacity = 0;
					if(gsPeakTimeInteval[cur_b].st_tyclr[cur_s].st_type != Discharge_mode)
					{
						priorityThatWarning.clear();
						CurrentVGet_FLag = 0;
					}
				}
				else
				{
					currentCapacity = Remain_Cap;
					if(gsPeakTimeInteval[cur_b].st_tyclr[cur_s].st_type == Discharge_mode)
					{
						priorityThatWarning.clear();
					}
				}

				pre_mode_manual = cur_mode;
				pre_clr_manual = cur_clr;
				pre_stagger_mode = ACRunMode;
				ModeSwitch_Flag = 0;	
				
				// 模式切换要重新赋值
				SysCurState_para.cur_stagger = ACRunMode;													// 当前错峰模式
				SysCurState_para.cur_typeAndclr.st_type = gsPeakTimeInteval[cur_b].st_tyclr[cur_s].st_type; // 当前充放模式
				SysCurState_para.cur_typeAndclr.st_clr = gsPeakTimeInteval[cur_b].st_tyclr[cur_s].st_clr;
				CLR_Now = gsPeakTimeInteval[cur_b].st_tyclr[cur_s].st_clr;
				Fun_Clear_Pho_ChargeCur();
			}
		}
	}
}

extern u8 vol_setCount;
u8 check_vbus_manual()
{
	s32 I_set;
	//	float i_temp3, i_temp4 = 0;
	float i_temp = RealTimeBatcur; // RealTimeBatcur 统计实时的电池总电流
								   //	TypeAndClr temp = gsPeakTimeInteval[cur_b].st_tyclr[cur_s];
	u8 BatHostAddrIndex = 0, conut_temp, conut_temp2;
	u8 Online_batt = 0, breaker_warn = 0;
	// 检查电池组主机地址索引   第一个在线电池的地址
	for (int i = 0; i < battID[1]; i++)
	{
		if (Power_Monitoring_Para_Bat[i].BattOnlineNum > 0)
		{
			BatHostAddrIndex = i;
			Online_batt = Power_Monitoring_Para_Bat[i].BattOnlineNum;
			break;
		}
	}

	// Power_Monitoring_Para_Bat 电池设置参数
	if ((char_error_flag == 1 || gWorkShiftMode == 0) && Power_Monitoring_Para_Bat[BatHostAddrIndex].Vbus_set == BattMinDV) // 充电异常状态下 电压设置均为49.5 错峰不使能
	{
		return 1;
	}
	else if ((char_error_flag == 1 || gWorkShiftMode == 0) && Power_Monitoring_Para_Bat[BatHostAddrIndex].Vbus_set != BattMinDV)
	{
		return 0;
	}

	if (SysCurState_para.cur_typeAndclr.st_type == 0) // 可充
	{
		if (Power_Monitoring_Para_Bat[BatHostAddrIndex].Vbus_set == BattMinDV)
			return 1;
		else
			return 0;
	}
	else
	{
		conut_temp = Online_batt;
		conut_temp2 = Online_batt;
		for (int i = 0; i < battID[1]; i++)
		{
			breaker_warn = AD_Quan_Data[i].State_BMS[3] & 0x0010;													  // 断路器
			if (AD_Quan_Data[i].SOC == 10000 || breaker_warn == 1 || Power_Monitoring_Para_Bat[i].BattOnlineNum == 0) // 电池满电、断路器告警、电池掉线
				conut_temp--;
			if (breaker_warn != 1)
				conut_temp2--; // 没有告警的电池数量
		}
		if (SysCurState_para.cur_typeAndclr.st_type == 3) // 不充不放
		{
			if ((i_temp > -150 && i_temp < 150) || (*(pMonitor->m_psysV)) <= BattMinDV + 20) // *(pMonitor -> m_psysV) 获取系统电压
				return 1;
			else
				return 0;
		}
		else if (SysCurState_para.cur_typeAndclr.st_type == 1) // 充电时
		{

			if ((Pho_ExcessPower_Charge_Flag == INCREASE_CHARGE_CUR) ||
				(Pho_ExcessPower_Charge_Flag == RETURN_BACK) ||
				(Pho_ExcessPower_Charge_Flag == KEEP_NOW_CUR))
			{
				if (Power_Monitoring_Para_Bat[BatHostAddrIndex].Vbus_set != 5250)
					return 0;
				else
					return 1;
			}

			I_set = (SysCurState_para.cur_typeAndclr.st_clr * batt_cap * conut_temp);

			// 最大允许每个电池电流偏差1.5A
			if ((i_temp < (I_set - (conut_temp * 150))) && ((*(pMonitor->m_psysV)) > BattMinDV))
				return 0;
			else
				return 1;
		}
		else if (SysCurState_para.cur_typeAndclr.st_type == 2) // 放电设置
		{
			//			i_temp3 = (float)(SysCurState_para.cur_typeAndclr.st_clr * batt_cap * conut_temp2) / 100;
			//			i_temp4 = i_temp / 100;
			//			if (Power_Monitoring_Para_Bat[BatHostAddrIndex].Vbus_set >= BattMaxDV - 10 && Power_Monitoring_Para_Bat[BatHostAddrIndex].Vbus_set <= BattMaxDV + 10) // 5-18DT??
			//				return 1;
			//			else
			//				return 0;

			// 下发设置指令后等待延时过后再检查，防止多次下发
			if (offsetChangeFlag == 0x10 && vol_setCount != 0)
			{
				return 1;
			}

			// vbus_set超出范围 监控重设放电压差
			if (Power_Monitoring_Para_Bat[BatHostAddrIndex].Vbus_set > BattMaxDV || Power_Monitoring_Para_Bat[BatHostAddrIndex].Vbus_set < BattMinDV || (offsetChangeFlag & 0x01) == 1)
				return 0;
			else
			{
				if (Power_Monitoring_Para_Bat[BatHostAddrIndex].Vbus_set >= v_dischar - 10 && Power_Monitoring_Para_Bat[BatHostAddrIndex].Vbus_set <= v_dischar + 10)
				{
					offsetChangeFlag = 0;
					return 1;
				}
				else
					return 0;
			}
		}
		return 1;
	}
}

void get_send_addr(u8 type1, u8 in_numb)
{
	u8 j, temp, f_temp = 0;
	temp = battID[1];
	if (type1 == 1) // 清除地址
	{
		for (j = 0; j < temp; j++)
		{
			if (send_addr[j] == in_numb)
			{
				send_addr[j] = 0;
				send_addr[32]--;
				// memcpy(&send_addr[j],&send_addr[j+1],(32-(j+1)));
				// for(  )

				break;
			}
		}
	}
	else // 添加地址
	{
		for (j = 0; j < temp; j++)
		{
			if (send_addr[j] == in_numb)
			{
				f_temp = 1; // 要发送的地址已经存在队列中
				break;
			}
		}
		for (j = 0; j < temp; j++)
		{
			if (send_addr[j] == 0 && f_temp == 0)
			{
				send_addr[j] = in_numb;
				send_addr[32]++; // 需要发送的地址总数
				break;
			}
		}
	}
}

/**
 * 检查充电MOS管
 */
u8 check_mos_manual()
{
	u8 bat_temp, rtr = 1;
	bat_temp = battID[1];
	// check_temp = check_vbus_manual();
	//	TypeAndClr temp = gsPeakTimeInteval[cur_b].st_tyclr[cur_s];

	// Power_Monitoring_Para_Bat[i].State_BMS[2] & 0x0080;

	if (SysCurState_para.cur_typeAndclr.st_type == 1 || SysCurState_para.cur_typeAndclr.st_type == 0) //					if (temp.st_type == 1 || H_Charge_Flag == 1)
	{
		if (((Pho_ExcessPower_Charge_Flag == INCREASE_CHARGE_CUR) ||
			 (Pho_ExcessPower_Charge_Flag == RETURN_BACK) ||
			 (Pho_ExcessPower_Charge_Flag == KEEP_NOW_CUR)) &&
			Single_ChargeBat_Add > 0)
		{

			for (u8 i = 0; i < battID[1]; i++)
			{
				if (Power_Monitoring_Para_Bat[i].BattOnlineNum > 0 &&
					((Pho_ExcessPower_ChargeCur[i] > 0 && (AD_Quan_Data[i].State_BMS[2] & 0x0002) != 0) || // 该组电池应该打开充电MOS && 实际充电MOS关闭
					 (Pho_ExcessPower_ChargeCur[i] == 0 && (AD_Quan_Data[i].State_BMS[2] & 0x0002) == 0))) // 该组电池应该关闭充电MOS && 实际充电MOS打开
				{
					return 0;
				}
			}
			return 1;
		}

		// check_temp == 1   电压设置成功
		for (int i = 0; i < bat_temp; i++)
		{ // 强制充电MOS开启 单体过压保护 充电 充电MOS导通 电池在线
			if ((AD_Quan_Data[i].State_BMS[2] & 0x0001) != 0 || (AD_Quan_Data[i].BMS_Protect_state & 0x0001) != 0 ||
				(AD_Quan_Data[i].State_BMS[1] & 0x0001) != 0 ||
				((AD_Quan_Data[i].State_BMS[1] & 0x1000) == 0 && Power_Monitoring_Para_Bat[i].BattOnlineNum != 0)) // 删掉了 Battery_State_Now[i].tmpt_fault == 1
			{

				get_send_addr(1, i + 1); // 删除地址

				continue;
			}
			else if (Power_Monitoring_Para_Bat[i].BattOnlineNum != 0)
			{
				get_send_addr(0, i + 1); // 添加地址
				rtr = 0;
			}
		}
		return rtr;
	}
	else if (SysCurState_para.cur_typeAndclr.st_type == 2 || SysCurState_para.cur_typeAndclr.st_type == 3) // 放电、不充不放应该关闭充电MOS管 else if (temp.st_type == 2 || H_Dischar_Flag == 1 || temp.st_type == 3)
	{
		for (int i = 0; i < bat_temp; i++)
		{
			if ((AD_Quan_Data[i].State_BMS[2] & 0x0002) != 0) // 强制充电mos管关闭
			{
				get_send_addr(1, i + 1); // 删除地址，不需要设置MOS管
				continue;
			}
			else if (Power_Monitoring_Para_Bat[i].BattOnlineNum != 0)
			{
				get_send_addr(0, i + 1); // 添加地址，需要设置MOS管
				rtr = 0;
			}
		}
		return rtr;
	}
	return 1;
}

/**
 * 检查充电系数  1成功 0失败
 */
u8 check_clr_manual()
{
	u8 bat_temp = battID[1];
	u16 charge_data = 0;
	float cap_temp;
	cap_temp = batt_cap; // 电池容量
	cap_temp = cap_temp / 10;
	//	TypeAndClr tmp;
	//	tmp.st_clr = gsPeakTimeInteval[cur_b].st_tyclr[cur_s].st_clr;
	//	tmp.st_type = gsPeakTimeInteval[cur_b].st_tyclr[cur_s].st_type;

	if (SysCurState_para.cur_typeAndclr.st_type == 2 || SysCurState_para.cur_typeAndclr.st_type == 3)
	{
		return 1;
	}
	else if (SysCurState_para.cur_typeAndclr.st_type == 1 && ((Pho_ExcessPower_Charge_Flag == INCREASE_CHARGE_CUR) ||
															  (Pho_ExcessPower_Charge_Flag == RETURN_BACK) ||
															  (Pho_ExcessPower_Charge_Flag == KEEP_NOW_CUR)))
	{
		// 检查电池组是否按照保存的光伏充电电流进行充电
		for (u8 i = 0; i < battID[1]; i++)
		{
			if (Pho_ExcessPower_ChargeCur[i] > 0 && (Pho_ExcessPower_ChargeCur[i] != Power_Monitoring_Para_Bat[i].Ibat_set / 100))
			{
				return 0;
			}
		}
		model_check1 = 1; // 标志充电系数检查通过
		return 1;
	}

	else if (SysCurState_para.cur_typeAndclr.st_type == 0)
	{
		charge_data = ChargeCoe;
		for (int i = 0; i < bat_temp; i++)
		{
			if (Power_Monitoring_Para_Bat[i].Ibat_set != 0)
			{
				if ((Power_Monitoring_Para_Bat[i].Ibat_set > ((charge_data * 10 * cap_temp) - 5)) && (Power_Monitoring_Para_Bat[i].Ibat_set < ((charge_data * 10 * cap_temp) + 5)))
				{
					get_send_addr(1, i + 1);
					continue;
				}
				else if (Power_Monitoring_Para_Bat[i].BattOnlineNum != 0)
				{
					get_send_addr(0, i + 1);
					return 0;
				}
			}
		}
		return 1;
	}

	else if (SysCurState_para.cur_typeAndclr.st_type == 1)
	{
		charge_data = SysCurState_para.cur_typeAndclr.st_clr;
		for (int i = 0; i < bat_temp; i++) // bat_temp 电池组数
		{
			if (Power_Monitoring_Para_Bat[i].Ibat_set != 0) // 均充电流设置百分比1000 = 10%
			{
				if ((Power_Monitoring_Para_Bat[i].Ibat_set > ((charge_data * 10 * cap_temp) - 20)) &&
					(Power_Monitoring_Para_Bat[i].Ibat_set < ((charge_data * 10 * cap_temp) + 20))) // 允许偏差0.2A
				{
					get_send_addr(1, i + 1); // 清除地址(需要设置的电池地址)
					continue;
				}
				else if (Power_Monitoring_Para_Bat[i].BattOnlineNum != 0)
				{
					get_send_addr(0, i + 1); // 添加地址(需要设置的电池地址)
					return 0;
				}
			}
		}
		return 1;
	}

	else // 考虑可以删除
	{
		for (int i = 0; i < bat_temp; i++) // temp 电池组数
		{
			if (Power_Monitoring_Para_Bat[i].Ibat_set != 0) // 均充电流设置百分比1000 = 10%
			{
				if ((Power_Monitoring_Para_Bat[i].Ibat_set > ((charge_data * 100) - 20)) &&
					(Power_Monitoring_Para_Bat[i].Ibat_set < ((charge_data * 100) + 20)))
				{
					get_send_addr(1, i + 1); // 清除地址
					continue;
				}
				else if (Power_Monitoring_Para_Bat[i].BattOnlineNum != 0)
				{
					get_send_addr(0, i + 1);
					return 0;
				}
			}
		}
		return 1;
	}
}

void Set_ChargeMos_BMS(u8 in_addr, u8 in_act) // 设置充电MOS管的开关
{
	//	TypeAndClr tyclr;
	//	tyclr = gsPeakTimeInteval[cur_b].st_tyclr[cur_s];
	if (in_addr == 0)
	{
		//			if ((tyclr.st_type == 1 || H_Charge_Flag == 1 || tyclr.st_type == 0)) // 充电 在充电/手动充电/只充不放
		if ((SysCurState_para.cur_typeAndclr.st_type == 1 || SysCurState_para.cur_typeAndclr.st_type == 0)) // 充电 在充电/手动充电/只充不放
		{
			// if (Battery_State_Now[Set_MOS_Num].tmpt_fault == 0)	   // 温度正常情况下
			// MOS_Switch(send_addr[Set_MOS_Num], Charge_MOS_On); // 充电mos闭合
			Set_Data_06H(send_addr[Set_MOS_Num], 0x107D, 1);
		}
		// else if ((BatRunFlag == 2 || tyclr.st_type == 2) || (BatRunFlag == 3 || tyclr.st_type == 3)) // 放电 在放电/手动放电/不充不放
		else if (SysCurState_para.cur_typeAndclr.st_type == 2 || SysCurState_para.cur_typeAndclr.st_type == 3) // 放电 在放电/手动放电/不充不放
			// MOS_Switch(send_addr[Set_MOS_Num], Charge_MOS_Off);																// 充电mos断开  set_mos_num为当前要打开的电池（可设置32个）
			Set_Data_06H(send_addr[Set_MOS_Num], 0x107D, 0X55);
		// temp2 = check_Vbus(); // 检查VBUS
		temp2 = check_vbus_manual();
		Set_MOS_Num++;
		// 最多三十二组电池 一个柜子最多8组电池 最多可以并4个柜子
		if (send_addr[32] >= 32)
			send_addr[32] = 32; // send_addr[32]为需要设置的电池个数

		if ((Set_MOS_Num >= send_addr[32])) // send_addr[32] 这个电池组数为32组时候错误
		{
			tick_tock = 0;					   // 时钟节拍   原750ms 间隔置1
			Set_Emerg_Flag(Set_CMos, t_RESET); // 关闭充电MOS管
			Set_MOS_Num = 0;				   // MOS已设置数量置0
											   //			if ((H_Charge_Flag == 0 && H_Dischar_Flag == 0) && (temp2 == 0))
											   //			{
											   //				set_vbus_flag = 1;
											   //			}
											   //			else if (H_Charge_Flag == 1)
											   //				h_setchar_flag = 1;
											   //			else if (H_Dischar_Flag == 1)
											   //				h_setdisch_flag = 1;

			//			check_charge_flag2 = 1; // 充电MOS管开关控制完毕
		}
		//	else
		//	{
		//		//MOS_Switch(in_addr, in_act); // 充电mos断开
		//		//Set_Data_06H(in_addr+1,0x107D ,0X55);
		//	}
	}
}

void Set_GroupCharge_BMS()
{
	static u8 i = 0;

	// if(BatRunFlag==1 && Pho_ExcessPower_Charge_Flag > 0 )
	if (Pho_ExcessPower_Charge_Flag > 0)
	{
		for (; i < battID[1]; i++)
		{
			if (Pho_ExcessPower_ChargeCur[i] > 0 && (AD_Quan_Data[i].State_BMS[2] & 0x0002) != 0) // 该组电池应该打开充电mos管 && 充电MOS关闭   删除&& Battery_State_Now[i].tmpt_fault == 0
			{
				// MOS_Switch(i + 1, Charge_MOS_On); // 充电mos闭合
				Set_Data_06H(i + 1, 0x107D, 1);
				i++;
				break;
			}

			else if (Pho_ExcessPower_ChargeCur[i] == 0 && (AD_Quan_Data[i].State_BMS[2] & 0x0002) == 0) // 该组电池应该关闭充电MOS && 充电MOS打开
			{
				// MOS_Switch(i + 1, Charge_MOS_Off); // 充电mos断开
				Set_Data_06H(i + 1, 0x107D, 0X55);
				i++;
				break;
			}
		}

		if (i >= battID[1])
		{
			i = 0;
			Set_Emerg_Flag(Set_CMos, t_RESET); // 设置完充电MOS管，标志位复位
			// if (check_CLR() == 0)			   // 再次检查充电是否有异常（排查MOS管打开后是否还会存在充电问题）
			if (check_clr_manual() == 0)
			{
				Set_Emerg_Flag(Set_Ibat, t_SET);
			}
		}
		return;
	}
}

/**
 * @Brief		modbus  下发设置指令
 * @para		bat_addr：电池起始地址（0为广播） reg_addr:BMS寄存器地址  set_data：需要设置的数据
 * @return
 * @sample usage
 */
u8 MonToBMS_cmdList[] = {0x00, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
void Set_Data_06H(u8 bat_addr, u16 reg_addr, u16 set_data) // 设定双向DC监控参数   93H
{
	u16 crc;

	if (bat_addr != 0)
	{
		MonToBMS_cmdList[0] = 0XD5 + bat_addr;
	}
	else
	{
		MonToBMS_cmdList[0] = bat_addr;
	}

	MonToBMS_cmdList[2] = reg_addr >> 8; // 寄存器高字节
	MonToBMS_cmdList[3] = reg_addr;		 // 寄存器低字节
	MonToBMS_cmdList[4] = set_data >> 8; // 数据高字节
	MonToBMS_cmdList[5] = set_data;		 // 数据低字节

	crc = count_CRC(MonToBMS_cmdList, 6);

	MonToBMS_cmdList[6] = crc;		// 校验码低字节
	MonToBMS_cmdList[7] = crc >> 8; // 校验码高字节
	pusart1->SendDataEx(MonToBMS_cmdList, 8);
}

void Set_Emerg_Flag(u8 ftype, u8 act) // 设置Emerg_Flag标志
{
	u8 type_temp, act_temp;
	type_temp = ftype;
	act_temp = act;
	switch (type_temp)
	{
	case Set_Ibat:
	{
		if (act_temp == t_SET)
			Emerg_Flag |= Set_Ibat; // 将Emerg设置成Set_Ibat
		else if (act_temp == t_RESET)
			Emerg_Flag &= 0xFE; // 将Emerg设置成0
		break;
	}
	case Set_CMos:
	{
		if (act_temp == t_SET)
			Emerg_Flag |= Set_CMos; // 将Emerg设置成Set_CMos
		else if (act_temp == t_RESET)
			Emerg_Flag &= 0xFD; // 将Emerg设置成0
		break;
	}
	case ShutDown:
	{
		if (act_temp == t_SET)
			Emerg_Flag |= ShutDown;
		else if (act_temp == t_RESET)
			Emerg_Flag &= 0xFB;
		break;
	}
	case Set_Domancy:
	{
		if (act_temp == t_SET)
			Emerg_Flag |= Set_Domancy;
		else if (act_temp == t_RESET)
			Emerg_Flag &= 0xF7;
		break;
	}
	case Led_Flash:
	{
		if (act_temp == t_SET)
			Emerg_Flag |= Led_Flash;
		else if (act_temp == t_RESET)
			Emerg_Flag &= 0xEF;
		break;
	}
	case Set_Time:
	{
		if (act_temp == t_SET)
			Emerg_Flag |= Set_Time;
		else if (act_temp == t_RESET)
			Emerg_Flag &= 0xDF;
		break;
	}
	case Get_PCBSN:
	{
		if (act_temp == t_SET)
			Emerg_Flag |= Get_PCBSN;
		else if (act_temp == t_RESET)
			Emerg_Flag &= 0xBF;
		break;
	}
	}
}

void Set_Ibat_BMS(void)
{
	u8 temp = 0, temp2 = 0;
	float cap_temp;
	u16 data_temp;
	cap_temp = batt_cap;
	cap_temp = cap_temp / 10;

	if (SysCurState_para.cur_typeAndclr.st_type == 1) // 充电
	{
		if (((Pho_ExcessPower_Charge_Flag == INCREASE_CHARGE_CUR) ||
			 (Pho_ExcessPower_Charge_Flag == RETURN_BACK) ||
			 (Pho_ExcessPower_Charge_Flag == KEEP_NOW_CUR)))
		{
			static u8 i = 0;
			for (; i < battID[1];)
			{
				if (Pho_ExcessPower_ChargeCur[i] > 0 && Pho_ExcessPower_ChargeCur[i] != Power_Monitoring_Para_Bat[i].Ibat_set / 100)
				{
					u16 tmp = Pho_ExcessPower_ChargeCur[i] * 100;
					// Set_TwoWay_DC_Data_93H(i + 1, 11, tmp);//设置充电电流
					Set_Data_06H(i + 1, 0x1013, tmp);
					i++;
					break;
				}
				i++;
			}
			if (i >= battID[1])
			{
				i = 0;
				Set_Emerg_Flag(Set_Ibat, t_RESET);
				check_charge_flag1 = 1;
				// check_model_flag2 = 1;
			}
			return;
		}

		if (SysCurState_para.cur_typeAndclr.st_type == 1)
		{
			data_temp = (SysCurState_para.cur_typeAndclr.st_clr * 10 * cap_temp);
		}

		// Set_TwoWay_DC_Data_93H(send_addr[Set_Ibat_Numb], 11, data_temp); //*6/10
		Set_Data_06H(send_addr[Set_Ibat_Numb], 0x1013, data_temp);
	}
	// else if (BatRunFlag == 0 || tyclr.st_type == 0) // 不充不放
	else if (SysCurState_para.cur_typeAndclr.st_type == 0) // 可充
	{
		// Set_TwoWay_DC_Data_93H(send_addr[Set_Ibat_Numb], 11, (ChargeCoe * 10 * cap_temp));
		Set_Data_06H(send_addr[Set_Ibat_Numb], 0x1013, (ChargeCoe * 10 * cap_temp));
	}
	Set_Ibat_Numb++;

	// if ((Set_Ibat_Numb >= send_addr[32]) || ((tyclr.st_type == 2 || tyclr.st_type == 3) && Manual_Mode == 0))
	if ((Set_Ibat_Numb >= send_addr[32]) || ((SysCurState_para.cur_typeAndclr.st_type == 2 || SysCurState_para.cur_typeAndclr.st_type == 3))) // 放电、不充不放时，直接退出
	{
		Set_Ibat_Numb = 0;
		Set_Emerg_Flag(Set_Ibat, t_RESET);

		temp = check_mos_manual();
		temp2 = check_vbus_manual();
		if (temp == 0)
			Set_Emerg_Flag(Set_CMos, t_SET);
		else
		{
			if (temp2 == 0)
				set_vbus_flag = 1;
			//			else
			//			{
			//				if (BatRunFlag == 1)
			//					check_charge_flag1 = 1;
			//			}
		}
	}
}

void Set_Vbus_BMS(void) // 设置放电电压
{
	u8 chek, chek1, count_temp = 0, i;
	s16 I_set = 0;
	u16 v_set = 0, V_target3 = 0;

	s32 i_temp = RealTimeBatcur; // 统计实时电池电流

	u8 BatHostAddrIndex = 0;

	// 检查主机地址
	for (i = 0; i < battID[1]; i++)
	{
		if (Power_Monitoring_Para_Bat[i].BattOnlineNum > 0)
		{
			BatHostAddrIndex = i;
			break;
		}
	}

	chek = check_vbus_manual(); // 检查放电BUS电压  成功：1   失败：0
	chek1 = check_mos_manual(); // 检查充电MOS管是否断开/闭合成功  成功：1，不成功：0.

	V_target3 = FloatCharge_Voltage; // 充电机电压  5400

	if ((char_error_flag == 1 || gWorkShiftMode == 0) && Power_Monitoring_Para_Bat[BatHostAddrIndex].Vbus_set != BattMinDV) // 充电异常
	{
		// Set_TwoWay_DC_Data_93H(BatHostAddrIndex + 1, 7, BattMinDV);
		// Set_Data_06H(BatHostAddrIndex + 1,0x1010,BattMinDV);  从机跟随失败，采用广播指令
		Set_Data_06H(0, 0x1010, BattMinDV);
		return;
	}
	else if ((char_error_flag == 1 || gWorkShiftMode == 0) && Power_Monitoring_Para_Bat[BatHostAddrIndex].Vbus_set == BattMinDV) // 充电异常
	{
		return;
	}

	// if ((BatRunFlag != 0) || (tyclr.st_type != 0))
	if ((SysCurState_para.cur_typeAndclr.st_type != 0))
	{
		if (chek1 == 1)
			set_vbat_flag = 0;
		if (SysCurState_para.cur_typeAndclr.st_type == 3) // 不充不放 BatRunFlag == 3 || tyclr.st_type ==3
		{
			if (chek == 1)
			{
				Set_Emerg_Flag(Set_Ibat, t_RESET);
				//				compst = 0;
				check_charge_flag2 = 1; // vbus电压设置完毕
			}
			if (chek == 0)
			{
				if (i_temp < -100) // 放电转
				{
					if (*(pMonitor->m_psysV) >= V_target3 + 200) //*(pMonitor -> m_psysV) 获取系统电压
						v_set = *(pMonitor->m_psysV) - 200;
					else
					{
						if ((*(pMonitor->m_psysV)) > (V_target3 - 150))
							v_set = (*(pMonitor->m_psysV)) - 100;
						else
							v_set = (*(pMonitor->m_psysV)) - 10;
					}
				}
				else if (i_temp > 500) // 充电转
				{
					if ((*(pMonitor->m_psysV)) < 5000)
						v_set = 5000;
					else
						v_set = (*(pMonitor->m_psysV)) + 10;
				}
				else
				{
					Set_Emerg_Flag(Set_Ibat, t_RESET);
					//					if (BatRunFlag == 3 || tyclr.st_type == 3)
					if (SysCurState_para.cur_typeAndclr.st_type == 3)
						check_charge_flag2 = 1;
					else
						check_charge_flag1 = 1;
				}
				if (v_set < BattMinDV) // 限定其边界值
					v_set = BattMinDV;
				if (v_set > BattMaxDV)
					v_set = BattMaxDV;

				// Set_TwoWay_DC_Data_93H(BatHostAddrIndex + 1, 7, v_set);
				// Set_Data_06H(BatHostAddrIndex + 1,0x1010,v_set);
				Set_Data_06H(0, 0x1010, v_set);
			}
		}
		else if (SysCurState_para.cur_typeAndclr.st_type == 1) // 充电 BatRunFlag == 1 || tyclr.st_type == 1
		{
			if ((Pho_ExcessPower_Charge_Flag == INCREASE_CHARGE_CUR) ||
				(Pho_ExcessPower_Charge_Flag == RETURN_BACK) ||
				(Pho_ExcessPower_Charge_Flag == KEEP_NOW_CUR))
			{
				// Set_TwoWay_DC_Data_93H(1,7,SINGLE_CHARGE_BATTERY_VOL);
				// Set_TwoWay_DC_Data_93H(BatHostAddrIndex+1,7,5300);
				// Set_TwoWay_DC_Data_93H(BatHostAddrIndex + 1, 7, 5250);
				// Set_Data_06H(BatHostAddrIndex + 1,0x1010,5250);
				Set_Data_06H(0, 0x1010, 5250);
				return;
			}

			for (i = 0; i < battID[1]; i++)
			{
				if (AD_Quan_Data[i].SOC == 10000 || Power_Monitoring_Para_Bat[i].BattOnlineNum == 0) // 删除warning_flag[i] == 1     ||Battery_State_Now[i].tmpt_fault == 1
					count_temp++;
			}

			I_set = (CLR_Now * batt_cap * (battID[1] - count_temp)); // 应充电流

			if (i_temp < 0) // 由放电模式转到充电模式
			{
				// if(total_voitage-V_target1>=100)
				v_set = *(pMonitor->m_psysV) - 250;

				// if(v_set>V_target3+200)
				//	v_set=V_target3+200;

				if (v_set > BattMaxDV)
					v_set = BattMaxDV;
				if (v_set < BattMinDV)
					v_set = BattMinDV;

				// Set_TwoWay_DC_Data_93H(BatHostAddrIndex + 1, 7, v_set); // 设置放电BUS电压
				// Set_Data_06H(BatHostAddrIndex + 1,0x1010,v_set);
				Set_Data_06H(0, 0x1010, v_set);
			}
			else if (i_temp >= 0 && i_temp < I_set) // 此时在充电
			{
				v_set = *(pMonitor->m_psysV) - 250;
				// if(v_set>V_target3+200)
				//	v_set=V_target3+200;

				if (v_set > BattMaxDV)
					v_set = BattMaxDV;
				if (v_set < BattMinDV)
					v_set = BattMinDV;
				// Set_TwoWay_DC_Data_93H(BatHostAddrIndex + 1, 7, v_set); // 设置放电BUS电压
				// Set_Data_06H(BatHostAddrIndex + 1,0x1010,v_set);
				Set_Data_06H(0, 0x1010, v_set);

				if (((i_temp > I_set - 500) && (i_temp < I_set + 1500)) || v_set <= BattMinDV)
				{
					Set_Emerg_Flag(Set_Ibat, t_RESET); // 将Emerg_Flag设置成0  此时充电电流符合所设
													   //					compst = 0;
													   //					if (BatRunFlag == 3 || tyclr.st_type == 3)
					if (SysCurState_para.cur_typeAndclr.st_type == 3)
						check_charge_flag2 = 1;
					else
						check_charge_flag1 = 1;
				}
			}
			else // 此刻i_temp >= I_set    实际电流 >= 应充电流
			{
				Set_Emerg_Flag(Set_Ibat, t_RESET); // 将Emerg_Flag设置成0
												   //				if (BatRunFlag == 3 || tyclr.st_type == 3)
				if (SysCurState_para.cur_typeAndclr.st_type == 3)
					check_charge_flag2 = 1;
				else
					check_charge_flag1 = 1;
			}
		}
		else if (SysCurState_para.cur_typeAndclr.st_type == 2) // 放电 BatRunFlag == 2 || tyclr.st_type == 2
		{
			if (chek == 1)
			{
				set_vbus_flag = 0;
				if (chek1 == 0)
					Set_Emerg_Flag(Set_Ibat, t_SET);
				check_model_flag2 = 1;
				return;
			}

			// 设置电压 = 母排电压 + OFFSET(V)

			if (offsetChangeFlag == 0x01)
			{
				v_dischar = (*(pMonitor->m_psysV)) + (s8)((VolOffset - pre_VolOffset) * 10); // 修改压差后才执行
			}
			else
			{
				v_dischar = (*(pMonitor->m_psysV)) + VolOffset * 10;
			}

			if (v_dischar >= BattMaxDV)
				v_dischar = BattMaxDV;
			if (v_dischar <= BattMinDV)
				v_dischar = BattMinDV;
			// Set_TwoWay_DC_Data_93H(BatHostAddrIndex + 1, 7, v_dischar);
			// Set_Data_06H(BatHostAddrIndex + 1,0x1010,v_dischar);
			Set_Data_06H(0, 0x1010, v_dischar);
			pre_VolOffset = VolOffset;
			if (offsetChangeFlag != 0) // 放电压差改变才进行延时计时
			{
				vol_setCount = 1; // 开始计时
				offsetChangeFlag = 0x10;
			}
		}
	}
	else
	{
		// Set_TwoWay_DC_Data_93H(BatHostAddrIndex + 1, 7, BattMinDV); // BatRunFlag == 0    设置电池Vbus电压为充电机电压-2
		// Set_Data_06H(BatHostAddrIndex + 1,0x1010,BattMinDV);
		Set_Data_06H(0, 0x1010, BattMinDV);
		if (chek == 1)
		{
			Set_Emerg_Flag(Set_Ibat, t_RESET);
			check_model_flag2 = 1;
		}
	}
}

void Fun_Clear_Pho_ChargeCur()
{
	// Pho_ExcessPower_Charge_Flag = NORMAL_MODEL;
	for (u8 i = 0; i < 32; i++)
	{
		if (Pho_ExcessPower_ChargeCur[i] != 0)
			Pho_ExcessPower_ChargeCur[i] = 0;
	}

	while (HisRecord.GetCount() > 0)
	{
		HisRecord.pop();
	}
}

/*
	光伏有多余电量对电池充电 -> 筛选可以充电的电池组地址（0 <= 该组电池充电电流 < 最大充电电流（0.2C）） -> 增加充电电流
	筛选电池充电条件 ：1）电池在线 2）SOC最低，3）不存在过压告警和保护，4）0 <= 该组充电电流 < 最大充电电流， 5）无断路器告警（开关未断开）
	返回0 -> 没有符合条件的电池组
	返回>0 -> 存在符合条件的电池组
*/
s8 Fun_Get_AbleCharge_BatteryAdd()
{
	s8 setaddr = -1;
	if(battHasComm == 1)
	{
		u16 min_soc = 10000;

		for (u8 i = 0; i < battID[1]; i++)
		{
			// 电池组出现过压告警/保护 || SOC==100，清空充电电流
			if (Power_Monitoring_Para_Bat[i].BattOnlineNum > 0 &&
				((AD_Quan_Data[i].State_BMS[4] & 0x0001) != 0 ||	  // 单体过压告警
				 (AD_Quan_Data[i].BMS_Protect_state & 0x0001) != 0 || // 单体过压保护
				 AD_Quan_Data[i].SOC == 10000))
			{
				if (Pho_ExcessPower_ChargeCur[i] != 0)
				{
					Pho_ExcessPower_ChargeCur[i] = 0;
				}
			}
			// 挑选符合条件的电池
			if (Power_Monitoring_Para_Bat[i].BattOnlineNum > 0 &&		// 电池在线
				(AD_Quan_Data[i].State_BMS[3] & 0x0010) == 0 &&			// 无断路器告警
				AD_Quan_Data[i].SOC <= min_soc &&						// SOC最低
				AD_Quan_Data[i].SOC < 10000 &&							// 电池未充满
				(AD_Quan_Data[i].State_BMS[4] & 0x0001) == 0 &&			// 单体过压告警
				(AD_Quan_Data[i].BMS_Protect_state & 0x0001) == 0 &&	// 单体过压保护
				(Pho_ExcessPower_ChargeCur[i] < batt_cap * 20 / 100) && // 电池最大加12A
				(Pho_ExcessPower_ChargeCur[i] >= 0))
			{
				min_soc = AD_Quan_Data[i].SOC;
				setaddr = i + 1;
			}
		}
		return setaddr;
	}
	else
	{
		u8 i=0,j=0;
		for (i = 0; i < pModule->m_batdcCount; i++)
		{
			j = gbattco.Deal_OnlineFun(i);
			if (gCoBattPara.gCoBattId[j].Charge_priority == ChargePri_Now)
			{
				if((gCoBattPara.gCoBattId[j].Charge_LimitI < syspara_setting.UpLimit_Pho * (gCoBattPara.gCoBattId[j].BattEle /10 ))
								&& gCoBattPara.gCoBattId[j].Charge_LimitI < 10000)
				{
					setaddr = j;
					break;
				}
			}
		}
		
		return setaddr;
	}
}

/*设置平时 / 尖峰 / 高峰时段CLR_NOW   根据光伏情况 */
u16 Fun_Set_CLR_Now(void)
{
	static u8 change_flag = 1; // 调整动态系数标志位 标志为1 表示调整系数
	static s32 sec_pre = 0;	   // 存储上次调整动态系数的时间， 间隔一定时间后再继续调整
	u16 Active_CLR = 0;
	s32 sec_now = gTimer.hour * 60 * 60 + gTimer.min * 60 + gTimer.sec; // 当前时间

	//u16 PHO_EXCESS_CHARGE_VOL_Stable = gSetfloatV + 30; // 光伏稳定电压为浮充电压+0.3V
	u16 PHO_EXCESS_CHARGE_VOL_Stable = Cur_BusV+30; // 光伏稳定电压为浮充电压+0.3V
	if (pModule->m_scrCount == 0) // 不存在光伏模块
	{
		Pho_ExcessPower_Charge_Flag = NORMAL_MODEL; // NORMAL_MODEL 0	退出光伏多余电量对电池分组充电的状态
		Fun_Clear_Pho_ChargeCur();					// 清除充电系数历史记录

		return SysCurState_para.cur_typeAndclr.st_clr;
	}
	else // 存在光伏模块
	{
		if(capCalPara.ActualValue == 0)
		{
					if (sec_now > sec_pre && sec_now - sec_pre >= 15) // 每隔30s进入一次逻辑
					change_flag = 1;
				else if (sec_now <= sec_pre)
					sec_pre = sec_now;

				static s32 delay_check_time = 0; // 延迟检查时间

				if (change_flag == 1)
				{
					//================光伏开启电压 > 系统电压 -> 光伏不足====================//
					if ((*(pMonitor->m_psysV)) < PHO_EXCESS_CHARGE_VOL_Stable) // 54.3 > 系统电压
					{
						delay_check_time = sec_now; // 记录时间

						if (HisRecord.GetCount() > 0)
						{
							Pho_ExcessPower_Charge_Flag = RETURN_BACK;
							// Active_CLR = 20;		//保证充电模式
							SysCurState_para.cur_typeAndclr.st_type = 1;

		//					if (HisRecord.GetCount() >= 2)
		//					{
		//						HisRecord.pop(); // 出栈
		//						HisRecord.pop(); // 出栈
		//					}
		//					else // count == 1
		//					{
		//						HisRecord.pop(); // 出栈
		//					}
							HisRecord.pop(); // 出栈

							if (HisRecord.GetCount() > 0)
								HisRecord.GetTop(Pho_ExcessPower_ChargeCur); // 获取上一步的充电电流  获取上次32组电池的数据
						}

						if (HisRecord.GetCount() == 0)
						{
							Pho_ExcessPower_Charge_Flag = NORMAL_MODEL;
							Fun_Clear_Pho_ChargeCur(); // 清空充电电流和记录

							// 退出光伏 还原刚进入光伏时的情况
							if (SafePowerFlag == 1 || AHUsedOutFlag == 1)
							{
								SysCurState_para.cur_typeAndclr.st_type = 3;
							}
							else if (char_error_flag > 0)
							{
								SysCurState_para.cur_typeAndclr.st_type = 0;
							}
							// Active_CLR = SysCurState_para.cur_typeAndclr.st_clr;//直接返回当时所处时段的系数
						}
					}

					//================光伏稳定电压 < 系统电压 -> 光伏充足====================//
					else if ((*(pMonitor->m_psysV)) > Cur_BusV + 50 && Cur_BusV > 0) // 光伏稳定电压 < 系统电压   RealTimeBatcur/100为实际锂电BUS电流
					{
						// Battery_Record_Type = Sufficient_PV;
						if (sec_now <= delay_check_time)
						{
							delay_check_time = 0;
						}

						if (sec_now - delay_check_time >= 120) // 光伏功率不足延迟120s充电
						{

							Pho_ExcessPower_Charge_Flag = INCREASE_CHARGE_CUR;
							// Active_CLR = 20;		//保证充电模式
							SysCurState_para.cur_typeAndclr.st_type = 1;
							if(battHasComm == 0)
								gCoBattPara.Charge_Mode = 1;
							

							Single_ChargeBat_Add = Fun_Get_AbleCharge_BatteryAdd(); // 获取充电电池地址

							if (Single_ChargeBat_Add == -1) // 没有电池组满足条件
							{
								Pho_ExcessPower_Charge_Flag = KEEP_NOW_CUR;
							}
							else
							{
								if(battHasComm == 0)
									Single_ChargeBat_Add+=1;
								
								
								if (Pho_ExcessPower_ChargeCur[Single_ChargeBat_Add - 1] == 0) // 该地址电池第一次充，则先充1A，其余1A往上累加充
									Pho_ExcessPower_ChargeCur[Single_ChargeBat_Add - 1] = 2;  // 增加1A电流(BMS最低有效2A)
								else if (model_check1 == 1 || gCoBattPara.gCoBattId[Single_ChargeBat_Add - 1].Charge_LimitI/100 == Pho_ExcessPower_ChargeCur[Single_ChargeBat_Add - 1])
								{
									 Pho_ExcessPower_ChargeCur[Single_ChargeBat_Add - 1] += 1; // 增加1A电流
								}
								HisRecord.push(Pho_ExcessPower_ChargeCur); // 入栈  将当前32组电池的充电电流信息都进行了保存（这算一次入栈）
							}
						}
					}

					sec_pre = sec_now; // 保存此次修改Active_CLR时间点
					change_flag = 0;
				}
		}
		else
		{
			memset(&Pho_ExcessPower_ChargeCur,0,sizeof(Pho_ExcessPower_ChargeCur));		//清除光伏电流
		}
		

		return Active_CLR;
	}
}

u8 loadcur_flag = 0; // 更新负载电流
void calc_TOT_SOC()
{
	s32 tmp_batcur = 0;
	// s16 Load_Current_temp = 0;
	u32 soc1 = 0, soh1 = 0;
	for (u8 i = 0; i < battID[1]; i++)
	{
		// 单个电池最大 120%*C 输出电流
		if ((Power_Monitoring_Para_Bat[i].Ibus > (-120 * batt_cap)) && (Power_Monitoring_Para_Bat[i].Ibus < 120 * batt_cap))
		{
			tmp_batcur += Power_Monitoring_Para_Bat[i].Ibus; // 获取单个电池的BUS电流
		}

		if (AD_Quan_Data[i].SOC != 0 && (AD_Quan_Data[i].SOC <= 10000) && (AD_Quan_Data[i].State_BMS[3] & 0x0010) == 0 &&
			AD_Quan_Data[i].SOH != 0 && (AD_Quan_Data[i].SOH <= 10000) && Power_Monitoring_Para_Bat[i].BattOnlineNum > 0) // 计算SOC，剔除SOC为0的、熔丝断开的、不在线的
		{
			soc1 += (AD_Quan_Data[i].SOC * AD_Quan_Data[i].SOH);
			soh1 += (AD_Quan_Data[i].SOH);
		}
	}

	RealTimeBatcur = tmp_batcur;

	soc1 = soc1 / 100;
	TOT_SOH = soh1 / 100;
	TOT_SOC = soc1 / TOT_SOH; // 9800   98%
}

// u16 TD_ALL_DischarAh = 0;
////u16 TD_Li_DischarAh = 0;
u16 TD_Standby_DischarAh = 0;
void powerFailureCalDisAH(u8 tick)
{
	pMonitor->getBattDischageSOC(tick); // 计算铅酸总放
	//	TD_ALL_DischarAh = TD_Li_DischarAh + TD_Standby_DischarAh;  //停电总放 = 锂电总放 + 备电总放
	// TD_ALL_DischarAh = TD_Standby_DischarAh;
}

s16 disCap = 0; // 改为u16，可能-1就会变65535导致马上到达时段电量
void AHUsedJudge()
{
	if (AHUsedOutFlag == 0 && InDischarAH != 0) // 时段电量用完标志位为0时，判断时段电量是否用完
	{
		u32 outah_temp = 0;
		u8 count_temp = 0;

		for (u8 i = 0; i < battID[1]; i++)
		{
			outah_temp += AD_Quan_Data[i].Total_Dischar_Capacity;
			// 熔丝告警 电池不在线
			if ((AD_Quan_Data[i].State_BMS[3] & 0x0010) != 0 || Power_Monitoring_Para_Bat[i].BattOnlineNum == 0)
				count_temp++;
		}

		UsedPowerAH = (CLR_Now * batt_cap * (battID[1] - count_temp)) / 100;

		// speak_time_now=GetSpeakTimeNow();
		//				UsedPowerAH=(float)(1*target_i);
		//				if(UsedPowerAH<0)
		//					UsedPowerAH=UsedPowerAH*-1;

		OutDischarAH = outah_temp;

		disCap = OutDischarAH - InDischarAH; // 若相减为负时会一直放电直至安全电量

		//				if(disCap>0 && char_error_flag == 1)
		//				{
		//					TD_Li_DischarAh = disCap;		//市电停电后统计锂电总放电量
		//				}

		if ((disCap >= UsedPowerAH) && (UsedPowerAH > 0)) // 时段电量用完，标志位置1
		{
			AHUsedOutFlag = 1;
			OutDischarAH = 0;
			InDischarAH = 0;
		}
		else
		{
			AHUsedOutFlag = 0;
		}
	}
}

extern u8 mscrCount;
///*统计开机之后光伏模块输入电量（光伏板发电量）KWH*/
// float Fun_GetPhModule_Total_Ele(void)
//{
//		float sum = 0;
//		for( u8 i = 0; i < mscrCount; i++ )
//		{
//				if( Module_Arr[ActivePhoModuleAdd_Arr[i]-1].addr != 0 )
//						sum += (float)Module_Arr[ActivePhoModuleAdd_Arr[i]-1].energy / 1000;
//		}
//		return sum;
// }

SysProfit GetProfit(u8 * curpage , u8 type)
{
	SysProfit Profit;
	s8 readAddr = 0;
	
	
	u8 position = 0,maxPage = 0,fullFlag = 0;
	u16 desAdress = 0;
	
	if(type == GET_DAY)
	{
		maxPage = 30;
		
		if(!(locatFlag_day>30))
			position = locatFlag_day;
		else 
			position = 0;
		
		desAdress = SYS_EarningsAndPower_DAYSTAR;
		fullFlag = dayFullFlag;
	}
	else if(type == GET_MON)
	{
		maxPage = 12;
		
		if(!(locatFlag_day>12))
			position = locatFlag_mon;
		else 
			position = 0;
		
		desAdress = SYS_EarningsAndPower_MONSTAR;
		fullFlag = monFullFlag;
	}
	
	if(position != 0)
	{
		if(fullFlag == 0)
		{
			//控制最大页数
			*(curpage+1) = position;
			
			//控制当前页
			if (*curpage > position)
				*curpage = 1; 				
			if (*curpage <= 0)
				*curpage = position; 
			
			
			
			readAddr = position - *curpage;	
			pgh52c0->readI2C(desAdress + readAddr * 36, (u8 *)&Profit, 36); // 保存当时年
			
		}
		else
		{
			if(type == GET_DAY)
				*(curpage+1) = 30;
			else if(type == GET_MON)
				*(curpage+1) = 12;
			
			if (*curpage > maxPage)
				*curpage = 1; 				
			if (*curpage == 0)
				*curpage = maxPage;
			
			readAddr = position - *curpage;	
			if(readAddr>0)
			{
				pgh52c0->readI2C(desAdress + readAddr * 36, (u8 *)&Profit, 36); // 保存当时年
			}
			else
			{
				readAddr = readAddr + 30;
				pgh52c0->readI2C(desAdress + readAddr * 36, (u8 *)&Profit, 36); // 保存当时年
			}
		}
	}else
	{
		if(fullFlag == 0)
		{
			//控制最大页数
			*(curpage+1) = position;
			
			//控制当前页
			if (*curpage > position)
				*curpage = 1; 				
			if (*curpage <= 0)
				*curpage = position; 
			memset(&Profit,0,sizeof(Profit));
		}
		else
		{
			//控制最大页数
			*(curpage+1) = position;
			
			//控制当前页
			if (*curpage > position)
				*curpage = 1; 				
			if (*curpage <= 0)
				*curpage = position; 
			
			
			
			readAddr = position - *curpage;	
			pgh52c0->readI2C(desAdress + readAddr * 36, (u8 *)&Profit, 36); // 保存当时年
		}
		
	}
	
	return Profit;
}

/*
**	保存日电量和收益
*/
u8 save_day_record(u8 day, SysProfit profit)
{

	pgh52c0->writeI2C(SYS_EarningsAndPower_DAY, (u8 *)&day, 1); // 保存已记录的天数

	pgh52c0->writeI2C(SYS_EarningsAndPower_DAYSTAR + 0 + day * 36, (u8 *)&(profit.sy_year), 2); // 保存当时年
	pgh52c0->writeI2C(SYS_EarningsAndPower_DAYSTAR + 2 + day * 36, (u8 *)&(profit.sy_mon), 1);	// 保存当时月
	pgh52c0->writeI2C(SYS_EarningsAndPower_DAYSTAR + 3 + day * 36, (u8 *)&(profit.sy_day), 1);	// 保存当时日

	pgh52c0->writeI2C(SYS_EarningsAndPower_DAYSTAR + 4 + day * 36, (u8 *)&profit.sys_power, 12); // 保存日电量
	pgh52c0->writeI2C(SYS_EarningsAndPower_DAYSTAR + 16 + day * 36, (u8 *)&profit.sys_cost, 20); // 保存日收益
	return 1;
}

//u8 get_day_record(u8 day, SysProfit* profit)
//{
//	pgh52c0->readI2C(SYS_EarningsAndPower_DAYSTAR + 0 + day * 36, (u8 *)&(profit.sy_year), 2); // 保存当时年
//	pgh52c0->readI2C(SYS_EarningsAndPower_DAYSTAR + 2 + day * 36, (u8 *)&(profit.sy_mon), 1);	// 保存当时月
//	pgh52c0->readI2C(SYS_EarningsAndPower_DAYSTAR + 3 + day * 36, (u8 *)&(profit.sy_day), 1);	// 保存当时日

//	pgh52c0->readI2C(SYS_EarningsAndPower_DAYSTAR + 4 + day * 36, (u8 *)&profit.sys_power, 12); // 保存日电量
//	pgh52c0->readI2C(SYS_EarningsAndPower_DAYSTAR + 16 + day * 36, (u8 *)&profit.sys_cost, 20); // 保存日收益
//	return 1;
//}

u8 get_day_record(u8 day, SysProfit* profit)
{
	pgh52c0->readI2C(SYS_EarningsAndPower_DAYSTAR + day * 36, (u8 *)profit,36); // 保存已记录的天数
	return 1;
}

/*
**	保存月电量和收益
*/
void save_mon_record(u8 mon, SysProfit profit)
{

	pgh52c0->writeI2C(SYS_EarningsAndPower_MON, (u8 *)&mon, 1); // 保存已记录的月份数

	pgh52c0->writeI2C(SYS_EarningsAndPower_MONSTAR + 0 + mon * 36, (u8 *)&(profit.sy_year), 2); // 保存当时的年
	pgh52c0->writeI2C(SYS_EarningsAndPower_MONSTAR + 2 + mon * 36, (u8 *)&(profit.sy_mon), 1);	// 保存当时的月
	pgh52c0->writeI2C(SYS_EarningsAndPower_MONSTAR + 3 + mon * 36, (u8 *)&(profit.sy_day), 1);	// 保存当时日

	pgh52c0->writeI2C(SYS_EarningsAndPower_MONSTAR + 4 + mon * 36, (u8 *)&(profit.sys_power), 12); // 保存月电量
	pgh52c0->writeI2C(SYS_EarningsAndPower_MONSTAR + 16 + mon * 36, (u8 *)&(profit.sys_cost), 20); // 保存月收益
}

u8 get_mon_record(u8 mon, SysProfit profit)
{
	pgh52c0->readI2C(SYS_EarningsAndPower_MONSTAR + mon * 36, (u8 *)&profit,36); // 保存已记录的天数
	return 1;
}

void get_dayAndmonth_numb()
{
	pgh52c0->readI2C(SYS_EarningsAndPower_DAY, (u8 *)&locatFlag_day, 1); // 保存已记录的天数
	pgh52c0->readI2C(SYS_EarningsAndPower_MON, (u8 *)&dayFullFlag, 1); // 保存已记录的天数
	
	pgh52c0->readI2C(SYS_EarningsAndPower_DAY, (u8 *)&locatFlag_day, 1); // 保存已记录的天数
	pgh52c0->readI2C(SYS_EarningsAndPower_MON, (u8 *)&dayFullFlag, 1); // 保存已记录的天数
}

float DayPowerIn[2], DayCostIn[5]; // 尖峰  高峰  平时  低谷  深谷  上一天开始时的日收益
float PhoPowerIn=0;

u8 oneminuteflag = 0, get_inpower_flag = 1, sy_save_flag = 0,saveDayProfitSu = 0;
u16 bfone_busV[DCDC_NUM] = {0};
float ydtAvrgV[DCDC_NUM] = {0};		//用于将DCDC传的总充总放（AH->wh）进行单位换算
void GetUsedPower(void)
{
	u8 i=0,k=0;
	float avrgV[DCDC_NUM] = {0};
	float charge_wh_temp = 0, dischar_wh_temp = 0;
	static float charge_ah_temp[DCDC_NUM] = {0}, dischar_ah_temp[DCDC_NUM] = {0};
	static float phoModule_total_energy = 0;
	SysProfit Dayprofit,Tmpprofit;
	
	u16 *BattV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC); // 电池电压
	u8 *typedata = (u8 *)pModuledata->GetDataAddr(MODULETYPE);
	

	if (save_day_record_flag == 1) // 到达日记录时间点
	{
		save_day_record_flag = 0;

		if (Day_Record_Flag == 1) // 开机获取一次（只会进入一次）
		{
			//统计总放
			DayPowerIn[0] = TOT_Spike_Power + TOT_Peak_Power + TOT_Normal_Power + TOT_Trough_Power + TOT_DeepTrough_Power;
			//统计总充
			DayPowerIn[1] = TOT_Spike_CharPower + TOT_Peak_CharPower + TOT_Normal_CharPower + TOT_Trough_CharPower+ TOT_DeepTrough_CharPower;
			//统计光伏发电量
			PhoPowerIn = PhModule_Total_OutELectricity;
			
			DayCostIn[0] = TOT_Spike_Cost;
			DayCostIn[1] = TOT_Peak_Cost;
			DayCostIn[2] = TOT_Normal_Cost;
			DayCostIn[3] = TOT_Trough_Cost;
			DayCostIn[4] = TOT_DeepTrough_Cost;

			Day_Record_Flag = 2; // 跑循环
		}
		else if (Day_Record_Flag == 2)
		{
			float DayPower[3], DayCost[5], PowerTemp = 0;

			
			//累计一天总放
			PowerTemp = TOT_Spike_Power + TOT_Peak_Power + TOT_Normal_Power + TOT_Trough_Power + TOT_DeepTrough_Power;
			DayPower[0] = PowerTemp - DayPowerIn[0];
			
			PowerTemp = 0;
			
			//累计一天总充
			PowerTemp = TOT_Spike_CharPower + TOT_Peak_CharPower + TOT_Normal_CharPower + TOT_Trough_CharPower+ TOT_DeepTrough_CharPower;
			DayPower[1] = PowerTemp - DayPowerIn[1];
			
			//累计一天光伏发电量
			DayPower[2] = PhModule_Total_OutELectricity - PhoPowerIn;
			
			DayCost[0] = TOT_Spike_Cost - DayCostIn[0];
			DayCost[1] = TOT_Peak_Cost - DayCostIn[1];
			DayCost[2] = TOT_Normal_Cost - DayCostIn[2];
			DayCost[3] = TOT_Trough_Cost - DayCostIn[3];
			DayCost[4] = TOT_DeepTrough_Cost - DayCostIn[4];
			
			

			// 保存某天的收益和已存天数
			Dayprofit.sy_year = gTimer.year;
			Dayprofit.sy_mon = gTimer.mon;
			Dayprofit.sy_day = gTimer.day;		
			
			gMOnCal.sy_year = gTimer.year;
			gMOnCal.sy_mon = gTimer.mon;
			
			
			Dayprofit.sys_power[0] = DayPower[0];//电池总放电量
			Dayprofit.sys_power[1] = DayPower[1];//电池总充电量
			Dayprofit.sys_power[2] = DayPower[2];//光伏发电量	
			
			gMOnCal.sys_power[0] +=DayPower[0];//电池总放电量
			gMOnCal.sys_power[1] += DayPower[1];//电池总充电量
			gMOnCal.sys_power[2] += DayPower[2];//光伏发电量
			
			
			
			
			
			for (u8 i = 0; i < 5; i++)
			{
				Dayprofit.sys_cost[i] = DayCost[i];
				gMOnCal.sys_cost[i] += DayCost[i];
			}
			
			
			if((Is_Leap_Year(gTimer.year)==1 && gTimer.mon == 2 && gTimer.day == mon_table[1]+1)&& saveMonSu != gMOnCal.sy_mon)  //缺少完成标志
			{
				//闰年
				save_mon_record(locatFlag_mon,gMOnCal);
				saveMonSu = gMOnCal.sy_mon;
				memset(&gMOnCal,0,sizeof(gMOnCal));  	//清空数据
				locatFlag_mon++;
				pgh52c0->savePara(&locatFlag_mon);
				
				if (locatFlag_mon >= 12)
				{
					locatFlag_mon = 0;
					monFullFlag = 1;
				}
				
			}
			else if(gTimer.day == mon_table[gTimer.mon-1])
			{
				save_mon_record(locatFlag_mon,gMOnCal);
				saveMonSu = gMOnCal.sy_mon;
				memset(&gMOnCal,0,sizeof(gMOnCal));		//清空数据
				
				
				locatFlag_mon++;
				pgh52c0->savePara(&locatFlag_mon);
				if (locatFlag_mon >= 12)
				{
					locatFlag_mon = 0;
					monFullFlag = 1;
				}
			}
			
			//两次保存
			if(saveDaySu != Dayprofit.sy_day)
			{
				save_day_record(locatFlag_day, Dayprofit);		// 保存昨天的数据	
				saveDaySu = Dayprofit.sy_day;
				get_day_record(locatFlag_day,&Tmpprofit);
				
				if(memcmp(&Dayprofit,&Tmpprofit,sizeof(SysProfit)) == 0)
				{
					saveDayProfitSu = 1;//日收益保存成功
				}
				else
				{
					saveDayProfitSu = 0;
				}
				
			}else
			{
				locatFlag_day--;
				save_day_record(locatFlag_day, Dayprofit);		
				saveDaySu = Dayprofit.sy_day;
			}
			locatFlag_day++;
			pgh52c0->savePara(&locatFlag_day);
			
			if (locatFlag_day >= 30)
			{
				locatFlag_day = 0;
				dayFullFlag = 1;
			}

			DayPowerIn[0] = TOT_Spike_Power + TOT_Peak_Power + TOT_Normal_Power + TOT_Trough_Power + TOT_DeepTrough_Power;
			DayPowerIn[1] = TOT_Spike_CharPower + TOT_Peak_CharPower + TOT_Normal_CharPower + TOT_Trough_CharPower+ TOT_DeepTrough_CharPower;
			PhoPowerIn = PhModule_Total_OutELectricity; 
			
			DayCostIn[0] = TOT_Spike_Cost;
			DayCostIn[1] = TOT_Peak_Cost;
			DayCostIn[2] = TOT_Normal_Cost;
			DayCostIn[3] = TOT_Trough_Cost;
			DayCostIn[4] = TOT_DeepTrough_Cost;

			// WritePhoPowerGenerate();	//保存光伏发电量
		}
	}

	////////////   上面为 日 月记录保存    /////////////
		
	///////////    下面计算每分钟电量收益累加  /////////
	if (get_inpower_flag == 1) // 每分钟统计一次 、 开机进来一次
	{
	
		for (i = 0; i < pModule->m_pmoduleaddr[2]; i++)
		{
			if(typedata[i] == BATTDCDC)
			{
				for(k = 0; k < DCDC_NUM ; k++)
				{
					if(gCoBattPara.gCoBattId[k].DCDC_ChargeCAP !=0 && DCbuf[k] == i)
					{
						charge_ah_temp[k] = gCoBattPara.gCoBattId[k].DCDC_ChargeCAP;		//保存总放
						dischar_ah_temp[k] = gCoBattPara.gCoBattId[k].DCDC_DisChargeCAP;		//保存总放
						bfone_busV[k] = BattV[i];		//记录此时电池电压
						break;
					}
							
				}
			}
			else
				continue;
			}
		
		phoModule_total_energy = TOT_PhoPower; // 保存光伏模块发电量 一分钟后再用 TOT_PhoPower - phoModule_total_energy
		get_inpower_flag = 0;
	}
		
	if (oneminuteflag == 1)
	{

		float phoModule_kwh_oneMin = 0; 

		oneminuteflag = 0;
		get_inpower_flag = 1;


		for (i = 0; i < pModule->m_pmoduleaddr[2]; i++)
		{
			if(typedata[i] == BATTDCDC)
			{
				for(k = 0; k < DCDC_NUM ; k++)
				{
					if(gCoBattPara.gCoBattId[k].DCDC_ChargeCAP !=0 && DCbuf[k] == i)
					{	
						charge_ah_temp[k] = gCoBattPara.gCoBattId[k].DCDC_ChargeCAP  - charge_ah_temp[k];		//计算前后总充差  当前 - 一分钟前
						dischar_ah_temp[k] = gCoBattPara.gCoBattId[k].DCDC_DisChargeCAP  - dischar_ah_temp[k]; //计算前后总放差
						avrgV[k] = (BattV[i] + bfone_busV[k])/(2*100.0);		//计算前后电池电压的平均值		
						break;
					}	
				}
				
			}	
			else
				continue;
		}
		
		for(k = 0; k < DCDC_NUM ; k++)
		{
			charge_wh_temp += (charge_ah_temp[k] / 360.0 )* avrgV[k];
			dischar_wh_temp += (dischar_ah_temp[k] / 360.0)* avrgV[k];
			ydtAvrgV[k] = avrgV[k];
		}
		
		//单位转换 wh->kwh
		charge_wh_temp = charge_wh_temp / 1000.0;		
		dischar_wh_temp = dischar_wh_temp / 1000.0;
		
		
		
		memset(&charge_ah_temp,0,sizeof(charge_ah_temp));
		memset(&dischar_ah_temp,0,sizeof(dischar_ah_temp));
		memset(&avrgV,0,sizeof(avrgV));
		
		if (charge_wh_temp < 0 || dischar_wh_temp < 0 || (charge_wh_temp > 0.512) || (dischar_wh_temp > 0.512))
		{ // 结束时刻记录点电量比开始时刻少时直接返回；结束时刻记录点电量比开始时刻多太多时直接返回
			return;
		}

		bkp_data_write((bkp_data_register_enum)19, 0x5A5A);

		phoModule_kwh_oneMin = (TOT_PhoPower - phoModule_total_energy) / 1000; // 光伏模块1分钟发电量
		if (phoModule_kwh_oneMin < 0)
		{
			phoModule_kwh_oneMin = 0;
		}

		PhModule_Total_OutELectricity += phoModule_kwh_oneMin; // 光伏模块1分钟发电量累计到系统

		float TroughTime_Price = (float)eleRate[TroughMode] / 1000; // 元/kwh
		float PeakTime_Price = (float)eleRate[PeakMode] / 1000;
		float OrdinaryTime_Price = (float)eleRate[NormalMode] / 1000;
		float PinacleTime_Price = (float)eleRate[SpikeMode] / 1000;
		float DeepTroughTime_Price = (float)eleRate[DeepTroughMode] / 1000;

		if (SysCurState_para.cur_stagger == DeepTroughMode)
		{

			TOT_DeepTrough_Power +=  dischar_wh_temp; // 单位千瓦时 度
			
			TOT_DeepTrough_CharPower += charge_wh_temp;

			TOT_DeepTrough_Cost += (phoModule_kwh_oneMin - (charge_wh_temp - dischar_wh_temp)) * DeepTroughTime_Price;

			TOT_Pho_Cost += phoModule_kwh_oneMin * DeepTroughTime_Price;
		}
		else if (SysCurState_para.cur_stagger == TroughMode)
		{
			
			TOT_Trough_Power += dischar_wh_temp; // 单位千瓦时 度
			
			TOT_Trough_CharPower += charge_wh_temp;
			
			TOT_Trough_Cost += (phoModule_kwh_oneMin - (charge_wh_temp - dischar_wh_temp)) * TroughTime_Price;

			TOT_Pho_Cost += phoModule_kwh_oneMin * TroughTime_Price;
		}
		else if (SysCurState_para.cur_stagger == PeakMode)
		{
			TOT_Peak_Power += dischar_wh_temp; // 单位千瓦时 度
			
			TOT_Peak_CharPower += charge_wh_temp;
			
			TOT_Peak_Cost += (phoModule_kwh_oneMin - (charge_wh_temp - dischar_wh_temp)) * PeakTime_Price;

			TOT_Pho_Cost += phoModule_kwh_oneMin * PeakTime_Price;
		}
		else if (SysCurState_para.cur_stagger == NormalMode || SysCurState_para.cur_stagger == RUNNULL) // 模式为未定义时，电价为平时的电价
		{

			TOT_Normal_Power += dischar_wh_temp;
			
			TOT_Normal_CharPower += charge_wh_temp;

			TOT_Normal_Cost += (phoModule_kwh_oneMin - (charge_wh_temp - dischar_wh_temp)) * OrdinaryTime_Price;

			TOT_Pho_Cost += phoModule_kwh_oneMin * OrdinaryTime_Price;
		}
		else if (SysCurState_para.cur_stagger == SpikeMode)
		{

			TOT_Spike_Power += dischar_wh_temp;
			
			TOT_Spike_CharPower += charge_wh_temp;

			TOT_Spike_Cost += (phoModule_kwh_oneMin - (charge_wh_temp - dischar_wh_temp)) * PinacleTime_Price;

			TOT_Pho_Cost += phoModule_kwh_oneMin * PinacleTime_Price;
		}
	}
	
	if (sy_save_flag == 1)
	{
		// 15分钟保存电量和收益
		sy_save_flag = 0;
		pgh52c0->savePara(&TOT_DeepTrough_Power, 4);
		pgh52c0->savePara(&TOT_Trough_Power, 4);
		pgh52c0->savePara(&TOT_Peak_Power, 4);
		pgh52c0->savePara(&TOT_Normal_Power, 4);
		pgh52c0->savePara(&TOT_Spike_Power, 4);
		pgh52c0->savePara(&PhModule_Total_OutELectricity, 4);

		pgh52c0->savePara(&TOT_DeepTrough_CharPower, 4);
		pgh52c0->savePara(&TOT_Trough_CharPower, 4);
		pgh52c0->savePara(&TOT_Peak_CharPower, 4);
		pgh52c0->savePara(&TOT_Normal_CharPower, 4);
		pgh52c0->savePara(&TOT_Spike_CharPower, 4);

		pgh52c0->savePara(&TOT_DeepTrough_Cost, 4);
		pgh52c0->savePara(&TOT_Trough_Cost, 4);
		pgh52c0->savePara(&TOT_Peak_Cost, 4);
		pgh52c0->savePara(&TOT_Normal_Cost, 4);
		pgh52c0->savePara(&TOT_Spike_Cost, 4);
		pgh52c0->savePara(&TOT_Pho_Cost, 4);
		
		pgh52c0->savePara(&gMOnCal,36);
	}
}

void LiBattOnlineJudge(void)
{
	u8 Lioffline_num = 0, temp = 0;

	for (u8 i = 0; i < battID[1]; i++)
	{
		if (Power_Monitoring_Para_Bat[i].BattOnlineNum != 0)
		{
			temp = Power_Monitoring_Para_Bat[i].BattOnlineNum;
			break;
		}
	}
	
	
	
	for (u8 i = 0; i < battID[1]; i++)
	{
		if (((OnlineLiBatt >> i) & 0x01) == 0) // 电池是否存在
		{
			Lioffline_num++;
			if (((LiBatcomm >> i) & 0X01) == 0)
			{
				addAlarm(BATOFFLINE, i + 1, COMM_BROKEN); // 锂电通讯故障
				LiBatcomm |= (1 << i);
			}
		}
		else
		{
			OnlineLiBattCounter[i]--;
			if (OnlineLiBattCounter[i] == 0 && ((OnlineLiBatt >> i) & 0x01) == 1) // 电池在线超时，清除电池数据
			{
				OnlineLiBatt &= ~(0x01 << i);													// 清除标志位
				memset(&AD_Quan_Data[i], 0, sizeof(AD_Quan_Data[i]));							// 清空数据
				memset(&Power_Monitoring_Para_Bat[i], 0, sizeof(Power_Monitoring_Para_Bat[i])); // 清空数据
			}
			else
			{
				if (((LiBatcomm >> i) & 0X01) == 1)
				{
					minusAlarm(BATOFFLINE, i + 1, COMM_BROKEN); // 移除锂电通讯故障
					LiBatcomm &= ~(1 << i);
				}
			}
		}
	}
	// 预防设置8个电池，出了8号告警后，修改为7个电池，但8号告警一直消除不掉
	for (u8 j = battID[1]; j < 32; j++)
	{
		if (LiBatcomm == 0)
			break;

		if (((LiBatcomm >> j) & 0X01) == 1)
		{
			minusAlarm(BATOFFLINE, j + 1, COMM_BROKEN); // 移除锂电通讯故障(移除设置锂电组数之外的离线告警)
			LiBatcomm &= ~(1 << j);
		}
		else
		{
			continue;
		}
	}

	//所有电池无通讯后，使用其他方式获取信息
	if(OnlineLiBatt == 0)
	{
		battHasComm = 0;
	}

	if ((battID[1] - Lioffline_num) != temp) // 在线电池数不等于BMS的并机数  重新读取全部电池
	{
		AllSend = 1;
	}
	else
	{
		AllSend = 0;
	}
}
s32 Last_loadcur = 0;
u16 calLoadTimes = 0;
u8 calAHFlag = 0;

void updateLoadCur()
{
	s16 Load_Current_temp = 0;

	Load_Current_temp = (*(u16 *)&gpSysData[LOADCURR]) - ((u16)(RealTimeBatcur / 10)) - (*(u16 *)&gpSysData[TOTAL_BATTI]); // 放大10倍的负载电流（为了显示）
	if (Load_Current_temp < 0)
		Load_Current_temp = 0;

	if (abs(Load_Current_temp - Last_loadcur) > 20) // 当前负载电流 - 上一次负载电流 2V以上变化
	{
		calLoadTimes++;
		if (calLoadTimes >= 100) // 防止负载瞬间跳动过大
		{
			calLoadTimes = 0;				  // 更新计数
			Last_loadcur = Load_Current_temp; // 更新旧值
			loadcur_flag = 0;				  // 更新负载电流
		}
		else
		{
			loadcur_flag = 1;
		}
	}
	else
	{
		loadcur_flag = 0; // 变化不大，可以直接更新
		calLoadTimes = 0; // 更新计数
	}

	if (OnlineLiBatt == 0)
	{
		if (*((s16 *)&gpSysData[LOADCURR]) > 0) // 没通讯后不更新负载电流
		{
			loadcur_flag = 1;
		}
		else
		{
			loadcur_flag = 0; // 锂电放空更新负载电流（铅酸电池）
		}
	}

	// 纯储情况下，充电模式不更新负载电流
	if (ExistModuleType == 0 && SysCurState_para.cur_typeAndclr.st_type == 1)
	{
		Load_Current_temp = 0; // 负载电流为0
		loadcur_flag = 0;
	}

	// 更新负载电流
	if (loadcur_flag == 0)
	{
		Load_Current = Load_Current_temp;
		loadcur_flag = 1;
	}
}




void BMS_Task_manual()
{
	// u16 Safe_Dischar_Power = SafeDischargePower * 10; // qpz 此处是为了倍数兼容  原来2000 20%  现在200 20%
	u16 Safe_Backchar_Power = RechargePower * 10;
	u32 vTaskTick = xTaskGetTickCount();

	if ((Emerg_Flag & Set_Ibat) != 0 || (Emerg_Flag & Set_CMos) != 0) // 是否有突发指令 设置充电电流和控制MOS管
	{
		check_model_flag2 = 0; // 存在突发指令,不进行电池运行模式检查
	}

	//首页充放电状态显示
	if (gs16_totalI < -2)
	{
		gcourrentWorkStatus = 3; // 放电
	}
	else 
	{
		if (gs16_totalI > 2)
		{
			gcourrentWorkStatus = 0; // 充电
		}
		else
		{
			gcourrentWorkStatus = 4; // 待机
		}
	}

	// model_check1 = check_clr_manual();	// 检查光伏充电电流是否设置成功
	calc_InDischarAH_manual();
	
		
		// 市电停电处理
		if (((RealTimeBatcur / 100) < -5) && (SysCurState_para.cur_typeAndclr.st_type == 1 || SysCurState_para.cur_typeAndclr.st_type == 3)) // 充电/不充不放 && 放电电流大于 5A
		{
			if (PowerIN_Timer == 0) // 开始停电计时
			{
				PowerIN_Timer = 1;
			}
			else if (PowerIN_Timer / 60 >= 5) // 为模式转换提供过度(时段电量用完转不充不放，可能有放电电流且模式为3的情况)
			{
				PowerIN_Timer = 0;
				if ((RealTimeBatcur / 100) < -5)
				{
					calAHFlag = 1;						 // 开始计算放电容量市电停电
					char_error_flag = 1;				 // 异常标准位置1
					pgh52c0->savePara(&char_error_flag); // 保存异常标志位
				}
			}
		}
		else
		{

			if (char_error_flag == 1) // 是否会与浮充均充冲突
			{
				if (RealTimeBatcur / 100 >= 0 && TOT_SOC >= Safe_Backchar_Power)
				{
					if (PowerIN_Timer == 0) // 开始计时
					{
						PowerIN_Timer = 1;
					}
					else if (PowerIN_Timer / 60 >= 10) // 清除char_error_flag 10分钟
					{
						PowerIN_Timer = 0;
						char_error_flag = 0; // 异常标准位置0
						AHUsedOutFlag = 0;
						TD_Standby_DischarAh = 0;
						//									 TD_ALL_DischarAh = 0;
						//									 TD_Li_DischarAh = 0;

						pgh52c0->savePara(&char_error_flag); // 保存异常标志位
					}
				}
				else // 清除来电计时
				{
					PowerIN_Timer = 0;
				}
			}
			else
			{
				PowerIN_Timer = 0;
			}
		}

		if (char_error_flag > 0) // 充放电异常
		{
			SysCurState_para.cur_typeAndclr.st_type = 0; // 可充  停电后保证充电MOS管打开
		}

		if ((SysCurState_para.cur_typeAndclr.st_type == 2 && (SafePowerFlag == 1 || AHUsedOutFlag == 1))) // 放电状态下  达到安全电量 || 时段电量用完
		{
			SysCurState_para.cur_typeAndclr.st_type = 3;
		}

		GetUsedPower();	 // 计算收益
		Fun_Set_CLR_Now(); // 光伏逻辑
		
		
}

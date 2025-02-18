#include "SetMenuitem.h"
#include "LiBattery.h"
#include "Staggeredpeak.h"
extern u8 gsetEn;

Item *pDCDMenu = NULL; // 首页

Item *pMainMenu = NULL; // 菜单页

Item *pSetPara = NULL;		 // 设置页
Item *pALARMMenu = NULL;	 // 实时告警页
Item *pSMRMenu = NULL;		 // 整流模块页
Item *pSCRMenu = NULL;		 // 光伏模块页
Item *pBDCDCMenu = NULL;	 // DCDC模块页
Item *pBATMenu = NULL;		 // 储能电池页
Item *pCumulElecMenu = NULL; // 电量累计页
Item *pProAnalyMenu = NULL;	 // 收益分析页
Item *pAlarmRecordMenu = NULL;	// 告警记录页
Item *pSYSINFO = NULL;	 	 // 系统信息页

//-----------------------------------设置页----------------------------------------------
Item *pStaggeredPeakSetMenu = NULL;	  // 错峰参数页
Item *pBADCMenu = NULL;			  // DCDC参数页
Item *pRECMenu = NULL;			  // REC参数页
Item *pDIDOMenu = NULL;			  // DIDO参数页
Item *pSYSPARA = NULL;			  // 系统参数页
Item *pCAPCALMenu = NULL;			  // 核容参数页
Item *pSysParaSetMenu = NULL;	  // 工厂设置页
Item *pFactorySettingMenu = NULL; // 清除记录页

//-----------------错峰参数页---------------------
Item *pPeakTimeMenu = NULL;		// 错峰时段页
//-----------------错峰参数页---------------------

//-----------------------------------设置页---------------------------------------------

//----------------------------------电量累计页-------------------------------------------
//-----------------近30日统计---------------------
Item *p30days_consum_E = NULL;	 	 // 近30日统计信息页
//-----------------近30日统计---------------------

//-----------------近12月统计---------------------
Item *p12mons_consum_E = NULL;	 	 // 近12月统计信息页
//-----------------近12月统计---------------------
//----------------------------------电量累计页-------------------------------------------

//----------------------------------收益分析页-------------------------------------------
//-----------------近30日统计---------------------
Item *p30days_consum_I = NULL;	 	 // 近30日统计信息页
//-----------------近30日统计---------------------

//-----------------近12月统计---------------------
Item *p12mons_consum_I = NULL;	 	 // 近12月统计信息页
//-----------------近12月统计---------------------
//----------------------------------收益分析页-------------------------------------------

Item *pACDMenu = NULL; // 交流配电页
Item *pUSRMenu = NULL;

; // 用户下电设置
Item *pSetDIMenu = NULL;
Item *pSetDOMenu = NULL;

Item *pCalibrationVMenu = NULL;	  // 压校准设置页
Item *pBattCalibrationMenu = NULL;

Item *pTimeMenu = NULL;

Item *pPASSWORD = NULL;

Item *pCoManageMenu = NULL; // 电池共管设置

Item *pSetCoManageMenu = NULL; // 共管界面

Item *pdisPlayItem = NULL;
u8 *pdisDisPlayData = NULL;
u8 isSetModule = 0;

// u8 typepoint=0;
// u16 calValuI=500;
u8 downModle = 0;
u8 timeDownEnable;
s8 UserDownSetItem[3];
// s8 UserDownSetItem[3]={1,0,1};
u16 downVoltageLimit;
u16 downDelayTimeMin = 225;
u8 starDownTime[2];
u8 stopDownTime[2];
u8 LocalInPutNb[2] = {1, 0};
u8 InitSOC = 1;

s16 preAlarmCount = 0;
s16 preBattTestCount = 0;
s8 preDayCount = 0;
u16 VerNB = 101; // 软件版本

u8 gmoduleSN[17] = {"               "};

const u8 *onofflist[] = {(const u8 *)"否", (const u8 *)"是", NULL, (const u8 *)"no", (const u8 *)"yes", NULL};
void *OnOffLis[] = {onofflist};

const u8 *battlist[] = {(const u8 *)"Li", (const u8 *)"Pb", NULL, NULL};
void *BattLis[] = {battlist};

const u8 *pdmodelist[] = {(const u8 *)"一次下电1", (const u8 *)"二次下电2", NULL, (const u8 *)"powerdown_1", (const u8 *)"powerdown_2", NULL};
void *PdModelist[] = {pdmodelist};

const u8 *onofflist2[] = {(const u8 *)"闭合", (const u8 *)"断开", NULL, (const u8 *)"close", (const u8 *)"open", NULL};
void *OnOffLis2[] = {onofflist2};

/*************************************告警***************************************************/
const u8 *ALarmStatusFlag[] = {(const u8 *)"告警", (const u8 *)"告警恢复", NULL, (const u8 *)"Alarm", (const u8 *)"Alarm recovery", NULL};
void *ALarmListStatus[] = {ALarmStatusFlag};

const u8 *statuslist[] = {(const u8 *)"无", (const u8 *)"预充", (const u8 *)"直充电", (const u8 *)"直放电",
						  (const u8 *)"BUCK充电", (const u8 *)"BOOST充电", (const u8 *)"BUCK放电", (const u8 *)"BOOST放电", (const u8 *)"待机",
						  (const u8 *)"告警", (const u8 *)"保护关机", (const u8 *)"故障关机", (const u8 *)"维护模式",
						  (const u8 *)"测试模式", (const u8 *)"休眠", (const u8 *)"异常", NULL};

void *StatuLis[] = {statuslist};

const u8 *ALarmList[] = {(const u8 *)"无", (const u8 *)"输出电压", (const u8 *)"电池电流", (const u8 *)"A相电压", (const u8 *)"B相电压", (const u8 *)"C相电压", 
						(const u8 *)"A相电流", (const u8 *)"B相电流", (const u8 *)"C相电流", (const u8 *)"交流频率", 
						(const u8 *)"缺A相", (const u8 *)"缺B相", (const u8 *)"缺C相", (const u8 *)"整流模块", (const u8 *)"光伏模块", (const u8 *)"DCDC模块", 
						(const u8 *)"门禁", (const u8 *)"水浸", (const u8 *)"烟雾", (const u8 *)"防雷", (const u8 *)"风机", (const u8 *)"空调", 
						(const u8 *)"市电输入", (const u8 *)"油机输入", (const u8 *)"防雷开关", (const u8 *)"电池熔丝", (const u8 *)"熔丝(1)",(const u8 *)"熔丝(2)", 
						(const u8 *)"电池反接", (const u8 *)"传感器", (const u8 *)"MOS", (const u8 *)"锂电熔丝", 
						(const u8 *)"环境低温", (const u8 *)"单体过压", (const u8 *)"总压过压", (const u8 *)"电芯过温", (const u8 *)"电芯低温", 
						(const u8 *)"电芯放电过流", (const u8 *)"电芯充电过流", (const u8 *)"MOS过温", (const u8 *)"MOS欠温", (const u8 *)"SOC",
						(const u8 *)"压差", (const u8 *)"环境高温", (const u8 *)"单体欠压", (const u8 *)"总压欠压", (const u8 *)"到达安全电量", (const u8 *)"锂电", 
						(const u8 *)"继电器", (const u8 *)"母线测", (const u8 *)"电池测", (const u8 *)"模块风扇", (const u8 *)"模块温度", (const u8 *)"DC_E2",
						(const u8 *)"均流", (const u8 *)"风扇驱动", (const u8 *)"核容", (const u8 *)"无", NULL,
						(const u8 *)" ", (const u8 *)"OutputVolt", (const u8 *)"BattCurr", (const u8 *)"Volt A", (const u8 *)"Volt B", 
						(const u8 *)"Volt C", (const u8 *)"Curr A", (const u8 *)"Curr B", (const u8 *)"Curr C", (const u8 *)"ACFreq", 
						(const u8 *)"Lack A", (const u8 *)"Lack B", (const u8 *)"Lack C", (const u8 *)"BranchFuse", (const u8 *)"Branch", 
						(const u8 *)"RecModule", (const u8 *)"PhoModule", (const u8 *)"DcdcModule", (const u8 *)"Batt Temp", (const u8 *)"LLVD", (const u8 *)"BLVD", (const u8 *)"BattSupply",
						(const u8 *)"Door", (const u8 *)"Water", (const u8 *)"Smog", (const u8 *)"SPD", (const u8 *)"FAN", (const u8 *)"A/C", 
						(const u8 *)"ACInput", (const u8 *)"GD Input", (const u8 *)"SPD SW", (const u8 *)"Batt Fuse", (const u8 *)"LoadFuse(1)", 
						(const u8 *)"LoadFuse(2)", (const u8 *)" ",NULL};

const u8 *ALarmnbList[] = {(const u8 *)" ", (const u8 *)"1", (const u8 *)"2", (const u8 *)"3", (const u8 *)"4",
						   (const u8 *)"5", (const u8 *)"6", (const u8 *)"7", (const u8 *)"8", (const u8 *)"9",
						   (const u8 *)"10", (const u8 *)"11", (const u8 *)"12", (const u8 *)"13", (const u8 *)"14",
						   (const u8 *)"15", (const u8 *)"16", (const u8 *)"17", (const u8 *)"18", (const u8 *)"19", (const u8 *)"20", (const u8 *)"21", (const u8 *)"22",
						   (const u8 *)"23", (const u8 *)"24", (const u8 *)"25", (const u8 *)"26", (const u8 *)"27", (const u8 *)"28",
						   (const u8 *)"29", (const u8 *)"30", (const u8 *)"31", (const u8 *)"32", NULL, NULL

};

const u8 *BehaviorList[] = {(const u8 *)" ", (const u8 *)"过低", (const u8 *)"过高", (const u8 *)"异常", (const u8 *)"断开", (const u8 *)"下电", (const u8 *)"故障", (const u8 *)"通信故障", 
							(const u8 *)"停电",(const u8 *)"低压", (const u8 *)"高压", (const u8 *)"保护", (const u8 *)"过流", (const u8 *)"短路", (const u8 *)"成功",(const u8 *)"失败",NULL,
							(const u8 *)" ", (const u8 *)" Low", (const u8 *)" High", (const u8 *)" Abnormal", (const u8 *)" OFF", (const u8 *)" Down", (const u8 *)" Fault", (const u8 *)" COMMError", 
							(const u8 *)" AC OFF", (const u8 *)" LowVolt", (const u8 *)" HighVolt", (const u8 *)" Protect", (const u8 *)"Overcur", (const u8 *)"Short_cir",
							(const u8 *)"Successful",(const u8 *)"Fail",NULL};

void *AlarmMunklis[] = {ALarmList, ALarmnbList, BehaviorList};

const u8 *removelist[] = {(const u8 *)" ", (const u8 *)"清除", (const u8 *)"0K", NULL, (const u8 *)" ", (const u8 *)"Clear", (const u8 *)"0K", NULL};
void *RemoveList[] = {removelist};

/*************************************工作模式***************************************************/
const u8 *Work_AC_Mode_Cur_List[] = {(const u8 *)"    ", (const u8 *)"尖峰", (const u8 *)"高峰", (const u8 *)"平段", (const u8 *)"低谷", (const u8 *)"深谷", NULL,
									 (const u8 *)"    ", (const u8 *)"Peak", (const u8 *)"High", (const u8 *)"FlatSection", (const u8 *)"Valley", (const u8 *)"DeepValley", NULL};

const u8 *workModList[] = {(const u8 *)"充电", (const u8 *)"均充", (const u8 *)"测试", (const u8 *)"放电", (const u8 *)"待机" /*,(const u8 *)"停电"*/, NULL,
						   (const u8 *)"Float", (const u8 *)"Equal", (const u8 *)"Test", (const u8 *)"Discharge", (const u8 *)"Standby", /*(const u8 *)"Stop",*/ NULL};
const u8 *workModList2[] = {(const u8 *)"    ", (const u8 *)"削峰", NULL, (const u8 *)"    ", (const u8 *)"PeakClipping", NULL};
const u8 *workModList3[] = {(const u8 *)"CL", (const u8 *)"  ", NULL, NULL};
const u8 *workModList4[] = {(const u8 *)"  ", (const u8 *)"SL", NULL, NULL};
void *Worklis[] = {workModList, Work_AC_Mode_Cur_List, workModList2, workModList3, workModList4};

const u8 *rangelist[] = {(const u8 *)"无", (const u8 *)"100", (const u8 *)"200", (const u8 *)"300", (const u8 *)"400", (const u8 *)"500",
						 (const u8 *)"600", (const u8 *)"700", (const u8 *)"800", (const u8 *)"900", (const u8 *)"1000",
						 (const u8 *)"1100", (const u8 *)"1200", NULL, NULL};
void *RangeList[] = {rangelist};

const u8 *changemodlist[] = {(const u8 *)"浮充", (const u8 *)"均充", /*(const u8 *)"测试",*/ (const u8 *)"无", NULL, (const u8 *)"Float", (const u8 *)"Equal", (const u8 *)"Test", (const u8 *)" ", NULL};

void *ChangeModList[] = {changemodlist};

const u8 *swlist[] = {(const u8 *)"休眠", (const u8 *)"开机", (const u8 *)"关机", (const u8 *)"--", NULL,
					  (const u8 *)"Sleep", (const u8 *)"on", (const u8 *)"off ", (const u8 *)"--", NULL};
const u8 *limtCurlist[] = {(const u8 *)"限流", (const u8 *)"正常", (const u8 *)"故障", (const u8 *)"--", NULL,
						   (const u8 *)"CL", (const u8 *)"Nor", (const u8 *)"Fau", (const u8 *)"--", NULL};

void *Workstatuslist[] = {limtCurlist, swlist};

const u8 *limtCurlist1[] = {(const u8 *)"放电", (const u8 *)"充电", (const u8 *)"故障", (const u8 *)"待机", (const u8 *)"--", NULL,
							(const u8 *)"Discharge", (const u8 *)"Charge", (const u8 *)"Fault", (const u8 *)"Standby", (const u8 *)"--", NULL};
void *Workstatuslist1[] = {limtCurlist1, swlist};

const u8 *capcallist[] = {(const u8 *)"未核容", (const u8 *)"核容中",NULL,(const u8 *)"NoCalCap", (const u8 *)"CalCap", NULL};
void *CapCallist[] = {capcallist};

const u8 *DcdcMode[] = {(const u8 *)"共充", (const u8 *)"优先充", NULL,
						(const u8 *)"Co_Charge", (const u8 *)"Pri_Charge", NULL};
void *DcdcModelist[] = {DcdcMode};

// const u8 *DcdcMode1[] = {(const u8 *)"自动共放", (const u8 *)"手动共放", (const u8 *)"自动优先放电", (const u8 *)"手动优先放电", NULL,
// 						 (const u8 *)"A_C_Dis", (const u8 *)"M_C_Dis", (const u8 *)"A_P_Dis", (const u8 *)"M_P_Dis", NULL};
const u8 *DcdcMode1[] = {(const u8 *)"共放", (const u8 *)"优先放", NULL,
						 (const u8 *)"A_C_Dis", (const u8 *)"A_P_Dis", NULL};
void *DcdcModelist1[] = {DcdcMode1};

const u8 *moduletPlist[] = {(const u8 *)"未绑定", (const u8 *)"已绑定", (const u8 *)"锁定", (const u8 *)"锁定", NULL,
							(const u8 *)"Unbind", (const u8 *)"Binded", (const u8 *)"Locked", (const u8 *)"Locked", NULL};
void *ModuletPList[] = {moduletPlist};

const u8 *cmdList[] = {(const u8 *)"0", (const u8 *)"1", (const u8 *)"2", (const u8 *)"3", (const u8 *)"4",
					   (const u8 *)"5", (const u8 *)"6", (const u8 *)"7", (const u8 *)"8", (const u8 *)"9",
					   (const u8 *)"A", (const u8 *)"B", (const u8 *)"C", (const u8 *)"D", (const u8 *)"E",
					   (const u8 *)"F", NULL, NULL

};
void *Cmdlist[] = {cmdList, cmdList, cmdList, cmdList, cmdList, cmdList, cmdList, cmdList};

const u8 *swlist2[] = {(const u8 *)"开机", (const u8 *)"关机", (const u8 *)"--", NULL,
					   (const u8 *)"on", (const u8 *)"off ", (const u8 *)"--", NULL};

void *SwitchModule[] = {swlist2};

const u8 *recsetmode[] = {(const u8 *)"浮充", (const u8 *)"跟随", NULL,
						(const u8 *)"Manual", (const u8 *)"Auto",NULL};

void *RecSetMode[] = {recsetmode};

const u8 *capcalsetmode[] = {(const u8 *)"手动", (const u8 *)"周期", NULL,
						(const u8 *)"Manual", (const u8 *)"Cycle",NULL};

void *CapCalSetMode[] = {capcalsetmode};

const u8 *mannualmode[] = {(const u8 *)"全部", (const u8 *)"单点", NULL,
						(const u8 *)"All", (const u8 *)"Single",NULL};
void *MannualMode[] = {mannualmode};

const u8 *singlestatus[] = {(const u8 *)"关闭", (const u8 *)"开启", NULL,
						(const u8 *)"Close", (const u8 *)"Open",NULL};
void *SingleStatus[] = {singlestatus};
/******************************************** 电量累计 *************************************************/
const u8 *AccumulatedpowerTypeList[] = {(const u8 *)"总充电量累计", (const u8 *)"总放电量累计", NULL, (const u8 *)"High", (const u8 *)"FlatSection"};
void *AccumulatedpowerType[] = {AccumulatedpowerTypeList};
/***************************************错峰模式************************************************************************************/
const u8 *WorkACModeCurList[] = {(const u8 *)"未定", (const u8 *)"尖峰", (const u8 *)"高峰", (const u8 *)"平段", (const u8 *)"低谷", (const u8 *)"深谷", NULL, (const u8 *)"Undefine", (const u8 *)"Peak", (const u8 *)"High", (const u8 *)"FlatSection", (const u8 *)"Valley", (const u8 *)"DeepValley", NULL};
void *ACWorkMode[] = {WorkACModeCurList};

/***************************************错峰可调的充放模式************************************************************************************/
const u8 *WorkACTypeCurList[] = {(const u8 *)"未定", (const u8 *)"充电", (const u8 *)"放电", (const u8 *)"不充不放", NULL,
								 (const u8 *)"Undefine", (const u8 *)"Charge", (const u8 *)"Discharge", (const u8 *)"Keep", NULL};
void *ACWorkType[] = {WorkACTypeCurList};

/*************************************电池电流校准***************************************************/
// const u8 * calibrationList[]={(const u8 *)"低点",(const u8 *)"高点",NULL,(const u8 *)"Low",(const u8 *)"High",NULL};
// void *Calilis[]={calibrationList};

const u8 *phaselist[] = {(const u8 *)"C相", (const u8 *)"A相", (const u8 *)"B相", NULL, (const u8 *)"Phase C", (const u8 *)"Phase A", (const u8 *)"Phase B", NULL};
void *PHlist[] = {phaselist};

/***************************************电池下电模式************************************************************************************/
// const u8 * battDownList[]={(const u8 *)"禁用",(const u8 *)"电压下电",(const u8 *)"时间下电",NULL,
//	                         (const u8 *)"Disabled",(const u8 *)"Volt",(const u8 *)"Time",NULL};
//
// void *BattDownLis[]={battDownList};

/***************************************远程本地下电模式************************************************************/
//const u8 *userDownList[] = {(const u8 *)"禁用下电", (const u8 *)"电压下电", (const u8 *)"时间下电"
//							/*,(const u8 *)"电量下电",(const u8 *)"定时下电",(const u8 *)"免责下电"*/,
//							(const u8 *)"手动下电", (const u8 *)"储能SOC下电", (const u8 *)"电量下电", NULL,
//							(const u8 *)"Disable", (const u8 *)"Volt", (const u8 *)"Time", (const u8 *)"Manual", (const u8 *)"SOC", (const u8 *)"Capacity", NULL};
//void *userDownlis[] = {userDownList};

/***************************************DI输入设置************************************************************/
const u8 *TriggerList[] = {(const u8 *)"常开", (const u8 *)"常闭", (const u8 *)"禁用", NULL, (const u8 *)"NO", (const u8 *)"NC", (const u8 *)"Disable", NULL};

const u8 *ALarmStatusFlag2[] = {(const u8 *)"未触发", (const u8 *)"已触发", NULL, (const u8 *)"NoTrigger", (const u8 *)"Trigger", NULL};
void *DiTriggerlist[] = {TriggerList};

const u8 *ALarmList2[] = {

	(const u8 *)"门禁", (const u8 *)"水浸", (const u8 *)"烟雾", (const u8 *)"防雷", (const u8 *)"风机", (const u8 *)"空调", (const u8 *)"市电输入", (const u8 *)"油机输入", (const u8 *)"防雷开关", (const u8 *)"电池熔丝", (const u8 *)"熔丝(1)", (const u8 *)"熔丝(2)", (const u8 *)"无" //,(const u8 *)"交流输出"
	,
	NULL, (const u8 *)"Door", (const u8 *)"Water", (const u8 *)"Smog", (const u8 *)"SPD", (const u8 *)"FAN", (const u8 *)"A/C", (const u8 *)"ACInput", (const u8 *)"GD Input", (const u8 *)"SPD SW", (const u8 *)"Batt Fuse", (const u8 *)"LoadFuse(1)", (const u8 *)"LoadFuse(2)", (const u8 *)" " //,(const u8 *)"交流输出"
	,
	NULL};

void *DIsetlist[] = {&ALarmList2};
void *ReLayerlist[] = {ALarmnbList};
void *Behaviorlist[] = {BehaviorList};
void *ALarmNblist[] = {ALarmnbList};
void *AlarmStatuslist[] = {ALarmnbList, ALarmStatusFlag2};

const u8 *outPutAlarmlist[] = {(const u8 *)"无", (const u8 *)"输入故障告警", (const u8 *)"输出电压告警", (const u8 *)"模块故障告警", (const u8 *)"熔丝告警", (const u8 *)"环境告警", (const u8 *)"公共告警",
							   (const u8 *)"燃料不足告警", (const u8 *)"启动降温", (const u8 *)"启动加热", (const u8 *)"启动发电机", (const u8 *)"负载下电", (const u8 *)"电池下电", NULL,
							   (const u8 *)" ", (const u8 *)"InputFault", (const u8 *)"OutputVolt", (const u8 *)"ModuleFault", (const u8 *)"Fuse alarm", (const u8 *)"Environment", (const u8 *)"Public",
							   (const u8 *)"LackFuel", (const u8 *)"StartCooling", (const u8 *)"StartHeating", (const u8 *)"StartEngine", (const u8 *)"LLVD", (const u8 *)"BLVD", NULL};

void *outAlarmList[] = {outPutAlarmlist};

/***************************************三相单相***********************************************************/

const u8 *threeandonephlist[] = {(const u8 *)"三相", (const u8 *)"单相", NULL, (const u8 *)"3 Phase", (const u8 *)"Single", NULL};
void *ThreeAndOnephlist[] = {threeandonephlist};

/***************************************用户配电校准***********************************************************/
const u8 *userAddrList[] = {(const u8 *)"本地", (const u8 *)"1", (const u8 *)"2", (const u8 *)"3", (const u8 *)"4", NULL};
const u8 *userCHList[] = {(const u8 *)"电池电流1", (const u8 *)"电池电流2", NULL, (const u8 *)"BattCurr1", (const u8 *)"BattCurr2", NULL};

void *UserList[] = {userCHList};

void *UserList2[] = {&userCHList[2]};

const u8 *PassWordList[] = {(const u8 *)"0", (const u8 *)"1", (const u8 *)"2", (const u8 *)"3", (const u8 *)"4",
							(const u8 *)"5", (const u8 *)"6", (const u8 *)"7", (const u8 *)"8", (const u8 *)"9",
							(const u8 *)"*", (const u8 *)"*", NULL, NULL

};

void *PassList[] = {PassWordList, PassWordList, PassWordList, PassWordList};

const u8 *langlList[] = {(const u8 *)"中", (const u8 *)"En", NULL, NULL};

void *LANGList[] = {langlList};

void *Braodlist[] = {PassWordList};

u8 *snlist[] = {&gmSN[0]};
void *SNList[] = {snlist, NULL, NULL};

u8 *ssnlist[] = {&gsSN[0]};
void *SSNList[] = {ssnlist, NULL, NULL};

u8 *msnlist[] = {&gmoduleSN[0], NULL, NULL};
void *MSNList[] = {msnlist};

u8 _sn = 0;
u16 passWord = 0000; // 监控设置页面密码
u8 eleType = 0;		 // 切换总充总放页面
u8 array_address[2]={0};
u8 readPage = 0;
void IintItemData(void)
{
	pdisPlayItem = (Item *)pvPortMalloc(sizeof(Item) * (20));
	pdisDisPlayData = (u8 *)pvPortMalloc(sizeof(u8) * (30));
}
u8 SetScreenItem(Item *pItem, u8 *pContext = NULL, u8 *pContextEn = NULL, void *plink = NULL, u8 *pParalist = NULL, u8 CtrlType = 0)
{
	static Item *pset = NULL;
	if (pItem != NULL)
	{
		pset = pItem;
	}
	if (pset == NULL)
		return 0;

	if ((gsetEn == 0) || (pContextEn == NULL))
	{
		pset->st_pContext = (u32)pContext;
	}
	else
	{
		pset->st_pContext = (u32)pContextEn;
	}

	// pset->st_pContext=(u32)pContext;
	pset->st_plink = plink;
	pset->st_pParalist = pParalist;
	pset->st_CtrlType = CtrlType;
	pItem->dec = 0;
	pset++;
	return 1;
}
void SetScreenItemSelectFirst(Item *pItem)
{
	pItem->dec = 1; // 设置进入界面后即为选择翻页
}
extern u16 Total_SOC;
extern u8 DcdcPhyArray[DCDC_NUM];
u8 setMenu(Item **ppItem)
{
	if (ppItem == &pCAPCALMenu)		//核容参数设置页面
	{
		memset(DcdcPhyArray, 0, DCDC_NUM);
		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = gbattco.Deal_OnlineFun(j_num);
			if (i == 0xFF)
			{
				continue;
			}
			DcdcPhyArray[i] = 1;
		}
		pCAPCALMenu = pdisPlayItem;
		if(pCAPCALMenu != NULL)
		{
			SetScreenItem(pCAPCALMenu, (u8 *)"核容模式   %l", NULL, CapCalSetMode, &pdisDisPlayData[0], MODIFI_PARA); // 0手动 1周期
			if(capCalPara.CapCalMode == CAPCALMODE_MANNUAL)
			{
				SetScreenItem(NULL, (u8 *)"手动模式   %l", NULL, MannualMode, &pdisDisPlayData[1], MODIFI_PARA); // 0全部 1单点
				SetScreenItem(NULL, (u8 *)"全部状态模式   %l", NULL, SingleStatus, &pdisDisPlayData[2], MODIFI_PARA); // 0全部 1单点
				SetScreenItem(NULL, (u8 *)"模块1   %l", NULL, SingleStatus, &pdisDisPlayData[3], MODIFI_PARA); // 0开启 1关闭
				SetScreenItem(NULL, (u8 *)"模块2   %l", NULL, SingleStatus, &pdisDisPlayData[4], MODIFI_PARA); 
				SetScreenItem(NULL, (u8 *)"模块3   %l", NULL, SingleStatus, &pdisDisPlayData[5], MODIFI_PARA); 
				SetScreenItem(NULL, (u8 *)"模块4   %l", NULL, SingleStatus, &pdisDisPlayData[6], MODIFI_PARA); 
				SetScreenItem(NULL, (u8 *)"模块5   %l", NULL, SingleStatus, &pdisDisPlayData[7], MODIFI_PARA); 
				SetScreenItem(NULL, (u8 *)"模块6   %l", NULL, SingleStatus, &pdisDisPlayData[8], MODIFI_PARA); 
				SetScreenItem(NULL, (u8 *)"模块7   %l", NULL, SingleStatus, &pdisDisPlayData[9], MODIFI_PARA); 
				SetScreenItem(NULL, (u8 *)"模块8   %l", NULL, SingleStatus, &pdisDisPlayData[10], MODIFI_PARA); 
			}
			else if(capCalPara.CapCalMode == CAPCALMODE_CYCLE )
			{
				SetScreenItem(NULL, (u8 *)"周期使能   %l", NULL, OnOffLis, &pdisDisPlayData[11], MODIFI_PARA); // 0否 1是
				SetScreenItem(NULL, (u8 *)"周期时长   %d天", NULL, &pdisDisPlayData[12], 0, MODIFI_PARA|SCREEN_TWO_BYTE); 
			}
			SetScreenItem(NULL); // 结束
			return 1;
		}
		else
		 return 0;
	}
	else if (ppItem == &pDCDMenu) // 首页菜单
	{
		pdisDisPlayData[0] = gcourrentWorkStatus;
		pdisDisPlayData[1] = ACRunMode;
		pdisDisPlayData[2] = gPeakShaveOnoff; // 削峰
		pdisDisPlayData[3] = glimitflag;
		pdisDisPlayData[4] = gsleepSucceedFlag; // 休眠
		pdisDisPlayData[5] = 0;
		//首次计算一次，之后根据修改标志位来判断是否更新
		// gCoBattPara.Total_Bat_Cap = 0;
		// for(int i = 0; i < pModule->m_batdcCount; i++)
		// {
		// 	u8 i_num = gbattco.Deal_OnlineFun(i);
		// 	gCoBattPara.Total_Bat_Cap += gCoBattPara.gCoBattId[i_num].Batt_CAP;
		// }
		
		//应放电量
		// u16 Batt_Discharge_Cap = 0;
		// for(int i = 0; i < pModule->m_batdcCount; i++)
		// {
		// 	u8 i_num = gbattco.Deal_OnlineFun(i);
		// 	Batt_Discharge_Cap += gCoBattPara.gCoBattId[i_num].Batt_CAP * gCoBattPara.gCoBattId[i_num].DisCAP_Count / 100;
		// }
		for (u8 i = 0; i < 17; i++)
		{
			pdisDisPlayData[i] = 0;
		}
		*((u16 *)&pdisDisPlayData[15]) = gCoBattPara.Total_Bat_Cap * syspara_setting.DisCAP_Coe / 100;

		pDCDMenu = pdisPlayItem;
		if (pDCDMenu != NULL)
		{
			SetScreenItem(pDCDMenu, (u8 *)"%l  %l %l %l %l", NULL, Worklis, pdisDisPlayData, NONE_DO);
			SetScreenItem(NULL, (u8 *)"直流电压    %F.2V", (u8 *)"BusVolt    %F.2V", &gpSysData[DCVOLTAGE], 0, SCREEN_TWO_BYTE); // 母排电压
			SetScreenItem(NULL, (u8 *)"电池电流    %F.2A", (u8 *)"BattCur   %F.2A", &pdisDisPlayData[5], 0, SCREEN_FOUR_BYTE); // 锂电电流
			SetScreenItem(NULL, (u8 *)"光伏电流    %F.2A", (u8 *)"PhoCur   %F.1A", &gpSysData[SOLAR_CURR], 0, SCREEN_TWO_BYTE);   // 模块输出电流（总电流）
			SetScreenItem(NULL, (u8 *)"系统SOC     %F.1%", (u8 *)"SOC        %F.1%", &Total_SOC, 0, SCREEN_TWO_BYTE); //
			SetScreenItem(NULL, (u8 *)"电池总容量  %F.1Ah", (u8 *)"BatTotalCap     %D Ah", &gCoBattPara.Total_Bat_Cap, 0, SCREEN_TWO_BYTE);
			SetScreenItem(NULL, (u8 *)"已放电量    %F.1Ah", (u8 *)"Disch Cap1  %F.1Ah", &pdisDisPlayData[13], 0, SCREEN_TWO_BYTE);
			SetScreenItem(NULL, (u8 *)"应放电量    %F.1Ah", (u8 *)"Disch Cap2  %F.1Ah", &pdisDisPlayData[15], 0, SCREEN_TWO_BYTE);
			SetScreenItem(NULL, (u8 *)"环境温度    %F.2℃", (u8 *)"Temp       %F.2℃", &gpSysData[ENV_TEMP], 0, SCREEN_TWO_BYTE); //
			SetScreenItem(NULL); // 结束
			return 1;
		}
		else
			return 0;
	}
	else if (ppItem == &pMainMenu) // 菜单界面
	{
		pMainMenu = pdisPlayItem;
		if (pMainMenu != NULL)
		{
			SetScreenItem(pMainMenu, (u8 *)"设置", (u8 *)"Set", &passWord, (u8 *)(&pSetPara), NEXT_SCREEN);
			SetScreenItem(NULL, (u8 *)"实时告警", (u8 *)"Alarm", NULL, (u8 *)(&pALARMMenu), NEXT_SCREEN); // pSetPara
			SetScreenItem(NULL, (u8 *)"整流模块", (u8 *)"Rectifier Module", NULL, (u8 *)(&pSMRMenu), NEXT_SCREEN);
			SetScreenItem(NULL, (u8 *)"光伏模块", (u8 *)"Photovoltaic Module", NULL, (u8 *)(&pSCRMenu), NEXT_SCREEN);
			SetScreenItem(NULL, (u8 *)"DCDC模块", (u8 *)"DCDC Module", NULL, (u8 *)(&pBDCDCMenu), NEXT_SCREEN);
			SetScreenItem(NULL, (u8 *)"储能电池", (u8 *)"Battery information", NULL, (u8 *)(&pBATMenu), NEXT_SCREEN);
			SetScreenItem(NULL, (u8 *)"电量累计", (u8 *)"Cumul.Elec", NULL, (u8 *)(&pCumulElecMenu), NEXT_SCREEN);
			SetScreenItem(NULL, (u8 *)"收益分析", (u8 *)"Profit Analysis", NULL, (u8 *)(&pProAnalyMenu), NEXT_SCREEN);
			SetScreenItem(NULL, (u8 *)"告警记录", (u8 *)"Alarm Record", NULL, (u8 *)(&pAlarmRecordMenu), NEXT_SCREEN);
			SetScreenItem(NULL, (u8 *)"系统信息", (u8 *)"System information", NULL, (u8 *)(&pSYSINFO), NEXT_SCREEN);
			SetScreenItem(NULL); // 结束

			return 1;
		}
		else
		{
			return 0;
		}
	}
	else if (ppItem == &pSetPara) // 设置界面
	{

		pSetPara = pdisPlayItem;
		if (pSetPara != NULL)
		{
			SetScreenItem(pSetPara, (u8 *)"错峰参数设置", (u8 *)"StaggeredPeak Set", NULL, (u8 *)(&pStaggeredPeakSetMenu), NEXT_SCREEN);
			SetScreenItem(NULL, (u8 *)"DCDC参数设置", (u8 *)"DCDC Set", NULL, (u8 *)(&pBADCMenu), NEXT_SCREEN);
			SetScreenItem(NULL, (u8 *)"整流参数设置", (u8 *)"REC Set", NULL, (u8 *)(&pRECMenu), NEXT_SCREEN);
			SetScreenItem(NULL, (u8 *)"核容参数设置", (u8 *)"CalCap Set", NULL, (u8 *)(&pCAPCALMenu), NEXT_SCREEN);
			SetScreenItem(NULL, (u8 *)"DIDO参数设置", (u8 *)"DIDO Set", NULL, (u8 *)(&pDIDOMenu), NEXT_SCREEN);
			SetScreenItem(NULL, (u8 *)"系统参数 ", (u8 *)"Sys Para ", NULL, (u8 *)(&pSYSPARA), NEXT_SCREEN);
			SetScreenItem(NULL, (u8 *)"工厂设置 ", (u8 *)"Factory Set ", NULL, (u8 *)(&pSysParaSetMenu), NEXT_SCREEN); //
			SetScreenItem(NULL, (u8 *)"清除记录 ", (u8 *)"Clear Record ", NULL, (u8 *)(&pFactorySettingMenu), NEXT_SCREEN);
			SetScreenItem(NULL); // 结束//14
			return 1;
		}
		else
			return 0;
	}
	else if (ppItem == &pALARMMenu) // 告警界面
	{
		pdisDisPlayData[0] = 0;
		alarmCount[1] = alarmCount[0];
		pALARMMenu = pdisPlayItem;
		if (pALARMMenu != NULL)
		{
			SetScreenItem(pALARMMenu, (u8 *)"告警数 :%O/$O", (u8 *)"Alarm number :%O/$O", &alarmCount[1], NULL, MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)" %l%l%l", NULL, AlarmMunklis, alarmdisplay, 0);
			SetScreenItem(NULL, (u8 *)"%l", NULL, RemoveList, &pdisDisPlayData[0], MODIFI_PARA);
			SetScreenItem(NULL);				  // 结束
			SetScreenItemSelectFirst(pALARMMenu); // 设置为选择翻页
			return 1;
		}
		else
			return 0;
	}
	else if (ppItem == &pSMRMenu) // 整流模块界面
	{
		pSMRMenu = pdisPlayItem;
		pdisDisPlayData[13] = 0; // 开关机电动标志，由第6条菜单触发
		for (u8 i = 0; i < 31; i++)
		{
			pdisDisPlayData[i] = 0;
		}
		pdisDisPlayData[1] = 2;
		pdisDisPlayData[30]=glockDelayTime;
		if (pSMRMenu != NULL)
		{

			SetScreenItem(pSMRMenu, (u8 *)"当前模块        %O/$O", (u8 *)"CurrModule       %O/$O", &ModuleOnlineMessage[4], 0, MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"工作状态  %l/%l", (u8 *)"WorkStatus   %l/%l", Workstatuslist, &pdisDisPlayData[0], NONE_DO);		// 0 1
			SetScreenItem(NULL, (u8 *)"输出 %F.2V  %F.2A", (u8 *)"Out %F.2V  %F.2A", (u8 *)&pdisDisPlayData[2], NULL, SCREEN_TWO_BYTE); // 2 3 4 5
			SetScreenItem(NULL, (u8 *)"输入 %F.1V  %F.2A", (u8 *)"In %F.1V  %F.2A", (u8 *)&pdisDisPlayData[6], NULL, SCREEN_TWO_BYTE);	// 6 7 8 9
			SetScreenItem(NULL, (u8 *)"温度     %F.2℃", (u8 *)"Temp     %F.2℃", (u8 *)&pdisDisPlayData[10], 0, SCREEN_TWO_BYTE);
			SetScreenItem(NULL, (u8 *)" %l", NULL, SwitchModule, &pdisDisPlayData[12], MODIFI_PARA); // 0 1	 extern u32 reInitCount;
			SetScreenItem(NULL, (u8 *)" %F.0", NULL, (u8 *)&reInitCount, NULL, SCREEN_FOUR_BYTE);
			if (genableTP == 1)																												// 启用防盗功能时，才显才解绑口令
			{
				SetScreenItem(NULL, (u8 *)"M/SN:%l", NULL, MSNList, NULL, NONE_DO);
				SetScreenItem(NULL, (u8 *)"解绑状态:%l", (u8 *)"UnbindStatus:%l", ModuletPList, &pdisDisPlayData[31], NONE_DO);
				SetScreenItem(NULL, (u8 *)"解绑口令:%l%l%l%l%l%l%l%l", (u8 *)"UnbindCmd:%l%l%l%l%l%l%l%l", Cmdlist, &pdisDisPlayData[14], MODIFI_PARA); // 14 15 16 17 18 19 20 21
				SetScreenItem(NULL, (u8 *)"锁定延时 %O小时", (u8 *)"LockDelay %O小时", (u8 *)&pdisDisPlayData[30], NULL, MODIFI_PARA);					// 30
			}
			SetScreenItem(NULL);				// 结束
			SetScreenItemSelectFirst(pSMRMenu); // 设置为选择翻页
			return 1;
		}
		else
		{
			return 0;
		}
	}
	else if (ppItem == &pSCRMenu) // 光伏模块界面
	{
		pSCRMenu = pdisPlayItem;
		pdisDisPlayData[13] = 0; // 开关机电动标志，由第6条菜单触发
		for (u8 i = 0; i < 12; i++)
		{
			pdisDisPlayData[i] = 0;
		}
		pdisDisPlayData[1] = 2;
		if (pSCRMenu != NULL)
		{
			SetScreenItem(pSCRMenu, (u8 *)"当前模块        %O/$O", (u8 *)"CurrModule       %O/$O", &ModuleOnlineMessage[4], 0, MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"工作状态  %l/%l", (u8 *)"WorkStatus   %l/%l", Workstatuslist, &pdisDisPlayData[0], NONE_DO);		// 0 1
			SetScreenItem(NULL, (u8 *)"输出 %F.2V  %F.2A", (u8 *)"Out %F.2V  %F.2A", (u8 *)&pdisDisPlayData[2], NULL, SCREEN_TWO_BYTE); // 2 3 4 5
			SetScreenItem(NULL, (u8 *)"输入 %F.1V  %F.2A", (u8 *)"In %F.1V  %F.2A", (u8 *)&pdisDisPlayData[6], NULL, SCREEN_TWO_BYTE);	// 6 7 8 9
			SetScreenItem(NULL, (u8 *)"温度     %F.2℃", (u8 *)"Temp     %F.2℃", (u8 *)&pdisDisPlayData[10], 0, SCREEN_TWO_BYTE);
			SetScreenItem(NULL, (u8 *)" %l", NULL, SwitchModule, &pdisDisPlayData[12], MODIFI_PARA); // 0 1	 extern u32 reInitCount;
			SetScreenItem(NULL, (u8 *)" %F.0", NULL, (u8 *)&reInitCount, NULL, SCREEN_FOUR_BYTE);
			SetScreenItem(NULL);				// 结束
			SetScreenItemSelectFirst(pSCRMenu); // 设置为选择翻页
			return 1;
		}
		else
		{
			return 0;
		}
	}
	else if (ppItem == &pBDCDCMenu) // 双向模块界面
	{
		pBDCDCMenu = pdisPlayItem;

		for (u8 i = 0; i < 39; i++)
		{
			pdisDisPlayData[i] = 0;
		}
		pdisDisPlayData[30] = glockDelayTime;
		if (pBDCDCMenu != NULL)
		{
			// 12 13 被占用
			SetScreenItem(pBDCDCMenu, (u8 *)"当前模块        %O/$O", (u8 *)"CurrModule       %O/$O", &ModuleOnlineMessage[4], 0, MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"电池类型        %l", NULL, BattLis, &pdisDisPlayData[38], NONE_DO);						 // 0
			SetScreenItem(NULL, (u8 *)"工作状态  %l/%l", (u8 *)"WorkStatus   %l/%l", Workstatuslist1, &pdisDisPlayData[0], NONE_DO);		// 0 1
			SetScreenItem(NULL, (u8 *)"母线 %F.2V  %F.2A", (u8 *)"Bus %F.2V  %F.2A", &pdisDisPlayData[2], NULL, SCREEN_TWO_BYTE);			// 2 3 4 5
			SetScreenItem(NULL, (u8 *)"电池 %F.2V  %F.2A", (u8 *)"Batt %F.2V  %F.2A", &pdisDisPlayData[6], NULL, SCREEN_TWO_BYTE);			// 6 7 8 9
			SetScreenItem(NULL, (u8 *)"实际容量 %F.1Ah", (u8 *)"ActualCap %F.1Ah", (u16 *)&pdisDisPlayData[36], NULL, SCREEN_TWO_BYTE); // 36 37
			SetScreenItem(NULL, (u8 *)"温度     %F.2℃", (u8 *)"Temp     %F.2℃", &pdisDisPlayData[10], 0, SCREEN_TWO_BYTE);					// 10  11
			if (gCoBattPara.DCDCgenableTP == 1)																												// 启用防盗功能时，才显才解绑口令
			{
				SetScreenItem(NULL, (u8 *)"M/SN:%l", NULL, MSNList, NULL, NONE_DO);
				SetScreenItem(NULL, (u8 *)"解绑状态:%l", (u8 *)"UnbindStatus:%l", ModuletPList, &pdisDisPlayData[31], NONE_DO);
				SetScreenItem(NULL, (u8 *)"解绑口令:%l%l%l%l%l%l%l%l", (u8 *)"UnbindCmd:%l%l%l%l%l%l%l%l", Cmdlist, &pdisDisPlayData[14], MODIFI_PARA); // 14 15 16 17 18 19 20 21
				SetScreenItem(NULL, (u8 *)"锁定延时 %O小时", (u8 *)"LockDelay %O小时", (u8 *)&pdisDisPlayData[30], NULL, MODIFI_PARA);					// 30
			}

			SetScreenItem(NULL);				  // 结束
			SetScreenItemSelectFirst(pBDCDCMenu); // 设置为选择翻页
			return 1;
		}
		else
		{
			return 0;
		}
	}
	else if (ppItem == &pBATMenu) // 储能电池界面
	{
		if(battHasComm==0)
			// array_address[1]=pModule->m_batdcCount;	//电池无通讯，采用DCDC数
			array_address[1]=DCDC_NUM;	//电池无通讯，采用DCDC数
		else
		 	array_address[1]=Power_Monitoring_Para_Bat[0].BattOnlineNum;  //电池有通讯，采用在线并机数		
		array_address[0] = 1;
		pBATMenu = pdisPlayItem;
		memset(DcdcPhyArray, 0, DCDC_NUM);
		for (u8 j_num = 0; j_num < pModule->m_batdcCount; j_num++)
		{
			u8 i = gbattco.Deal_OnlineFun(j_num);
			if (i == 0xFF)
			{
				continue;
			}
			DcdcPhyArray[i] = 1;
		}
		if(pBATMenu != NULL)
		{
			SetScreenItem(pBATMenu, (u8 *)"当前模块        %O/$O", (u8 *)"CurrModule       %O/$O", &array_address[0], 0, MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"电池类型        %l", NULL, BattLis, &pdisDisPlayData[0], NONE_DO);						 // 0
			//SetScreenItem(NULL, (u8 *)"母线 %F.2V  %F.2A", (u8 *)"Bus %F.2V  %F.2A", &pdisDisPlayData[1], NULL, SCREEN_TWO_BYTE);			// 2 3 4 5
			SetScreenItem(NULL, (u8 *)"电池 %F.2V  %F.2A", (u8 *)"Batt %F.1V  %F.2A", &pdisDisPlayData[5], NULL, SCREEN_TWO_BYTE);			// 6 7 8 9
			SetScreenItem(NULL, (u8 *)"核容状态  %l", (u8 *)"CapCalStatus   %l", CapCallist, &pdisDisPlayData[22], NONE_DO);		// 0 1
			SetScreenItem(NULL, (u8 *)"SOC   %F.1 %", NULL, (u16 *)&pdisDisPlayData[9], NULL, SCREEN_TWO_BYTE);							// 32 33
			SetScreenItem(NULL, (u8 *)"SOH   %F.1 %", NULL, (u16 *)&pdisDisPlayData[11], NULL, SCREEN_TWO_BYTE);							// 34 35
			SetScreenItem(NULL, (u8 *)"电池实际容量 %F.1Ah", (u8 *)"ActualCap %F.1Ah", (u16 *)&pdisDisPlayData[13], NULL, SCREEN_TWO_BYTE); // 36 37
			
			SetScreenItem(NULL, (u8 *)"单体电压  %F.1V-%F.1V", (u8 *)"CellVol %F.1V-%F.1V", &pdisDisPlayData[15], 0, SCREEN_TWO_BYTE);			// 22 23 24	25
			SetScreenItem(NULL, (u8 *)"单体温度  %d℃-%d℃", (u8 *)"CellTmp    %d℃-%d℃", &pdisDisPlayData[19], 0, SCREEN_TWO_BYTE);					// 10  11
			
			SetScreenItem(NULL);				  // 结束
			SetScreenItemSelectFirst(pBDCDCMenu); // 设置为选择翻页
			return 1;
		}
		else
			return 0;
	}
	else if (ppItem == &pCumulElecMenu) // 电量累计界面
	{
		for(int i=0;i<16;i++)
		{
			pdisDisPlayData[i] = 0;
		}
		pCumulElecMenu = pdisPlayItem;
		if(pCumulElecMenu != NULL)
		{
			SetScreenItem(pCumulElecMenu, (u8 *)"总充电量  %F.2kWh", (u8 *)"TotalCharge %F.2kWh", &pdisDisPlayData[0], 0, SCREEN_FOUR_BYTE);			// 22 23 24	25
			SetScreenItem(NULL, (u8 *)"总放电量  %F.2kWh", (u8 *)"TotalDis %F.2kWh", &pdisDisPlayData[4], 0, SCREEN_FOUR_BYTE);				//	26 27 28 29
			SetScreenItem(NULL, (u8 *)"光伏发电  %F.2kWh", (u8 *)"PhoTotalDis %F.2Kwh", &pdisDisPlayData[8], 0, SCREEN_FOUR_BYTE);				//	26 27 28 29
			SetScreenItem(NULL, (u8 *)"近30日统计", (u8 *)"TotalDis", NULL, (u8 *)(&p30days_consum_E), NEXT_SCREEN);				//	26 27 28 29
			SetScreenItem(NULL, (u8 *)"近12月统计", (u8 *)"TotalDis", NULL, (u8 *)(&p12mons_consum_E), NEXT_SCREEN);				//	26 27 28 29
			SetScreenItem(NULL);				  // 结束
			return 1;
		}
		else
			return 0;
	}
	else if (ppItem == &pProAnalyMenu) // 收益分析界面
	{
		for(int i=0;i<12;i++)
		{
			pdisDisPlayData[i] = 0;
		}
		pProAnalyMenu = pdisPlayItem;
		if(pProAnalyMenu != NULL)
		{
			SetScreenItem(pProAnalyMenu, (u8 *)"储能 %F.2元", (u8 *)"TotalCharge %F.2 CNY", &pdisDisPlayData[0], 0, SCREEN_FOUR_BYTE);			// 22 23 24	25
			SetScreenItem(NULL, (u8 *)"光伏 %F.2元", (u8 *)"TotalDis %F.2 CNY", &pdisDisPlayData[4], 0, SCREEN_FOUR_BYTE);				//	26 27 28 29
			SetScreenItem(NULL, (u8 *)"近30日统计", (u8 *)"TotalDis", NULL, (u8 *)(&p30days_consum_I), NEXT_SCREEN);				//	26 27 28 29
			SetScreenItem(NULL, (u8 *)"近12月统计", (u8 *)"TotalDis", NULL, (u8 *)(&p12mons_consum_I), NEXT_SCREEN);				//	26 27 28 29
			SetScreenItem(NULL);				  // 结束
			return 1;
		}
		else
			return 0;
	}
	else if (ppItem == &pAlarmRecordMenu) // 告警记录界面
	{

		pAlarmRecordMenu = pdisPlayItem;
		if (pAlarmRecordMenu != NULL)
		{
			u16 *para16 = (u16 *)pdisDisPlayData;
			u16 *recordTime = &para16[2];
			u8 *alarmRecordType = (u8 *)&recordTime[6];

			preAlarmCount = -1;
			para16[0] = 1; // 设置进入告警记录界面时都指向第一条

			para16[1] = galarmRecordMax; //

			for (u8 i = 0; i < 6; i++) // 12byte
				recordTime[i] = 0;

			for (u8 i = 0; i < 4; i++)
				alarmRecordType[i] = 0; // 4byte

			SetScreenItem(pAlarmRecordMenu, (u8 *)"当前记录    %o/$o", (u8 *)"CurrRecord     %o/$o", para16, NULL, MODIFI_PARA); // 3告警记录条目控制
			SetScreenItem(NULL, (u8 *)"%d/%d/%d %d:%d:%d", NULL, recordTime, NULL, 0);											 // 4告警记录日期时间
			SetScreenItem(NULL, (u8 *)"%l", NULL, ALarmListStatus, &alarmRecordType[3], 0);										 // 告警状态
			SetScreenItem(NULL, (u8 *)"%l%l%l", NULL, AlarmMunklis, alarmRecordType, 0);										 // 告警记录
			SetScreenItem(NULL);																								 // 结束//6
			SetScreenItemSelectFirst(pAlarmRecordMenu);																			 // 设置为选择翻页
			return 1;
		}
		else
			return 0;
	}
	else if (ppItem == &pSYSINFO) // 系统信息界面
	{
		pSYSINFO = pdisPlayItem;
		if (pSYSINFO != NULL)
		{
			SetScreenItem(pSYSINFO, (u8 *)"硬件版本 V1.0", (u8 *)"H/W     V1.0", NULL, NULL, NONE_DO);
			SetScreenItem(NULL, (u8 *)"软件版本 V%F.2", (u8 *)"S/W     V%F.2", (u8 *)&VerNB, NULL, NONE_DO | SCREEN_TWO_BYTE);
			SetScreenItem(NULL, (u8 *)"字库版本 V%O.%O", (u8 *)"FontVer V%O.%O", (u8 *)0x8040002, NULL, NONE_DO);
			SetScreenItem(NULL, (u8 *)"C/SN:%l", NULL, SNList, &_sn, 0);
			// SetScreenItem(NULL, (u8 *)"S/SN:%l", NULL, SSNList, &_sn, 0);
			SetScreenItem(NULL, pdisDisPlayData, NULL, 0, 0, 0);
			SetScreenItem(NULL); // 结束
			return 1;
		}
		else
			return 0;
	}
	//设置页
	else if (ppItem == &pStaggeredPeakSetMenu) // 错峰设置页面
	{

		pdisDisPlayData[0] = gWorkShiftMode;
		*((u16 *)(&pdisDisPlayData[2])) = eleRate[TroughMode];
		*((u16 *)(&pdisDisPlayData[4])) = eleRate[PeakMode];
		*((u16 *)(&pdisDisPlayData[6])) = eleRate[SpikeMode];
		*((u16 *)(&pdisDisPlayData[8])) = eleRate[NormalMode];
		*((u16 *)(&pdisDisPlayData[10])) = eleRate[DeepTroughMode];

		pStaggeredPeakSetMenu = pdisPlayItem;
		if (pStaggeredPeakSetMenu != NULL)
		{
			SetScreenItem(pStaggeredPeakSetMenu, (u8 *)"错峰使能   %l", (u8 *)"Stagger Peak   %l", OnOffLis, &pdisDisPlayData[0], MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"时段设置      ", (u8 *)"Time Set     ", NULL, (u8 *)(&pPeakTimeMenu), NEXT_SCREEN);
			SetScreenItem(NULL, (u8 *)"尖峰电价 %G.3元/度", (u8 *)"Spike price %G.3元/度", &pdisDisPlayData[6], (u8 *)&eleRate[SpikeMode], MODIFI_PARA | SCREEN_TWO_BYTE);
			SetScreenItem(NULL, (u8 *)"高峰电价 %G.3元/度", (u8 *)"Peak price %G.3元/度", &pdisDisPlayData[4], (u8 *)&eleRate[PeakMode], MODIFI_PARA | SCREEN_TWO_BYTE);
			SetScreenItem(NULL, (u8 *)"平段电价 %G.3元/度", (u8 *)"Normal price %G.3元/度", &pdisDisPlayData[8], (u8 *)&eleRate[NormalMode], MODIFI_PARA | SCREEN_TWO_BYTE);
			SetScreenItem(NULL, (u8 *)"低谷电价 %G.3元/度", (u8 *)"Trough price %G.3元/度", &pdisDisPlayData[2], (u8 *)&eleRate[TroughMode], MODIFI_PARA | SCREEN_TWO_BYTE);
			SetScreenItem(NULL, (u8 *)"深谷电价 %G.3元/度", (u8 *)"DeepTrough price %G.3元/度", &pdisDisPlayData[10], (u8 *)&eleRate[DeepTroughMode], MODIFI_PARA | SCREEN_TWO_BYTE);

			SetScreenItem(NULL);							 // 结束
			return 1;
		}
		else
		{
			return 0;
		}
	}
	else if (ppItem == &pPeakTimeMenu) // 错峰时段界面
	{

		pdisDisPlayData[0] = setPeakKey0;
		pdisDisPlayData[1] = setPeakKey1;

		*(u16 *)&pdisDisPlayData[10] = GetSpeakFlag(pdisDisPlayData[0] - 1, pdisDisPlayData[1] - 1);		 // 错峰
		*(u16 *)&pdisDisPlayData[18] = gsPeakTimeInteval[setPeakKey0 - 1].st_tyclr[setPeakKey1 - 1].st_type; // 充放模式
		*(u16 *)&pdisDisPlayData[14] = gsPeakTimeInteval[setPeakKey0 - 1].st_tyclr[setPeakKey1 - 1].st_clr;	 // 充放系数
		pPeakTimeMenu = pdisPlayItem;
		if (pPeakTimeMenu != NULL)
		{

			SetScreenItem(pPeakTimeMenu, (u8 *)"当前时段       %O/%O", (u8 *)"Time interval  %O/%O", pdisDisPlayData, NULL, MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"日期段  %O/%O-$O/$O", (u8 *)"Date     %O/%O-$O/$O", &pdisDisPlayData[2], NULL, MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"开始时间  $O:$O", (u8 *)"StartTime     $O:$O", &pdisDisPlayData[6], NULL, NONE_DO);
			SetScreenItem(NULL, (u8 *)"结束时间  %O:%O", (u8 *)"EndTime     %O:%O", &pdisDisPlayData[8], NULL, MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"错峰模式  %l", (u8 *)"StaggerMode  %l", ACWorkMode, &pdisDisPlayData[10], MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"充放模式  %l", (u8 *)"ChargeOrDis  %l", ACWorkType, &pdisDisPlayData[18], MODIFI_PARA);
			//SetScreenItem(NULL, (u8 *)"充放系数  %F.2C", (u8 *)"Coefficient  %F.2C", &pdisDisPlayData[14], NULL, MODIFI_PARA | SCREEN_TWO_BYTE);
			SetScreenItem(NULL);					 // 结束
			SetScreenItemSelectFirst(pPeakTimeMenu); // 设置为选择翻页
			return 1;
		}
		else
			return 0;
	}
	else if (ppItem == &pBADCMenu) // 双向DCDC模块界面
	{
		pBADCMenu = pdisPlayItem;

		for (u8 i = 0; i < 16; i++)
		{
			pdisDisPlayData[i] = 0;
		}

		if (pBADCMenu != NULL)
		{
			SetScreenItem(pBADCMenu, (u8 *)"当前槽位模块 %O/$O", NULL, &DCDC_List, NULL, MODIFI_PARA);								 // 19
			SetScreenItem(NULL, (u8 *)"电池类型        %l", NULL, BattLis, &pdisDisPlayData[0], MODIFI_PARA);						 // 0
			SetScreenItem(NULL, (u8 *)"电池额定容量 %F.1Ah", NULL, (u16 *)&pdisDisPlayData[1], NULL, MODIFI_PARA | SCREEN_TWO_BYTE); // 1  2
			SetScreenItem(NULL, (u8 *)"充电限流系数 %F.1", NULL, (u8 *)&pdisDisPlayData[5], NULL, MODIFI_PARA | SCREEN_TWO_BYTE);	 // 5 6
			SetScreenItem(NULL, (u8 *)"放电限流系数 %F.1", NULL, (u8 *)&pdisDisPlayData[7], NULL, MODIFI_PARA | SCREEN_TWO_BYTE);	 // 7 8
			SetScreenItem(NULL, (u8 *)"充电优先级   %D", NULL, (u8 *)&pdisDisPlayData[3], NULL, MODIFI_PARA);						 // 3
			SetScreenItem(NULL, (u8 *)"放电优先级   %D", NULL, (u8 *)&pdisDisPlayData[4], NULL, MODIFI_PARA);						 // 4
			SetScreenItem(NULL, (u8 *)"充电截至电压 %F.1", NULL, (u8 *)&pdisDisPlayData[15], NULL, MODIFI_PARA | SCREEN_TWO_BYTE); // 15 16
			SetScreenItem(NULL, (u8 *)"放电截至电压 %F.1", NULL, (u8 *)&pdisDisPlayData[13], NULL, MODIFI_PARA | SCREEN_TWO_BYTE); // 13 14
			SetScreenItem(NULL); // 结束
			SetScreenItemSelectFirst(pBADCMenu);//设置为选择翻页
			return 1;
		}
		else
		{
			return 0;
		}
	}
	else if (ppItem == &pRECMenu)  // 整流模块界面
	{
		pRECMenu = pdisPlayItem;

		pdisDisPlayData[0] = gRecworkmode;
		*(u16*)&pdisDisPlayData[1] = gSetfloatV;

		if (pRECMenu != NULL)
		{
			SetScreenItem(pRECMenu, (u8 *)"工作模式   %l", NULL, RecSetMode, &pdisDisPlayData[0], MODIFI_PARA); // 0手动 1自动
			SetScreenItem(NULL, (u8 *)"浮充电压 %F.2V", NULL, &pdisDisPlayData[1], NULL, MODIFI_PARA | SCREEN_TWO_BYTE);			  // 1
			SetScreenItem(NULL); // 结束

			return 1;
		}
		else
			return 0;
	}
	else if (ppItem == &pDIDOMenu)  // DIDO界面
	{
		pDIDOMenu = pdisPlayItem;

		if (pDIDOMenu != NULL)
		{
			SetScreenItem(pDIDOMenu, (u8 *)"DI设置", NULL, NULL, (u8 *)&pSetDIMenu, NEXT_SCREEN); // 0
			SetScreenItem(NULL, (u8 *)"DO设置", NULL, NULL, (u8 *)&pSetDOMenu, NEXT_SCREEN);			  // 1
			SetScreenItem(NULL); // 结束

			return 1;
		}
		else
			return 0;
	}
	else if (ppItem == &pSYSPARA) // 系统参数界面
	{
		pSYSPARA = pdisPlayItem;

		for (u8 i = 0; i < 13; i++)
		{
			pdisDisPlayData[i] = 0;
		}

		if (pSYSPARA != NULL)
		{
			SetScreenItem(pSYSPARA, (u8 *)"充电模式 %l", NULL, DcdcModelist, &pdisDisPlayData[0], MODIFI_PARA | SCREEN_ONE_BYTE); // 0
			SetScreenItem(NULL, (u8 *)"放电模式 %l", NULL, DcdcModelist1, &pdisDisPlayData[1], MODIFI_PARA | SCREEN_ONE_BYTE);			  // 1
			SetScreenItem(NULL, (u8 *)"延时开机 %D分钟", NULL, &pdisDisPlayData[2], NULL, MODIFI_PARA | SCREEN_ONE_BYTE);		  // 2
			SetScreenItem(NULL, (u8 *)"放电压差 %F.1V", NULL, &pdisDisPlayData[3], NULL, MODIFI_PARA | SCREEN_TWO_BYTE);			  // 3 4
			SetScreenItem(NULL, (u8 *)"MAXDV %F.2V", NULL, &pdisDisPlayData[5], NULL, MODIFI_PARA | SCREEN_TWO_BYTE);			  // 5 6
			SetScreenItem(NULL, (u8 *)"MINDV %F.2V", NULL, &pdisDisPlayData[7], NULL, MODIFI_PARA | SCREEN_TWO_BYTE);			  // 7 8
			SetScreenItem(NULL, (u8 *)"放电深度系数 %D%", NULL, (u8 *)&pdisDisPlayData[11], NULL, MODIFI_PARA | SCREEN_TWO_BYTE);	 // 11  12
			SetScreenItem(NULL, (u8 *)"安全容量系数 %D%", NULL, (u8 *)&pdisDisPlayData[9], NULL, MODIFI_PARA | SCREEN_TWO_BYTE);	 // 9  10
			SetScreenItem(NULL, (u8 *)"光伏上限电流 %F.2C", NULL,(u8 *)&pdisDisPlayData[13] ,NULL, MODIFI_PARA | SCREEN_TWO_BYTE);			  // 1
			SetScreenItem(NULL); // 结束

			return 1;
		}
		else
			return 0;
	}
	else if (ppItem == &pSysParaSetMenu) // 工厂设置界面
	{
		pdisDisPlayData[0] = gGetEnergyDay;
		pdisDisPlayData[1] = monitor_addr;
		(*(u16 *)&pdisDisPlayData[2]) = gRateCurr;
		(*(u16 *)&pdisDisPlayData[4]) = gdiverter;
		pdisDisPlayData[6] = gbeeEnable;
		if (genableTP == 0xFF)
			genableTP = 0;
		pdisDisPlayData[7] = genableTP;
		pdisDisPlayData[8] = gCoBattPara.DCDCgenableTP;
		pSysParaSetMenu = pdisPlayItem;
		if (pSysParaSetMenu != NULL)
		{
			SetScreenItem(pSysParaSetMenu, (u8 *)"时间设置 ", (u8 *)"TimeSet ", NULL, (u8 *)(&pTimeMenu), NEXT_SCREEN);
			SetScreenItem(NULL, (u8 *)"语言/Language     %l", NULL, LANGList, &pdisDisPlayData[18], MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"电压校准         ", (u8 *)"VoltCalibration    ", NULL, (u8 *)(&pCalibrationVMenu), NEXT_SCREEN); //
			SetScreenItem(NULL, (u8 *)"电池电流校准     "   ,(u8 *)"BattCurrCalibration", NULL,(u8 *)(&pBattCalibrationMenu),NEXT_SCREEN);  
			SetScreenItem(NULL, (u8 *)"通信地址      %D", (u8 *)"CommAddr      %D", &pdisDisPlayData[1], NULL, MODIFI_PARA);
			// SetScreenItem(NULL, (u8 *)"模块限流点    %d%", (u8 *)"CurrLimit     %d%", &pdisDisPlayData[2], NULL, MODIFI_PARA | SCREEN_TWO_BYTE);
			SetScreenItem(NULL, (u8 *)"禁用蜂鸣器    %l", (u8 *)"DisableBuz    %l", OnOffLis, &pdisDisPlayData[6], MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"整流模块防盗      %l", NULL, OnOffLis, &pdisDisPlayData[7], MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"DCDC模块防盗      %l", NULL, OnOffLis, &pdisDisPlayData[8], MODIFI_PARA);
			SetScreenItem(NULL); // 结束
			return 1;
		}
		else
			return 0;
	}
	else if(ppItem==&pCalibrationVMenu)//电压校准界面
	{
		pdisDisPlayData[0]=0;//进入设校准界面，设置为低点
		*((u16 *)(&pdisDisPlayData[1]))=5000;//设置初始校准值
		pCalibrationVMenu=pdisPlayItem;
		if(pCalibrationVMenu!=NULL)
		{
			SetScreenItem(pCalibrationVMenu ,(u8 *)"校准电压: %F.2V",(u8 *)"Volt: %F.2V",&gpSysData[DCVOLTAGE],0,SCREEN_TWO_BYTE);
			SetScreenItem(NULL,   (u8 *)"校准值: %F.2V",  (u8 *)"Valu: %F.2V",&pdisDisPlayData[1],NULL,MODIFI_PARA|SCREEN_TWO_BYTE);
			SetScreenItem(NULL);//结束
			return 1;
		}
		else 
			return 0;
	}
	else if(ppItem==&pBattCalibrationMenu)//电池电流校准
	{
		pBattCalibrationMenu=pdisPlayItem;
		pdisDisPlayData[0]=0;	
		*(u16 *)&pdisDisPlayData[1]=gk[0];
		pdisDisPlayData[3]=0;
		pdisDisPlayData[4]=0;
		pdisDisPlayData[5]=0;
		pdisDisPlayData[6]=0;
		pdisDisPlayData[7]=0;
		pdisDisPlayData[8]=0;
		pdisDisPlayData[9]=0;
		pdisDisPlayData[10]=0;
		pdisDisPlayData[11]=0;
		pdisDisPlayData[12]=0;
					
		if(pBattCalibrationMenu!=NULL)
		{
			SetScreenItem(pBattCalibrationMenu ,(u8 *)"%l",       NULL,         UserList, &pdisDisPlayData[3],MODIFI_PARA);
			SetScreenItem(NULL,   (u8 *)"分流器量程: %l",    (u8 *)"BranchRange: %l",RangeList,&pdisDisPlayData[4],MODIFI_PARA);
			SetScreenItem(NULL   ,(u8 *)"校准电流:  %F.1A",  (u8 *)"Curr:        %F.1A",&pdisDisPlayData[5],0,SCREEN_TWO_BYTE);//
			SetScreenItem(NULL,   (u8 *)"模块电流:  %F.1A",  (u8 *)"RefCurr:     %F.1A",        &gpSysData[LOADCURR],0,SCREEN_TWO_BYTE);
			SetScreenItem(NULL,   (u8 *)"增益:  %F.2",       (u8 *)"Gain:        %F.2",&pdisDisPlayData[1],NULL,MODIFI_PARA|SCREEN_TWO_BYTE);
			SetScreenItem(NULL,   (u8 *)"零点:  %l",         (u8 *)"Zero:        %l",OnOffLis,&pdisDisPlayData[0],MODIFI_PARA);	
			SetScreenItem(NULL,   (u8 *)"%F.3V/%F.3V",            NULL,          &pdisDisPlayData[7],NULL,SCREEN_TWO_BYTE|NONE_DO);	
			SetScreenItem(NULL,   (u8 *)"实测电流:  %F.1A",  (u8 *)"RealCurr:    %F.1A", &pdisDisPlayData[11],NULL,MODIFI_PARA|SCREEN_TWO_BYTE);								
			SetScreenItem(NULL);//结束
			return 1;
		}
		else 
			return 0;
	}
	else if (ppItem == &pFactorySettingMenu) // 清除记录菜单
	{
		pFactorySettingMenu = pdisPlayItem;

		pdisDisPlayData[0] = 0;
		pdisDisPlayData[1] = 0;
		pdisDisPlayData[2] = 0;
		pdisDisPlayData[3] = 0;
		pdisDisPlayData[4] = 0;
		pdisDisPlayData[5] = 0;

		if (pFactorySettingMenu != NULL)
		{

			SetScreenItem(pFactorySettingMenu, (u8 *)"恢复出厂设置     %l", (u8 *)"Factory Reset   %l", OnOffLis, &pdisDisPlayData[0], MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"清除告警记录     %l", (u8 *)"ClearAlarms     %l", OnOffLis, &pdisDisPlayData[1], MODIFI_PARA); // 1
			//SetScreenItem(NULL, (u8 *)"清除电量信息     %l", (u8 *)"ClearPowerInfo  %l", OnOffLis, &pdisDisPlayData[4], MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"清除收益电量     %l", (u8 *)"ClearProfitPower  %l", OnOffLis, &pdisDisPlayData[2], MODIFI_PARA);

			SetScreenItem(NULL); // 结束
			return 1;
		}
		else
			return 0;
	}
	//电量累计页
	else if (ppItem == &p30days_consum_E) // 近30日统计界面
	{
		for (u8 i = 0; i < 18; i++)
		{
			pdisDisPlayData[i] = 0;
		}
		p30days_consum_E = pdisPlayItem;
		readPage = 0;

		pdisDisPlayData[0] = 1;

		if (p30days_consum_E != NULL)
		{
			SetScreenItem(p30days_consum_E, (u8 *)"当前 %O/$O", NULL, &pdisDisPlayData[0], NULL, MODIFI_PARA);								 // 19
			SetScreenItem(NULL, (u8 *)"日期 %d年%D月%D日", NULL, &pdisDisPlayData[2], NULL, NONE_DO);						 // 0
			SetScreenItem(NULL, (u8 *)"电池总充: %F.2 kWh", NULL, (u8 *)&pdisDisPlayData[7], NULL, SCREEN_FOUR_BYTE); // 1  2
			SetScreenItem(NULL, (u8 *)"电池总放: %F.2 kWh", NULL, (u8 *)&pdisDisPlayData[11], NULL, SCREEN_FOUR_BYTE);	 // 5 6
			SetScreenItem(NULL, (u8 *)"光伏发电: %F.2 kWh", NULL, (u8 *)&pdisDisPlayData[15], NULL, SCREEN_FOUR_BYTE);	 // 7 8
			SetScreenItem(NULL); // 结束
			SetScreenItemSelectFirst(p30days_consum_E);//设置为选择翻页
			return 1;
		}
		else
		{
			return 0;
		}
	}
	else if (ppItem == &p12mons_consum_E) // 近12月统计界面
	{
		for (u8 i = 0; i < 16; i++)
		{
			pdisDisPlayData[i] = 0;
		}
		p12mons_consum_E = pdisPlayItem;
		readPage = 0;

		pdisDisPlayData[0] = 1;

		if (p12mons_consum_E != NULL)
		{
			SetScreenItem(p12mons_consum_E, (u8 *)"当前 %O/$O", NULL, &pdisDisPlayData[0], NULL, MODIFI_PARA);								 // 19
			SetScreenItem(NULL, (u8 *)"日期 %d年%D月", NULL, &pdisDisPlayData[2],NULL , NONE_DO);						 // 0
			SetScreenItem(NULL, (u8 *)"电池总充: %F.2 kWh", NULL, (u16 *)&pdisDisPlayData[5], NULL, SCREEN_FOUR_BYTE); // 1  2
			SetScreenItem(NULL, (u8 *)"电池总放: %F.2 kWh", NULL, (u8 *)&pdisDisPlayData[9], NULL, SCREEN_FOUR_BYTE);	 // 5 6
			SetScreenItem(NULL, (u8 *)"光伏发电: %F.2 kWh", NULL, (u8 *)&pdisDisPlayData[13], NULL, SCREEN_FOUR_BYTE);	 // 7 8
			SetScreenItem(NULL); // 结束
			SetScreenItemSelectFirst(p12mons_consum_E);//设置为选择翻页
			return 1;
		}
		else
		{
			return 0;
		}
	}
	//收益累计页
	else if (ppItem == &p30days_consum_I) // 近30日统计界面
	{
		for (u8 i = 0; i < 29; i++)
		{
			pdisDisPlayData[i] = 0;
		}
		readPage = 0;
		p30days_consum_I = pdisPlayItem;

		pdisDisPlayData[0] = 1;

		if (p30days_consum_I != NULL)
		{
			SetScreenItem(p30days_consum_I, (u8 *)"当前 %O/$O", NULL, &pdisDisPlayData[0], NULL, MODIFI_PARA);								 // 19
			SetScreenItem(NULL, (u8 *)"日期 %d年%D月%D日", NULL, &pdisDisPlayData[2], NULL, NONE_DO);						 // 0
			SetScreenItem(NULL, (u8 *)"尖峰: %F.2元", (u8 *)"Spike price %F.2元", &pdisDisPlayData[6], NULL, SCREEN_FOUR_BYTE);
			SetScreenItem(NULL, (u8 *)"高峰: %F.2元", (u8 *)"Peak price %F.2元", &pdisDisPlayData[10], NULL, SCREEN_FOUR_BYTE);
			SetScreenItem(NULL, (u8 *)"平段: %F.2元", (u8 *)"Normal price %F.2元", &pdisDisPlayData[14], NULL, SCREEN_FOUR_BYTE);
			SetScreenItem(NULL, (u8 *)"低谷: %F.2元", (u8 *)"Trough price %F.2元", &pdisDisPlayData[18], NULL, SCREEN_FOUR_BYTE);
			SetScreenItem(NULL, (u8 *)"深谷: %F.2元", (u8 *)"DeepTrough price %F.2元", &pdisDisPlayData[22], NULL, SCREEN_FOUR_BYTE);
			SetScreenItem(NULL); // 结束
			SetScreenItemSelectFirst(p30days_consum_E);//设置为选择翻页
			return 1;
		}
		else
		{
			return 0;
		}
	}
	else if (ppItem == &p12mons_consum_I) // 近12月统计界面
	{
		for (u8 i = 0; i < 28; i++)
		{
			pdisDisPlayData[i] = 0;
		}
		p12mons_consum_I = pdisPlayItem;
		readPage = 0;
		pdisDisPlayData[0] = 1;

		if (p12mons_consum_I != NULL)
		{
			SetScreenItem(p12mons_consum_I, (u8 *)"当前 %O/$O", NULL, &pdisDisPlayData[0], NULL, MODIFI_PARA);								 // 19
			SetScreenItem(NULL, (u8 *)"月份 %d年%D月", NULL, &pdisDisPlayData[2],NULL , NONE_DO);						 // 0
			SetScreenItem(NULL, (u8 *)"尖峰: %F.2元", (u8 *)"Spike price %F.2元", &pdisDisPlayData[5], NULL, SCREEN_FOUR_BYTE);
			SetScreenItem(NULL, (u8 *)"高峰: %F.2元", (u8 *)"Peak price %F.2元", &pdisDisPlayData[9], NULL, SCREEN_FOUR_BYTE);
			SetScreenItem(NULL, (u8 *)"平段: %F.2元", (u8 *)"Normal price %F.2元", &pdisDisPlayData[13], NULL, SCREEN_FOUR_BYTE);
			SetScreenItem(NULL, (u8 *)"低谷: %F.2元", (u8 *)"Trough price %F.2元", &pdisDisPlayData[17], NULL, SCREEN_FOUR_BYTE);
			SetScreenItem(NULL, (u8 *)"深谷: %F.2元", (u8 *)"DeepTrough price %F.2元", &pdisDisPlayData[21], NULL, SCREEN_FOUR_BYTE);
			SetScreenItem(NULL); // 结束
			SetScreenItemSelectFirst(p12mons_consum_E);//设置为选择翻页
			return 1;
		}
		else
		{
			return 0;
		}
	}

	else if (ppItem == &pSetDIMenu) // DI设置页面
	{
		pdisDisPlayData[0] = gInPutAlarm[LocalInPutNb[0] - 1].st_AlarmType;
		pdisDisPlayData[1] = gInPutAlarm[LocalInPutNb[0] - 1].st_AlarmTrigger;
		pdisDisPlayData[2] = gInPutAlarm[LocalInPutNb[0] - 1].st_InputNb;
		pdisDisPlayData[3] = gInPutAlarm[LocalInPutNb[0] - 1].st_behavior;
		u16 diMask = 1;
		if ((gDiInPutFlag & (diMask << (LocalInPutNb[0] - 1))) == 0)
			LocalInPutNb[1] = 0;
		else
			LocalInPutNb[1] = 1;
		pSetDIMenu = pdisPlayItem;
		if (pSetDIMenu != NULL)
		{
			SetScreenItem(pSetDIMenu, (u8 *)"DI:%l 告警:$l", (u8 *)"DI:%l warn:$l", AlarmStatuslist, LocalInPutNb, MODIFI_PARA); // 注DI序号从1开始，到12
			SetScreenItem(NULL, (u8 *)"告警类型    %l", (u8 *)"AlarmType  %l", DIsetlist, &pdisDisPlayData[0], MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"触发型式    %l", (u8 *)"Trigger    %l", DiTriggerlist, &pdisDisPlayData[1], MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"告警号  %l", (u8 *)"AlarmNO.   %l", ALarmNblist, &pdisDisPlayData[2], MODIFI_PARA);
			SetScreenItem(NULL);				  // 结束
			SetScreenItemSelectFirst(pSetDIMenu); // 设置为选择翻页
			return 1;
		}
		else
			return 0;
	}
	else if (ppItem == &pSetDOMenu) // DO设置页面
	{
		pdisDisPlayData[0] = 1;
		pdisDisPlayData[1] = gInPutAlarm[0].st_behavior;

		pSetDOMenu = pdisPlayItem;
		if (pSetDOMenu != NULL)
		{
			SetScreenItem(pSetDOMenu, (u8 *)"继电器:%D ", (u8 *)"Relayer:%D ", &pdisDisPlayData[0], 0, MODIFI_PARA); // 注DI序号从1开始，到12
			SetScreenItem(NULL, (u8 *)"%l", NULL, outAlarmList, &pdisDisPlayData[1], MODIFI_PARA);
			SetScreenItem(NULL); // 结束
			return 1;
		}
		else
			return 0;
	}
	else if (ppItem == &pTimeMenu) // 时间设置界面
	{

		pTimeMenu = pdisPlayItem;
		if (pTimeMenu != NULL)
		{
			SetScreenItem(pTimeMenu, (u8 *)"%d年%d月%d日 ", (u8 *)"%d-%d-%d ", pdisDisPlayData, NULL, MODIFI_PARA);
			SetScreenItem(NULL, (u8 *)"%d时%d分%d秒 ", (u8 *)"%d:%d:%d ", &pdisDisPlayData[6], NULL, MODIFI_PARA);
			SetScreenItem(NULL); // 结束
			return 1;
		}
		else
			return 0;
	}
	else if (ppItem == &pPASSWORD) // 密码
	{

		pPASSWORD = pdisPlayItem;
		if (pPASSWORD != NULL)
		{

			SetScreenItem(pPASSWORD, (u8 *)"密码: %x%x%x%x", (u8 *)"PASSWORD: %x%x%x%x", PassList, passwordshow, MODIFI_PARA);
			SetScreenItem(NULL); // 结束

			return 1;
		}
		else
			return 0;
	} // Item *pFactorySettingMenu
	return 0; //
}
void OnTickSetPara(Screen *pCurrentScreen)
{
	Item **CurrentPpItem = pCurrentScreen->m_layer[pCurrentScreen->m_LayerCount].st_ppItem;

	if (CurrentPpItem == &pDCDMenu) // 模块开关机
	{
		SetDCDMenu(pCurrentScreen);
	}
	else if (CurrentPpItem == &pSMRMenu) // 整流模块开关机
	{
		setSMRONOFF(pCurrentScreen);
		isSetModule = 0x11;
		if (genableTP == 1)
		{
			SetModuleTP(pCurrentScreen);
		}
	}
	else if (CurrentPpItem == &pSCRMenu) // 光伏开关机
	{
		setSMRONOFF(pCurrentScreen);
		isSetModule = 0x21;
	}
	else if (CurrentPpItem == &pBDCDCMenu) // 双向DCDC信息界面
	{
		setSMRONOFF(pCurrentScreen);
		isSetModule = 0x41;
		if (genableTP == 1)
		{
			SetModuleTP(pCurrentScreen);
		}
		
	}
	else if (CurrentPpItem == &pPeakTimeMenu) // 错峰时段设置
	{
		SetPeakPara(pCurrentScreen);
	}
	else if (CurrentPpItem == &pCalibrationVMenu) // 校准电池电压界面动作
	{
		SetCalibrationBattV(pCurrentScreen); // 校准电压
	}
	else if(CurrentPpItem==&pBattCalibrationMenu)//校准电池电流界面动作
	{
		SetBttCalibration(pCurrentScreen);
	}
	else if (CurrentPpItem == &pALARMMenu)
	{
		ShowALARM(pCurrentScreen); // 告警
	}
	else if (CurrentPpItem == &pSetDIMenu)
	{
		setDiPara(pCurrentScreen); // DI设置界面
	}
	else if (CurrentPpItem == &pSetDOMenu)
	{
		setDoPara(pCurrentScreen); // Do设置界面
	}
	else if (CurrentPpItem == &pTimeMenu) // 时间界面动作
	{
		SetTimePara(pCurrentScreen);
	}
	else if (CurrentPpItem == &pSysParaSetMenu) // 工厂参数设置
	{
		SetOter(pCurrentScreen);
	}
	else if (CurrentPpItem == &pAlarmRecordMenu) // 告警记录
	{
		GetAlarmRecordMenu(pCurrentScreen);
	}
	else if (CurrentPpItem == &pPASSWORD) // 密码设置
	{
		ComparaPassWord(pCurrentScreen);
	}
	else if (CurrentPpItem == &pFactorySettingMenu) // 愎恢默认参数
	{
		FactorySettingPara(pCurrentScreen);
	}
	else if (CurrentPpItem == &pStaggeredPeakSetMenu)
	{
		SetStaggerPeak(pCurrentScreen); // 设置错峰是否使能
	}
	else if (CurrentPpItem == &pBADCMenu) // 双向DCDC参数
	{
		SetBADCDC(pCurrentScreen);
	}
	else if (CurrentPpItem == &pRECMenu) // 整流模块参数
	{
		SetREC(pCurrentScreen);
	}
	else if (CurrentPpItem == &pBATMenu) // 储能电池界面
	{
		GetBat(pCurrentScreen);
	}
	else if (CurrentPpItem == &pCumulElecMenu) // 电量累计界面
	{
		GetElectriAccu(pCurrentScreen);
	}
	else if (CurrentPpItem == &pProAnalyMenu) // 收益分析界面
	{
		GetIncomeAnalyse(pCurrentScreen);
	}
	else if(CurrentPpItem == &pCAPCALMenu)
	{
		SetCapCalPara(pCurrentScreen);
	}
	else if (CurrentPpItem == &pSYSPARA) // 系统参数界面
	{
		SetSysPara(pCurrentScreen);
	}
	else if (CurrentPpItem == &p12mons_consum_E) // 电量近12月累计界面
	{
		GetElectriAccu_12(pCurrentScreen);
	}
	else if (CurrentPpItem == &p30days_consum_E) // 电量近30日累计界面
	{
		GetElectriAccu_30(pCurrentScreen);
	}
	else if (CurrentPpItem == &p12mons_consum_I) // 收益近12月累计界面
	{
		GetIncomeAnalyse_12(pCurrentScreen);
	}
	else if (CurrentPpItem == &p30days_consum_I) // 收益近30日累计界面
	{
		GetIncomeAnalyse_30(pCurrentScreen);
	}
}

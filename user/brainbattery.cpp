#include "globalval.h"


//#define  BATT_ONLINE_DELAT 90


//extern u8 senndflag; 
#define GET_BATT_VOLT           0   //  寄存器0000  
#define GET_BATT_CHAR_DATA      1   //  寄存器1031 
#define GET_BATT_CELL_TEMP      2   //  寄存器0012
#define GET_BATT_CELL_VOLT      3   //  寄存器0022
#define GET_BATT_CELL_NUM       4   //  寄存器010F 
#define GET_BATT_SET_VOLT_CURR  5   //  寄存器1010
#define GET_BATT_SET_MOS        6   //  寄存器107D
#define GET_BATT_VERSION        7   //  寄存器0101
#define GET_BATT_DISCAP         8   //  寄存器1042

#define SET_BATT_VOLT      1//设置电池电压
#define SET_BATT_CHR_CURR  2//设置电池充电电流
#define SET_BATT_CHR_MOS   3//设置电池充电MOS
#define SET_BATT_DIS_MOS   4//设置电池放电MOS
#define SET_BATT_WORK_MOD  5//设置电池工作模式

//#define BATTCOMM_SOI 0x7E
//#define BATTCOMM_EOI 0x0D
//#define BATTCOMM_VER 0x20
//#define BATT_MAX_NUM LI_BATTERY_NUM
//#define BATTERY_START_ADDR 1
//#define SINGLE_HEX_FRAME_LENGTH 250   //原来64

u8 BarreryCmd[9][3]={
                      {0x00,0x00,0x07},//总线电压，电池电压，最大温度，最小温度
                      {0x10,0x30,0x0E},//充放电数据
											{0x00,0x12,0x10},//单体温度
											{0x00,0x22,0x10},//单体电池
											{0x01,0x0f,0x01},//电芯数
											{0x10,0x10,0x04},//读取放电电压,电流设定值
											{0x10,0x7D,0x02},//读取充放电回路控制
											{0x01,0x01,0x02},//软件版本，硬件版本
											{0x10,0x42,0x02},//累计放电电量
										};




u8 BattOnlineList[LI_BATTERY_NUM];

u8 Set_BattPara[8]={0xD6,0x06,0x00,0x00,0x00,0x00,0x00,0x00};
u8 tmpSend[8]={0xD6,0x03,0,0,0,0,0,0};
u16 Battery_buf[16]={0};//临时存放数据
u8 ErrCode=0;
u8 Next_flag=0;
u8 gCmdCode=0;//判断发送的是查询还是设置指令
u8 set_addr=0;
//u8 onlineNum=8,checkflag=1,pronlineNum=4;
//u8 battID[2]={0,onlineNum};//电池模块数列表   0:第n个电池   1:总锂电模块数
u8 SetBattCmd=0,SetBattAddr=0, *pBattData;
//u8 recvBattCount[2]={0,0};
u16 currdiscap = 0;

//u32 totalBattdisCap = 0;
u32 prtotalBattdisCap = 0;
s16 totalBattI = 0;  //0.1A
u32 totalSOC = 10000;
u32 totalSOH = 0;
u16 vagBatVolt = 5300;


//SetBattery setbatt;






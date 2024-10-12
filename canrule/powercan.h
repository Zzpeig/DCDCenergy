#ifndef  __POWERCAN_H
#define  __POWERCAN_H



#include "globalval.h"

//CID1

#define UPDATA     0x01         //升级
#define DEVICE_MESSAGE  0x02        //设备信息
#define REMOTE_CTRL  0x04        //遥控
#define DEVICE_PARA  0x07      //设备参数
#define BASIC_DATA    0x08   //基本数据
#define STATISTICS_DATA 0x0B // 统计参数
#define DEBUG_DATA  0x1A    //调试数据

//DTC

#define MAIN_CTRL 0x01//主控
#define ACM       0x03//交流配电单元
#define DCM       0x05//直流瓶电单元
#define MRM      0x11//整流模块
#define WR      0x12//风机模块
#define SC      0x18//光伏模块




typedef struct
{
	u8 st_times:4;
	u8 st_success:4;
	
}DcmParaSucc;


class PowrCan{
	
	
	


	public:	

	
		
void DuleWiteData(CanBuf *prbuf);
u8 CanPowerOnTick(CanBuf *prbuf,void *pScreen);
u8 FindDTC05CH(u8 _addr,u8 _branch);
	
};


s8 CompareTime(DateTimeF33 *pTime1,DateTimeF33 *pTime2);
//extern ACdistribution * pgACmointor;
extern uTIME gTimer;
extern u8 gDcmOnLineCount[8];

extern u8 gDcmOnlineFlag[8];
extern u8 gAcmOnLineCount;
extern u8 gAcOnLineFlag;



extern u8 SyncPass[8];

extern u8 SyncInFlag;
extern u8 SyncTimeOut;
extern u8 powerCanSendEnable;



#endif 


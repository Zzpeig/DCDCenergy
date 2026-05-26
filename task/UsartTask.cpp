// #include "globalval.h"
#include "user.h"
#include "LiBattery.h"

extern u8 OnlineLiBattCounter[BatteryPack_Max];
extern u32 LiBatcomm;	//32位存储电池通信故障
void Uart_Task(void *pvParameters)
{
	u8 Batttmp=0;//暂存电池数
	u8 commtmp=1;
	while (1)
	{

		// 上位机接口及测试用
		pusart4->onRecvFrame((PTRFUN1)DuleWithData);
		
		
		bool dataParseDoneFlag = pusart1->onRecvCommon((PTRFUN1)DuleWithDataBatteryCommon);
				
		BattCmdPollingCommon(dataParseDoneFlag);
		Batttmp=0;
		commtmp=0;
		for(u8 i=0;i<BatteryPack_Max;i++)
		{
			if(OnlineLiBattCounter[i]>0)
			{
				OnlineLiBattCounter[i]--;  //30s
				
				if(OnlineLiBattCounter[i]==0)//通讯异常
				{
					memset(&AD_Quan_Data[i],0,sizeof(Get_AD_Quantitative_Data_Type));
				}
				else
				{
					Batttmp++;
					commtmp=1;	//只要其中一个有通讯则认为有协议
				}
				
			}
			
			
		}
		battHasComm=commtmp;
		battID[1]=Batttmp; //在线数
		BattCapBinding();//更新实际容量
		vTaskDelay(150 / portTICK_RATE_MS);
	}
}

#include "globalval.h"
#include "powercan.h"
PowrCan PowCanDevice;	

u8 canReSetMaxCount=1;
u8 canReSetTimes=0;
u32 reInitCount=0;

void CAN_Task(void * pvParameters)
{
   CanBuf rbuf ;
	 CanBuf rbuf2 ;
	 u8 canRutern=0;
	
	
	while(1)
	{   /*-----------------------雷能协义------------------------------*/
	     while(pcan1->onRecvFrame(0,&rbuf)==true)//历遍所有缓冲数据帧 
		   {                                       //并将模块数据传到pModuledata中
          
			       canRutern=pcanruleln->DuleWithData(&rbuf,pModuledata);
			       if(canRutern==SET_ADDR)
							    break;
								
				     
				}		 
							if(canRutern==SET_ADDR)//地址分配设置
						 {
							 pcan1->SendData(&rbuf);
							      canRutern=_NONE_;
						 }		
						 else if(pcanruleln->SendCmd(&rbuf,pModuledata)==true)//突发命令
						 {  
							pcan1->SendData(&rbuf);
						 }
						 else if(pcanruleln->PollingModuleCmd(&rbuf)==true)//周期轮询协议中的命令
						 { 
									pcan1->SendData(&rbuf); 
						 }
					 
					
					 
						 
						 
						 pcanruleln->ModuleOnLineDetect(pModuledata);
						 
						 reInitCount++;
						 if(reInitCount>7500*canReSetMaxCount)//5分钟,10分钟,20分钟,40分钟,80分钟,160分钟内无通信重新复位一次CAN接口
						 {  reInitCount=0;
							  pcan1->reInit();
							  pcanruleln->reInit();
							   canReSetTimes++;
							   if(canReSetTimes>5) canReSetTimes=0;
							   canReSetMaxCount=((u8)1<<canReSetTimes);
						 }
						
						 
						 /*-------------------------PowerCan  三相板--------------------------------------*/
						 
						if(pcan2->onRecvFrame(0,&rbuf2)==true) 
						{
							    PowCanDevice.DuleWiteData(&rbuf2);
						}
						else if(pcan2->onRecvFrame(1,&rbuf2)==true)
						{
							    PowCanDevice.DuleWiteData(&rbuf2);
						}
				
        
						  u8 n;//是否连续发送 1继续发送，0结束发送

							 do{ 
										n=PowCanDevice.CanPowerOnTick(&rbuf2,pScreen);
										if(powerCanSendEnable==1)
										{
										 pcan2->SendData(&rbuf2);
											powerCanSendEnable=0;
										}
								 } while(n==1);
						 
						 ADMonlineDetect();

				     vTaskDelay(40 / portTICK_RATE_MS);		 
		 }
						 
		 
	
	
	
	

}

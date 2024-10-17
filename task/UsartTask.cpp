// #include "globalval.h"
#include "user.h"
#include "LiBattery.h"

void Uart_Task(void *pvParameters)
{
	while (1)
	{

		// 上位机接口及测试用
		pusart4->onRecvFrame((PTRFUN1)DuleWithData);
		//		  pusart3->onRecvFrame(NULL);

		//	 if(modelbusreqflag==1)
		//	 {
		//		 modelbusreqflag=0;
		//
		//
		//
		//
		//		 pusart3->onRecvModulebus((PTRFUN1)DuleWithModelBus);
		//		 pusart3->CRCcheck(modelbusreq,8);
		//     pusart3->SendData(modelbusreq,8);
		//	 }

		// pusart1->onRecvFrameModbus((PTRFUN1 )DuleWithDataBattery);	//处理来自电池响应的数据  qpz
		pusart1->onRecvFrameModbus((PTRFUN1)DuleWithDataBatteryF); // 修改后的电池数据处理

		//		u8 send_dataG[] = {0xD6, 0x03, 0x00, 0x22, 0x00, 0x10,0xFB,0x26};
		//					pusart1->SendDataEx(send_dataG,8);
		// South_Comct_Task();		//qpz 南向通信轮询电池信息
		South_Comct_TaskF(); // 修改发送逻辑后的南向通信
		vTaskDelay(150 / portTICK_RATE_MS);
	}
}

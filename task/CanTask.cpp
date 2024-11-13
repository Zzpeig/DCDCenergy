#include "globalval.h"
#include "powercan.h"
PowrCan PowCanDevice;

extern s8 gmoduleTPdeay;
extern s8 gmoduleTPdeay2;
extern u8 setTP;

u8 canReSetMaxCount = 1;
u8 canReSetTimes = 0;
u32 reInitCount = 0;

void CAN_Task(void *pvParameters)
{
	CanBuf rbuf;
	CanBuf rbuf2;
	u8 canRutern = 0;
	Lnid *DCDCpid = (Lnid *)&rbuf.id;

	while (1)
	{												 /*-----------------------雷能协义------------------------------*/
		while (pcan1->onRecvFrame(0, &rbuf) == true) // 历遍所有缓冲数据帧
		{											 // 并将模块数据传到pModuledata中

			canRutern = pcanruleln->DuleWithData(&rbuf, pModuledata);
			if ((canRutern == SET_ADDR)||(canRutern==SET_MODULE_TP))
				break;
		}
		if (canRutern == SET_ADDR) // 地址分配设置
		{
			pcan1->SendData(&rbuf);
			canRutern = _NONE_;
		}
		else if ((gmoduleTPdeay == 0) && ((genableTP == 1) || (gmoduleTPdeay == 0 &&gCoBattPara.DCDCgenableTP == 1))) // 使能防盗功能并且计时为0时，才触请求命令激活与绑定
		{
			if (genableTP == 1) // 整流使能防盗
			{
				gmoduleTPdeay = -1;
				for (u8 i = 0; i < 11; i++)
				{
					pcanruleln->ModudleTP(&rbuf, i);
					DCDCpid->st_systemType = 2; // 整流模块
					pcan1->SendData(&rbuf);
				}
			}

			if (gCoBattPara.DCDCgenableTP == 1)
			{
				gmoduleTPdeay = -1;
				for (u8 i = 0; i < 11; i++)
				{
					pcanruleln->ModudleTP(&rbuf, i);
					DCDCpid->st_systemType = 5; // 双向DCDC
					pcan1->DCDCWriteToSendBuf(rbuf);
				}
			}
		}
		else if (setTP == 1) // 使能防盗功能并且计时为0时，才触请求命令//解绑
		{
			setTP = 0;

			for (u8 i = 0; i < 6; i++)
			{

				pcanruleln->ModudleTP2(&rbuf, i);
				if (isSetModule == 0x41) // 双向DCDC
				{
					DCDCpid->st_dAddr = 0;
					DCDCpid->st_systemType = 5; // 双向DCDC
					pcan1->DCDCWriteToSendBuf(rbuf);
				}
				else
				{
					DCDCpid->st_systemType = 2; // 整流模块
					pcan1->SendData(&rbuf);
				}
			}
			gmoduleTPdeay = 60; // 解绑60秒后,重新发激活命令
		}
		else if (setTP == 2)
		{
			setTP = 0;

			pcanruleln->ModudleTP3(&rbuf, 5); // 设置锁定延时
			if (isSetModule == 0x41)		  // 双向DCDC
			{
				DCDCpid->st_systemType = 5; // 双向DCDC
				pcan1->DCDCWriteToSendBuf(rbuf);
			}
			else
			{
				DCDCpid->st_systemType = 2; // 整流模块
				pcan1->SendData(&rbuf);
			}
		}
		else if ((gmoduleTPdeay2 == 0) && (genableTP == 1 || gCoBattPara.DCDCgenableTP==1))
		{
			gmoduleTPdeay2 = -1;

			if (isSetModule == 0x41)
			{
				pcanruleln->ModudleTP3(&rbuf, 0); // 查询模块序列号
				DCDCpid->st_systemType = 5;		  // 双向DCDC
				pcan1->DCDCWriteToSendBuf(rbuf);

				pcanruleln->ModudleTP3(&rbuf, 3); // 查询锁定延时时间
				DCDCpid->st_systemType = 5;		  // 双向DCDC
				pcan1->DCDCWriteToSendBuf(rbuf);

				pcanruleln->ModudleTP3(&rbuf, 4); // 查询模块绑定状态
				DCDCpid->st_systemType = 5;		  // 双向DCDC
				pcan1->DCDCWriteToSendBuf(rbuf);
			}
			else
			{
				pcanruleln->ModudleTP3(&rbuf, 0); // 查询模块序列号
				DCDCpid->st_systemType = 2; // 整流模块
				pcan1->SendData(&rbuf);
				pcanruleln->ModudleTP3(&rbuf, 3); // 查询锁定延时时间
				DCDCpid->st_systemType = 2; // 整流模块
				pcan1->SendData(&rbuf);
				pcanruleln->ModudleTP3(&rbuf, 4); // 查询模块绑定状态
				DCDCpid->st_systemType = 2; // 整流模块
				pcan1->SendData(&rbuf);
			}
		}
		else if (pcanruleln->SendCmd(&rbuf, pModuledata) == true) // 突发命令
		{
			pcan1->SendData(&rbuf);
		}
		else if (DCDCpid->st_systemType == 5 && pcan1->DCDCSend() == true)
		{
			// 将DCDC突发指令发送到CAN队列
		}
		else if (pcanruleln->PollingModuleCmd(&rbuf) == true) // 周期轮询协议中的命令
		{
			pcan1->SendData(&rbuf);
		}

		pcanruleln->ModuleOnLineDetect(pModuledata);

		reInitCount++;
		if (reInitCount > 7500 * canReSetMaxCount) // 5分钟,10分钟,20分钟,40分钟,80分钟,160分钟内无通信重新复位一次CAN接口
		{
			reInitCount = 0;
			pcan1->reInit();
			pcanruleln->reInit();
			canReSetTimes++;
			if (canReSetTimes > 5)
				canReSetTimes = 0;
			canReSetMaxCount = ((u8)1 << canReSetTimes);
		}

		/*-------------------------PowerCan  三相板--------------------------------------*/
#ifdef AD_BORAD

		if (pcan2->onRecvFrame(0, &rbuf2) == true)
		{
			PowCanDevice.DuleWiteData(&rbuf2);
		}
		else if (pcan2->onRecvFrame(1, &rbuf2) == true)
		{
			PowCanDevice.DuleWiteData(&rbuf2);
		}

		u8 n; // 是否连续发送 1继续发送，0结束发送

		do
		{
			n = PowCanDevice.CanPowerOnTick(&rbuf2, pScreen);
			if (powerCanSendEnable == 1)
			{
				pcan2->SendData(&rbuf2);
				powerCanSendEnable = 0;
			}
		} while (n == 1);

		ADMonlineDetect();
#endif
		vTaskDelay(40 / portTICK_RATE_MS);
	}
}

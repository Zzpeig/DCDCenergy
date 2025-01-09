#include "cydt1363.h"
#include "Staggeredpeak.h"
#include "LiBattery.h"
#include "BattCoManage.h"

CYDT1363 com1363;

CYDT1363::CYDT1363(void)
{
}

CYDT1363::~CYDT1363(void)
{
}
/***********************************************************/
// Ascii码转16进制数
// op:接收数据缓冲区
// pdat:待转换数据缓冲区
// 返回:0转换失败,1转换成功
/***********************************************************/
u8 CYDT1363::AsciitoHex(u8 *op, u8 *pdat) // Ascii码转16进制数
{
	u8 i = 2, tmp;
	if (*pdat < 0x30 || *pdat > 0x46)
		return 0;
	if (*(pdat + 1) < 0x30 || *(pdat + 1) > 0x46)
		return 0;
	*op = 0;
	while (i--)
	{
		if (*pdat < 0x40)
		{
			tmp = *pdat - 0x30;
		}
		if (*pdat > 0x40)
		{
			tmp = *pdat - 0x37;
		}
		pdat++;

		*op = *op | (tmp << (i * 4));
	}
	return 1;
}

/***********************************************************/
// Ascii码转半字节十六进制数
// op:接收数据缓冲区
// pdat:待转换数据缓冲区
// 返回:0转换失败,1转换成功
/***********************************************************/
u8 CYDT1363::AsciitoHexOneByte(u8 *op, u8 *pdat) // Ascii码转半字节十六进制数
{
	if (*pdat < 0x30 || *pdat > 0x46)
		return 0;
	if (*pdat < 0x40)
	{
		*op = *pdat - 0x30;
	}
	if (*pdat > 0x40)
	{
		*op = *pdat - 0x37;
	}
	return 1;
}

/***********************************************************/
// Ascii码转两字节16进制数
// op:接收数据缓冲区
// pdat:待转换数据缓冲区
// 返回:0转换失败,1转换成功
/***********************************************************/
u8 CYDT1363::AsciitoHex16(u16 *op, u8 *pdat) // 16位ASCii码转为16进制码
{
	u8 i = 4, tmp;
	if (*pdat < 0x30 || *pdat > 0x46)
		return 0;
	if (*(pdat + 1) < 0x30 || *(pdat + 1) > 0x46)
		return 0;
	if (*(pdat + 2) < 0x30 || *(pdat + 2) > 0x46)
		return 0;
	if (*(pdat + 3) < 0x30 || *(pdat + 3) > 0x46)
		return 0;
	u16 result = 0;
	while (i--)
	{
		if (*pdat < 0x40)
		{
			tmp = *pdat - 0x30;
		}
		if (*pdat > 0x40)
		{
			tmp = *pdat - 0x37;
		}
		pdat++;

		result = result | (tmp << (i * 4));
	}
	*op = result;
	return 1;
}

/***********************************************************/
// Ascii码转4字节浮点数（小端模式）
// op32:接收数据缓冲区
// pdat:待转换数据缓冲区
// 返回:0转换失败,1转换成功
/***********************************************************/
u8 CYDT1363::AsciitoHex32L(u32 *op32, u8 *pdat) // Ascii码转4字节浮点数（小端模式）
{
	if (*pdat < 0x30 || *pdat > 0x46)
		return 0;
	if (*(pdat + 1) < 0x30 || *(pdat + 1) > 0x46)
		return 0;
	if (*(pdat + 2) < 0x30 || *(pdat + 2) > 0x46)
		return 0;
	if (*(pdat + 3) < 0x30 || *(pdat + 3) > 0x46)
		return 0;
	if (*(pdat + 4) < 0x30 || *(pdat + 4) > 0x46)
		return 0;
	if (*(pdat + 5) < 0x30 || *(pdat + 5) > 0x46)
		return 0;
	if (*(pdat + 6) < 0x30 || *(pdat + 6) > 0x46)
		return 0;
	if (*(pdat + 7) < 0x30 || *(pdat + 7) > 0x46)
		return 0;

	u32 tmp32 = 0;

	AsciitoHex(((u8 *)&tmp32 + 3), &pdat[6]);
	AsciitoHex(((u8 *)&tmp32 + 2), &pdat[4]);
	AsciitoHex(((u8 *)&tmp32 + 1), &pdat[2]);
	AsciitoHex(((u8 *)&tmp32 + 0), &pdat[0]);

	*op32 = tmp32;

	return 1;
}

/***********************************************************/
// 16进制数码转两字节Ascii码
// op:接收数据缓冲区
// pdat:待转换数据缓冲区
// 返回:无
// 注：转换结果为两字节，注意偏移量为2
/***********************************************************/
void CYDT1363::HextoAscii(u8 *op, u8 dat) // 16进制码A转为ASCii码
{
	u8 i = 2, tmp;

	while (i--)
	{
		tmp = (dat >> (4 * i)) & 0x0f;
		if (tmp < 10)
		{
			*op = tmp + 0x30;
		}
		else
		{
			*op = tmp + 0x37;
		}
		op++;
	}
}
/***********************************************************/
// 设置单字节数据到1363发送缓冲区
// dat:待转换数据
// def:默认取1,正常发送,非1发送0x20
// 返回:无
// 注：转换结果为两字节，注意偏移量为2
/***********************************************************/
void CYDT1363::SetOneByteData(u8 dat, u8 def) // 设置单字节数据
{
	if (def == 1)
	{
		HextoAscii(&m_senddata[13 + m_sdatlen], dat);
	}
	else
	{
		m_senddata[13 + m_sdatlen] = 0x20;
		m_senddata[13 + m_sdatlen + 1] = 0x20;
	}
	m_sdatlen += 2;
}
/***********************************************************/
// 设置双字节数据到1363发送缓冲区（大端模式）
// dat:待转换数据
// def:默认取1,正常发送,非1发送0x20
// 返回:无
// 注：转换结果为两字节，注意偏移量为4
/***********************************************************/
void CYDT1363::SetTowByeteData(u16 dat, u8 def)
{

	SetOneByteData(*((u8 *)&dat + 1), def);
	SetOneByteData(*((u8 *)&dat), def);
}
/***********************************************************/
// 设置双字节数据到1363发送缓冲区（小端模式）
// dat:待转换数据
// def:默认取1,正常发送,非1发送0x20
// 返回:无
// 注：转换结果为两字节，注意偏移量为4
/***********************************************************/
void CYDT1363::SetTowByeteDataL(u16 dat, u8 def)
{

	SetOneByteData(*((u8 *)&dat), def);
	SetOneByteData(*((u8 *)&dat + 1), def);
}
/***********************************************************/
// 设置4字节数据(浮点数)到1363发送缓冲区
// dat:待转换数据（浮点数）
// def:默认取1,正常发送,非1发送0x20
// 返回:无
// 注：转换结果为8字节，注意偏移量为8
/***********************************************************/
void CYDT1363::SetFourByteData(float dat, u8 def) // 设置4字节数据（浮点数）
{

	for (u8 j = 0; j < 4; j++)
	{
		SetOneByteData(*((u8 *)&dat + j), def);
	}
}
/***********************************************************/
// 设置开关量单字节到1363发送缓冲区
// dat:为logic非零时的发送值，
// logic：为非零时，发送值为dat,为0时发送值为0
// def:默认取1,正常发送,非1发送0x20
// 注：转换结果为2字节，注意偏移量为2
/***********************************************************/
void CYDT1363::SetOneByteSwitchStatus(u8 dat, u32 logic, u8 def) // 设置开关量单字节到1363发送缓冲区
{
	if (def == 1)
	{
		if (logic != 0)
		{
			HextoAscii(&m_senddata[13 + m_sdatlen], dat);
		}
		else
		{
			HextoAscii(&m_senddata[13 + m_sdatlen], 0);
		}
	}
	else
	{
		m_senddata[13 + m_sdatlen] = 0x20;
		m_senddata[13 + m_sdatlen + 1] = 0x20;
	}

	m_sdatlen += 2;
}

/***********************************************************/
// 无效响应返回
// rtn:异常的rtn值
/***********************************************************/
void CYDT1363::ReturnVailData(u8 rtn) // 无效响应
{
	m_rtn = rtn;
	SetDataLen(m_sdatlen);
	Set1363Packet();
}

/***********************************************************/
// 获取数据长度
// op:接收数据缓冲区
// pdat:待转换数据缓冲区
// 返回:0获取失败,1获取成功
/************************************************************/
u8 CYDT1363::Getdatalen(u16 *op, u8 *pdat) // 获取数据长度
{

	u8 lensum[4];
	// lensum=pdat[9];
	AsciitoHexOneByte(&lensum[0], &pdat[0]);
	AsciitoHexOneByte(&lensum[1], &pdat[1]);
	AsciitoHexOneByte(&lensum[2], &pdat[2]);
	AsciitoHexOneByte(&lensum[3], &pdat[3]);

	if (((lensum[0] + lensum[1] + lensum[2] + lensum[3]) & 0x0F) != 0)
		return 0;

	u16 result = 0;
	AsciitoHex16(&result, &pdat[0]);

	*op = result & 0x0FFF;

	return 1;
}

/***********************************************************/
// 设置数据长度到1363发送缓冲区
// datlen:待设置长度
// 返回:无
/************************************************************/
void CYDT1363::SetDataLen(u16 datlen) // 设置数据长度到1363发送缓冲区
{
	u8 L1 = 0, L2 = 0, L3 = 0, LCHKSUM = 0, tmp = 0;
	u16 tmpdat = 0;

	L1 = (u8)(datlen >> 8) & 0x0F;
	L2 = (((u8)datlen) & 0xF0) >> 4;
	L3 = (u8)datlen & 0x0F;
	LCHKSUM = ~((L1 + L2 + L3) % 16) + 1;
	LCHKSUM <<= 4;
	tmpdat = (LCHKSUM << 8) | datlen;

	tmp = (tmpdat & 0xff00) >> 8;
	HextoAscii(&m_senddata[9], tmp); // Len1
	tmp = (u8)tmpdat;
	HextoAscii(&m_senddata[11], tmp); // Len2
}

/***********************************************************/
// 设置发送缓冲区指针 设置版本号
// pdat:发送缓冲区指针
/************************************************************/
void CYDT1363::Init(u8 *pdat) // 初始化
{
	m_senddata = pdat;
	m_dataflag = 0;
	m_MyVer = 0x22;
	m_BigVer = 0;
	m_warnCount[0] = 0;
	m_warnCount[1] = 0;
}
/***********************************************************/
// 设置版本号
// pdat:0 H52c0_F,1 H52C0_F0 2 TA2.0(铁塔2.0）
// 返回：无
/************************************************************/
void CYDT1363::SetVersion(u8 dat) // 设置协议版本
{

	if (dat == 0)
	{
		m_MyVer = 0x22;
		m_BigVer = 0;
	}
	else if (dat == 1)
	{
		m_MyVer = 0x22;
		m_BigVer = 1;
	}
	else if (dat == 2)
	{
		m_MyVer = 0x12;
		m_BigVer = 2;
	}
}

/***********************************************************/
// 最终打包1363数据
// 返回：无
/************************************************************/
void CYDT1363::Set1363Packet(void) // 最终打包1363数据
{
	u16 tmp_sum = 0;

	m_senddata[0] = 0x7E;
	HextoAscii(&m_senddata[1], m_MyVer);
	HextoAscii(&m_senddata[3], monitor_addr);
	HextoAscii(&m_senddata[5], m_cid1);
	HextoAscii(&m_senddata[7], m_rtn);

	for (u16 i = 1; i < m_sdatlen + 13; i++)
	{
		tmp_sum += m_senddata[i];
	}

	tmp_sum = ~(tmp_sum % 65536) + 1; // 校验码

	u8 tmp = (tmp_sum & 0xff00) >> 8;
	HextoAscii(&m_senddata[m_sdatlen + 13], tmp); // Len1  高字节
	tmp = (u8)tmp_sum;
	HextoAscii(&m_senddata[m_sdatlen + 15], tmp); // Len2  低字节

	m_senddata[m_sdatlen + 17] = 0x0D;
	m_senddata[m_sdatlen + 18] = '\0';
}

/***********************************************************/
// 获得1363请求
// pdat:待转换数据缓冲区
// 返回:0获取失败（长度错误,校验错误）,
// 1获取成功（取得 CID1，CID2,版本号,设置参数指针等信息）
/************************************************************/
u8 CYDT1363::Get1363Data(u8 *pdat) // 获得1363设求
{

	m_senddata[0] = '\0'; // 清空发送内容
	m_sdatlen = 0;		  // 清空发送数数据长度
	m_rtn = 0;			  // 复位rtn

	// 取得基本数据信息
	AsciitoHex(&m_cid2, &pdat[7]); // CID2
	AsciitoHex(&m_cid1, &pdat[5]); // CID1
	AsciitoHex(&m_addr, &pdat[3]); // 地址
	AsciitoHex(&m_ver, &pdat[1]);  // 版本号

	if (Getdatalen(&m_datlen, &pdat[9]) == 0) // 验证数据长度是否正常
	{
		m_rtn = 3; // 长度错误
		SetDataLen(m_sdatlen);
		Set1363Packet();
		return 0;
	}

	u16 tmp_sum = 0;

	AsciitoHex16(&tmp_sum, &pdat[m_datlen + 13]); // 获取数据校验和

	for (u16 i = 1; i < m_datlen + 13; i++) // 计算数据校验和
	{
		tmp_sum += pdat[i];
	}

	if (tmp_sum != 0) // 验证校验和是否正确
	{
		m_rtn = 2; // 校验和错误
		SetDataLen(m_sdatlen);
		Set1363Packet();
		return 0;
	}

	///////////////////////////获取接收数据////////////////////////////////

	m_recvdata = &pdat[13];

	return 1;
}

/***********************************************************/
// 1363协议打包处理
// 返回：无
/************************************************************/
void CYDT1363::DuleWith1363Data(void) // 1363协议打包处理
{
	if (m_cid2 == 0x4f) // 请求版本号
	{

		m_rtn = 0;
		SetDataLen(m_sdatlen);
		Set1363Packet();
	}
	else if (m_cid2 == 0x50) // 请求设备地址
	{
		m_rtn = 0;
		SetDataLen(m_sdatlen);
		Set1363Packet();
	}
	else if (m_ver == m_MyVer) // 检查版本号
	{
		if (m_addr == monitor_addr) // 检查通信地址 若通信地址不正确时不返回数据
		{
			// 其它指令
			if (m_BigVer == 0) // 最新版协议F
			{
				if (m_cid2 == 0x41) // 模拟量指令
				{
					if (m_cid1 == 0x40)
					{
						//set4041F(); // 交流瓶
					}
					else if (m_cid1 == 0x41)
					{
						set4141F(); // 整流模块
					}
					else if (m_cid1 == 0x42)
					{
						set4241F(); // 直流瓶
					}
					else if (m_cid1 == 0x43)
					{
						set4341F(); // 光伏模块
					}
					else if (m_cid1 == 0xE1)
					{
						setE141F(); // 系统
					}
					else if (m_cid1 == 0xE2)
					{ // setE241F();//配电分路
					}
					else if (m_cid1 == 0x4A)
					{
						set4A41F(); // 锂电池组
					}else if (m_cid1 == 0x44)
					{
						set4441F();
					}
				}
				else if (m_cid2 == 0x43) // 状态指令
				{
					if (m_cid1 == 0x40)
					{
						//set4043F(); // 交流瓶
					}
					else if (m_cid1 == 0x41)
					{
						set4143F(); // 整流模块
					}
					else if (m_cid1 == 0x42)
					{
						set4243F(); // 直流配电
					}
					else if (m_cid1 == 0x43)
					{
						set4343F(); // 光伏模块
					}
					else if (m_cid1 == 0xE1)
					{
						//setE143F(); // 系统
					}
					else if (m_cid1 == 0x4A)
					{
						set4A43F(); // 锂电池
					}else if(m_cid1 == 0x44)
					{
						set4443F();
					}
				}
				else if (m_cid2 == 0x44) // 告警指令
				{
					if (m_cid1 == 0x40)
					{
						//set4044F(); // 交流瓶
					}
					else if (m_cid1 == 0x41)
					{
						set4144F(); // 整流模块
					}
					else if (m_cid1 == 0x42)
					{
						set4244F(); // 直流瓶
					}
					else if (m_cid1 == 0x43)
					{
						set4344F(); // 光伏模块
					}
					else if (m_cid1 == 0xE1)
					{
						setE144F(); // 系统
					}
					else if (m_cid1 == 0xE2)
					{
						//setE244F(); // 配电分路
					}
					else if (m_cid1 == 0x4A)
					{
						set4A44F(); // 锂电
					}else if(m_cid1 == 0x44)
					{
						set4444F();
					}
				}
				else if (m_cid2 == 0x45) // 遥控指令
				{
					if (m_cid1 == 0x41)
					{
						set4145F(); // 整流模块
					}
					else if (m_cid1 == 0x43)
					{
						set4345F(); // 光伏模块
					}
					else if(m_cid1 == 0x44)
					{
						set4445F();
					}
					else if (m_cid1 == 0xE1)
					{
						setE145F(); // 系统
					}
				}
				else if (m_cid2 == 0x46) // 获取参数
				{
					if (m_cid1 == 0x40)
					{
						//set4046F(); // 交流瓶
					}
					else if (m_cid1 == 0x41)
					{
						set4146F(); // 整流模块
					}
					else if (m_cid1 == 0x42)
					{
						//set4246F(); // 直流瓶
					}
					else if (m_cid1 == 0xE1)
					{
						setE146F(); // 系统
					}
					else if(m_cid1 == 0x44)
					{
						set4446F();
					}
					else if (m_cid1 == 0xE2)
					{
						//setE246F(); // 配电分路
					}
				}
				else if (m_cid2 == 0x48) // 设置参数
				{
					if (m_cid1 == 0x40)
					{
						//set4048F(); // 交流瓶
					}
					else if (m_cid1 == 0x41)
					{
						//set4148F(); // 整流模块
					}
					else if (m_cid1 == 0x42)
					{
						//set4248F(); // 直流瓶
					}
					else if(m_cid1 == 0x44)
					{
						set4448F();
					}
					else if (m_cid1 == 0xE1)
					{
						setE148F(); // 系统
					}
					else if (m_cid1 == 0xE2)
					{
						//setE248F(); // 直流瓶
					}
				}
				else if (m_cid2 == 0x4D) // 获取设备时间
				{
					setXX4DF();
				}
				else if (m_cid2 == 0x4E) // 设置设备时间
				{
					setXX4EF();
				}
				else if (m_cid2 == 0x51) // 厂家信息
				{
					setXX51F();
				}
				else if (m_cid2 == 0xD2) // 扩展参数
				{
					if (m_cid1 == 0x40)
					{
						set40D2F();
					}
					else if (m_cid1 == 0x4A)
					{
						set4AD2F();
					}
					else if (m_cid1 == 0x42)
					{
						//set42D2F();
					}
					else if (m_cid1 == 0x43)
					{
						//set43D2F();
					}
				}
				else if (m_cid2 == 0xD3) // 设置扩展参数
				{
					if (m_cid1 == 0x40)
					{
						set40D3F();
					}
					else if (m_cid1 == 0x4A)
					{
						set4AD3F();
					}
					else if (m_cid1 == 0x43)
					{
						//set43D3F();
					}
					else if (m_cid1 == 0x42)
					{
						//set42D3F();
					}
				}
				else if (m_cid2 == 0xD4) // 获取告警记录
				{

					setXXD4F();
				}
				else if (m_cid2 == 0xD5) // 设备信息
				{
					if (m_cid1 == 0xE1)
					{
						setE1D5F();
					}
					else if (m_cid1 == 0x4A)
					{
						//set4AD5F();
					}
				}
				else if (m_cid2 == 0xD6) // 获取时刻表
				{
					if (m_cid1 == 0x40)
					{
						set40D6F();
					}
				}
				else if (m_cid2 == 0xD7) // 设置时刻表
				{
					if (m_cid1 == 0x40)
					{
						set40D7F();
					}
				}
				else if (m_cid2 == 0xD8) // 校准电流，电压
				{

					setXXD8F();
				}
				else if (m_cid2 == 0xDC) // 校准电流，电压
				{

					setXXDCF();
				}
				else if (m_cid2 == 0xDD) // 设备信息设置
				{
					setXXDDF();
				}
				else // 无效CID2
				{
					m_rtn = 4;
					SetDataLen(m_sdatlen);
					Set1363Packet();
				}
			}
			else if (m_BigVer == 1) // 初版协议F0
			{
			}
			else if (m_BigVer == 2) // 铁塔协议2.0
			{
			}
		}
	}
	else
	{
		m_rtn = 1; // rtn=1;版本号不对
		SetDataLen(m_sdatlen);
		Set1363Packet();
	}
}

///////////////////////////////////////////////////////////////////////////////////////////
////////////////获取模拟数据////////////////////////////////////////////////////////////////
void CYDT1363::set4041F(void)
{
	u8 command_group = 0;

	SetOneByteData(m_dataflag); // dataflag

	if (AsciitoHex(&command_group, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
			
	SetOneByteData(0,0x20); // dataflag
	
	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set4141F(void)
{
	u8 tmplen = 0, moduleNum = 0;

	u16 *moduleCurr = (u16 *)pModuledata->GetDataAddr(CURRENT);
	s16 *moduleTemp = ((s16 *)pModuledata->GetDataAddr(TEMP));
	u16 *moduleAC = ((u16 *)pModuledata->GetDataAddr(VOLTAGE_AC));
	u8 *moduletype = ((u8 *)pModuledata->GetDataAddr(MODULETYPE));

	SetOneByteData(m_dataflag);										 // dataflag
	SetFourByteData((float)(*((s16 *)&gpSysData[DCVOLTAGE])) / 100); // 直流电压

	tmplen = m_sdatlen; // 暂存模块数位置
	SetOneByteData(0);	// 临时写入模块数

	for (u8 i = 0; i < ModuleOnlineMessage[2]; i++) // 历编所有在线的整流模块
	{
		if (moduletype[i] == ACDC)
		{
			SetFourByteData((float)moduleCurr[i] / 100); // 输出电流
			SetOneByteData(2);							 // 自定义数
			SetFourByteData((float)moduleTemp[i] / 100); // 模块温度
			SetFourByteData((float)moduleAC[i] / 100);	 // 输出电流
			moduleNum++;
		}
	}

	HextoAscii(&m_senddata[13 + tmplen], moduleNum); // 设置真实模块数

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set4241F(void)
{
	u8 command_group = 0;

	SetOneByteData(m_dataflag); // dataflag

	if (AsciitoHex(&command_group, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (command_group == 0xff)
		SetOneByteData(1); // 直流瓶数

	SetFourByteData((float)(*((s16 *)&gpSysData[DCVOLTAGE])) / 100); // 直流电压
	SetFourByteData((float)(*((u16 *)&gpSysData[USER_CURR])) / 10);					 // 负载总电流
	SetOneByteData(0); 					// 电池路数
	SetOneByteData(0);					// 负载分路数0
	SetOneByteData(12);										// 自定P=12+Q Q=0
	SetFourByteData(0,0x20);  						// 备电电压
	SetFourByteData(0,0x20); 							// 电池后备时间
	SetFourByteData(0,0x20);							// 电池剩余容量Ah
	SetFourByteData(0);										// 电池温度数Q
	SetFourByteData((float)(*((s16 *)&gpSysData[LOADCURR])) / 10);	// 整流器电流（实际是光伏+整流）
	SetFourByteData(0);														// 光伏电流
	SetFourByteData(0, 0x20);											// 风机电流
	SetFourByteData(0, 0x20);											// 燃料电池电流
	SetFourByteData((float)PhModule_Total_OutELectricity);	// 光伏发电量
	SetFourByteData(0, 0x20);											// 风机发电量
	SetFourByteData(0, 0x20);											// 燃料电池发电量
	SetFourByteData(0, 0x20);											// 负载总用电量

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set4341F(void)
{
	u8 tmplen = 0, moduleNum = 0;

	u16 *moduleVotl = ((u16 *)pModuledata->GetDataAddr(VOLTAGE));
	u16 *moduleCurr = (u16 *)pModuledata->GetDataAddr(CURRENT);
	s16 *moduleTemp = ((s16 *)pModuledata->GetDataAddr(TEMP));
	u16 *moduleAC = ((u16 *)pModuledata->GetDataAddr(VOLTAGE_AC));
	u8 *moduletype = ((u8 *)pModuledata->GetDataAddr(MODULETYPE));

	SetOneByteData(m_dataflag); // dataflag

	tmplen = m_sdatlen; // 暂存模块数位置
	SetOneByteData(0);	// 临时写入模块数

	for (u8 i = 0; i < ModuleOnlineMessage[2]; i++) // 历编所有在线的光伏模块
	{
		if (moduletype[i] == DCDC)
		{
			SetFourByteData((float)moduleVotl[i] / 100); // 直流电压
			SetFourByteData((float)moduleCurr[i] / 100); // 输出电流
			SetOneByteData(2);							 // 自定义数
			SetFourByteData((float)moduleTemp[i] / 100); // 模块温度
			SetFourByteData((float)moduleAC[i] / 100);	 // 输出电流
			moduleNum++;
		}
	}

	HextoAscii(&m_senddata[13 + tmplen], moduleNum); // 设置真实模块数

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
extern u16 TOT_SOC;
extern u16 TOT_SOH;
u32 hisCharEnergy[8] = {0};
u32 hisDisEnergy[8] = {0};
u32 dcdc_hisCharEnergy[8] = {0};
u32 dcdc_hisDisEnergy[8] = {0};
void CYDT1363::setE141F(void)
{
	static u8 firstFlag = 1; // 第一次获取
	float tmp = 0;
	u8 onlineNum = 0, lu8_count = 0;
	u16 char_range = 0, dis_range = 0;
	u32 lu32_ChargeCal = 0, lu32_DischargeCal = 0;
	SetOneByteData(m_dataflag);										   // dataflag
	SetFourByteData((float)(*((s16 *)&gpSysData[ENV_TEMP])) / 100);	   // 环境温度
	SetFourByteData((float)(*((s16 *)&gpSysData[HUMIDITY])));		   // 相对湿度
	SetFourByteData((float)pModule->m_smrCount * gMaxModuleCurr / 10); // 整流模块总容量
	SetFourByteData((float)pModule->m_scrCount * gMaxModuleCurr / 10); // 光伏模块总容量
	
	SetFourByteData(gCoBattPara.Total_Bat_Cap/10); // 电池总容量
	if(battHasComm == 0)
	{
		SetFourByteData((float)Total_SOC / 10); // SOC
		SetFourByteData(100);				   // SOH
	}
	else
	{
		SetFourByteData((float)TOT_SOC / 100); // SOC
		SetFourByteData(100);				   // SOH
	}
	
	SetFourByteData(0, 0x20);			   // 电池连续放电时间 min
	SetFourByteData(0, 0x20);			   // 市电连续供电时间 s
	SetFourByteData(0, 0x20);			   // 油机连续供电时间 min
	SetFourByteData(0, 0x20);			   // 光伏连续供电时间 min

	SetFourByteData((float)(((int)(TOT_Spike_Power * 100 + 0.5) / 100.0) * 100) / 100);		 // 尖峰累计用电量
	SetFourByteData((float)(((int)(TOT_Peak_Power * 100 + 0.5) / 100.0) * 100) / 100);		 // 高峰累计用电量
	SetFourByteData((float)(((int)(TOT_Normal_Power * 100 + 0.5) / 100.0) * 100) / 100);	 // 平时累计用电量
	SetFourByteData((float)(((int)(TOT_Trough_Power * 100 + 0.5) / 100.0) * 100) / 100);	 // 低谷累计用电量
	SetFourByteData((float)(((int)(TOT_DeepTrough_Power * 100 + 0.5) / 100.0) * 100) / 100); // 低谷累计用电量

	SetFourByteData((float)(((int)(TOT_Spike_Cost * 100 + 0.5) / 100.0) * 100) / 100);		// 尖峰累计电费
	SetFourByteData((float)(((int)(TOT_Peak_Cost * 100 + 0.5) / 100.0) * 100) / 100);		// 高峰累计电费
	SetFourByteData((float)(((int)(TOT_Normal_Cost * 100 + 0.5) / 100.0) * 100) / 100);		// 平时累计电费
	SetFourByteData((float)(((int)(TOT_Trough_Cost * 100 + 0.5) / 100.0) * 100) / 100);		// 低谷累计电费
	SetFourByteData((float)(((int)(TOT_DeepTrough_Cost * 100 + 0.5) / 100.0) * 100) / 100); // 低谷累计电费

	tmp = (((int)(TOT_Spike_Cost * 100 + 0.5) / 100.0) * 100) + (((int)(TOT_Peak_Cost * 100 + 0.5) / 100.0) * 100) + (((int)(TOT_Normal_Cost * 100 + 0.5) / 100.0) * 100) + (((int)(TOT_Trough_Cost * 100 + 0.5) / 100.0) * 100) + (((int)(TOT_DeepTrough_Cost * 100 + 0.5) / 100.0) * 100);
	SetFourByteData(tmp / 100); // 累计收益
	SetFourByteData(0, 0x20);	// PUE
	
	if(battHasComm == 1)
	{
		for (u8 i = 0; i < battID[1]; i++)
		{
			if (Power_Monitoring_Para_Bat[i].BattOnlineNum != 0)
			{
				onlineNum = Power_Monitoring_Para_Bat[i].BattOnlineNum;
				break;
			}
		}
		
		for (u8 i = 0; i < battID[1]; i++)
		{
			if(i>7)break;
			char_range = AD_Quan_Data[i].Total_Charge_Wh - hisCharEnergy[i];		//单位为wh
			if (char_range >= 1500 && firstFlag != 1)		//防止两次跳变太大  1.5kwh
			{
				lu32_ChargeCal += hisCharEnergy[i];
				if (AD_Quan_Data[i].Total_Charge_Wh != 0)
				{
					hisCharEnergy[i] = AD_Quan_Data[i].Total_Charge_Wh;
				}
			}
			else
			{
				hisCharEnergy[i] = AD_Quan_Data[i].Total_Charge_Wh;
				lu32_ChargeCal += hisCharEnergy[i];
			}

			dis_range = AD_Quan_Data[i].Total_Dischar_Wh - hisDisEnergy[i];
			if (dis_range >= 1500 && firstFlag != 1)
			{
				lu32_DischargeCal += hisDisEnergy[i];
				if (AD_Quan_Data[i].Total_Dischar_Wh != 0)
				{
					hisDisEnergy[i] = AD_Quan_Data[i].Total_Dischar_Wh;
				}
			}
			else
			{
				hisDisEnergy[i] = AD_Quan_Data[i].Total_Dischar_Wh;
				lu32_DischargeCal += hisDisEnergy[i];
			}

			if (AD_Quan_Data[i].Total_Charge_Wh != 0 && AD_Quan_Data[i].Total_Dischar_Wh != 0)
			{
				lu8_count++;
			}
		}
	}
	else
	{
		for (u8 i = 0; i < DCDC_NUM; i++)
		{
			if(i>7)break;
			
			char_range = gCoBattPara.gCoBattId[i].DCDC_ChargeCAP * ydtAvrgV[i] - dcdc_hisCharEnergy[i];		
			
			if(char_range >= 3000 && firstFlag != 1) //3kwh
			{
				lu32_ChargeCal += dcdc_hisCharEnergy[i] * ydtAvrgV[i];
				if(gCoBattPara.gCoBattId[i].DCDC_ChargeCAP != 0)
				{
					dcdc_hisCharEnergy[i] = gCoBattPara.gCoBattId[i].DCDC_ChargeCAP * ydtAvrgV[i];
				}
			}
			else
			{
				dcdc_hisCharEnergy[i] = gCoBattPara.gCoBattId[i].DCDC_ChargeCAP * ydtAvrgV[i];
				lu32_ChargeCal += dcdc_hisCharEnergy[i];
			}
			
			
			dis_range = gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP - dcdc_hisDisEnergy[i];
			
			if(dis_range >= 3000 && firstFlag != 1)
			{
				lu32_DischargeCal += dcdc_hisDisEnergy[i] * ydtAvrgV[i];
				if(gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP != 0)
				{
					dcdc_hisDisEnergy[i] = gCoBattPara.gCoBattId[i].DCDC_DisChargeCAP * ydtAvrgV[i];
				}
			}
			else
			{
				dcdc_hisDisEnergy[i] = gCoBattPara.gCoBattId[i].DCDC_ChargeCAP * ydtAvrgV[i];
				lu32_DischargeCal += dcdc_hisDisEnergy[i];
			}
			
			if (AD_Quan_Data[i].Total_Charge_Wh != 0 && AD_Quan_Data[i].Total_Dischar_Wh != 0)
			{
				lu8_count++;
			}
		}
	}


	if(battHasComm == 1)
	{
		// 不等于在线电池数，数据无效
		if (lu8_count != onlineNum)
		{
			lu32_ChargeCal = 0;
			lu32_DischargeCal = 0;
		}
	}
	else
	{
		if (lu8_count != pModule->m_batdcCount)
		{
			lu32_ChargeCal = 0;
			lu32_DischargeCal = 0;
		}
	}
	

	SetFourByteData(lu32_ChargeCal / 1000.0);	 // 总充累计 kwh
	SetFourByteData(lu32_DischargeCal / 1000.0); // 总放累计 kwh

	firstFlag = 0;
	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::setE241F(void)
{
	u8 command_group = 0;

	if (AsciitoHex(&command_group, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (command_group == 0xff)
	{
		SetOneByteData(m_dataflag); // dataflag
		SetOneByteData(2);			// 2个用户分路
		for (u8 i = 0; i < 4; i++)
		{
			SetFourByteData(0, 0x20); // 用户电流
			SetOneByteData(1);		  // 自定义数
			SetFourByteData(0, 0x20); // 累计用电量
		}
	}
	else if ((command_group >= 1) && (command_group <= 4)) // command_group有效取值 1--4（返回单分路）
	{
		SetOneByteData(m_dataflag); // dataflag
		SetFourByteData(0, 0x20);	// 用户电流
		SetOneByteData(1);			// 自定义数
		SetFourByteData(0, 0x20);	// 累计用电量
	}
	else // 不在请读求范围内
	{
		m_rtn = 6;
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

void CYDT1363::set4A41F(void) // 获取锂电池组信息
{
	u8 command_group = 0;
	u16 * v16pdata = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC);
	u16 *vAccpdata = (u16 *)pModuledata->GetDataAddr(CURRENT_AC);
	if (AsciitoHex(&command_group, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (command_group > battID[1] || command_group <= 0)
		return;
	if(battHasComm == 1)
	{
		SetOneByteData(m_dataflag);														 // dataflag
		SetFourByteData((float)AD_Quan_Data[command_group - 1].SOC / 100);				 // SOC
		SetFourByteData((float)Power_Monitoring_Para_Bat[command_group - 1].Vbat / 100); // 电池组电压
		SetOneByteData(16);																 // 16个单体
		for (u8 i = 0; i < 16; i++)
		{
			SetFourByteData((float)AD_Quan_Data[command_group - 1].Monomer_Voltage[i] / 1000); // 单体电压
		}

		SetFourByteData(0, 0x20); // 环境温度
		SetFourByteData(0, 0x20); // 电池组温度
		SetFourByteData(0, 0x20); // PCBA温度

		SetOneByteData(8); // 16个单体温度

		for (u8 j = 0; j < 8; j++)
		{
			SetFourByteData((float)AD_Quan_Data[command_group - 1].TemP[j]); // 单体温度
		}

		SetFourByteData((float)Power_Monitoring_Para_Bat[command_group - 1].Ibat / 100); // 电池组电流
		// SetFourByteData(0,0x20);//电池组电流
		SetFourByteData(0, 0x20);										   // 电池组内阻
		SetFourByteData((float)AD_Quan_Data[command_group - 1].SOH / 100); // SOH
		SetOneByteData(0);												   // 自定义数P=0
		SetFourByteData((float)AD_Quan_Data[command_group - 1].Cycles);	   // 循环次数
	}
	else
	{
		SetOneByteData(m_dataflag);
		SetFourByteData((float)gCoBattPara.gCoBattId[command_group - 1].Batt_SOC / 10);				// SOC
		SetFourByteData((float)v16pdata[DCbuf[command_group - 1]] / 100); 			// 电池组电压
		SetOneByteData(0);
		SetFourByteData(0, 0x20); // 环境温度
		SetFourByteData(0, 0x20); // 电池组温度
		SetFourByteData(0, 0x20); // PCBA温度
		SetOneByteData(0); // 单体温度
		SetFourByteData((float)vAccpdata[DCbuf[command_group - 1]] / 10); 			// 电池组电流
		SetFourByteData(0, 0x20);										   // 电池组内阻
		SetFourByteData((float)gCoBattPara.gCoBattId[command_group - 1].Batt_SOH / 10); // SOH
		SetOneByteData(0);												   // 自定义数P=0
		SetFourByteData(0);	   // 循环次数
	}
	

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

void CYDT1363::set4441F(void)
{
	u8 command_group = 0;
	u8 dcdcNum = 0,count = 0;
	
	u8 *moduletype = ((u8 *)pModuledata->GetDataAddr(MODULETYPE));
	u16* vpdataINV = (u16 *)pModuledata->GetDataAddr(VOLTAGE_AC); //电池电压  输入电压
	s16 *vPdataINI = (s16 *)pModuledata->GetDataAddr(CURRENT_AC);		//输入电流
	u16 *vPdataOutV = (u16 *)pModuledata->GetDataAddr(VOLTAGE);			//输出电压
	s16 *vpdataOutI = (s16 *)pModuledata->GetDataAddr(CURRENT);			//输出电流
	u16 *vPdataTemp = (u16 *)pModuledata->GetDataAddr(TEMP); 				// 温度
	
	dcdcNum = pModule->m_batdcCount;
	if (AsciitoHex(&command_group, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	}
	
	SetOneByteData(m_dataflag);	
	SetOneByteData(dcdcNum);
	for(u8 i=0; i< ModuleOnlineMessage[2]; i++)
	{
		if(moduletype[i] == BATTDCDC)
		{
			SetFourByteData((float)vpdataINV[i] / 100);
			SetFourByteData((float)vPdataINI[i] / 100);
			SetFourByteData((float)vPdataOutV[i] / 100);
			SetFourByteData((float)vpdataOutI[i] / 100);
			SetOneByteData(1);	
			SetFourByteData((float)vPdataTemp[i] / 100);
			count++;
		}
		
		if(count == dcdcNum)break;
	}
	
	SetDataLen(m_sdatlen);
	Set1363Packet();
}

///////////////////获取状态量///////////////////////////////////////////////////////////////
void CYDT1363::set4043F(void)
{
	u8 command_group = 0;

	SetOneByteData(m_dataflag); // dataflag

	if (AsciitoHex(&command_group, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (command_group == 0xff)
		SetOneByteData(1); // 交流瓶数

	SetOneByteData(1);	 // 输出开关数
	SetOneByteData(0);	 // 开关M状态
	SetOneByteData(1);	 // 自定义P=1
	SetOneByteData(mod); // 供电方式

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set4143F(void)
{
	u16 *moduleCurr = (u16 *)pModuledata->GetDataAddr(CURRENT);
	u8 *moduleOnoff = (u8 *)pModuledata->GetDataAddr(ONOFF);
	u8 *modulelimitcurr = (u8 *)pModuledata->GetDataAddr(LIMIT_CURR_STATUS);
	u8 *moduleph = (u8 *)pModuledata->GetDataAddr(PHASEPOSITION);
	u8 *moduletype = ((u8 *)pModuledata->GetDataAddr(MODULETYPE));
	u8 tmplen = 0, moduleNum = 0;

	SetOneByteData(m_dataflag); // dataflag
	tmplen = m_sdatlen;			// 暂存模块数位置
	SetOneByteData(0);			// 临时写入模块数

	for (u8 i = 0; i < ModuleOnlineMessage[2]; i++) // 历编所有在线的整流模块
	{
		if (moduletype[i] == ACDC)
		{
			SetOneByteData(moduleOnoff[i]);		// 模块开关机
			SetOneByteData(modulelimitcurr[i]); // 模块限流态
			if (gcourrentWorkStatus == 4)
			{
				if ((float)moduleCurr[i] / 100 > 0)
				{
					SetOneByteData(0); // 模块浮充
				}
				else if ((float)moduleCurr[i] / 100 == 0)
				{
					SetOneByteData(4); // 模块待机
				}
			}
			else
			{
				SetOneByteData(0);
			}

			SetOneByteData(1); // 自定义P=1
			// SetOneByteData(1,0x20);//模块防盗

			u8 phtmp = 0;
			if (moduleph[i] > 0)
			{
				phtmp = moduleph[i] % 3;
				if (phtmp == 0)
					phtmp = 3;
			}

			SetOneByteData(phtmp); // 模块相位
			moduleNum++;
		}
	}

	HextoAscii(&m_senddata[13 + tmplen], moduleNum); // 设置真实模块数

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set4243F(void)
{
	u8 shavestatus = 0;

	u16 *moduleCurr = (u16 *)pModuledata->GetDataAddr(CURRENT);
	u8 *moduletype = ((u8 *)pModuledata->GetDataAddr(MODULETYPE));

	if (gWorkShiftMode == 1)
	{
		if (ACRunMode == RUNNULL)
		{
			shavestatus = 0x00;
		}
		else if (ACRunMode == TroughMode) // 谷
		{
			shavestatus = 0x01;
		}
		else if (ACRunMode == NormalMode)
		{
			shavestatus = 0x02;
		}
		else if (ACRunMode == PeakMode)
		{
			shavestatus = 0x03;
		}

		else if (ACRunMode == SpikeMode)
		{
			shavestatus = 0x04;
		}
	}

	SetOneByteData(m_dataflag);			 // dataflag
	SetOneByteData(gcourrentWorkStatus); // 充电状态
	SetOneByteData(gSleepOnoff);		 // 节能状态
	SetOneByteData(gPeakShaveOnoff);	 // 削峰状态
	SetOneByteData(shavestatus);		 // 错峰时段

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

void CYDT1363::set4343F(void)
{

	u8 *moduleOnoff = (u8 *)pModuledata->GetDataAddr(ONOFF);
	u8 *moduletype = ((u8 *)pModuledata->GetDataAddr(MODULETYPE));
	u8 tmplen = 0, moduleNum = 0;

	SetOneByteData(m_dataflag); // dataflag
	tmplen = m_sdatlen;			// 暂存模块数位置
	SetOneByteData(0);			// 临时写入模块数

	for (u8 i = 0; i < ModuleOnlineMessage[2]; i++) // 历编所有在线的整流模块
	{
		if (moduletype[i] == DCDC)
		{
			SetOneByteData(moduleOnoff[i]); // 模块开关机
			SetOneByteData(0);				// 自定义P=0

			moduleNum++;
		}
	}

	HextoAscii(&m_senddata[13 + tmplen], moduleNum); // 设置真实模块数

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

void CYDT1363::set4443F(void)
{

	u8 *moduleOnoff = (u8 *)pModuledata->GetDataAddr(ONOFF);
	u8 *moduletype = ((u8 *)pModuledata->GetDataAddr(MODULETYPE));
	u8 tmplen = 0, moduleNum = 0;

	SetOneByteData(m_dataflag); // dataflag
	tmplen = m_sdatlen;			// 暂存模块数位置
	SetOneByteData(0);			// 临时写入模块数

	for (u8 i = 0; i < ModuleOnlineMessage[2]; i++) // 历编所有在线的整流模块
	{
		if (moduletype[i] == BATTDCDC)
		{
			SetOneByteData(moduleOnoff[i]); // 模块开关机
			SetOneByteData(0);				// 自定义P=0

			moduleNum++;
		}
	}

	HextoAscii(&m_senddata[13 + tmplen], moduleNum); // 设置真实模块数

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

void CYDT1363::set4A43F(void) // 获取锂电开关状态
{
	SetOneByteData(m_dataflag); // dataflag

	//	for(k=0;k<battID[1];k++)
	//	{
	//		if(Power_Monitoring_Para_Bat[k].BattOnlineNum!=0)
	//		{
	//			battNum = Power_Monitoring_Para_Bat[k].BattOnlineNum;
	//			break;
	//		}
	//	}
	
	if(battHasComm == 1)
	{
		SetOneByteData(battID[1]); // 电池组数

		for (u8 i = 0; i < battID[1]; i++)
		{
			u8 tmp = AD_Quan_Data[i].BMS_Running_state & 0x00ff;
			switch (tmp)
			{
				case 1:
				case 2:
				case 4:
				case 5:
					SetOneByteData(0);
					break; // 浮充

				case 3:
				case 6:
				case 7:
					SetOneByteData(2);
					break; // 放电
				case 8:
					SetOneByteData(3);
					break; // 待机
				case 10:
					SetOneByteData(5);
					break; // 保护
				case 11:
					SetOneByteData(6);
					break; // 故障
				case 14:
					SetOneByteData(4);
					break; // 休眠

				default:
					SetOneByteData(0, 0x20);
			}
		}

		SetOneByteData(battID[1]); // 自定义数P

		for (u8 j = 0; j < battID[1]; j++)
		{
			if (((AlarmAndProtectionFlag[j].bms_warnType1.warn1_value >> 2) & 0x01) == 1)
			{
				SetOneByteData(1);
			}
			else
			{
				SetOneByteData(0);
			}
			SetOneByteData(0, 0x20);
		}

	}
		
	SetDataLen(m_sdatlen);
	Set1363Packet();
}

void CYDT1363::setE143F(void)
{
	u8 dat[8];

	SetOneByteData(m_dataflag); // dataflag
	SetOneByteData(8);			// 数字输入数M
	for (u8 i = 0; i < 8; i++)
	{
		dat[i] = ((((u8)(pgh52c0->m_di._diData)) ^ 0xff) >> i) & 0x01; // 输入低电平
		SetOneByteData(dat[i]);										   // 数字输入状态
	}
	SetOneByteData(0); // 油箱数N=0

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

///////////////////获取告警量///////////////////////////////////////////////////////////////
void CYDT1363::set4044F(void)
{
	u8 command_group = 0;

	SetOneByteData(m_dataflag); // dataflag

	if (AsciitoHex(&command_group, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (command_group == 0xff)
		SetOneByteData(1); // 交流瓶数

	SetOneByteData(1);											// 输入路数
	SetOneByteSwitchStatus(acAlarmV[0], 1);						// A相电压
	SetOneByteSwitchStatus(acAlarmV[1], 1, (1 - gSinglePhase)); // B相电压
	SetOneByteSwitchStatus(acAlarmV[2], 1, (1 - gSinglePhase)); // C相电压
	SetOneByteSwitchStatus(acAlarmV[3], 1);						// 频率告警
	SetOneByteData(1);											// 熔丝数
	SetOneByteSwitchStatus(acAlarmV[4], 1);						// 熔丝1告警
	SetOneByteSwitchStatus(0xE1, (gWarnbit & 0x00100000));		// 防雷
	SetOneByteData(3);											// 自定义数P=3
	SetOneByteSwitchStatus(acAlarmV[6], 1);						// 交流主开关
	SetOneByteSwitchStatus(acAlarmV[7], 1);						// 交流停电
	SetOneByteData(0);											// 油机告警
	if (gpAlarmbit->bit_IN_OVER_IA == 1)
		SetOneByteData(2); // A相电流告警 过流
	else
		SetOneByteData(0); // 正常

	if (gpAlarmbit->bit_IN_OVER_IB == 1)
		SetOneByteData(2, (1 - gSinglePhase)); // B相电流告警
	else
		SetOneByteData(0); // 正常

	if (gpAlarmbit->bit_IN_OVER_IC == 1)
		SetOneByteData(2, (1 - gSinglePhase)); // C相电流告警
	else
		SetOneByteData(0); // 正常

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
extern u32 moduleCommBreakFlag;
extern u8 moduleCommAlarm[8]; // 表达模块通讯故障
void CYDT1363::set4144F(void)
{

	u8 moduleNum = 0, tmplen = 0;
	u8 *moduleAlarm = (u8 *)pModuledata->GetDataAddr(WRANNING);
	u8 *moduletype = ((u8 *)pModuledata->GetDataAddr(MODULETYPE));

	SetOneByteData(m_dataflag); // dataflag
	tmplen = m_sdatlen;			// 暂存模块数位置
	SetOneByteData(5);			// 临时写入模块数

	if (moduleCommBreakFlag == 0) // 模块没有通讯故障
	{
		for (u8 i = 0; i < ModuleOnlineMessage[2]; i++) // 历编所有在线的光伏模块
		{
			if (moduletype[i] == ACDC)
			{
				SetOneByteSwitchStatus(moduleAlarm[i]&0x01, 1); // 模块故障
				SetOneByteData(2);						   // 自定义数
				SetOneByteData(0);						   // 正常
				SetOneByteData(1, 0x20);				   // 模块防盗
				moduleNum++;
			}
			else
			{
				continue;
			}
		}
		HextoAscii(&m_senddata[13 + tmplen], moduleNum); // 设置真实模块数
	}
	else
	{
		for (u8 i = 0; i < 8; i++)
		{
			if (((moduleCommBreakFlag >> i) & 0x01) == 1)
			{
				if (moduletype[i] == ACDC)
				{
					SetOneByteSwitchStatus(moduleAlarm[i]&0x01, 1); // 模块故障
					SetOneByteData(2);						   // 自定义数
					SetOneByteData(1);						   // 告警
					SetOneByteData(1, 0x20);				   // 模块防盗
				}
			}
			else
			{
				if (moduletype[i] == ACDC)
				{
					SetOneByteSwitchStatus(moduleAlarm[i]&0x01, 1); // 模块故障
					SetOneByteData(2);						   // 自定义数
					SetOneByteData(0);						   // 正常
					SetOneByteData(1, 0x20);				   // 模块防盗
					moduleNum++;
				}
			}
		}
		HextoAscii(&m_senddata[13 + tmplen], moduleNum); // 设置真实模块数
	}

	//							for(u8 i=0;i<ModuleOnlineMessage[2];i++)//历编所有在线的整流模块
	//							{
	//

	//											 if(moduleCommAlarm[i]==ACDC)
	//											 {
	//													if(in_num==1)SetOneByteData(5);//临时写入模块数
	//												  in_num=0;
	//													SetOneByteSwitchStatus(moduleAlarm[i],1);//模块故障
	//													SetOneByteData(2);//自定义数
	//													 if(moduletype[i]==0)
	//													 {
	//														 SetOneByteData(1);				//告警
	//														 moduleCommAlarm[i] = 0;
	//													 }
	//													 else
	//													 {
	//														 SetOneByteData(0);			//正常
	//														 moduleNum++;
	//													 }
	//													 SetOneByteData(1,0x20);//模块防盗
	//												}
	//												else if(moduleCommAlarm[i]==0)
	//												 {
	//													 if(in_num==1)SetOneByteData(5);//临时写入模块数
	//												  in_num=0;
	//													 SetOneByteSwitchStatus(moduleAlarm[i],1);//模块故障
	//													SetOneByteData(2);//自定义数
	//													 if(moduletype[i]==ACDC)
	//													 {
	//														 SetOneByteData(0);
	//														 moduleCommAlarm[i] = 2;
	//														 moduleNum++;
	//													 }
	//													 else if(moduletype[i]==0)
	//													 {
	//														 SetOneByteData(1);
	//													 }else
	//													 {
	//														 continue;
	//													 }
	//													 SetOneByteData(1,0x20);//模块防盗
	//												 }
	//
	//						}
	/*
													//moduleNum++;
	//											 if(moduletype[i]==ACDC)
	//												{
	//													SetOneByteSwitchStatus(moduleAlarm[i],1);//模块故障
	//													SetOneByteData(2);//自定义数
	//													if(((moduleCommBreakFlag>>i)&0x01) == ((pre_moduleCommBreakFlag>>i)&0x01))  //通信故障
	//													{
	//														SetOneByteData(0);
	//													}
	//													else
	//													{
	//														SetOneByteData(1);
	//													}
	//													SetOneByteData(1,0x20);//模块防盗
	//
	//													moduleNum++;
	//												}


	//						HextoAscii(&m_senddata[13+tmplen],moduleNum);//设置真实模块数
	*/
	// HextoAscii(&m_senddata[13+tmplen],moduleNum);//设置真实模块数
	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set4244F(void)
{
	u8 command_group = 0;

	SetOneByteData(m_dataflag); // dataflag

	if (AsciitoHex(&command_group, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (command_group == 0xff)
		SetOneByteData(1); // 直流瓶数

	SetOneByteSwitchStatus(AlarmVolitage, 1);			   // 模块故障
	SetOneByteData(1);									   // 电池熔丝数
	SetOneByteSwitchStatus(0x03, (gWarnbit & 0x20000000)); // 电池熔丝
	SetOneByteData(2);									   // 负载熔丝数
	if (((gDiInPutFlag >> 10) & 0x01) == 1)				   // 负载熔丝1
		SetOneByteData(3);
	else
		SetOneByteData(0);

	if (((gDiInPutFlag >> 11) & 0x01) == 1) // 负载熔丝2
		SetOneByteData(3);
	else
		SetOneByteData(0);

	SetOneByteData(0);									   // 绝缘告警
	SetOneByteData(3);									   // 自定义P=2+N N=1
	SetOneByteSwitchStatus(0x80, (gWarnbit & 0x00000008)); // 电池下电
	SetOneByteData(1);									   // 电池温度数
	u8 battTmp = 0;
	if ((gWarnbit & 0x01000000) != 0) // 电池温度低
	{
		battTmp = 0x1;
	}
	else if ((gWarnbit & 0x02000000) != 0) // 电池温度高
	{
		battTmp = 0x02;
	}
	SetOneByteSwitchStatus(battTmp, 1); // 电池温度告警

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set4344F(void)
{
	u8 moduleNum = 0, tmplen = 0;
	u8 *moduleAlarm = (u8 *)pModuledata->GetDataAddr(WRANNING);
	u8 *moduletype = ((u8 *)pModuledata->GetDataAddr(MODULETYPE));

	SetOneByteData(m_dataflag); // dataflag
	tmplen = m_sdatlen;			// 暂存模块数位置
	SetOneByteData(3);			// 临时写入模块数

	if (moduleCommBreakFlag == 0) // 模块没有通讯故障
	{
		for (u8 i = 0; i < ModuleOnlineMessage[2]; i++) // 历编所有在线的光伏模块
		{
			if (moduletype[i] == DCDC)
			{
				SetOneByteSwitchStatus(moduleAlarm[i]&0x01, 1); // 模块故障
				SetOneByteData(2);						   // 自定义数
				SetOneByteData(0);						   // 正常
				SetOneByteData(1, 0x20);				   // 模块防盗
				moduleNum++;
			}
			else
			{
				continue;
			}
		}
		HextoAscii(&m_senddata[13 + tmplen], moduleNum); // 设置真实模块数
	}
	else
	{
		for (u8 i = 0; i < 8; i++)
		{
			if (((moduleCommBreakFlag >> i) & 0x01) == 1)
			{
				if (moduletype[i] == DCDC)
				{
					SetOneByteSwitchStatus(moduleAlarm[i]&0x01, 1); // 模块故障
					SetOneByteData(2);						   // 自定义数
					SetOneByteData(1);						   // 告警
					SetOneByteData(1, 0x20);				   // 模块防盗
				}
			}
			else
			{
				if (moduletype[i] == DCDC)
				{
					SetOneByteSwitchStatus(moduleAlarm[i]&0x01, 1); // 模块故障
					SetOneByteData(2);						   // 自定义数
					SetOneByteData(0);						   // 正常
					SetOneByteData(1, 0x20);				   // 模块防盗
					moduleNum++;
				}
			}
		}
		HextoAscii(&m_senddata[13 + tmplen], moduleNum); // 设置真实模块数
	}
	
	SetDataLen(m_sdatlen);
	Set1363Packet();
}

void CYDT1363::set4444F(void)
{
	u8 moduleNum = 0,tmplen = 0;
	u8 *moduleAlarm = (u8 *)pModuledata->GetDataAddr(WRANNING);
	u8 *moduletype = ((u8 *)pModuledata->GetDataAddr(MODULETYPE));
	static u32 dcdcComWarn = 0;

	SetOneByteData(m_dataflag); // dataflag
	tmplen = m_sdatlen;			// 暂存模块数位置
	SetOneByteData(3);			// 临时写入模块数

	if (moduleCommBreakFlag == 0) // 模块没有通讯故障
	{
		for (u8 i = 0; i < ModuleOnlineMessage[2]; i++) // 历编所有在线的光伏模块
		{
			if (moduletype[i] == BATTDCDC)
			{
				SetOneByteSwitchStatus(moduleAlarm[i]&0x01, 1); // 模块故障
				SetOneByteData(1);						   // 自定义数
				SetOneByteData(0);						   // 正常
				moduleNum++;
			}
			else
			{
				continue;
			}
		}
		HextoAscii(&m_senddata[13 + tmplen], moduleNum); // 设置真实模块数
	}
	else
	{
		for (u8 i = 0; i < 8; i++)
		{
			if (((moduleCommBreakFlag >> i) & 0x01) == 1)
			{
				if (moduleCommAlarm[i] == BATTDCDC)	//有通讯故障且为第一传输该故障，因为下一次moduleCommAlarm会为0无法进入
				{
					SetOneByteSwitchStatus(moduleAlarm[i]&0x01, 1); // 模块故障
					SetOneByteData(1);						   // 自定义数
					SetOneByteData(1);						   // 告警
					dcdcComWarn |= (1>>i);
				}
				else if(moduleCommAlarm[i] == 0)
				{
					if(((dcdcComWarn >> i) & 0x01) == 1)
					{
						SetOneByteSwitchStatus(moduleAlarm[i]&0x01, 1); // 模块故障
						SetOneByteData(1);						   // 自定义数
						SetOneByteData(1);						   // 告警
						dcdcComWarn &= ~(1>>i);
					}
				}
			}
			else
			{
				if (moduleCommAlarm[i] == BATTDCDC)
				{
					SetOneByteSwitchStatus(moduleAlarm[i]&0x01, 1); // 模块故障
					SetOneByteData(1);						   // 自定义数
					SetOneByteData(0);						   // 正常
					dcdcComWarn &= ~(1>>i);
					moduleNum++;
				}
			}
		}
		//HextoAscii(&m_senddata[13 + tmplen], moduleNum); // 设置真实模块数
	}
	
	SetDataLen(m_sdatlen);
	Set1363Packet();
}
// 用于锂电上行协议中的告警部分
void CYDT1363::set4a44(u8 battNum)
{
	if (((AlarmAndProtectionFlag[battNum - 1].bms_warnType1.warn1_value >> 2) & 0x01) == 1) // 电池反接
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_warnType2.warn2_value >> 2) & 0x01) == 1) // 短路保护
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_warnType3.warn3_value >> 9) & 0x01) == 1) // 环境温度过高保护
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_warnType3.warn3_value >> 8) & 0x01) == 1) // 环境温度过低保护
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_protType.protection_value) & 0x01) == 1) // 单体过压保护
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_protType.protection_value >> 1) & 0x01) == 1) // 总体过压保护
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_protType.protection_value >> 2) & 0x01) == 1) // 单体欠压保护
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_protType.protection_value >> 3) & 0x01) == 1) // 总体欠压保护
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_warnType5.warn5_value >> 8) & 0x01) == 1) // 环境温度过高告警
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_warnType5.warn5_value >> 9) & 0x01) == 1) // 环境温度过低告警
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_warnType5.warn5_value >> 11) & 0x01) == 1) // SOC过低告警
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_warnType5.warn5_value >> 12) & 0x01) == 1) // 压差过大告警
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_warnType5.warn5_value) & 0x01) == 1) // 单体过压告警
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_warnType5.warn5_value >> 1) & 0x01) == 1) // 单体欠压告警
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_warnType5.warn5_value >> 2) & 0x01) == 1) // 总体过压告警
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_warnType5.warn5_value >> 3) & 0x01) == 1) // 总体欠压告警
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_warnType5.warn5_value >> 4) & 0x01) == 1) // 充过流告警
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}

	if (((AlarmAndProtectionFlag[battNum - 1].bms_warnType5.warn5_value >> 5) & 0x01) == 1) // 放过流告警
	{
		SetOneByteData(1); // 0正常 1告警
	}
	else
	{
		SetOneByteData(0);
	}
}
void CYDT1363::set4A44F(void) // 获取锂电告警状态
{
	u8 command_group = 0, temp = 0; // 上位机发送的电池组号
	SetOneByteData(m_dataflag);		// dataflag

	if (AsciitoHex(&command_group, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;

	if(battHasComm == 1)
	{
		if (command_group == 0xff)
		{
			for (u8 i = 0; i < battID[1]; i++)
			{
				if (Power_Monitoring_Para_Bat[i].BattOnlineNum != 0)
				{
					temp = Power_Monitoring_Para_Bat[i].BattOnlineNum;
					break;
				}
			}

			SetOneByteData(temp); // 发送在线电池数
			for (u8 i = 1; i <= temp; i++)
			{
				set4a44(i);
			}
		}
		else
		{
			if (command_group > battID[1] || command_group <= 0)
				return;
			set4a44(command_group); //
		}
	}
	

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

void CYDT1363::setE144F(void)
{
	SetOneByteData(m_dataflag); // dataflag
	u8 envTmp = 0;
	if ((gWarnbit & 0x01000000) != 0) // 环境温度告警
	{
		envTmp = 0x1;
	}
	else if ((gWarnbit & 0x02000000) != 0) // 环境温度高
	{
		envTmp = 0x02;
	}
	SetOneByteSwitchStatus(envTmp, 1);					   // 环境温度告警
	SetOneByteData(0);									   // 相对湿度告警
	SetOneByteSwitchStatus(0x01, (gWarnbit & 0x10000000)); // 门禁告警
	SetOneByteSwitchStatus(0x01, (gWarnbit & 0x08000000)); // 烟雾告警
	SetOneByteSwitchStatus(0x01, (gWarnbit & 0x04000000)); // 水浸告警
	SetOneByteData(0);									   // 油箱数M=0

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::setE244F(void)
{
	u8 command_group = 0;

	u8 *pDC8data = gDCdistribution.pst_status;

	if (AsciitoHex(&command_group, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (command_group == 0xff)
	{

		SetOneByteData(m_dataflag); // dataflag
		SetOneByteData(2);			// 2个用户分路
		for (u8 i = 0; i < 2; i++)
		{
			//							    SetOneByteSwitchStatus(0x80,(pDC8data[i]&0x00000001));//下电告警
			//							    SetOneByteSwitchStatus(0x03,(pDC8data[i]&0x00000080));//断路器告警
			//							    SetOneByteData(0);//保留

			SetOneByteData(0, 0x20); // 下电告警
			if (((locdDownFlag >> i) & 0x01) == 1)
				SetOneByteData(4); // 断路器告警
			else
				SetOneByteData(0);
		}
	}
	else if ((command_group >= 1) && (command_group <= 2)) // command_group有效取值 1--4（返回单分路）
	{
		SetOneByteData(m_dataflag); // dataflag
		//					     SetOneByteSwitchStatus(0x80,(pDC8data[command_group-1]&0x00000001));//下电告警
		//							 SetOneByteSwitchStatus(0x03,(pDC8data[command_group-1]&0x00000080));//断路器告警
		SetOneByteData(0, 0x20); // 下电告警
		if (((locdDownFlag >> (command_group - 1)) & 0x01) == 1)
			SetOneByteData(4); // 断路器告警
		else
			SetOneByteData(0);
	}
	else // 不在请读求范围内
	{
		m_rtn = 6;
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

///////////////////获取参数///////////////////////////////////////////////////////////////
void CYDT1363::set4046F(void)
{
	SetFourByteData((float)gInOverVLimit / 100); // 电压告警上限
	SetFourByteData((float)gInOwrVLimit / 100);	 // 电压告警下限
	SetFourByteData((float)gInOverILimit / 100); // 电流告警上限
	SetFourByteData((float)gOverFLimit / 100);	 // 频率上限
	SetFourByteData((float)gOwrFLimit / 100);	 // 频率下限
	SetOneByteData(5);							 // 自定义数P=5
	SetFourByteData(0, 0x20);					 // 油机额定功率
	SetFourByteData(0, 0x20);					 // 燃料余量下限
	SetFourByteData(0, 0x20);					 // 燃料箱额定容量
	SetFourByteData(0, 0x20);					 // 发电机启动时间
	SetFourByteData(0, 0x20);					 // 发电机关闭时间

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set4146F(void)
{
	SetFourByteData((float)gMaxModuleCurr / 10);  // 模块限流值
	SetFourByteData((float)gsleepLoadRate);		  // 休眠负载率
	SetFourByteData((float)gsleepWakeupLoadRate); // 唤醒负载率
	SetFourByteData(47);						  // 退出休眠电压
	SetFourByteData(gsleepStartDelay);			  // 退出休眠电压
	SetFourByteData(90);						  // 最佳负载率
	SetFourByteData(gbootBattCap * 60);			  // 最小放电时长  min

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set4246F(void)
{
	SetFourByteData((float)gOutOverVLimit / 100);	   // 电压告警上限
	SetFourByteData((float)gOutOwrVLimit / 100);	   // 电压告警下限
	SetOneByteData(23);								   // 自定义P=22+Q Q=1
	SetFourByteData(1);								   // 电池组数量 Q
	SetFourByteData((float)gSetBattC);				   // 电池容量
	SetFourByteData((float)gSetfloatV / 100);		   // 浮充电压
	SetFourByteData((float)gSetBattLimitPerC / 100);   // 充电限流系数
	SetFourByteData((float)ghtemp / 100);			   // 电池温度上限
	SetFourByteData((float)(*(s16 *)(&gltemp)) / 100); // 电池温度下限
	SetFourByteData((float)gSleepOnoff);			   // 休眠节能功能
	SetFourByteData((float)gsleepMinCount);			   // 最少开机模块数
	SetFourByteData((float)(gsleepTurnPeriod / 24));   // 模块轮换周期 天
	SetFourByteData(20, 0x20);						   // 电池检测持续时间(分钟)
	
	SetFourByteData(20, 0x20);				  // 电池下电模式
	SetFourByteData(20, 0x20);				  // 电池下电电压
	SetFourByteData(20, 0x20);				  // 电池下电时间
	SetFourByteData(20, 0x20);				  // 电池下电延时
	SetFourByteData((float)gAutoBootEnable);  // 周期均充功能
	SetFourByteData((float)gSetequalV / 100); // 均充电压
	SetFourByteData((float)gAutoPeriod);	  // 均充周期
	SetFourByteData(20, 0x20);				  // 周期测试功能
	SetFourByteData(20, 0x20);				  // 测试终止电压
	SetFourByteData(20, 0x20);				  // 电池测试周期
	SetFourByteData(20, 0x20);				  // 测试终止时间
	//          SetFourByteData((float)gtestPeriodEnable);//周期测试功能
	//				  SetFourByteData((float)gtestV/100);//测试终止电压
	//				  SetFourByteData((float)gtestPeriod);//电池测试周期
	//				  SetFourByteData((float)gtestTimeout);//测试终止时间
	SetFourByteData(0, 0x20); // 电池备电模式  不支持
	SetFourByteData(1, 0x20); // 负载下电模式  不支持

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
extern u16 UplimitV;
void CYDT1363::set4446F(void)
{
	u8 command_group = 0;
	if (AsciitoHex(&command_group, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} 
	//SetOneByteData(4);	   // 自定义数
	SetFourByteData(0x20);	   // 电压告警上限
	SetFourByteData(0x20);	   // 电压告警下限
	SetFourByteData(0x20);	   // 电流告警上限
	SetOneByteData(0);	   // 自定义数
	SetFourByteData(gCoBattPara.gCoBattId[command_group-1].Charge_Count);			//充电限流
	SetFourByteData(gCoBattPara.gCoBattId[command_group-1].DisCharge_Count);	//放电限流
	SetFourByteData(gCoBattPara.gCoBattId[command_group-1].Charge_priority);	//充电优先级
	SetFourByteData(gCoBattPara.gCoBattId[command_group-1].DisCharge_priority);	//放电优先级
	SetFourByteData(UplimitV);	//母排上限电压
	SetFourByteData(syspara_setting.MINDV);	//母排下限电压
	SetFourByteData(gCoBattPara.gCoBattId[command_group-1].Batt_EquChargeV);	//电池上限电压
	SetFourByteData(gCoBattPara.gCoBattId[command_group-1].DisCharge_cutoffV);	//电池下限电压
	SetFourByteData(gCoBattPara.gCoBattId[command_group-1].Batt_CAP);	//电池下限电压
	
	SetDataLen(m_sdatlen);
	Set1363Packet();
	
}
void CYDT1363::setE146F(void)
{
	SetFourByteData((float)ghtemp / 100);			   // 环境温度上限
	SetFourByteData((float)(*(s16 *)(&gltemp)) / 100); // 环境温度下限
	SetFourByteData(0, 0x20);						   // 相对湿度上限
	SetFourByteData(0, 0x20);						   // 相对湿度下限
	SetFourByteData(9600);							   // 串口波特率
	SetFourByteData(monitor_addr);					   // 设备地址
	SetFourByteData(ipPort);						   // 透传端口
	SetFourByteData(0, 0x20);						   // Modbus端口
	SetFourByteData(1 - gbeeEnable);				   // 告警声禁止
	//SetFourByteData(gGetEnergyDay);					   // 自动抄表日
	SetFourByteData(0,0x20);
	SetFourByteData(0, 0x20);						   // 自动抄表时间
	SetFourByteData(0, 0x20);						   // 动控制维持时间
							  // IPv4地址
	SetOneByteData(gIP[0]);
	SetOneByteData(gIP[1]);
	SetOneByteData(gIP[2]);
	SetOneByteData(gIP[3]);
	// 子网掩码
	SetOneByteData(gMask[0]);
	SetOneByteData(gMask[1]);
	SetOneByteData(gMask[2]);
	SetOneByteData(gMask[3]);
	// 默认网关
	SetOneByteData(gGW[0]);
	SetOneByteData(gGW[1]);
	SetOneByteData(gGW[2]);
	SetOneByteData(gGW[3]);
	SetFourByteData(0, 0x20); // 主DNS
	SetFourByteData(0, 0x20); // 备用DNS

	//SetTowByeteData(gRateCurr);			  // 模块限流点
	SetTowByeteData(0,0x20);			  // 模块限流点
	SetTowByeteData(gdiverter);			  // 分流器量程
	//SetTowByeteData(1 - gSinglePhase);	  // 相位模式  1单项   0三相
	//SetTowByeteData(1 - ExistModuleType); // 纯储模式
	SetTowByeteData(0,0x20);	  
	SetTowByeteData(0,0x20); 
	SetTowByeteData(0);					  // 恢复出厂设置
	SetTowByeteData(0);					  // 清除告警记录
	SetTowByeteData(0);					  // 清除用户电量
	SetTowByeteData(0);					  // 清除收益记录
	SetTowByeteData(0);					  // 清除抄表记录
	SetTowByeteData(syspara_setting.UpLimit_Pho);					  // 光伏上限电流
	

	for (u8 i = 0; i < 20; i++)
	{
		SetOneByteData(1, 0x20); // 业主名称
	}

	for (u8 i = 0; i < 20; i++)
	{
		SetOneByteData(1, 0x20); // 资产编号
	}

	for (u8 i = 0; i < 20; i++)
	{
		SetOneByteData(1, 0x20); // 站点名称
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

void CYDT1363::setE246F(void)
{
	u8 command_group = 0;
	u16 *precoverV = &recoverV1;
	u16 *precoverSOC = &RecoverySOC;
	if (AsciitoHex(&command_group, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (command_group == 0xff)
	{
		SetOneByteData(2); // 2个用户分路
		for (u8 i = 0; i < 2; i++)
		{
			//					if(gDcParam0[i].st_downModle>0)
			//					{
			//					     SetFourByteData(1);//允许下电
			//					}
			//					else
			//					{
			//						   SetFourByteData(0);//禁止下电
			//					}
			SetFourByteData(gDcParam0[i].st_downModle);				 // 下电模式
			SetFourByteData((float)gDcParam1[i].st_LDDelay / 10);	 // 下电时间
			SetFourByteData((float)gDcParam0[i].st_LDVoltage / 100); // 下电电压
			SetFourByteData((float)precoverV[i] / 100);				 // 恢复电压
			SetFourByteData((float)gDcParam0[i].st_LDSoc / 100);	 // 下电SOC
			SetFourByteData((float)precoverSOC[i] / 100);			 // 恢复SOC
			SetOneByteData(2);										 // 自定义数P=2
			SetFourByteData(0, 0X20);								 // 保留
			SetFourByteData(0, 0X20);								 // 保留
		}
	}
	else if ((command_group >= 1) && (command_group <= 2)) // command_group有效取值 1--2（返回单分路）
	{
		//			    if(gDcParam0[command_group-1].st_downModle>0)
		//					{
		//					     SetFourByteData(1);//允许下电
		//					}
		//					else
		//					{
		//						   SetFourByteData(0);//禁止下电
		//					}

		SetFourByteData(gDcParam0[command_group - 1].st_downModle); // 下电模式

		SetFourByteData((float)gDcParam1[command_group - 1].st_LDDelay / 10);	 // 下电时间
		SetFourByteData((float)gDcParam0[command_group - 1].st_LDVoltage / 100); // 下电电压
		SetFourByteData((float)precoverV[command_group - 1] / 100);				 // 恢复电压
		SetFourByteData((float)gDcParam0[command_group - 1].st_LDSoc / 100);	 // 下电SOC
		SetFourByteData((float)precoverSOC[command_group - 1] / 100);			 // 恢复SOC
		//					SetFourByteData(0);
		//					SetFourByteData(0);
		//					SetFourByteData(0);
		//					SetFourByteData(0);
		//					SetFourByteData(0);
		SetOneByteData(2);		  // 自定义数P=2
		SetFourByteData(0, 0x20); // 保留
		SetFourByteData(0, 0x20); // 保留
	}
	else // 不在请读求范围内
	{
		m_rtn = 6;
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

///////////////////设置参数///////////////////////////////////////////////////////////////
void CYDT1363::set4048F(void)
{
	u32 cmd_dat = 0;
	u8 cmd_type = 0;

	if (AsciitoHex(&cmd_type, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (AsciitoHex32L(&cmd_dat, &m_recvdata[2]) == 0)
	{
		ReturnVailData(6);
		return;
	}
	if (cmd_type == 0x80) // 交流电压高阀值
	{
		gInOverVLimit = *((float *)&cmd_dat) * 100;
		pgh52c0->savePara(&gInOverVLimit);
	}
	else if (cmd_type == 0x81) // 交流电压低阀值
	{
		gInOwrVLimit = *((float *)&cmd_dat) * 100;
		pgh52c0->savePara(&gInOwrVLimit);
	}
	else if (cmd_type == 0x82) // 交流电流高阀值
	{
		gInOverILimit = *((float *)&cmd_dat) * 100;
		pgh52c0->savePara(&gInOverILimit);
	}
	else if (cmd_type == 0x83) // 交流频率高阀值
	{
		gOverFLimit = *((float *)&cmd_dat) * 100;
		pgh52c0->savePara(&gOverFLimit);
	}
	else if (cmd_type == 0x84) // 交流频率低阀值
	{
		gOwrFLimit = *((float *)&cmd_dat) * 100;
		pgh52c0->savePara(&gOwrFLimit);
	}
	else if (cmd_type == 0xA0) // 油机额定功率（保留）
	{
	}
	else if (cmd_type == 0xD0) // 燃料余量下限
	{
	}
	else if (cmd_type == 0xD1) // 燃料箱额定容量
	{
	}
	else if (cmd_type == 0xD2) // 发电机启动时间
	{
	}
	else if (cmd_type == 0xD3) // 发电机关闭时间
	{
	}
	else // 无效命令
	{
		m_rtn = 5;
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set4148F(void)
{
	u32 cmd_dat = 0;
	u8 cmd_type = 0;

	if (AsciitoHex(&cmd_type, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (AsciitoHex32L(&cmd_dat, &m_recvdata[2]) == 0)
	{
		ReturnVailData(6);
		return;
	};

	if (cmd_type == 0x80) // 模块限流值
	{
		gMaxModuleCurr = *((float *)&cmd_dat) * 10;
		if (ModuleCap != 0)
			gRateCurr = (gMaxModuleCurr * 10) / ModuleCap;
		pgh52c0->savePara(&gMaxModuleCurr);
	}
	else if (cmd_type == 0x81) // 进入休眠负载率
	{
		gsleepLoadRate = *((float *)&cmd_dat);
		pgh52c0->savePara(&gsleepLoadRate);
	}
	else if (cmd_type == 0x82) // 退出休眠负载率
	{
		gsleepWakeupLoadRate = *((float *)&cmd_dat);
		pgh52c0->savePara(&gsleepWakeupLoadRate);
	}
	else if (cmd_type == 0x83) // 退出休眠电压
	{
	}
	else if (cmd_type == 0x84) // 启动休眠延迟
	{
		gsleepStartDelay = *((float *)&cmd_dat);
		pgh52c0->savePara(&gsleepStartDelay);
	}
	else if (cmd_type == 0x86) // 最小放电时长
	{
		gbootBattCap = (*((float *)&cmd_dat)) / 60;
		pgh52c0->savePara(&gbootBattCap);
	}
	else // 无效命令
	{
		m_rtn = 5;
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set4248F(void)
{
	u32 cmd_dat = 0;
	u8 cmd_type = 0;

	if (AsciitoHex(&cmd_type, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (AsciitoHex32L(&cmd_dat, &m_recvdata[2]) == 0)
	{
		ReturnVailData(6);
		return;
	}

	if (cmd_type == 0x80) // 直流电压高阀值
	{
		gOutOverVLimit = *((float *)&cmd_dat) * 100;
		pgh52c0->savePara(&gOutOverVLimit);
	}
	else if (cmd_type == 0x81) // 直流电压低阀值
	{
		gOutOwrVLimit = *((float *)&cmd_dat) * 100;
		pgh52c0->savePara(&gOutOwrVLimit);
	}
	else if (cmd_type == 0xA0) // 电池组1容量
	{
		gSetBattC = *((float *)&cmd_dat);
		pgh52c0->savePara(&gSetBattC);
		pbattCap->Init();
	}
	else if (cmd_type == 0xA8) // 浮充电压
	{
		gSetfloatV = *((float *)&cmd_dat) * 100;
		pgh52c0->savePara(&gSetfloatV);
	}
	else if (cmd_type == 0xA9) // 电池充电系数
	{
		gSetBattLimitPerC = *((float *)&cmd_dat) * 100;
		pgh52c0->savePara(&gSetBattLimitPerC); // 总电池限流系数
	}
	else if (cmd_type == 0xAA) // 电流温度高
	{
		//									ghtemp=*((float*)&cmd_dat)*100;
		//								  pgh52c0->savePara(&ghtemp);
	}
	else if (cmd_type == 0xAB) // 电流温度低
	{
		//								  *((s16 *)&gltemp)=*((float*)&cmd_dat)*100;
		//								   pgh52c0->savePara(&gltemp);
	}
	else if (cmd_type == 0xAE) // 节能
	{
		gSleepOnoff = (u8)(*((float *)&cmd_dat));
		pgh52c0->savePara(&gSleepOnoff);
	}
	else if (cmd_type == 0xAF) // 最小开机数
	{
		gsleepMinCount = (u8)(*((float *)&cmd_dat));
		pgh52c0->savePara(&gsleepMinCount);
	}
	else if (cmd_type == 0xB0) // 轮换周期
	{

		gsleepTurnPeriod = (*((float *)&cmd_dat)) * 24;
		pMonitor->m_sleepTurnPeriodCount = gsleepTurnPeriod * TURN_TIME;
		pgh52c0->savePara(&gsleepTurnPeriod);
	}
	else if (cmd_type == 0xB1) // 电池测试时长
	{
		//								 gsleepBattTestTime=(u16)(*((float*)&cmd_dat));
		//								  pgh52c0->savePara(&gsleepBattTestTime);
	}
	else if (cmd_type == 0xB2) // 下电模式
	{
		//								gbattDownMod=(u8)(*((float*)&cmd_dat));
		//								 pgh52c0->savePara(&gbattDownMod);
	}
	else if (cmd_type == 0xB3) // 下电使能
	{
	}
	else if (cmd_type == 0xB4) // 下电电压
	{
		//								 gdownV=*((float*)&cmd_dat)*100;
		//								 pgh52c0->savePara(&gdownV);
	}
	else if (cmd_type == 0xB5) // 下电时间
	{
		//								 gbattDownTime=(u16)(*((float*)&cmd_dat));
		//								 pgh52c0->savePara(&gbattDownTime);
	}
	else if (cmd_type == 0xB6) // 周期均充使能
	{
		gAutoBootEnable = (u8)(*((float *)&cmd_dat));
		pgh52c0->savePara(&gAutoBootEnable);
	}
	else if (cmd_type == 0xB7) // 均充电压
	{
		gSetequalV = *((float *)&cmd_dat) * 100;
		pgh52c0->savePara(&gSetequalV);
	}
	else if (cmd_type == 0xB8) // 均充周期
	{
		gAutoPeriod = *((float *)&cmd_dat);
		pMonitor->m_Autobootcount = 86400 * gAutoPeriod;
		pgh52c0->savePara(&gAutoPeriod);
	}
	else if (cmd_type == 0xB9) // 电池周期测试使能
	{
		//								  gtestPeriodEnable=(u8)(*((float*)&cmd_dat));
		//								   pgh52c0->savePara(&gtestPeriodEnable);
	}
	else if (cmd_type == 0xBA) // 测试终止电压
	{
		//								   gtestV=*((float*)&cmd_dat)*100;
		//								   pgh52c0->savePara(&gtestV);
	}

	else if (cmd_type == 0xBB) // 测试周期
	{
		//								   gtestPeriod=(*((float*)&cmd_dat));
		//								   pgh52c0->savePara(&gtestPeriod);
	}
	else if (cmd_type == 0xBC) // 测试终止时间
	{
		//								   gtestTimeout=*((float*)&cmd_dat); //页面以小时表示，因些"*60",变为分钟
		//									 pgh52c0->savePara(&gtestTimeout);
	}
	else if (cmd_type == 0xBD) // 电池备电模式
	{
		//								    gSinglePhase =1- (u8)(*((float*)&cmd_dat));
		//
		//								     pgh52c0->savePara(&gSinglePhase);
	}
	else if (cmd_type == 0xBE) // 负载下电模式
	{
	}
	else // 无效命令
	{
		m_rtn = 5;
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set4448F(void)
{
	u32 cmd_dat = 0;
	u8 cmd_type = 0;
	u8 command_group = 0;
	float tmpData = 0;
	

	if (AsciitoHex(&command_group, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (AsciitoHex(&cmd_type, &m_recvdata[2]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (AsciitoHex32L(&cmd_dat, &m_recvdata[4]) == 0)
	{
		ReturnVailData(6);
		return;
	}
	
	command_group = command_group - 1;
	if(!(command_group>0 && command_group<=DCDC_NUM))
		return;
		
	
	if (cmd_type == 0x83) // 充电限流
	{
		tmpData = *((float *)&cmd_dat);
		if( tmpData>1 || tmpData <=0) 
			tmpData = 0.1;
			
		gCoBattPara.gCoBattId[command_group].Charge_Count = tmpData * 10;
	}
	else if(cmd_type == 0x84)		//放电限流
	{
		tmpData = *((float *)&cmd_dat);
		if( tmpData>1 || tmpData <=0) 
			tmpData = 0.1;
			
		gCoBattPara.gCoBattId[command_group].DisCharge_Count = tmpData * 10;
	}
	else if(cmd_type == 0x85)
	{
		tmpData = *((float *)&cmd_dat);
		if( tmpData>8 || tmpData <=0) 
			tmpData = 1;
		
		gCoBattPara.gCoBattId[command_group].Charge_priority = tmpData;
	}
	else if(cmd_type == 0x86)
	{
		tmpData = *((float *)&cmd_dat);
		
		if( tmpData>8 || tmpData <=0) 
			tmpData = 1;
		
		gCoBattPara.gCoBattId[command_group].DisCharge_priority = tmpData;
	}
	else if(cmd_type == 0xA0)				//母排上限
	{
		tmpData = *((float *)&cmd_dat);
		
		if( tmpData>=60 || tmpData <=40) 
			tmpData = 5400;
		
		UplimitV = tmpData;
	}
	else if(cmd_type == 0xA1)				//母排下限
	{
		tmpData = *((float *)&cmd_dat);
		
		if( tmpData>=60 || tmpData <=40) 
			tmpData = 5100;
		
		syspara_setting.MINDV = tmpData;
	}
	else if(cmd_type == 0xA2)				//电池上限
	{
		tmpData = *((float *)&cmd_dat);
		
		if( tmpData>=60 || tmpData <=40) 
			tmpData = 56500;
		
		gCoBattPara.gCoBattId[command_group].Batt_EquChargeV = tmpData;
	}
	else if(cmd_type == 0xA3)				//电池下限
	{
		tmpData = *((float *)&cmd_dat);
		
		if( tmpData>=60 || tmpData <=40) 
			tmpData = 43200;
		
		gCoBattPara.gCoBattId[command_group].DisCharge_cutoffV = tmpData;
	}
	else if(cmd_type == 0xA4)				//电池额定容量
	{
		tmpData = *((float *)&cmd_dat);
		
		if( tmpData>=1000 || tmpData <=0) 
			tmpData = 100;
		
		gCoBattPara.gCoBattId[command_group].Batt_CAP = tmpData*10;
	}
}
void CYDT1363::setE148F(void)
{
	u32 cmd_dat = 0;
	u8 cmd_type = 0;

	if (AsciitoHex(&cmd_type, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (AsciitoHex32L(&cmd_dat, &m_recvdata[2]) == 0)
	{
		ReturnVailData(6);
		return;
	}

	if (cmd_type == 0x80) // 环境温度上限
	{
		ghtemp = (*((float *)&cmd_dat)) * 100;
		pgh52c0->savePara(&ghtemp);
	}
	else if (cmd_type == 0x81) // 环境温度下限
	{
		gltemp = (*((float *)&cmd_dat)) * 100;
		pgh52c0->savePara(&gltemp);
	}
	else if (cmd_type == 0xA0) // 串口波特率
	{
	}
	else if (cmd_type == 0xA1) // 设备地址
	{
	}
	else if (cmd_type == 0xA2) // 1363透传端口
	{
		ipPort = (*((float *)&cmd_dat));
		pgh52c0->savePara(&ipPort);
	}
	else if (cmd_type == 0xA4) // 告警蜂鸣器
	{
		gbeeEnable = 1 - ((u8)(*((float *)&cmd_dat)));
		pgh52c0->savePara(&gbeeEnable);
	}
	else if (cmd_type == 0xA5) // 自动抄表日期
	{
		gGetEnergyDay = (u8)(*((float *)&cmd_dat));
		pgh52c0->savePara(&gGetEnergyDay);
	}
	else if (cmd_type == 0xA8) // IPv4地址
	{
		u8 tmp8 = 0;
		if (AsciitoHex(&tmp8, &m_recvdata[2]) == 0)
		{
			ReturnVailData(6);
			return;
		} // 无效命令;
		gIP[0] = tmp8;
		if (AsciitoHex(&tmp8, &m_recvdata[4]) == 0)
		{
			ReturnVailData(6);
			return;
		} // 无效命令;
		gIP[1] = tmp8;
		if (AsciitoHex(&tmp8, &m_recvdata[6]) == 0)
		{
			ReturnVailData(6);
			return;
		} // 无效命令;
		gIP[2] = tmp8;
		if (AsciitoHex(&tmp8, &m_recvdata[8]) == 0)
		{
			ReturnVailData(6);
			return;
		} // 无效命令;
		gIP[3] = tmp8;

		gnetwork.OsRest();
	}
	else if (cmd_type == 0xA9) // 子网掩码
	{
		u8 tmp8 = 0;
		if (AsciitoHex(&tmp8, &m_recvdata[2]) == 0)
		{
			ReturnVailData(6);
			return;
		} // 无效命令;
		gMask[0] = tmp8;
		if (AsciitoHex(&tmp8, &m_recvdata[4]) == 0)
		{
			ReturnVailData(6);
			return;
		} // 无效命令;
		gMask[1] = tmp8;
		if (AsciitoHex(&tmp8, &m_recvdata[6]) == 0)
		{
			ReturnVailData(6);
			return;
		} // 无效命令;
		gMask[2] = tmp8;
		if (AsciitoHex(&tmp8, &m_recvdata[8]) == 0)
		{
			ReturnVailData(6);
			return;
		} // 无效命令;
		gMask[3] = tmp8;

		gnetwork.OsRest();
	}
	else if (cmd_type == 0xAA) // 默认网关
	{
		u8 tmp8 = 0;
		if (AsciitoHex(&tmp8, &m_recvdata[2]) == 0)
		{
			ReturnVailData(6);
			return;
		} // 无效命令;
		gGW[0] = tmp8;
		if (AsciitoHex(&tmp8, &m_recvdata[4]) == 0)
		{
			ReturnVailData(6);
			return;
		} // 无效命令;
		gGW[1] = tmp8;
		if (AsciitoHex(&tmp8, &m_recvdata[6]) == 0)
		{
			ReturnVailData(6);
			return;
		} // 无效命令;
		gGW[2] = tmp8;
		if (AsciitoHex(&tmp8, &m_recvdata[8]) == 0)
		{
			ReturnVailData(6);
			return;
		} // 无效命令;
		gGW[3] = tmp8;

		gnetwork.OsRest();
	}
//	else if (cmd_type == 0xAD) // 模块限流点
//	{
//		u16 tmp16 = 0;
//		// if(AsciitoHex16(&tmp16,&m_recvdata[2])==0){ReturnVailData(6);return ;}//无效命令;
//		tmp16 = (u16)(*((float *)&cmd_dat));
//		if (tmp16 >= 10 && tmp16 <= 150)
//		{
//			gRateCurr = tmp16;
//			pgh52c0->savePara(&gRateCurr);
//		}
//	}
	else if (cmd_type == 0xAE) // 分流器量程
	{
		u16 tmp16 = 0;
		// if(AsciitoHex16(&tmp16,&m_recvdata[2])==0){ReturnVailData(6);return ;}//无效命令;
		tmp16 = (u16)(*((float *)&cmd_dat));
		if (tmp16 >= 50 && tmp16 <= 3000)
		{
			gdiverter = tmp16;
			pgh52c0->savePara(&gdiverter);
		}
	}
//	else if (cmd_type == 0xAF) // 相位模式
//	{
//		u16 tmp16 = 0;
//		// if(AsciitoHex16(&tmp16,&m_recvdata[2])==0){ReturnVailData(6);return ;}//无效命令;
//		tmp16 = (u16)(*((float *)&cmd_dat));
//		if (tmp16 == 1 || tmp16 == 0)
//		{
//			gSinglePhase = 1 - tmp16;
//			pgh52c0->savePara(&gSinglePhase);
//		}
//	}
//	else if (cmd_type == 0xB0) // 纯储模式
//	{
//		u16 tmp16 = 0;
//		// if(AsciitoHex16(&tmp16,&m_recvdata[2])==0){ReturnVailData(6);return ;}//无效命令;
//		tmp16 = (u16)(*((float *)&cmd_dat));
//		if (tmp16 == 1 || tmp16 == 0)
//		{
//			ExistModuleType = 1 - tmp16;
//			pgh52c0->savePara(&ExistModuleType);
//		}
//	}
	else if (cmd_type == 0xB1) // 恢复出厂设置
	{
		u16 tmp16 = 0;
		// if(AsciitoHex16(&tmp16,&m_recvdata[2])==0){ReturnVailData(6);return ;}//无效命令;
		tmp16 = (u16)(*((float *)&cmd_dat));
		if (tmp16 == 1)
		{
			// 恢复默认值
			if (tmp16 == 1)
			{
				u16 _flag = 0;
				pgh52c0->writeI2C(SYS_PARA_FLAG, (u8 *)&_flag, 2);
				SoftReset(); // 重启CPU
			}
		}
	}
	else if (cmd_type == 0xB2) // 清除告警记录
	{
		u16 tmp16 = 0;
		// if(AsciitoHex16(&tmp16,&m_recvdata[2])==0){ReturnVailData(6);return ;}//无效命令;
		tmp16 = (u16)(*((float *)&cmd_dat));
		if (tmp16 == 1)
		{
			// 清告警记录
			if (tmp16 == 1)
			{
				u16 _flag = 0;
				pgh52c0->writeI2C(ALARM_DATA_FlAG, (u8 *)&_flag, 2); // 读取记录位置
				recordAlarmCount = 0;
				galarmRecordMax = 0;
				pgh52c0->savePara(&galarmRecordMax);
			}
		}
	}
	else if (cmd_type == 0xB3) // 清除用户电量
	{
		u16 tmp16 = 0;
		// if(AsciitoHex16(&tmp16,&m_recvdata[2])==0){ReturnVailData(6);return ;}//无效命令;
		tmp16 = (u16)(*((float *)&cmd_dat));
		if (tmp16 == 1)
		{
				//清除收益信息
			TOT_Spike_Cost = 0;
			TOT_Peak_Cost = 0;
			TOT_Normal_Cost = 0;
			TOT_Trough_Cost = 0;
			TOT_DeepTrough_Cost = 0;
			TOT_Pho_Cost = 0; // 清除光伏收益

			pgh52c0->savePara(&TOT_Spike_Cost, 4);		// 尖峰收益清除
			pgh52c0->savePara(&TOT_Peak_Cost, 4);		// 高峰收益清除
			pgh52c0->savePara(&TOT_Normal_Cost, 4);		// 平时收益清除
			pgh52c0->savePara(&TOT_Trough_Cost, 4);		// 低谷收益清除
			pgh52c0->savePara(&TOT_DeepTrough_Cost, 4); // 深谷收益清除
			pgh52c0->savePara(&TOT_Pho_Cost, 4); // 光伏收益清除
			
			//清除电量信息
			TOT_Spike_Power = 0;
			TOT_Peak_Power = 0;
			TOT_Normal_Power = 0;
			TOT_Trough_Power = 0;
			TOT_DeepTrough_Power = 0;
			PhModule_Total_OutELectricity = 0;
			
			TOT_DeepTrough_CharPower = 0;
			TOT_Trough_CharPower = 0;
			TOT_Peak_CharPower = 0;
			TOT_Normal_CharPower = 0;
			TOT_Spike_CharPower = 0;

			pgh52c0->savePara(&TOT_Spike_Power, 4);
			pgh52c0->savePara(&TOT_Peak_Power, 4);
			pgh52c0->savePara(&TOT_Normal_Power, 4);
			pgh52c0->savePara(&TOT_Trough_Power, 4);
			pgh52c0->savePara(&TOT_DeepTrough_Power, 4);
			pgh52c0->savePara(&PhModule_Total_OutELectricity, 4);
			
			pgh52c0->savePara(&TOT_DeepTrough_CharPower, 4);
			pgh52c0->savePara(&TOT_Trough_CharPower, 4);
			pgh52c0->savePara(&TOT_Peak_CharPower, 4);
			pgh52c0->savePara(&TOT_Normal_CharPower, 4);
			pgh52c0->savePara(&TOT_Spike_CharPower, 4);
			
			//30日 12月记录清除
			locatFlag_day = 0;
			locatFlag_mon = 0;
			dayFullFlag = 0;
			monFullFlag = 0;
			
			pgh52c0->savePara(&locatFlag_day);
			pgh52c0->savePara(&locatFlag_mon);
			pgh52c0->savePara(&dayFullFlag);
			pgh52c0->savePara(&monFullFlag);
		}
	}
	else if(cmd_type == 0xB6)
	{
		u16 tmp16 = 0;
		tmp16 = (u16)(*((float *)&cmd_dat));
		if(tmp16>0 || tmp16<=100)
		{
			syspara_setting.UpLimit_Pho = tmp16;
		}
	}
	else // 无效命令
	{
		m_rtn = 5;
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

void CYDT1363::setE248F(void)
{
	u32 cmd_dat = 0;
	u8 cmd_type = 0;
	u8 command_group = 0;
	u16 *precoverV = &recoverV1;
	u16 *precoverSOC = &RecoverySOC;
	u16 tmp1 = 0, tmp2 = 0, tmp3 = 0;

	if (AsciitoHex(&command_group, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (AsciitoHex(&cmd_type, &m_recvdata[2]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (AsciitoHex32L(&cmd_dat, &m_recvdata[4]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;

	if ((command_group >= 1) && (command_group <= 2)) // command_group有效取值 1--2（返回单分路）
	{

		if (cmd_type == 0x80) // 铁塔A协议 通道号2453 本地下电1使能
		{

			gDcParam0[command_group - 1].st_downModle = (u8)(*((float *)&cmd_dat)); // 设置下电使能
			pgh52c0->savePara((u16 *)&gDcParam0[command_group - 1] + 0);			// 指向st_downModle位置
		}
		else if (cmd_type == 0x81)
		{

			downDelayTimeMin = (u16)(*((float *)&cmd_dat) * 10);
			gDcParam1[command_group - 1].st_LDDelay = downDelayTimeMin;	 // 设置下电时间
			pgh52c0->savePara((u16 *)&gDcParam1[command_group - 1] + 2); // 指st_LDDelay位置	//写入E2ROM
		}
		else if (cmd_type == 0x82)
		{

			downVoltageLimit = *((float *)&cmd_dat) * 100;

			gDcParam0[command_group - 1].st_LDVoltage = downVoltageLimit; // 设置下电电压
			pgh52c0->savePara((u16 *)&gDcParam0[command_group - 1] + 3);  // 指st_LDVoltage位置		//写入E2ROM
		}
		else if (cmd_type == 0x83)
		{
			tmp1 = (u16) * ((float *)&cmd_dat) * 100;
			precoverV[command_group - 1] = *((float *)&cmd_dat) * 100;	 // 恢复电压
			pgh52c0->savePara((u16 *)&gDcParam0[command_group - 1] + 3); // 指st_LDVoltage位置		//写入E2ROM
		}
		else if (cmd_type == 0x84)
		{
			tmp2 = (u16) * ((float *)&cmd_dat) * 100;
			gDcParam0[command_group - 1].st_LDSoc = *((float *)&cmd_dat) * 100; // 设置下电SOC
			pgh52c0->savePara((u16 *)&gDcParam0[command_group - 1] + 3);		// 指st_LDVoltage位置		//写入E2ROM
		}
		else if (cmd_type == 0x85)
		{
			tmp3 = (u16) * ((float *)&cmd_dat) * 100;
			precoverSOC[command_group - 1] = *((float *)&cmd_dat) * 100; // 恢复SOC
			pgh52c0->savePara((u16 *)&gDcParam0[command_group - 1] + 3); // 指st_LDVoltage位置		//写入E2ROM
		}
		else // 无效命令
		{
			m_rtn = 5;
		}
	}
	else // 无效数据
	{
		m_rtn = 6;
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
////////////////////遥控///////////////////////////////////////////// 光伏+整流 监控重启
void CYDT1363::set4145F(void)
{

	u8 cmd_type = 0;
	u8 cmd_id = 0;
	u8 count = 0;
	
	u8 *moduletype = ((u8 *)pModuledata->GetDataAddr(MODULETYPE));
	if (AsciitoHex(&cmd_type, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (AsciitoHex(&cmd_id, &m_recvdata[2]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;

	if (cmd_type == 0x10) // 转均充
	{
		pMonitor->m_workMode = EQUAL_MOD;
	}
	else if (cmd_type == 0x1F) // 转浮充
	{
		pMonitor->m_workMode = FLOAT_MOD;
	}
	else if (cmd_type == 0x11) // 转测试
	{
		// pMonitor->m_workMode=TEST_MOD;
	}
	else if (cmd_type == 0x20) // 开机
	{

		if ((cmd_id > ModuleOnlineMessage[2]) || (cmd_id == 0))
		{
			m_rtn = 6;
		}
		else
		{
			for(u8 i=0;i < ModuleOnlineMessage[2];i++)
			{
				if(moduletype[i] == ACDC)
				{
					count++;
					if(count == cmd_id)
						pcanruleln->SetModuleOnOff(cmd_id, 0);
				}
			}
		}
	}
	else if (cmd_type == 0x2F) // 关机
	{
		if ((cmd_id > ModuleOnlineMessage[2]) || (cmd_id == 0))
		{
			m_rtn = 6;
		}
		else
		{
			for(u8 i=0;i < ModuleOnlineMessage[2];i++)
			{
				if(moduletype[i] == ACDC)
				{
					count++;
					if(count == cmd_id)
						pcanruleln->SetModuleOnOff(cmd_id, 1);
				}
			}
			
		}
	}
	else
	{
		m_rtn = 6;
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set4345F(void)
{
	u8 cmd_type = 0;
	u8 cmd_id = 0;
	u8 count = 0;
	u8 *moduletype = ((u8 *)pModuledata->GetDataAddr(MODULETYPE));
	
	if (AsciitoHex(&cmd_type, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (AsciitoHex(&cmd_id, &m_recvdata[2]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;

	if (cmd_type == 0x10) // 开机
	{

		if ((cmd_id > ModuleOnlineMessage[2]) || (cmd_id == 0))
		{
			m_rtn = 6;
		}
		else
		{
			for(u8 i=0;i < ModuleOnlineMessage[2];i++)
			{
				if(moduletype[i] == DCDC)
				{
					count++;
					if(count == cmd_id)
						pcanruleln->SetModuleOnOff(i+1, 0);
				}
			}
		}
	}
	else if (cmd_type == 0x1F) // 关机
	{
		if ((cmd_id > ModuleOnlineMessage[2]) || (cmd_id == 0))
		{
			m_rtn = 6;
		}
		else
		{
			for(u8 i=0;i < ModuleOnlineMessage[2];i++)
			{
				if(moduletype[i] == DCDC)
				{
					count++;
					if(count == cmd_id)
						pcanruleln->SetModuleOnOff(i+1, 1);
				}
			}
		}
	}
	else
	{
		m_rtn = 6;
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}


void CYDT1363::set4445F(void)
{
	u8 cmd_type = 0;
	u8 cmd_id = 0;
	u8 count = 0;
	u8 *moduletype = ((u8 *)pModuledata->GetDataAddr(MODULETYPE));

	if (AsciitoHex(&cmd_type, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (AsciitoHex(&cmd_id, &m_recvdata[2]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;

	if (cmd_type == 0x00) // 开启核容
	{

		if ((cmd_id > ModuleOnlineMessage[2]) || (cmd_id == 0))
		{
			m_rtn = 6;
		}
		else
		{
			//设置值
			capCalPara.SetDCDCStatus |= (1<<(cmd_id-1)); 
			if(capCalPara.SetDCDCStatus !=0 )
			{
				setFromYdtFlag = 1;
			}	
		}
	}
	else if (cmd_type == 0x01) // 关闭核容
	{

		if ((cmd_id > ModuleOnlineMessage[2]) || (cmd_id == 0))
		{
			m_rtn = 6;
		}
		else
		{
			//设置值
			capCalPara.SetDCDCStatus &= ~(1<<(cmd_id-1));
			if(capCalPara.SetDCDCStatus !=0 )
			{
				setFromYdtFlag = 1;
			}
			else
			{
				setFromYdtFlag = 0;				
			}
		}
	}
	else if (cmd_type == 0x1F) // 关机
	{
		if ((cmd_id > ModuleOnlineMessage[2]) || (cmd_id == 0))
		{
			m_rtn = 6;
		}
		else
		{			
			pcanruleln->SetDCDC_Para(DCbuf[cmd_id-1] + 1,1, SET_ONOFF);
		}
	}
	else
	{
		m_rtn = 6;
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::setE145F(void)
{
	u8 cmd_type = 0;

	if (AsciitoHex(&cmd_type, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;

	if (cmd_type == 0xF0)
	{
		SoftReset(); // 复位系统
	}
	else
	{
		m_rtn = 6;
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
////////////////////获取扩展参数/////////////////////////////////////

void CYDT1363::set40D2F(void)
{
	SetTowByeteData(0,0x20);//尖峰充电系数
	SetTowByeteData(0,0x20);//高峰充电系数
	SetTowByeteData(0,0x20);//平时充电系数
	SetTowByeteData(0,0x20);//低谷充电系数
	SetTowByeteData(6000,0x20);//尖峰电价
	SetTowByeteData(6000,0x20);//高峰电价
	SetTowByeteData(6000,0x20);//平段电价
	SetTowByeteData(6000,0x20);//低谷电价
	SetTowByeteData(20,0x20);//尖峰充电系数
	SetTowByeteData(20,0x20);//高峰充电系数
	SetTowByeteData(20,0x20);//平时充电系数
	SetTowByeteData(20,0x20);//低谷充电系数
	SetTowByeteData(eleRate[SpikeMode] * 10);	   // 尖峰电价
	SetTowByeteData(eleRate[PeakMode] * 10);	   // 高峰电价
	SetTowByeteData(eleRate[NormalMode] * 10);	   // 平段电价
	SetTowByeteData(eleRate[TroughMode] * 10);	   // 低谷电价
	SetTowByeteData(eleRate[DeepTroughMode] * 10); // 深谷电价

	SetTowByeteData(gWorkShiftMode); // 电池充电模式
	//	   SetTowByeteData(gsafedisV);//峰期终止电压
	//	   SetTowByeteData(gsafedisV);//平时终止电压
	//	   SetTowByeteData(gdisDeep);//错峰保留电量
	SetTowByeteData(4800, 0x20);			  // 峰期终止电压
	SetTowByeteData(4800, 0x20);			  // 平时终止电压
	SetTowByeteData(SafeDischargePower * 10); // 错峰保留电量
	SetTowByeteData(syspara_setting.DisCAP_Coe * 10); // 错峰保留电量
	SetTowByeteData(0, 0x20);				  // 削峰功能
	//	   SetTowByeteData(1-gSinglePhase);//削峰配置
	SetTowByeteData(0, 0x20);	  // 削峰配置
	SetTowByeteData(180, 0x20);	  // 市电总限功率
	SetTowByeteData(60, 0x20);	  // 市电A相限功率
	SetTowByeteData(60, 0x20);	  // 市电B相限功率
	SetTowByeteData(60, 0x20);	  // 市电C相限功率
	SetTowByeteData(1500, 0x20);  // 市电A相限流值
	SetTowByeteData(1500, 0x20);  // 市电B相限流值
	SetTowByeteData(1500, 0x20);  // 市电C相限流值
	SetTowByeteData(1500, 0x20);  // 油机A相限流值
	SetTowByeteData(1500, 0x20);  // 油机B相限流值
	SetTowByeteData(1500, 0x20);  // 油机C相限流值
	SetTowByeteData(22000, 0x20); // 额定相电压
	SetTowByeteData(100, 0x20);	  // 交流降额系数
	SetTowByeteData(0, 0x20);	  // 削峰下电
	SetTowByeteData(3000, 0x20);  // 削峰保留电量

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set42D2F(void)
{
	SetTowByeteData(0, 0x20);		   // 均充开启电压
	SetTowByeteData(gSetStartBRI);	   // 均充开启系数
	SetTowByeteData(0, 0x20);		   // 均充开启SOC
	SetTowByeteData(gstartdelay * 60); // 均充开始延时 s
	SetTowByeteData(0, 0x20);		   // 均充结束电压
	SetTowByeteData(gSetEndBRI);	   // 均充结束系数
	SetTowByeteData(0, 0x20);		   // 均充结束SOC
	SetTowByeteData(genddelay * 60);   // 均充结束延时 s

	SetTowByeteData(0, 0x20); // 放电测试电流
	SetTowByeteData(0, 0x20); // 周期均充时刻
	SetTowByeteData(0, 0x20); // 周期测试时刻

	SetTowByeteData(gequalTimeMax * 60); // 均充时长 min

	SetTowByeteData(0, 0x20); // 系统额定电压
	SetTowByeteData(0, 0x20); // 系统额定电流
	SetTowByeteData(0, 0x20); // 电池下电恢复值
	SetTowByeteData(0, 0x20); // 负载下电恢复值

	SetTowByeteData(gtmpCompEn);		 // 温度补偿使能
	SetTowByeteData(gtmpFactor16 * 100); // 温度补偿系数

	SetTowByeteData(0, 0x20); // 绝缘告警值
	SetTowByeteData(0, 0x20); // 绝缘告警恢复值

	SetTowByeteData(0, 0x20); // 绝缘告警恢复值
	SetTowByeteData(0, 0x20); // 绝缘告警恢复值

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set43D2F(void)
{
	SetTowByeteData(20, 0x20);
	SetTowByeteData(PHO_EXCESS_CHARGE_VOL);
	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set4AD2F(void) // 获取锂电扩展参数
{
	if(battHasComm == 1)
	{
		SetTowByeteData(BattMaxDV);
		SetTowByeteData(20, 0x20);
		SetTowByeteData(BattMinDV);
		SetTowByeteData(20, 0x20);
		SetTowByeteData(20, 0x20);
		SetOneByteData(battID[1]);			 // 电池数
		SetTowByeteData(batt_cap);			 // 单个电池容量
		SetTowByeteData(RechargePower / 10); // 回充电量
		SetTowByeteData(VolOffset * 10);	 // 放电压差

		SetDataLen(m_sdatlen);
		Set1363Packet();
	}
	
}

void CYDT1363::set42D3F(void)
{
	u16 tmp1 = 0, tmp2 = 0, tmp3 = 0, tmp4 = 0, tmp5 = 0, tmp6 = 0, tmp7 = 0;

	AsciitoHex16(&tmp1, &m_recvdata[4]);
	if (tmp1 >= 0 && tmp1 <= 100) // 均充开启系数
	{
		gSetStartBRI = tmp1;
		pgh52c0->savePara(&gSetStartBRI);
	}

	AsciitoHex16(&tmp2, &m_recvdata[12]);
	if (tmp2 >= 0 && tmp2 <= 180) // 均充开启延时
	{
		gstartdelay = tmp2 / 60;
		pgh52c0->savePara(&gstartdelay);
	}

	AsciitoHex16(&tmp3, &m_recvdata[20]);
	if (tmp3 >= 0 && tmp3 <= 100) // 均充结束系数
	{
		gSetEndBRI = tmp3;
		pgh52c0->savePara(&gSetEndBRI);
	}

	AsciitoHex16(&tmp4, &m_recvdata[28]);
	if (tmp4 >= 0 && tmp4 <= 100) // 均充结束延时
	{
		genddelay = tmp4 / 60;
		pgh52c0->savePara(&genddelay);
	}

	AsciitoHex16(&tmp5, &m_recvdata[44]);
	if ((tmp5 / 60) >= 1 && (tmp5 / 60) <= 18) // 均充时长
	{
		gequalTimeMax = tmp5 / 60;
		pgh52c0->savePara(&gequalTimeMax);
	}

	AsciitoHex16(&tmp6, &m_recvdata[64]);
	if (tmp6 == 1 || tmp6) //=0温度使能
	{
		gtmpCompEn = tmp6;
		pgh52c0->savePara(&gtmpCompEn);
	}

	AsciitoHex16(&tmp7, &m_recvdata[68]);
	if (tmp7 >= 0 && tmp7 <= 50000) // 温补系数
	{
		gtmpFactor16 = tmp7 / 100;
		pgh52c0->savePara(&gtmpFactor16);
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

void CYDT1363::set43D3F(void)
{
	u16 tmp1 = 0;
	AsciitoHex16(&tmp1, &m_recvdata[4]);
	if (tmp1 >= 4000 && tmp1 <= 6000) // 40v-60v
	{
		PHO_EXCESS_CHARGE_VOL = tmp1;
		pgh52c0->savePara(&PHO_EXCESS_CHARGE_VOL);
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

void CYDT1363::set4AD3F(void) // 设置锂电扩展参数
{
	u16 tmp1 = 0, tmp2 = 0, tmp4 = 0, tmp5 = 0, tmp6 = 0;
	u8 tmp3 = 0;

	AsciitoHex16(&tmp1, &m_recvdata[0]);				  // MaxDV
	if (tmp1 >= 4000 && tmp1 <= 6000 && tmp1 > BattMinDV) // MAXDV 40v-60v
	{
		BattMaxDV = tmp1;
		pgh52c0->savePara(&BattMaxDV);
	}

	AsciitoHex16(&tmp2, &m_recvdata[8]);				  // MinDV
	if (tmp2 >= 4000 && tmp2 <= 6000 && tmp2 < BattMaxDV) // MAXDV 40v-60v
	{
		BattMinDV = tmp2;
		pgh52c0->savePara(&BattMinDV);
	}

	if(battHasComm)
	{
		AsciitoHex(&tmp3, &m_recvdata[20]); // 电池组数
		if (tmp3 <= 32)
		{
			battID[1] = tmp3;
			pgh52c0->savePara(&battID);
		}

		AsciitoHex16(&tmp4, &m_recvdata[22]); // 单个电池容量
		if (tmp4 >= 0 && tmp4 <= 500)
		{
			batt_cap = tmp4;
			pgh52c0->savePara(&batt_cap);
		}
	}
	

	AsciitoHex16(&tmp5, &m_recvdata[26]); // 回充电量
	if (tmp5 >= 20 && tmp5 <= 100)
	{
		RechargePower = tmp5 * 10;
		pgh52c0->savePara(&RechargePower);
	}

	AsciitoHex16(&tmp6, &m_recvdata[30]); // 放电压差
	if (tmp6 >= 10 && tmp6 <= 500)
	{
		VolOffset = tmp6 / 10;
		pgh52c0->savePara(&VolOffset);
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

void CYDT1363::set40D3F(void)
{
	u16 tmp1 = 0, tmp2 = 0, tmp3 = 0, tmp4 = 0;
	u16 tmp5 = 0, tmp6 = 0, tmp7 = 0;

	AsciitoHex16(&tmp1, &m_recvdata[0]); // 尖峰电价
	if (tmp1 > 55000)
		tmp1 = 55000;
	eleRate[SpikeMode] = tmp1 / 10;

	AsciitoHex16(&tmp2, &m_recvdata[4]); // 高峰电价
	if (tmp2 > 55000)
		tmp2 = 5500;
	eleRate[PeakMode] = tmp2 / 10;

	AsciitoHex16(&tmp3, &m_recvdata[8]); // 平时电价
	if (tmp3 > 55000)
		tmp3 = 55000;
	eleRate[NormalMode] = tmp3 / 10;

	AsciitoHex16(&tmp4, &m_recvdata[12]); // 低谷电价
	if (tmp4 > 55000)
		tmp4 = 55000;
	eleRate[TroughMode] = tmp4 / 10;

	AsciitoHex16(&tmp7, &m_recvdata[16]); // 深谷电价
	if (tmp7 > 55000)
		tmp7 = 55000;
	eleRate[DeepTroughMode] = tmp7 / 10;

	AsciitoHex16(&tmp5, &m_recvdata[20]); // 错峰使能
	if (tmp5 > 1 || tmp5 < 0)
		tmp5 = 1;
	gWorkShiftMode = tmp5;

	AsciitoHex16(&tmp6, &m_recvdata[32]); // 安全电量
	if (tmp6 < 1000 || tmp6 >= 10000)
		tmp6 = 1000; // 1000对应10%
	SafeDischargePower = tmp6 / 10;
	
	AsciitoHex16(&tmp6, &m_recvdata[36]); // 放电深度
	if (tmp6 < 1000 || tmp6 >= 10000)
		tmp6 = 1000; // 1000对应10%
	syspara_setting.DisCAP_Coe = tmp6;
	
	SetDataLen(m_sdatlen);
	Set1363Packet();

	pgh52c0->savePara(&eleRate[SpikeMode]);
	pgh52c0->savePara(&eleRate[PeakMode]);
	pgh52c0->savePara(&eleRate[NormalMode]);
	pgh52c0->savePara(&eleRate[TroughMode]);
	pgh52c0->savePara(&eleRate[DeepTroughMode]);
	pgh52c0->savePara(&gWorkShiftMode);		// 保存错峰模式
	pgh52c0->savePara(&SafeDischargePower); // 保存安全放电电量
}

/////////////////////////其它////////////////////////////////////////////
void CYDT1363::setXXD4F(void) // 获取告警事件记录
{
	u8 cmd_type = 0;
	u8 tmpwarn[12];

	s16 getaddr = 0;
	if (AsciitoHex(&cmd_type, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;

	if (cmd_type == 0)
	{
		m_warnCount[0] = 0; // 取第一条
	}
	else if (cmd_type == 1)
	{
		m_warnCount[0]++; // 取下一条
	}
	else if (cmd_type == 2)
	{
		if (m_warnCount[0] > 0)
			m_warnCount[0]--; // 取上一条
	}

	RecordInfo Record = {&recordAlarmCount, &galarmRecordMax, &m_warnCount[0]};
	getaddr = RecordOrderNumToGetAddr(&Record, ALARM_RECORD_LEN);
	tmpwarn[0] = 0;

	if (m_warnCount[0] == m_warnCount[1]) // 最后一条
	{
		tmpwarn[0] = 1;
		m_warnCount[0]--;
	}

	pgh52c0->readI2C(ALARM_DATA_STAR + 12 * getaddr, &tmpwarn[6], 6); // 获取当记录时间

	tmpwarn[1] = ((uTIME *)(&tmpwarn[6]))->mon;
	tmpwarn[2] = ((uTIME *)(&tmpwarn[6]))->day;
	tmpwarn[3] = ((uTIME *)(&tmpwarn[6]))->hour;
	tmpwarn[4] = ((uTIME *)(&tmpwarn[6]))->min;
	tmpwarn[5] = ((uTIME *)(&tmpwarn[6]))->sec;

	pgh52c0->readI2C(ALARM_DATA_STAR + 6 + 12 * getaddr, &tmpwarn[6], 2); // 获取告警数据

	SetOneByteData(tmpwarn[0]);
	SetTowByeteData(((uTIME *)(&tmpwarn[6]))->year);
	for (u8 i = 1; i < 8; i++)
	{
		SetOneByteData(tmpwarn[i]);
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set4AD5F(void) // 获取锂电设备信息
{
	u8 num = 15;				  // 单体数15
	u16 tmpV = (3.2 * num) * 100; // 3.2*15
	u16 tmpA = (batt_cap) * 100;  // 60*15

	//	SetOneByteData(*(((u8 *)&tmpV)+1));//标称电压
	//	SetOneByteData(*((u8 *)&tmpV));

	//	SetOneByteData(*(((u8 *)&tmpA)+1));//额定电流
	//	SetOneByteData(*((u8 *)&tmpA));

	//	SetOneByteData(*(((u8 *)&batt_cap)+1));//单个电池容量
	//	SetOneByteData(*((u8 *)&batt_cap));
	SetTowByeteData(tmpV);
	SetTowByeteData(tmpA);
	SetTowByeteData(batt_cap * 10);

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::setE1D5F(void) // 获取设备信息
{
	u16 tmp16 = 5350;
	SetOneByteData(*(((u8 *)&tmp16) + 1)); // 标称输出电压
	SetOneByteData(*((u8 *)&tmp16));
	
	if(ExistModuleType == 1)
		tmp16 = (pModule->m_smrCount + pModule->m_scrCount) * gMaxModuleCurr;
	else
		tmp16 = batt_cap * 10;
	
	SetOneByteData(*(((u8 *)&tmp16) + 1)); // 系统额定电流
	SetOneByteData(*((u8 *)&tmp16));
	SetOneByteData(0, 0x20);	 // 保留
	SetOneByteData(0, 0x20);	 // 保留
	SetOneByteData(VerNB / 100); // 主版本
	SetOneByteData(VerNB % 100); // 次版本

	// 系统型号
	u8 sysName[] = {"MER048-600"};
	for (u8 i = 0; i < 10; i++)
	{
		SetOneByteData(sysName[i]);
	}
	for (u8 i = 0; i < 6; i++)
	{
		SetOneByteData(0x20);
	}

	for (u8 i = 0; i < 16; i++)
	{
		SetOneByteData(gmSN[i]);
	}
	for (u8 i = 0; i < 16; i++)
	{
		SetOneByteData(0x20); // 系统序列号
	}

	for (u8 i = 0; i < 6; i++)
	{
		SetOneByteData(gMAC[i]); // MAC
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set40D6F(void) // 获取时刻表
{
	u16 tmp16 = 0;
	u8 tmp = 0, tmp1 = 0, tmp2 = 0, tmp3 = 0;
	SetOneByteData(5); // 时间表数量5
	for (u8 i = 0; i < 5; i++)
	{

		YeardayToDate(gsPeakTimeInteval[i].st_yday, (u8 *)&tmp16, 1);
		SetTowByeteData(tmp16); // 时刻表生效日期

		for (u8 j = 1; j < 12; j++) // 时段2~12
		{
			GetTimeInMin(gsPeakTimeInteval[i].st_time[j], (u8 *)&tmp16, 1);
			SetTowByeteData(tmp16);
		}

		//				 for(u8 j=0;j<12;j++)//时段类型1~12
		//				{
		//					  tmp8=GetSpeakFlag(i,j);
		//					  SetOneByteData(tmp8);
		//				}
		// 新的上行协议时刻表中充放电和错峰模式共占用一个字节 高四位为充放模剩(0自动 1充电 2待定 3放电) 低四位为错峰模式(0未用 1尖峰 2高峰 3平时 4低谷)

		for (u8 j = 0; j < 12; j++) // 时段类型1~12
		{
			tmp1 = GetSpeakFlag(i, j);						 // 获取错峰模式
			tmp2 = gsPeakTimeInteval[i].st_tyclr[j].st_type; // 获取充放模式 0可充 1充电 2放电 3不充不放

			if (tmp1 >= RUNNULL && tmp1 <= DeepTroughMode)
			{
				tmp = tmp1;
			}
			if (tmp2 >= 0 && tmp2 <= 3)
			{
				switch (tmp2)
				{
				case 1:
					tmp |= 0x10;
					break;
				case 2:
					tmp |= 0x30;
					break;
				case 3:
					tmp |= 0x20;
					break;
				}
			}
			SetOneByteData(tmp);
			tmp = 0;
		}

		for (u8 k = 0; k < 12; k++)
		{
			tmp3 = gsPeakTimeInteval[i].st_tyclr[k].st_clr; // 获取充放系数
			SetOneByteData(tmp3);
			tmp3 = 0;
		}
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::set40D7F(void) // 设置时刻表
{
	u8 tmp1, tmp2, tmp3, speakflag = 0, typeflag = 0, clr_tmp = 0;
	AsciitoHex(&tmp1, &m_recvdata[0]); // 时刻表编号
	tmp1 = tmp1 - 1;

	AsciitoHex(&tmp2, &m_recvdata[2]);
	AsciitoHex(&tmp3, &m_recvdata[4]);

	SetSPeakData(tmp1, tmp2, tmp3); // 设置大段日期
	SetIimeInteval(tmp1, 0, 0, 0);	// 第一个时段默认为0时0分

	for (u8 i = 0; i < 11; i++)
	{

		AsciitoHex(&tmp2, &m_recvdata[6 + 4 * i]);
		AsciitoHex(&tmp3, &m_recvdata[6 + 4 * i + 2]);

		SetIimeIntevalEx(tmp1, i + 1, tmp2, tmp3);
		pgh52c0->savePara(&gsPeakTimeInteval[tmp1].st_time[i + 1]);
	}

	for (u8 i = 0; i < 12; i++)
	{

		AsciitoHex(&tmp2, &m_recvdata[50 + 2 * i]);

		speakflag = (u8)(tmp2 & 0x0F);
		typeflag = (u8)(tmp2 & 0xF0) / 16;

		// 解析充放模式
		switch (typeflag)
		{
		case 0:
		case 1:
			gsPeakTimeInteval[tmp1].st_tyclr[i].st_type = 1; // 自动和充电
			break;
		case 2:
			gsPeakTimeInteval[tmp1].st_tyclr[i].st_type = 3;
			break;
		case 3:
			gsPeakTimeInteval[tmp1].st_tyclr[i].st_type = 2;
			break;
		}

		if (speakflag == RUNNULL || speakflag > DeepTroughMode)
			speakflag = DeepTroughMode; // 若上位机设未用，默认改为深谷模式
		SetSpeakFlag(tmp1, i, (SpeakFlag)speakflag);

		pgh52c0->savePara(&gsPeakTimeInteval[tmp1].st_tyclr[i].st_type); // 保存充放模式
	}

	// 解析系数
	for (u8 k = 0; k < 12; k++)
	{
		AsciitoHex(&clr_tmp, &m_recvdata[74 + 2 * k]);
		if (clr_tmp > 100)
			clr_tmp = 100;
		gsPeakTimeInteval[tmp1].st_tyclr[k].st_clr = clr_tmp;
		pgh52c0->savePara(&gsPeakTimeInteval[tmp1].st_tyclr[k].st_clr);
	}

	u16 offset = pgh52c0->GetOffSet(gsPeakTimeInteval);
	pgh52c0->writeI2C(SYS_PARA + offset + tmp1 * 26, (u8 *)&gsPeakTimeInteval[0] + tmp1 * 26, 26); // 读取错峰参数到内存
	offset = pgh52c0->GetOffSet(gSpeakFlag);
	pgh52c0->writeI2C(SYS_PARA + offset + tmp1 * 6, (u8 *)&gSpeakFlag[0] + tmp1 * 6, 6); // 读取错峰参数到内存

	SetDataLen(m_sdatlen);
	Set1363Packet();
}


void CYDT1363::setXXDCF(void) // 设备数量
{
	SetOneByteData(6);
	SetOneByteData(65); // 41H 整流
	SetOneByteData(4); 
	SetOneByteData(66); // 42H 直流配电
	SetOneByteData(1);
	SetOneByteData(67); // 43H 光伏
	SetOneByteData(4);
	SetOneByteData(68); // 44H DCDC
	SetOneByteData(4);
	SetOneByteData(74); // 4AH 锂电
	SetOneByteData(4);
	SetOneByteData(225); // E1H 系统
	SetOneByteData(1);

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::setXXD8F(void) // 模拟量校准
{
	u8 cmd_type = 0;
	u8 cmd_ch = 0;
	u32 cmd_dat = 0;
	if (AsciitoHex(&cmd_type, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (AsciitoHex(&cmd_ch, &m_recvdata[2]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;
	if (AsciitoHex32L(&cmd_dat, &m_recvdata[4]) == 0)
	{
		ReturnVailData(6);
		return;
	}
	if (cmd_type == 0) // 电压
	{
		gyh[3] = *((float *)&cmd_dat) * 100;
		gxh[3] = AD_channel[3];

		gyl[3] = 0;
		gxl[3] = 0;

		pgh52c0->SaveAdcData();
	}
	else if (cmd_type == 1) // 电流
	{

		if (cmd_ch == 1) // 通道2 电池电流1
		{
			gxl[2] = pgh52c0->setIvalue(*((float *)&cmd_dat), 2);

			pgh52c0->SaveAdcData();
		}
		else if (cmd_ch == 2) // 通道4 电池电流2
		{

			gxl[4] = pgh52c0->setIvalue(*((float *)&cmd_dat) * 10, 4);
			pgh52c0->SaveAdcData();
		}
		else if (cmd_ch == 3) // 通道0高点 用户电流1
		{
			gyh[0] = *((float *)&cmd_dat) * 10;
			gxh[0] = AD_channel[0];

			pgh52c0->SaveAdcData();
		}
		else if (cmd_ch == 4) // 通道1高点 用户电流2
		{
			gyh[1] = *((float *)&cmd_dat) * 10;
			gxh[1] = AD_channel[1];

			pgh52c0->SaveAdcData();
		}
		else if (cmd_ch == 13) // 通道0低点 用户电流1
		{
			gyl[0] = *((float *)&cmd_dat) * 10;
			gxl[0] = AD_channel[0];

			pgh52c0->SaveAdcData();
		}
		else if (cmd_ch == 14) // 通道1低点 用户电流2
		{
			gyl[1] = *((float *)&cmd_dat) * 10;
			gxl[1] = AD_channel[1];

			pgh52c0->SaveAdcData();
		}
		else if (cmd_ch == 21) // 通道2 分流器值
		{
			gyh[2] = *((float *)&cmd_dat) / 100;
			pgh52c0->SaveAdcData();
		}
		else if (cmd_ch == 22) // 通道4 分流器值
		{
			gyh[4] = *((float *)&cmd_dat) / 100;
			pgh52c0->SaveAdcData();
		}
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

void CYDT1363::setXX4DF(void) // 获取设备时间
{

	SetOneByteData(*(((u8 *)&gTimer.year) + 1)); // 年
	SetOneByteData(*((u8 *)&gTimer.year));
	SetOneByteData(gTimer.mon);
	SetOneByteData(gTimer.day);
	SetOneByteData(gTimer.hour);
	SetOneByteData(gTimer.min);
	SetOneByteData(gTimer.sec);

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

void CYDT1363::setXX4EF(void) // 设置设备时间
{
	u8 Mon = 0;
	u8 Day = 0;
	u8 Hour = 0;
	u8 Min = 0;
	u8 Sec = 0;
	u16 Year = 0;

	if (AsciitoHex16(&Year, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	}
	if (AsciitoHex(&Mon, &m_recvdata[4]) == 0)
	{
		ReturnVailData(6);
		return;
	}
	if (AsciitoHex(&Day, &m_recvdata[6]) == 0)
	{
		ReturnVailData(6);
		return;
	}
	if (AsciitoHex(&Hour, &m_recvdata[8]) == 0)
	{
		ReturnVailData(6);
		return;
	}
	if (AsciitoHex(&Min, &m_recvdata[10]) == 0)
	{
		ReturnVailData(6);
		return;
	}
	if (AsciitoHex(&Sec, &m_recvdata[12]) == 0)
	{
		ReturnVailData(6);
		return;
	}

	RTC_Set(Year, Mon, Day, Hour, Min, Sec);

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

void CYDT1363::setXXDDF(void) // 设置设备信息
{
	u8 cmd_type = 0;
	if (AsciitoHex(&cmd_type, &m_recvdata[0]) == 0)
	{
		ReturnVailData(6);
		return;
	} // 无效命令;

	if (cmd_type == 0x80)
	{
		for (u8 i = 0; i < 16; i++)
		{
			AsciitoHex(&gmSN[i], &m_recvdata[(i + 1) * 2]);
		}
		gmSN[16] = 0;
		pgh52c0->writeI2C(SYS_INFO_START, gmSN, 17);
	}
	else if (cmd_type == 0x81)
	{
		for (u8 i = 0; i < 16; i++)
		{

			AsciitoHex(&gsSN[i], &m_recvdata[(i + 1) * 2]);
		}
		gsSN[16] = 0;
		pgh52c0->writeI2C(SYS_INFO_START + 17, gsSN, 17);
	}
	else if (cmd_type == 0x82)
	{
		for (u8 i = 0; i < 6; i++)
		{

			AsciitoHex(&gMAC[i], &m_recvdata[(i + 1) * 2]);
		}

		pgh52c0->writeI2C(SYS_INFO_START + 34, gMAC, 6);
	}
	else
	{
		m_rtn = 6;
	}

	SetDataLen(m_sdatlen);
	Set1363Packet();
}
void CYDT1363::setXX51F(void) // 工厂信息
{
	u8 moduleSn[10];
	u8 factory[20];
	u8 sysName[10];

	for (u8 i = 0; i < 10; i++)
	{
		moduleSn[i] = 0x20;
		sysName[i] = 0x20;
	}

	for (u8 i = 0; i < 20; i++)
	{
		moduleSn[i] = 0x20;
		factory[i] = 0x20;
	}
	sprintf((char *)moduleSn, (const char *)"H52C0");

	sprintf((char *)factory, (const char *)"Mentech");

	sprintf((char *)sysName, (const char *)"MEC048-600");

	for (u8 i = 0; i < 10; i++) // 1、	采集器名称
	{
		SetOneByteData(moduleSn[i]);
	}
	SetOneByteData(VerNB / 100); // 主版本
	SetOneByteData(VerNB % 100); // 次版本

	for (u8 i = 0; i < 20; i++) // 厂家名
	{
		SetOneByteData(factory[i]);
	}

	for (u8 i = 0; i < 10; i++) // 系统
	{
		SetOneByteData(sysName[i]);
	}

	u16 t_year = 2023;

	SetOneByteData(*(((u8 *)&t_year) + 1)); // 年
	SetOneByteData(*((u8 *)&t_year));

	SetOneByteData(7);	// 月
	SetOneByteData(25); // 日

	for (u8 i = 0; i < 17; i++) // 产品序列号
	{
		SetOneByteData(gsSN[i]);
	}
	SetOneByteData(0x20);
	SetOneByteData(0x20);
	SetOneByteData(0x20);

	SetDataLen(m_sdatlen);
	Set1363Packet();
}

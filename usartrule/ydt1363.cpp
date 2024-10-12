//#include "powercan.h"
#include "globalval.h"
#include "ydt1363.h"

#include "Staggeredpeak.h"

extern u8 acAlarmV[8],AlarmVolitage,mod,galram;

u8 saveE1D3=0;
u8 saveE2D3=0;
u8 save40D7=0;
u8 setCalibrationI=0;
u8 setCalibrationV=0;
u8 tenant[10]={1,2,3,4,0,0,0,0,0,0};//配电中的租户分配
//u8 tenantcount[10];//不同租户的个数统计.tenantcount[0]储存用作租户1的配电个数，如此类推 tenantcount[2....]
//协议转换（监控告警与《H52C0 监控模块上位机 1363 标准通信协议》之间的告警映射）
const u8 InputDItoWeb[13]={4,6,5,3,12,11,8,9,7,2,1,10,0};//0门禁4，1水浸6，2烟雾5，3防雷3，4风机12，5空调11，6市电8，7油机9，8防雷开关7，9电池熔丝2，10负载熔丝（1）1，11负载熔丝（2）[燃料不足]10，12无0，
const u8 WebtoInputDI[13]={12,10,9,3,0,2,1,8,6,7,11,5,4};
u8 dataflag=0x10;
u8  moduledatatmp3[30];
u8  moduledatatmp4[30];
u8  moduledatatmp5[30];
u8  WorkingStatus[30];
u16 gAlarmRecord[5]={0,0,0,0,0};
u8 nomal=0;
u16 _NONE=0;

u8 battCellVoltAlarm[]={0,0,0,0};
u8 battCellFaultAlarm[]={0,0,0,0};

u8 battCellTAlarm[]={0,0,0,0};



//将小端模式数据转为大端模式数据
u16 LittleToBig(u16 val)
{
	u8 *pval=(u8 *)&val;
	  return (u16)((pval[0]<<8)+pval[1]);
}

void warnChange(u8 * pdat,WarnStruct *pwra)
{
	
	if((pwra->wtype==IN_VA)||(pwra->wtype==IN_VB)||(pwra->wtype==IN_VB))//交流电压
	{
		 
		if(pwra->behavior==LOW)
		{
			pdat[6]=0;//低 
		}
		else if(pwra->behavior==HIGH)
		{
			pdat[6]=1;//高 
		}
		pdat[7]=0x10+pwra->wtype-2;//市电//3,4,5 对应1,2,3 A,B,C
		pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}
	
	else if((pwra->wtype==IN_IA)||(pwra->wtype==IN_IB)||(pwra->wtype==IN_IC))//交流电流
	{
		 
	 if(pwra->behavior==HIGH)
		{
			pdat[6]=2;//高 
		}
		pdat[7]=0x10+pwra->wtype-5;//市电//3,4,5 对应1,2,3 A,B,C
		pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}
	else if(pwra->wtype==FRQ)//频率
	{
		if(pwra->behavior==LOW)
		{
			pdat[6]=4;//低 
		}
		else if(pwra->behavior==HIGH)
		{
			pdat[6]=3;//高 
		}
			pdat[7]=0x10;//市电
		  pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}
	else if(pwra->wtype==ACINPUT||pwra->wtype==SPDSW)//市电输入，防雷开关
	{
		pdat[6]=5;
		pdat[7]=0x10;//市电
		pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}
	else if(pwra->wtype==OILINPUT)//油机输入
	{
		pdat[6]=5;
		pdat[7]=0x20;//油机
		pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}
	else if(pwra->wtype==SPD)//防雷
	{
		pdat[6]=6;
		pdat[7]=0x10;//市电
		pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}/////////////////以上为交流瓶告警//////////////////////////////////////		
	else if(pwra->wtype==MODULE)//模块相关告警
	{
		if(pwra->behavior==COMM_BROKEN)
		{
			pdat[6]=4;//高 
		}
		else if(pwra->behavior==BROKEN)
		{
			pdat[6]=6;//高 
		}			
		
			pdat[7]=pwra->nb;//模块号
		  pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}/////////////////以上为整流模块告警//////////////////////////////////////
	else if(pwra->wtype==OUT_V)//输出电压
	{
			if(pwra->behavior==LOW)
		{
			pdat[6]=0;//低 
		}
		else if(pwra->behavior==HIGH)
		{
			pdat[6]=1;//高 
		}
		
			pdat[7]=0;//
		  pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}
	else if(pwra->wtype==BATTFUSR_BREAK)//电池熔丝
	{ 
		 pdat[6]=2;
		  pdat[7]=0x10;//
		  pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}
	else if((pwra->wtype==LOAD_FUSE1)||(pwra->wtype==LOAD_FUSE2))//负载熔丝
	{ 
		  pdat[6]=3;
		  pdat[7]=0x20+pwra->wtype-30;//负载分路
		  pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}
	else if(pwra->wtype==BATTDOWN_ALARM)//电池下电
	{ 
		  pdat[6]=5;
		  pdat[7]=0x10;//
		  pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}
	else if(pwra->wtype==MONITOR_BRANCH)//主分路下电
	{ 
		  pdat[6]=6;
		  pdat[7]=0x20+pwra->nb;//
		  pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}/////////////////以上为直流瓶告警//////////////////////////////////////
	  else if(pwra->wtype==BATT_TEMP)//电池温度
	{
		if(pwra->behavior==HIGH)
		{
			pdat[6]=0;//高 
		}
		else if(pwra->behavior==LOW)
		{
			pdat[6]=1;//低
		}
		
			pdat[7]=0;
		  pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}
	 else if(pwra->wtype==DOOR_OPEN)//门禁
	{
		
			pdat[6]=4; 
		
		
			pdat[7]=0;
		  pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}
	 else if(pwra->wtype==SMOKE)//烟雾
	{
		
			pdat[6]=5; 
		
		
			pdat[7]=0;
		  pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}
	else if(pwra->wtype==WATER_INVASION)//水浸
	{
		
			pdat[6]=6; 
		
		
			pdat[7]=0;
		  pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}/////////////////以上为系统告警//////////////////////////////////////
	
	
	
  else if(pwra->wtype==USER_DOWN)//用户下电
	{
		  pdat[6]=0;
		  pdat[7]=0x20+pwra->nb;//
		  pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}
	 else if(pwra->wtype==USER_BREAK)//用户熔丝
	{
		  pdat[6]=1;
		  pdat[7]=0x20+pwra->nb;//
		  pdat[8]=1-pwra->wstatus;//页面显示与wstatus刚好相反，因此用1减
	}


}




u8 AsciitoHex(u8 *op,u8* pdat)
{ u8 i=2,tmp;
	  if(*pdat<0x30||*pdat>0x46) return 0;
	    if(*(pdat+1)<0x30||*(pdat+1)>0x46) return 0;
	   *op=0;
	while(i--)
	{
	    if( *pdat<0x40)
			{
				  tmp=*pdat-0x30;
				
			}
			if(*pdat>0x40)
			{
				tmp=*pdat-0x37;
			}
			   pdat++;
			
			  *op=*op|(tmp<<(i*4));
		}
	  return 1;
}
//将4个ACSII合成为一个16位数 数据为0~9 A~F
u16 AsciitoHex16(u8* pdat)//16位ASCii码转为16进制码
{ u8 i=4,tmp;
	  if(*pdat<0x30||*pdat>0x46) return 0;
	    if(*(pdat+1)<0x30||*(pdat+1)>0x46) return 0;
	      if(*(pdat+2)<0x30||*(pdat+2)>0x46) return 0;
	         if(*(pdat+3)<0x30||*(pdat+3)>0x46) return 0;
	   u16 result=0;
	while(i--)
	{
	    if( *pdat<0x40)
			{
				  tmp=*pdat-0x30;
				
			}
			if(*pdat>0x40)
			{
				tmp=*pdat-0x37;
			}
			   pdat++;
			
			  result=result|(tmp<<(i*4));
		}
	  return result;
}

u32 AsciitoHex32(u8* pdat)//32位ASCii码转为16进制码
{ u8 i=8,tmp;
	  if(*pdat<0x30||*pdat>0x46) return 0;
	    if(*(pdat+1)<0x30||*(pdat+1)>0x46) return 0;
	      if(*(pdat+2)<0x30||*(pdat+2)>0x46) return 0;
	         if(*(pdat+3)<0x30||*(pdat+3)>0x46) return 0;
	if(*(pdat+4)<0x30||*(pdat+4)>0x46) return 0;
	    if(*(pdat+5)<0x30||*(pdat+5)>0x46) return 0;
	      if(*(pdat+6)<0x30||*(pdat+6)>0x46) return 0;
	         if(*(pdat+7)<0x30||*(pdat+7)>0x46) return 0;
	   u32 result=0;
	while(i--)
	{
	    if( *pdat<0x40)
			{
				  tmp=*pdat-0x30;
				
			}
			if(*pdat>0x40)
			{
				tmp=*pdat-0x37;
			}
			   pdat++;
			
			  result=result|(tmp<<(i*4));
		}
	  return result;
}





u8 HextoAscii(u8 *op,u8* pdat)//16进制码A转为ASCii码
{ u8 i=2,tmp;
	
	 while(i--)
	{
	   tmp=(*pdat>>(4*i))&0x0f;
			if(tmp<10)
			{
				*op=tmp+0x30;
			}
			else
	    {
				*op=tmp+0x37;
			}
			  op++;
	    
	}
	    return 0;
}


u16 GetPackLen(ytd1363data *pytd,u16 length,u16 *plen)//取得数据包长度
{
	  u8 len=0,typelen=1;
    u16 datalen=length ;
	
//	testpytd=pytd;
//	testlen=0;
	
	    while(pytd[len].st_type!=0)
			{
				u8 looptimes=pytd[len].len&0x3f;
				u8 type=pytd[len].st_type&0x07;
				       if((type==TYPE_FOURBYTE)||(type==TYPE_FOURBYTE_L))
							 {
								  typelen=4;
							 }
							 else if(type==TYPE_TWOBYTE)
							 {
								  typelen=2;
							 }
							 else
				       {
								  typelen=1;
							 }
				
				
				
				if((pytd[len].st_type&TYPE_EXTERN)==TYPE_EXTERN)
				{
				     ytd1363data *pytd2= (ytd1363data *)pytd[len].pdata;
					       if(pytd2==NULL) 
									 return 0;
						   for(u8 i=0;i<looptimes;i++)
						  {
						    datalen=GetPackLen(pytd2,datalen,NULL);
						  }
						    datalen+=2;
							
				}
				else if((looptimes>1)&&(pytd[len].pdata!=NULL))
				{ 
					
				
						     datalen+=typelen*2*looptimes+2;//计算扩展长度，加2为标记扩展数位置的长度
					
				}
				else
				{
				      	datalen+=typelen*2;//计算一般数据长度
					
				}
				  len++;
//				testlen=len;
			}
	
	      if(plen!=NULL)
					*plen=len;
					
	return datalen;

}


u8 * Getdata(ytd1363data *pytd ,u8 kp,u8  *pdatbase,u16 *plen2)//将1363数据包转换为待发送数据
{u8 *pdat=pdatbase ;
 u16 datalen=0, datalen2=0,len=0,base=0;


    if(pytd==NULL) return NULL;
		datalen=GetPackLen(pytd,0,&len);
		
		if(plen2!=NULL)
    *plen2=datalen;
	
			
			//缓存区空间计算
	if(pdatbase==NULL){		
	      pdat=(u8 *)pvPortMalloc(datalen+1);//
       if(pdat==NULL) return NULL;
	      memset(pdat,0x00,datalen+1);
	   }
			for(u16 i=0;i<len;i++)
			{
				
				u8 looptimes=pytd[i].len&0x3f;
				if(pytd[i].pdata==NULL)
							{//填入自定义数 P
							   if((pytd[i].len&0x80)==0)
								 {
											HextoAscii(&pdat[base],&looptimes);
											base+=2;
								 }
								 else  // 无有效内容，填充空格（0x20）  pytd[i].len=(1xxx xxxx)二进制数
								 {    
									     u8 type=pytd[i].st_type&0x07;
									      if(type==TYPE_ONEBYTE)
												{
													 pdat[base]=0x20;
													 pdat[base+1]=0x20;
													 base+=2;
												}
									      if(type==TYPE_TWOBYTE)
												{
													  for(u8 j=0;j<2; j++) 
													  { pdat[base]=0x20;
															pdat[base+1]=0x20;
													    base+=2;
														}
													  
												}
												if((type==TYPE_FOURBYTE)||(type==TYPE_FOURBYTE_L))
												{
													    for(u8 j=0;j<4; j++) 
													  { pdat[base]=0x20;
															pdat[base+1]=0x20;
													    base+=2;
														}
												}
									 
									 
								 }
								continue;
							}  
					
			  if((looptimes>1)||(looptimes==0)||((pytd[i].st_type&TYPE_EXTERN)==TYPE_EXTERN))
							{//填入扩展数
								HextoAscii(&pdat[base],&looptimes);
								base+=2;
							}
				
				
				
				    if((pytd[i].st_type&TYPE_EXTERN)==0)//扩展循环
				    {
							
							
							
							
							for(u8 k=0;k<looptimes;k++)
							{
								u32 tmpu32;
								  u8 typelen;
								  u8 type=pytd[i].st_type&0x07;
								      if((type==TYPE_FOURBYTE)||(type==TYPE_FOURBYTE_L))typelen=4;
								 else  if(type==TYPE_TWOBYTE)typelen=2;
								 else  typelen=1;
								
									
							   if(typelen==1) 
							  {  
										
										  u8 bittype=pytd[i].st_type&0x07;
										  
										  u32 mask=0;
								   u8 bitlen=pytd[i].len&0xC0;
								
								    
								if(((pytd[i].st_type&TYPE_CIRCLE_ONEBETY)==TYPE_CIRCLE_ONEBETY)&&looptimes>1)
								{     
												
									     		if(bitlen==LEN_FOURBYTE)//选择合适的输入数据字节数//11XX
										{
											     u32  * pu32=(u32 *)pytd[i].pdata; //4字节数据
											     tmpu32=pu32[kp*looptimes];
											
										}
										else if(bitlen==LEN_TWOBYTE)//10XX
										{
											     u16  * pu16=(u16 *)pytd[i].pdata; //双字节数据
											     tmpu32=pu16[kp*looptimes];
										}
										else if(bitlen==LEN_CIRCLE_ONEBETY)//01XX
										{
											     u8  * pu8=(u8 *)pytd[i].pdata; //单字节数据
											    tmpu32=pu8[kp*looptimes+k/8];
										}
										else
										{
											     u8  * pu8=(u8 *)pytd[i].pdata; //单字节数据
											    tmpu32=pu8[kp*looptimes];
										}
									
									
									
									    if(bittype==TYPE_ONEBIT)
												{
														 mask=1;
														mask=mask<<(1*k);
													 tmpu32=mask&tmpu32;
													tmpu32=tmpu32>>(1*k);
													
												}
												else if(bittype==TYPE_TWOBIT)
												{
														mask=3;
														mask=mask<<(2*k);
													 tmpu32=mask&tmpu32;
													tmpu32=tmpu32>>(2*k);
												}
												else if(bittype==TYPE_THREEBIT)
												{
													if(bitlen==LEN_CIRCLE_ONEBETY)//逻辑参数，0时输出为000，1时输出为(pytd[i].st_type&0x70)>>4
													{
														 mask=1;
														mask=mask<<(k%8);
														 tmpu32=mask&tmpu32;
														if(tmpu32!=0)
														{
															 tmpu32=(pytd[i].st_type&0x70)>>4; 
														}
														
													}
													else
													{
															 mask=7;
														mask=mask<<(3*k);
													 tmpu32=mask&tmpu32;
													tmpu32=tmpu32>>(3*k);
													}
												}
									
									
									}
								else
								{   u8 startbit=(pytd[i].st_type&0xF0)>>4;
									   		if(bitlen==LEN_FOURBYTE)//选择合适的输入数据字节数
										{
											     u32  * pu32=(u32 *)pytd[i].pdata; //4字节数据
											     tmpu32=pu32[k+kp*looptimes];
											
										}else if(bitlen==LEN_TWOBYTE)
										{
											     u16  * pu16=(u16 *)pytd[i].pdata; //双字节数据
											     tmpu32=pu16[k+kp*looptimes];
										}
										else
										{
											     u8  * pu8=(u8 *)pytd[i].pdata; //单字节数据
											    tmpu32=pu8[k+kp*looptimes];
										}
									   
									  if(bittype==TYPE_ONEBIT)
												{
														 mask=1;
														mask=mask<<startbit;
													 tmpu32=mask&tmpu32;
													tmpu32=tmpu32>>startbit;
													
												}
												else if(bittype==TYPE_TWOBIT)
												{

														mask=3;
														mask=mask<<startbit;
													 tmpu32=mask&tmpu32;
													tmpu32=tmpu32>>startbit;
												}
												else if(bittype==TYPE_THREEBIT)
												{											
															 mask=7;
														mask=mask<<startbit;
													 tmpu32=mask&tmpu32;
													tmpu32=tmpu32>>startbit;
												}										  
								}
										
										
								
										
										
										
									}
								 else if(typelen==2)
							 	 {
										if((pytd[i].st_type&TYPE_FLOAT)==0)
										{
										 u16  * pu16=(u16 *)pytd[i].pdata;//双字节数据
										 tmpu32=pu16[k+kp*looptimes];
										}
										else
										{
											 float  * pu16=(float *)pytd[i].pdata;//数据为浮点数扩大100倍
											tmpu32=pu16[k+kp*looptimes]*100;
										}
									}
								 else if(typelen==4) //((pytd[i].st_type&0x07)==4)
								 {
										if((pytd[i].st_type&TYPE_FLOAT)==0)
										{
											u32  * pu32=(u32 *)pytd[i].pdata;//四字节数据
											tmpu32=pu32[k+kp*looptimes];
										}
										else
										{
												float  * pu16=(float *)pytd[i].pdata;//数据为浮点数扩大100倍
												tmpu32=pu16[k+kp*looptimes]*100;
										}
									}
								
									
									
								
								if(type!=TYPE_FOURBYTE_L)//其它情况按大端模式传输
								 {
										for(u8 j=0;j<typelen;j++)	
										{
											HextoAscii(&pdat[base],((u8 *)&tmpu32+(typelen-1)-j));
											base+=2;
										}
								 }
								else//4节浮点数按小端模式传输
								 {
										for(u8 j=0;j<typelen;j++)	
											{
												HextoAscii(&pdat[base],((u8 *)&tmpu32+j));
												base+=2;
											}
								 }
								
								
								
								
								
							}
							
				}
				else{//多字节扩展（不确定字节扩展）
					       u16 base2=base;
					      for(u8 k=0;k<looptimes;k++)
								{   
									ytd1363data *pytd2= (ytd1363data *)pytd[i].pdata;
									 Getdata(pytd2,k,&pdat[base2],&datalen2);//递归调用
									  base2+=datalen2;
								}
					     base=base2;
				}
		}
			pdat[base]='\0';
			
			return pdat;

}




u16 Check_Sum(u8* dat,u16 length)//校验和计算
{
   
	u16 i;
	u16 CheckSum=0;

	

	for(i=0;i<length;i++ )
	{
	    CheckSum+=dat[i+1];//跳过SOI
	}


    CheckSum = ~(CheckSum%65536)+1;

	return CheckSum;
}



void  SetYDT1363(ytd1363data *pcid,u8 type,void*pdata,u8 len)//1363数据包设置
{
	static ytd1363data *p=NULL;
	   if(pcid!=NULL)
		 {
			  p=pcid;
		 }

		 if(p!=NULL)
		 {
			 p->st_type=type;
			 p->pdata=pdata;
			 p->len=len;
		 }
	
		 p++;
}

u8 * get1363data(u8 *cmd,u8 *predat)//打包1363数据包
{
	u8 *pdat=NULL;

  
	if(cmd[1]==0x41)	//cid2 获取模拟量量化后数据(浮点数)
	{
		if(cmd[0]==0x40)
		{
			
				u16 *ptemp=(u16 *)pgACmointor;
			  float fdat[11];	
					 fdat[0]=((float)ptemp[0])/100;//VA
					 fdat[1]=((float)ptemp[1])/100;//VB
				   fdat[2]=((float)ptemp[2])/100;//VC
				   fdat[3]=((float)ptemp[3])/10;//f
					 fdat[4]=((float)(*((u32 *)(&ptemp[16]))))/10;//市电电能
					 fdat[5]=((float)ptemp[10])/100;//
				   fdat[6]=((float)ptemp[11])/100;
				   fdat[7]=((float)ptemp[12])/100;
			     fdat[8]=((float)ptemp[13])/100;
			     fdat[9]=0;
			     fdat[10]=0;
			

			if(isTieta==1){
				isTieta=0;
							u8 len=19;
							u8 command_groud=0;
						AsciitoHex(&command_groud,&predat[0]);
						
							if(command_groud==0xff)
							 len=len+1;
							
						 ytd1363data *cid4041=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*len);
						
						
							if(cid4041!=NULL)
							{
							
														 ytd1363data *ytdtmp=&cid4041[6];
														SetYDT1363(cid4041,TYPE_ONEBYTE,&dataflag ,1);
								
														if(command_groud==0xff)
														{ 
															 SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//交流瓶数
																 ytdtmp=&cid4041[7];
														}
														
														
														SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,ytdtmp ,1);//交流瓶数据扩展
														SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[5],1);//A相电流
														SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[6],1);//B相电流//A相1.01版本 单相交流电流读取
														SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[7],1);//C相电流
												
												
														END_SET_YDT1363
														 /////////////交流瓶数据扩展项/////////////
														SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[0],1);//A相电压
														SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[1],1);//B相电压
														SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[2],1);//C相电压 
																			
														SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[3],1);//频率
														SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//自定义数
														SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[4] ,1);//交流总电能
														SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,0);//自定义数
														END_SET_YDT1363//结束标志，用以计算长度

								
							 
							}
						 pdat=Getdata(cid4041,0,NULL,NULL);
						 vPortFree(cid4041);	
						cid4041=NULL;	
			}
      else
			{//自家协议
				  ytd1363data *cid4041=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*16);
				   ytd1363data *ytdtmp=&cid4041[6];
			
					
						if(cid4041!=NULL)
						{
							
											SetYDT1363(cid4041,TYPE_ONEBYTE,&dataflag ,1);
											SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,ytdtmp ,1);//交流瓶数据扩展
											SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[5],1);//A相电流
							if(gSinglePhase==0)
							{								
											SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[6],1);//B相电流
											SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[7],1);//C相电流
							}
							else
							{
							        SetYDT1363(NULL,TYPE_FOURBYTE_L,NULL,0x81);//B相电流
											SetYDT1363(NULL,TYPE_FOURBYTE_L,NULL,0x81);//C相电流 
							}
											
											END_SET_YDT1363
							   
							
							 /////////////交流瓶数据扩展项/////////////
											SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[0],1);//A相电压	
                   if(gSinglePhase==0)	
									 {										 
											SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[1],1);//B相电压
											SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[2],1);//C相电压 
									 }
									 else
									 {
							
							        SetYDT1363(NULL,TYPE_FOURBYTE_L,NULL,0x81);//B相电压
											SetYDT1363(NULL,TYPE_FOURBYTE_L,NULL,0x81);//C相电压 
									 }
													
											SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[3],1);//频率
											SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,5);//自定义数
										  SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[4] ,1);//交流总电能
										  SetYDT1363(NULL,TYPE_FOURBYTE_L,NULL ,0x81);//油机电能
											SetYDT1363(NULL,TYPE_FOURBYTE_L,NULL ,0x81);//功率
											SetYDT1363(NULL,TYPE_FOURBYTE_L,NULL ,0x81);//燃料余量
											END_SET_YDT1363//结束标志，用以计算长度
							
							
						}
				
						
						
				   pdat=Getdata(cid4041,0,NULL,NULL);
			      vPortFree(cid4041);	
			     cid4041=NULL;	
				
				
				
			}				
		}
		
		if(cmd[0]==0x41)
		{
		   
			 u16 *moduleCurr=(u16 *)pModuledata->GetDataAddr(CURRENT);
			 s16 *moduleTemp=((s16 *)pModuledata->GetDataAddr(TEMP));
			 u16 *moduleAC=((u16 *)pModuledata->GetDataAddr(VOLTAGE_AC));
			  u8  *moduletype=((u8*)pModuledata->GetDataAddr(MODULETYPE));

			
			  float *pfdat= (float *)pvPortMalloc(sizeof(u32)*ModuleOnlineMessage[2]*3);  
				  
			
				  
			  float fdat;
			     	fdat=((float)(*((s16 *)&gpSysData[DCVOLTAGE])))/100;
					
					        for(u8 i=0;i<ModuleOnlineMessage[2];i++)
									{
										if(moduletype[i]==ACDC)
										{
										  pfdat[i]=((float)moduleCurr[i])/100;
										  pfdat[ModuleOnlineMessage[2]+i]=((float)moduleTemp[i])/100;
											pfdat[2*ModuleOnlineMessage[2]+i]=((float)moduleAC[i])/100;
										}
										else
										{
											pfdat[i]=0;
										  pfdat[ModuleOnlineMessage[2]+i]=0;
											pfdat[2*ModuleOnlineMessage[2]+i]=0;
										}
									}
					       
					   

			//if(predat!=NULL){//铁塔协议
			 if(isTieta==1){//铁塔协议	
		   	ytd1363data *cid4141=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*9);
			 
				if(cid4141!=NULL)
				{  
                 
      				
	 
									SetYDT1363(cid4141,TYPE_ONEBYTE,&dataflag ,1);//dataflag
								  SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat ,1);//模块电压
								  SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cid4141[4] ,(u8)ModuleOnlineMessage[2]);//模块数据扩展
								 END_SET_YDT1363
								 /////////////模块数据扩展项/////////////
									SetYDT1363(NULL,TYPE_FOURBYTE_L,pfdat ,1);//模块电流
									SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//自定数
									SetYDT1363(NULL,TYPE_FOURBYTE_L,&pfdat[ModuleOnlineMessage[2]] ,1);//模块温度
									SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,0);//厂家自定义数为0
									END_SET_YDT1363//结束标志，用以计算长度
											

					
				 
				}
			 pdat=Getdata(cid4141,0,NULL,NULL);
				
			 vPortFree(cid4141);	
			 vPortFree(pfdat);
			 //vPortFree(pfdat2);
			cid4141=NULL;	
			}		
    else//自定议协议
		{
			 	ytd1363data *cid4141=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*9);
		
				if(cid4141!=NULL)
				{  
                 

	 
									SetYDT1363(cid4141,TYPE_ONEBYTE,&dataflag ,1);//dataflag
								  SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat ,1);//模块电压
								  SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cid4141[4] ,(u8)ModuleOnlineMessage[2]);//模块数据扩展
					
					
					
								 END_SET_YDT1363
								 /////////////模块数据扩展项/////////////
									SetYDT1363(NULL,TYPE_FOURBYTE_L,pfdat ,1);//模块电流
									SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,2);//自定数
									SetYDT1363(NULL,TYPE_FOURBYTE_L,&pfdat[ModuleOnlineMessage[2]] ,1);//模块温度
					        SetYDT1363(NULL,TYPE_FOURBYTE_L,&pfdat[2*ModuleOnlineMessage[2]] ,1);//输入电压
									END_SET_YDT1363//结束标志，用以计算长度
					
											

					
				 
				}
			 pdat=Getdata(cid4141,0,NULL,NULL);
				
			 vPortFree(cid4141);	
			 vPortFree(pfdat);
			 //vPortFree(pfdat2);
			cid4141=NULL;	
			
			
			
			
		}			
		}
		
		
		if(cmd[0]==0x42)
		{
			
			   float fdat[12];
			   	u8 len=27;
			   u8 command_groud=0;
			   AsciitoHex(&command_groud,&predat[0]);
			
			     if(command_groud==0xff)
			       len=len+1;
			

			   ytd1363data * cid4241=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*len);	
				 if(cid4241!=NULL)
				 {
					     fdat[0]=((float)(*((s16 *)&gpSysData[DCVOLTAGE])))/100;
					     fdat[1]=((float)(*((s16 *)&gpSysData[USER_CURR])))/10; 
					     fdat[2]=((float)(*((s16 *)&gpSysData[TOTAL_BATTI])))/10;
					     fdat[3]=((float)(*((s16 *)&gpSysData[DCVOLTAGE])))/100;
					     fdat[4]=60*(float)(*(u16*)&gpSysData[BATT_SOC])/10000*gSetBattC/fdat[1];
					 if(fdat[4]>1440)fdat[4]=1440;
					     fdat[5]=((float)(*(u16*)&gpSysData[BATT_SOC]))/10000*gSetBattC;
					     fdat[6]=((float)*((s16 *)(&gpSysData[ENV_TEMP])))/100;
					     fdat[8]=gpEnergy_100Wh[0]/10;//用户1电能
					     fdat[7]=(float)1;
					     fdat[9]=(float)2;
					     fdat[10]=((float)(*((s16 *)&gpSysData[LOADCURR])))/10;
					     fdat[11]=gpEnergy_100Wh[1]/10;//用户1电能
					  		
		     
		 
         float fuserI[2];


			          fuserI[0]=((float)gDCdistribution.pst_I[0])/10;
			          fuserI[1]=((float)gDCdistribution.pst_I[1])/10;
								
//			    fuserI[2]=0;
//			    fuserI[3]=0;
					 
					 
					 SetYDT1363(cid4241,TYPE_ONEBYTE,&dataflag ,1);//dataflag
					  if(command_groud==0xff)
					 SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//直流瓶数
					 
					 SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[0] ,1);//电压
					 SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[1],1);//输出电流
					 SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//电池电流数
					 SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[2] ,1);//电池电流
					 SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,2);//负载电流数
					 SetYDT1363(NULL,TYPE_FOURBYTE_L,&fuserI[0],1);//分路电流
					 SetYDT1363(NULL,TYPE_FOURBYTE_L,&fuserI[1],1);//分路电流
//					 SetYDT1363(NULL,TYPE_FOURBYTE_L,&fuserI[2],1);//分路电流	
//					 SetYDT1363(NULL,TYPE_FOURBYTE_L,&fuserI[3],1);//分路电流
						
						
						
					 SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,15);//铁塔定定 5
					 SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[3] ,1);//电池电压
					 SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[4] ,1);//后备时间 分钟
					 SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[5] ,1);//电池余量 
					 SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[7] ,1);//电池温度数				 
					 SetYDT1363(NULL,TYPE_FOURBYTE_L,& fdat[6],1);//电池温度
				
					 SetYDT1363(NULL,TYPE_FOURBYTE_L, &fdat[9] ,1);//分路数
					 SetYDT1363(NULL,TYPE_FOURBYTE_L, &fdat[8],1);//用户1电能
					 SetYDT1363(NULL,TYPE_FOURBYTE_L, &fdat[11],1);//用户2电能
					 SetYDT1363(NULL,TYPE_FOURBYTE_L, &fdat[10],1);//模块总电流
					 SetYDT1363(NULL,TYPE_FOURBYTE_L, NULL,0x81);//光伏总电流
					 SetYDT1363(NULL,TYPE_FOURBYTE_L, NULL,0x81);//风机总电流
					 SetYDT1363(NULL,TYPE_FOURBYTE_L, NULL,0x81);//燃料电池电流
					 SetYDT1363(NULL,TYPE_FOURBYTE_L, NULL,0x81);//光伏电能
					 SetYDT1363(NULL,TYPE_FOURBYTE_L, NULL,0x81);//风机发电量
					 SetYDT1363(NULL,TYPE_FOURBYTE_L, NULL,0x81);//燃料电池发电量
		      	END_SET_YDT1363//结束标志，用以计算长度 

					
				 }
         pdat=Getdata(cid4241,0,NULL,NULL);	
         vPortFree(cid4241);			
				 cid4241=NULL;
			 
		}
		if(cmd[0]==0xE2)
		{
			/*
         		u16* usrI1=(u16 *)gpDCdistribution->GetDataAddr(USERCURRENT1);
		      
       
					memset(tenantcount,0,10);
		
			   for(u8 i=0;i<10;i++)//统计每个租户的个数
				 {
					 if(tenant[i]>0)
					 tenantcount[tenant[i]-1]++;
				 }
				 u8 tenantCount=0;
				 
				 for(u8 i=0;i<10;i++)//统计不同租户个数
				 {
					   if (tenantcount[i]>0)
						 {
							 tenantCount++;
							
						 }
							 
				 }
				 
				  float *puserI=NULL,*penergy=NULL;
				  puserI=(float *)pvPortMalloc(sizeof(float)*tenantCount);
				  if ( puserI==NULL) return NULL;
				  memset((u8 *)puserI,0,tenantCount*4);
				 
				  penergy=(float *)pvPortMalloc(sizeof(float)*tenantCount);
				  if ( penergy==NULL) return NULL;
				  memset((u8 *)penergy,0,tenantCount*4);
				 
				  u8 *prek=(u8 *)pvPortMalloc(sizeof(u8 )*tenantCount);
				  if ( prek==NULL) return NULL;
				  memset((u8 *)prek,0,tenantCount);
				 
				 u8 kout=0;
				 u8 i=1;
				 u8 n=1;
				for(u8 k=0;k<tenantCount;k++)
				 {
						for(i=n;i<=10;i++)
					 {
						 
							for(u8 j=0;j<10;j++)
						 {
									if(i==tenant[j])
									{
										prek[k]=i;
										kout=1;
										break;
									}
									
									
						 }
						 if(kout==1) 
						 {  
							 n=i+1;
							 break;
						 }
						 
					 }
					 kout=0;
					
			 }
				 
			 
			 for(u8 i=0;i<tenantCount;i++)
			 {
				 for(u8 j=0;j<10;j++)
				 {
					 if(prek[i]==tenant[j])
					 {
						 puserI[i]+=((float)usrI1[j])/10;
						 penergy[i]+=(float)gpEnergy_100Wh[j]/10;
					 }
				 }
			 }
				  
				 
				 */
				 
				 float puserI[2]={10,10};//,0,0};
				 puserI[0]=((float)gDCdistribution.pst_I[0])/10;
				 puserI[1]=((float)gDCdistribution.pst_I[1])/10;
				 float penergy[2]={100,100};//,0,0};
			     penergy[0]=(float)gpEnergy_100Wh[0]/10;
				   penergy[1]=(float)gpEnergy_100Wh[1]/10;
			
			u8 command_groud=0;
			AsciitoHex(&command_groud,&predat[0]);
			 ytd1363data * cidE241;
			 
			// if(predat!=NULL){//铁塔协议
				if(isTieta==1){//铁塔协议 
			  if(command_groud==0xff)
				{
							 cidE241=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*8);	
						 if(cidE241!=NULL) 
						{
							
									SetYDT1363(cidE241,TYPE_ONEBYTE,&dataflag ,1);//dataflag
									SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cidE241[3] ,2);//模块数据扩展
									END_SET_YDT1363//结束标志，用以计算长度
							
									SetYDT1363(NULL,TYPE_FOURBYTE_L,puserI ,1);//模块数据扩展
									SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//铁塔定义数
									SetYDT1363(NULL,TYPE_FOURBYTE_L,penergy ,1);//模块数据扩展
									SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,0);//厂家定义数
									END_SET_YDT1363//结束标志，用以计算长度
							
							pdat=Getdata(cidE241,0,NULL,NULL);
							
						}
					
			  }
				else
				{ // u16 tmpI=0;
//					 u32 tmpE=0;
					
					
					   float fuserI[2]={10,10};//,10,10};

			     fuserI[0]=((float)gDCdistribution.pst_I[0])/10;
			     fuserI[1]=((float)gDCdistribution.pst_I[1])/10;

			
			     
			

			

           float fenergy[2];
          fenergy[0]=(float)gpEnergy_100Wh[0]/10;	 
					fenergy[1]=(float)gpEnergy_100Wh[1]/10;


					
					
       /*
           for(u8 i=0;i<10;i++)
					{
							if(command_groud==tenant[i])//找到对应租户
							{
								tmpI+=fuserI[i];//统计对应租户总电流
								tmpE+=fenergy[0];//统计对应租户总电量
							}
								
					}
					
      */



					
					   cidE241=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*6);
					    
            if(cidE241!=NULL) 
						{		if((command_groud<3)&&command_groud>0)	
								{	
								  SetYDT1363(cidE241,TYPE_ONEBYTE,&dataflag ,1);//dataflag	
					        SetYDT1363(NULL,TYPE_FOURBYTE_L,&fuserI ,1);//模块数据扩展
									SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//铁塔定义数
									SetYDT1363(NULL,TYPE_FOURBYTE_L,&fenergy ,1);//模块数据扩展
									SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,0);//厂家定义数
									END_SET_YDT1363//结束标志，用以计算长度
									
									pdat=Getdata(cidE241,0,NULL,NULL);
								}
						}
				}
		  	}
			 else//自定义协议
			 {
				      cidE241=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*8);
				      	 if(cidE241!=NULL) 
						{
							
									SetYDT1363(cidE241,TYPE_ONEBYTE,&dataflag ,1);//dataflag
									SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cidE241[3] ,2);//模块数据扩展
									END_SET_YDT1363//结束标志，用以计算长度
							
									SetYDT1363(NULL,TYPE_FOURBYTE_L,puserI ,1);//模块数据扩展
									SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//铁塔定义数
									SetYDT1363(NULL,TYPE_FOURBYTE_L,penergy ,1);//模块数据扩展
									//SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,0);//厂家定义数
									END_SET_YDT1363//结束标志，用以计算长度
							
							pdat=Getdata(cidE241,0,NULL,NULL);
							
						}
			 }



//   				vPortFree(prek);
//				   vPortFree(puserI);
//				   vPortFree(penergy);
					 vPortFree(cidE241);
					 cidE241=NULL;
			
			
		}
		if(cmd[0]==0x43)
		{
				
			
			
 			     
			  
			  u16 *outputV=(u16 *)pModuledata->GetDataAddr(VOLTAGE);
			  u16 *moduleCurr=(u16 *)pModuledata->GetDataAddr(CURRENT);
        u16 *moduleTemp=((u16 *)pModuledata->GetDataAddr(TEMP));
			  u16 *moduleAC=((u16 *)pModuledata->GetDataAddr(VOLTAGE_AC));
			 u8  *moduletype=((u8*)pModuledata->GetDataAddr(MODULETYPE));
			
			  float *pfdat= (float *)pvPortMalloc(sizeof(u32)*ModuleOnlineMessage[2]*4);  
				   
			  
				 
			
		
			       for(u8 i=0;i<ModuleOnlineMessage[2];i++)
									{
										if(moduletype[i]==DCDC)
										{
										  pfdat[i]=((float)outputV[i])/100;
										  pfdat[ModuleOnlineMessage[2]+i]=((float)moduleCurr[i])/100;
											pfdat[2*ModuleOnlineMessage[2]+i]=((float)moduleTemp[i])/100;
											pfdat[3*ModuleOnlineMessage[2]+i]=((float)moduleAC[i])/100;
										}
										else
										{
											pfdat[i]=0;
										  pfdat[ModuleOnlineMessage[2]+i]=0;
											pfdat[2*ModuleOnlineMessage[2]+i]=0;
											pfdat[3*ModuleOnlineMessage[2]+i]=0;
										}
									}

			
			//if(predat!=NULL){//铁塔协议
					if(isTieta==1){//铁塔协议 					
			    ytd1363data *	cid4341	=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*8);	
						 if(cid4341!=NULL)	
						 {		

								SetYDT1363(cid4341,TYPE_ONEBYTE,&dataflag ,1);//dataflag
								SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cid4341[3],(u8)ModuleOnlineMessage[2]);//光伏模块数据扩展
								END_SET_YDT1363//结束标志，用以计算长度
								
								///////////////光伏扩展项///////////////
								SetYDT1363(NULL,TYPE_FOURBYTE_L,pfdat ,1);//光伏电压 
								SetYDT1363(NULL,TYPE_FOURBYTE_L,&pfdat[ModuleOnlineMessage[2]] ,1);//光伏电流 
								SetYDT1363(NULL,TYPE_ONEBYTE,NULL,0);//自定数 p=1
							  SetYDT1363(NULL,TYPE_ONEBYTE,NULL,0);//自定数 p=1
								END_SET_YDT1363//结束标志，用以计算长度
						 }
								pdat=Getdata(cid4341,0,NULL,NULL);
								vPortFree(cid4341);
								cid4341=NULL;
							 vPortFree(pfdat);
							 				 
							
					 }
			else
			{
				      ytd1363data *	cid4341	=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*9);	
						 if(cid4341!=NULL)	
						 {		

								SetYDT1363(cid4341,TYPE_ONEBYTE,&dataflag ,1);//dataflag
								SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cid4341[3],(u8)ModuleOnlineMessage[2]);//光伏模块数据扩展
								END_SET_YDT1363//结束标志，用以计算长度
								
								///////////////光伏扩展项///////////////
								SetYDT1363(NULL,TYPE_FOURBYTE_L,pfdat ,1);//光伏电压 
								SetYDT1363(NULL,TYPE_FOURBYTE_L,&pfdat[ModuleOnlineMessage[2]] ,1);//光伏电流 
							  SetYDT1363(NULL,TYPE_ONEBYTE,NULL,2);//自定数 p=1
							  SetYDT1363(NULL,TYPE_FOURBYTE_L,&pfdat[2*ModuleOnlineMessage[2]] ,1);//温度
								SetYDT1363(NULL,TYPE_FOURBYTE_L,&pfdat[3*ModuleOnlineMessage[2]] ,1);//输入电压 
								END_SET_YDT1363//结束标志，用以计算长度
						 }
								pdat=Getdata(cid4341,0,NULL,NULL);
								vPortFree(cid4341);
								cid4341=NULL;
							 vPortFree(pfdat);
							
			}
		}
	
		

	  if(cmd[0]==0xE1)
		{
				ytd1363data *cidE141=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*14);
			 
				if(cidE141!=NULL)
				{ 
					  float fdat[12];
					
					  fdat[0]=(float)(*((s16 *)&gpSysData[ENV_TEMP]))/100;
					  fdat[1]=(float)(*((s16 *)&gpSysData[HUMIDITY]));
            fdat[2]=(float)pModule->m_smrCount* gMaxModuleCurr/10;
					  fdat[3]=(float)pModule->m_scrCount* gMaxModuleCurr/10;
					  fdat[4]=(float)gSetBattC;
					  fdat[5]=(float)(*((s16 *)&gpSysData[BATT_SOC]))/100;
					  fdat[6]=100;
					  fdat[8]=10;
					  fdat[9]=24;
					  fdat[10]=0;
					  fdat[11]=0;
					  SetYDT1363(cidE141,TYPE_ONEBYTE,&dataflag ,1);//dataflag
					  SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[0] ,1);//环境温度数	
					  SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[1] ,1);//相对湿度温度数	
					  SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[2] ,1);//整流模块总容量	
					  SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[3] ,1);//光伏模块总容量	
					  SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[4] ,1);//电池总容量	
					  SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[5] ,1);//电池 SOC	
					  SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[6] ,1);//电池 SOH	
					
					  SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[8] ,1);//市电连续供电时间
					  SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[9] ,1);//油机连续供电时间
					  SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[10] ,1);//油机连续供电时间
					  SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[11] ,1);//光伏连续供电时间
					 END_SET_YDT1363//结束标志，用以计算长度 
					  
				}
				 pdat=Getdata(cidE141,0,NULL,NULL);	
         vPortFree(cidE141);			
				 cidE141=NULL;
			 
		}
	
	}
	
	else if(cmd[1]==0x43)//	获取开关输入状态
	{
		if(cmd[0]==0x40)
		{   
			
         u8 len=7;
			   u8 command_groud=0;
			  // u8 mod=2;
         u8 onoffstatus = 0;
			   AsciitoHex(&command_groud,&predat[0]);
			
			     if(command_groud==0xff)
			       len=len+1;
			
				ytd1363data * cid4043=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*len);	
				if(cid4043!=NULL)
				{
					
						SetYDT1363(cid4043,TYPE_ONEBYTE,&dataflag ,1);
				     if(command_groud==0xff)
					  SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//交流瓶数
					  SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//交流开关数量
					  SetYDT1363(NULL,TYPE_ONEBYTE,&onoffstatus ,1);//开关状态
						SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//自定a
						SetYDT1363(NULL,TYPE_ONEBYTE,&mod ,1);
					  SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,0);//设置A协议厂家自定数据B
						END_SET_YDT1363//结束标志，用以计算长度
					
				}
			
			pdat=Getdata(cid4043,0,NULL,NULL);
			 vPortFree(cid4043);
       cid4043=NULL;				
		
		}
		else if(cmd[0]==0x41)
		{  
			
//			  u8 len=9;
//			  if((cmd[2]==0x10)&&(predat!=NULL))//请求协议版本为10时增加一行数据
//			   {
//					 len=len+1;
//				 }
			
			       
				ytd1363data * cid4143=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*9);
			   u8 * moduleOnoff=(u8 *)pModuledata->GetDataAddr(ONOFF);	
         u8 * modulelimitcurr=(u8 *)pModuledata->GetDataAddr(LIMIT_CURR_STATUS);	
				 u8 * moduleph =(u8 *)pModuledata->GetDataAddr(PHASEPOSITION);
				 
				   u8 modulecount=0;
			     u8  *moduletype=((u8*)pModuledata->GetDataAddr(MODULETYPE));
			
			  for(u8 i=0;i<ModuleOnlineMessage[2];i++)
			{
				    if(moduletype[i]==ACDC)
						{
							
							moduledatatmp3[i]=moduleOnoff[i];
							moduledatatmp4[i]=modulelimitcurr[i];
							//if(moduleph[i]==0)moduleph[i]=3;
							moduledatatmp5[i]=moduleph[i]%3;
							if(moduledatatmp5[i]==0)moduledatatmp5[i]=3;
							 WorkingStatus[i]=gcourrentWorkStatus; 
							modulecount++;
						}
						else
						{
							moduledatatmp3[i]=0;
							moduledatatmp4[i]=1;
							moduledatatmp5[i]=0;
							WorkingStatus[i]=0; 
						}
						
						
			}
				 
				 
			
				if(cid4143!=NULL)
				{
					     					
					
								SetYDT1363(cid4143,TYPE_ONEBYTE,&dataflag ,1);//dataflag
								SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cid4143[3],ModuleOnlineMessage[2]);//模块状态扩展
								END_SET_YDT1363
								////////状态扩展项///////
								SetYDT1363(NULL,TYPE_ONEBYTE,moduledatatmp3 ,1);//开机
								SetYDT1363(NULL,TYPE_ONEBYTE,moduledatatmp4 ,1);//限流
								SetYDT1363(NULL,TYPE_ONEBYTE,&WorkingStatus ,1);//充电
					
								
					     
					     if((cmd[2]==0x10)&&(predat!=NULL))//铁塔协议
							 {
								 SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,0);//自定数
								 SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,0);//设置A协议厂家自定数据B
							 }
							 else//自定义协议
							 {
								  SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//自定数
								  SetYDT1363(NULL,TYPE_ONEBYTE,moduledatatmp5 ,1);//相位
							 }
					
								END_SET_YDT1363//结束标志，用以计算长度
					
				}
			 pdat=Getdata(cid4143,0,NULL,NULL);
			vPortFree(cid4143);	
      cid4143=NULL;				
			
		}
		else if(cmd[0]==0x42)
		{ 
			
		  	ytd1363data * cid4243	=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*6);	
			
			   u8 shavestatus=0;
				 

	

			      if(gWorkShiftMode==1)
			      {
			         if(ACRunMode==RUNNULL)
							 {
								 shavestatus=0x00;
							 }
							 else  if(ACRunMode==TroughMode)//谷
							 {
								 shavestatus=0x01;
							 }
							 else if(ACRunMode==NormalMode)
							 {
								 shavestatus=0x02;
							 }
							 else if(ACRunMode==PeakMode)
							 {
								 shavestatus=0x03;
							 }
							 
							 else if(ACRunMode==SpikeMode)
							 {
								 shavestatus=0x04;
							 }
						 }
							
							
							
				
			
			 if(cid4243!=NULL)
			 {			 
						SetYDT1363(cid4243,TYPE_ONEBYTE,&dataflag ,1);//dataflag
						SetYDT1363(NULL,TYPE_ONEBYTE,&gcourrentWorkStatus ,1);//充电状态
						SetYDT1363(NULL,TYPE_ONEBYTE,&gSleepOnoff ,1);//节能状态
						SetYDT1363(NULL,TYPE_ONEBYTE,&gPeakShaveOnoff ,1);//削峰状态
				    SetYDT1363(NULL,TYPE_ONEBYTE,&shavestatus ,1);//削峰状态
						END_SET_YDT1363//结束标志，用以计算长度
			 }
		  pdat=Getdata(cid4243,0,NULL,NULL);
			 vPortFree(cid4243);	
			 cid4243=NULL;
    
			
		}
		else if(cmd[0]==0x43)
		{
			ytd1363data *	cid4343;
			
				
			   u8 * moduleOnoff=(u8 *)pModuledata->GetDataAddr(ONOFF);	
			   u8 * moduleAlarm=(u8 *)pModuledata->GetDataAddr(WRANNING);	
         u8 * modulelimitcurr=(u8 *)pModuledata->GetDataAddr(LIMIT_CURR_STATUS);	
				 
				  
			     u8  *moduletype=((u8*)pModuledata->GetDataAddr(MODULETYPE));
			
			  for(u8 i=0;i<ModuleOnlineMessage[2];i++)
			{
				    if(moduletype[i]==DCDC)
						{
							
							moduledatatmp3[i]=moduleOnoff[i];
							moduledatatmp4[i]=moduleAlarm[i];
							//modulecount++;
						}
						else
						{
							moduledatatmp3[i]=1;
							moduledatatmp4[i]=0;
						}
						
						
			}
			
			
			
			 if((cmd[2]==0x10)&&(predat!=NULL))//A协议
			 {
				 cid4343=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*8);	 
				 if(cid4343!=NULL)
				 {
						SetYDT1363(cid4343,TYPE_ONEBYTE,&dataflag ,1);//dataflag
						SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cid4343[3],ModuleOnlineMessage[2]);//光伏模块状态数据扩展
						 END_SET_YDT1363//结束标志，用以计算长度
					     
					    SetYDT1363(NULL,TYPE_ONEBYTE,moduledatatmp4 ,1);//工作状态
							SetYDT1363(NULL,TYPE_ONEBYTE,moduledatatmp3 ,1);//开关机状态
							SetYDT1363(NULL,TYPE_ONEBYTE,NULL,0);//铁塔自定数 p=0
					    SetYDT1363(NULL,TYPE_ONEBYTE,NULL,0);//厂家自定数 p=0
							END_SET_YDT1363//结束标志，用以计算长度
			   }
			 }
			 else
			 {
				cid4343=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*6);	 
				 if(cid4343!=NULL)
				 {
						SetYDT1363(cid4343,TYPE_ONEBYTE,&dataflag ,1);//dataflag
						SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cid4343[3],ModuleOnlineMessage[2]);//光伏模块状态数据扩展
						 END_SET_YDT1363//结束标志，用以计算长度
					 
							SetYDT1363(NULL,TYPE_ONEBYTE,moduledatatmp3 ,1);//开关机状态
							SetYDT1363(NULL,TYPE_ONEBYTE,NULL,0);//自定数 p=0
							END_SET_YDT1363//结束标志，用以计算长度
				 }
			  }
				 
				 
			pdat=Getdata(cid4343,0,NULL,NULL);
			 vPortFree(cid4343);	
       cid4343=NULL;				 
		
		}
		else if(cmd[0]==0x44)
		{
		}
		else if(cmd[0]==0x4A)
		{
				ytd1363data * cid4a43=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*5);	 
				 if(cid4a43!=NULL)
				 {
							SetYDT1363(cid4a43,TYPE_ONEBYTE,&dataflag ,1);//dataflag
							//SetYDT1363(NULL,TYPE_CIRCLE_ONEBETY|TYPE_THREEBIT,&battStatus ,2);//电池组状态
					    SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);
					    SetYDT1363(NULL,TYPE_ONEBYTE,&pMonitor->m_workStatusModeFlag ,1);
							SetYDT1363(NULL,TYPE_ONEBYTE,NULL,0);//自定数 p=0
							 END_SET_YDT1363//结束标志，用以计算长度
				 }
			pdat=Getdata(cid4a43,0,NULL,NULL);
			 vPortFree(cid4a43);
				cid4a43=NULL; 
		}
		
	  else if(cmd[0]==0xE1)
		{
			  	ytd1363data * cidE143=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*3);	 
			    if(cidE143!=NULL)
				 {
					 	SetYDT1363(cidE143,TYPE_ONEBYTE,&dataflag ,1);//dataflag
					  SetYDT1363(NULL,TYPE_ONEBYTE, NULL ,0);//下电
					  END_SET_YDT1363//结束标志，用以计算长度		
				 }
			pdat=Getdata(cidE143,0,NULL,NULL);
			 vPortFree(cidE143);
				cidE143=NULL; 
		}
		else if(cmd[0]==0xE2)
		{
			  // u8 tmptest[4]={0,0,0,0};
			/*	 
				 	memset(tenantcount,0,10);
		
			   for(u8 i=0;i<10;i++)//统计每个租户的个数
				 {
					 if(tenant[i]>0)
					 tenantcount[tenant[i]-1]++;
				 }
				 u8 tenantCount=0;
				 
				 for(u8 i=0;i<10;i++)//统计不同租户个数
				 {
					   if (tenantcount[i]>0)
						 {
							 tenantCount++;
							
						 }
							 
				 }
				 */
				 
			 u8* pDC8data=gDCdistribution.pst_status;
			
			  u8 puserd[2]={0,0};//,0,0};
			 // u8 puserf[4]={0,0};//,0,0};
				
				
				for(u8 i=0;i<2;i++)
				{
					if((pDC8data[i]&0x07)!=0)
								 {
										puserd[i]=0x80;
								 }
								 
//									if((pDC8data[i]&0x80)==0x80)
//								 {
//										puserf[i]=0x03;
//								 }
				}
				 
				 
				 
				 
				 
			  	ytd1363data * cidE243=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*5);	 
			    if(cidE243!=NULL)
				 {
					 	SetYDT1363(cidE243,TYPE_ONEBYTE,&dataflag ,1);//dataflag
					  SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cidE243[3] ,2);//模块数据扩展 用户数
					 	END_SET_YDT1363//结束标志，用以计算长度		
					  SetYDT1363(NULL,TYPE_ONEBYTE, puserd ,1);//下电
					  END_SET_YDT1363//结束标志，用以计算长度		
				 }
				 
			 pdat=Getdata(cidE243,0,NULL,NULL);
			 vPortFree(cidE243);
				cidE243=NULL;  
				 
		}
	
	}
	else if(cmd[1]==0x44)	// 获取告警状态
	{
		if(cmd[0]==0x40)
		{
			 u8 len=20;
			 u8 command_groud=0;
			AsciitoHex(&command_groud,&predat[0]);
			
			  if(command_groud==0xff)
			   len=len+1;
			
				
				 if((gWarnbit&0x00100000)!=0)//防雷
					 {
						 acAlarmV[5]=0xE1;
					 }
					 else
					 {
						  acAlarmV[5]=0;
					 }	
			
			
				ytd1363data * cid4044=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*len);	
				if(cid4044!=NULL)
				{
					SetYDT1363(cid4044,1,&dataflag ,1);
					if(command_groud==0xff)
					  SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);
					SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);
					SetYDT1363(NULL,TYPE_ONEBYTE,&acAlarmV[0] ,1);//a
					if(gSinglePhase==0)
					{
						SetYDT1363(NULL,TYPE_ONEBYTE,&acAlarmV[1] ,1);//b
						SetYDT1363(NULL,TYPE_ONEBYTE,&acAlarmV[2] ,1);//c
					}
					else
					{
						SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,0x81);//b
						SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,0x81);//c
					}
					SetYDT1363(NULL,TYPE_ONEBYTE,&acAlarmV[3] ,1);//f
					SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//交流熔丝数
					SetYDT1363(NULL,TYPE_ONEBYTE,&acAlarmV[4] ,1);//交流熔丝
					SetYDT1363(NULL,TYPE_ONEBYTE,&acAlarmV[5] ,1);//spd
					
					SetYDT1363(NULL,1,NULL ,3);//p
				  SetYDT1363(NULL,TYPE_ONEBYTE,&acAlarmV[6] ,1);//交流主开关
					SetYDT1363(NULL,TYPE_ONEBYTE,&acAlarmV[7] ,1);//交流停电
					SetYDT1363(NULL,1,NULL ,0);//
					SetYDT1363(NULL,1,NULL ,0);//
					SetYDT1363(NULL,1,NULL ,0);//
					SetYDT1363(NULL,1,NULL ,0);//
	
					
					
					
					
					 END_SET_YDT1363//结束标志，用以计算长度
				}
			
		     pdat=Getdata(cid4044,0,NULL,NULL);
				 vPortFree(cid4044);
         cid4044=NULL;				
		
		}
		else if(cmd[0]==0x41)
		{
			  u8 * moduleAlarm=(u8 *)pModuledata->GetDataAddr(WRANNING);	 
			  u8  *moduletype=((u8*)pModuledata->GetDataAddr(MODULETYPE));
			  u8 i;
			
			
				ytd1363data *  cid4144=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*8);
       
			  u8 comModuleFault[30];
			   for(i=0;i<30;i++)
			   comModuleFault[i]=0;
			

					 for( i=0;i<ModuleOnlineMessage[2];i++)
					{    
			        
							
							
						if(moduletype[i]==ACDC)
					  {
							
							  moduledatatmp3[i]=moduleAlarm[i];
						 
						}
						else
						{
							moduledatatmp3[i]=0;
							
						}
							
						 if((((u32)1<<(i))&pcanruleln->m_ModuleAddrlistOK)==0)
							{
								comModuleFault[i]=1;
							}	
							
							
							
							
					}
						
	
			
			
			
			
				if(cid4144!=NULL)
				{
					SetYDT1363(cid4144,TYPE_ONEBYTE,&dataflag ,1);//dataflag
					SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cid4144[3],(u8)ModuleOnlineMessage[2]);//扩展模块告警
					END_SET_YDT1363
					/////////////模块告警扩展项//////////////
					SetYDT1363(NULL,TYPE_ONEBYTE,moduledatatmp3 ,1);//模块告警
					SetYDT1363(NULL,TYPE_ONEBYTE,NULL,1);//自定p=0
					SetYDT1363(NULL,TYPE_ONEBYTE,comModuleFault ,1);//模块通信故障
					
					
					   if((cmd[2]==0x10)&&(predat!=NULL))
							 {
								 SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,0);//设置A协议厂家自定数据B
							 }
					//SetYDT1363(NULL,TYPE_ONEBYTE,NULL,0);
					END_SET_YDT1363//结束标志，用以计算长度
					
				}
			 pdat=Getdata(cid4144,0,NULL,NULL);
			vPortFree(cid4144);
		  cid4144=NULL;
		
		}
		else if(cmd[0]==0x42)
		{
				ytd1363data * cid4244;	
			
			
			u8 battfuse=0;
			     if((gWarnbit&0x20000000)!=0)//电池熔丝
					 {
						 battfuse=0x03;
					 }
					 else
					 {
						  battfuse=0;
					 }
				
      u8 battdown=0;
			     if((gWarnbit&0x00000008)!=0)//电池下电
					 {
						 battdown=0x80;
					 }
					 else
					 {
						  battdown=0;
					 }					 
			u8 battTmp=0;
					   if((gWarnbit&0x01000000)!=0)//电池温度低
					 {
						 battTmp=0x1;
					 }
					 else if((gWarnbit&0x02000000)!=0)//电池温度高
					 {
						  battTmp=0x02;
					 }		
					 
					u8 *puserf=NULL;
					u8 *puserd=NULL;
				
				 
				  puserf=(u8 *)pvPortMalloc(sizeof(u8)*8);
				  if ( puserf==NULL) return NULL;
				  memset((u8 *)puserf,0,8);
					 puserd=&puserf[4];
			u8* pDC8data=gDCdistribution.pst_status;//(u8 *)gpDCdistribution->GetDataAddr(WRANNING);
			
			for(u8 i=0;i<2;i++)
			{

				  if((pDC8data[i]&0x80)!=0)
				 {
					  puserf[i]=0x03;
				 }
				 

				 puserd[i]=pDC8data[i]&0x07;
				 
				 
				 
			}	 
					 

			     if((cmd[2]==0x10)&&(predat!=NULL))//A协议
			 {
				 
				   
			  
			   	u8 len =17;
			   u8 command_groud=0;
			   AsciitoHex(&command_groud,&predat[0]);
			
			     if(command_groud==0xff)
			       len=len+1;
					 
				 
				 
				    cid4244	=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*len);	
				 
				    SetYDT1363(cid4244,TYPE_ONEBYTE,&dataflag ,1);//dataflag
					     if(command_groud==0xff)
			      SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);

						SetYDT1363(NULL,TYPE_ONEBYTE,&AlarmVolitage ,1);//电压告警
					  SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//电池熔丝数
						SetYDT1363(NULL,TYPE_ONEBYTE,&battfuse ,1);//电池熔丝警
					
							SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,2);//自定义数	 
							SetYDT1363(NULL,TYPE_ONEBYTE,&puserf[0] ,1);//回路开关（配电熔丝）
							SetYDT1363(NULL,TYPE_ONEBYTE,&puserf[1] ,1);//回路开关（配电熔丝） 
//							SetYDT1363(NULL,TYPE_ONEBYTE,&puserf[2] ,1);//回路开关（配电熔丝）  
//							SetYDT1363(NULL,TYPE_ONEBYTE,&puserf[3] ,1);//回路开关（配电熔丝）   
					 
						SetYDT1363(NULL,TYPE_ONEBYTE,&nomal ,1);//dataflag;//绝缘告警
						SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,3);//铁塔自定义字段数量a=1+1+m
						SetYDT1363(NULL,TYPE_ONEBYTE,&battdown ,1);//电池下电
				    SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//电池组数 m
				    SetYDT1363(NULL,TYPE_ONEBYTE,&battTmp ,1);//电池温度告警
				    SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,0);//厂家自定义
				     END_SET_YDT1363//结束标志，用以计算长度
			 }
			 else
			 {
			   cid4244	=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*20);	
				 if(cid4244!=NULL)
				 {
					 
						SetYDT1363(cid4244,TYPE_ONEBYTE,&dataflag ,1);//dataflag
						SetYDT1363(NULL,TYPE_ONEBYTE,&AlarmVolitage ,1);//电压告警
					  SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//dataflag
						SetYDT1363(NULL,TYPE_ONEBYTE,&battfuse ,1);//电池熔丝警
					    SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,2);//自定义数	 
							SetYDT1363(NULL,TYPE_ONEBYTE,&puserf[0] ,1);//回路开关（配电熔丝）
							SetYDT1363(NULL,TYPE_ONEBYTE,&puserf[1] ,1);//回路开关（配电熔丝） 
//							SetYDT1363(NULL,TYPE_ONEBYTE,&puserf[2] ,1);//回路开关（配电熔丝）  
//							SetYDT1363(NULL,TYPE_ONEBYTE,&puserf[3] ,1);//回路开关（配电熔丝）   
					 
					 
						SetYDT1363(NULL,TYPE_ONEBYTE,&nomal ,1);//dataflag;//绝缘告警
						SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,6);//自定义数
						SetYDT1363(NULL,TYPE_ONEBYTE,&battdown ,1);//电池切断
					  SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//电池温度数
					  SetYDT1363(NULL,TYPE_ONEBYTE,&galram ,1);//电池温度告警
						SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,2);//分路下电数
						SetYDT1363(NULL,TYPE_ONEBYTE,&puserd[0] ,1);//分路1下电
						SetYDT1363(NULL,TYPE_ONEBYTE,&puserd[1] ,1);//分路2下电
//						SetYDT1363(NULL,TYPE_ONEBYTE,&puserd[2] ,1);//分路3下电
//						SetYDT1363(NULL,TYPE_ONEBYTE,&puserd[3] ,1);//分路4下电
						 END_SET_YDT1363//结束标志，用以计算长度
				 }
			 }
				 
				 
				 
			 pdat=Getdata(cid4244,0,NULL,NULL);
			 
				 vPortFree(puserf);
       vPortFree(cid4244);				 
        cid4244=NULL;				 
		
						
		}
		else if(cmd[0]==0x43)
		{
			    	ytd1363data * cid4344=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*8);	 
			
			
			     u8 * moduleAlarm=(u8 *)pModuledata->GetDataAddr(WRANNING);	
       
			     u8  *moduletype=((u8*)pModuledata->GetDataAddr(MODULETYPE));
			
			      u8 comModuleFault[12];
			   for(u8 i=0;i<12;i++)
			   comModuleFault[i]=0;
			
			  for(u8 i=0;i<ModuleOnlineMessage[2];i++)
			{
				    if(moduletype[i]==DCDC)
						{						
							moduledatatmp3[i]=moduleAlarm[i];
						}
						else
						{
							moduledatatmp3[i]=0;
						
						}
						
						 if((((u32)1<<(i))&pcanruleln->m_ModuleAddrlistOK)==0)
						{
							comModuleFault[i]=1;
						}
						
						
			}
			
			
			
			
				 if(cid4344!=NULL)
				 {
						SetYDT1363(cid4344,TYPE_ONEBYTE,&dataflag ,1);//dataflag
						SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cid4344[3],ModuleOnlineMessage[2]);//光伏模块告警数据扩展
						 END_SET_YDT1363//结束标志，用以计算长度
					 
							SetYDT1363(NULL,TYPE_ONEBYTE,moduledatatmp3 ,1);
							SetYDT1363(NULL,TYPE_ONEBYTE,NULL,0);//自定数 p=0
					    SetYDT1363(NULL,TYPE_ONEBYTE,comModuleFault ,1);//模块通信故障
					
					
					     if((cmd[2]==0x10)&&(predat!=NULL))
							 {
								 SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,0);//设置A协议厂家自定数据B
							 }
							END_SET_YDT1363//结束标志，用以计算长度
				 }
			 pdat=Getdata(cid4344,0,NULL,NULL);
			 vPortFree(cid4344);	
				cid4344=NULL; 
			
		}
		else if(cmd[0]==0x44)
		{
		}
		else if(cmd[0]==0x4A)
		{
					ytd1363data * cid4a44=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*15);	
				if(cid4a44!=NULL)
				{
						SetYDT1363(cid4a44,TYPE_ONEBYTE,&dataflag ,1);//dataflag
						SetYDT1363(NULL,TYPE_ONEBYTE,&nomal ,1);//电池电压告警
						SetYDT1363(NULL,TYPE_ONEBYTE,&nomal ,1);//电池电流告警
						SetYDT1363(NULL,TYPE_ONEBYTE,&nomal ,1);//反接告警
						SetYDT1363(NULL,TYPE_ONEBYTE,&nomal ,1);//电池环境温度告警
						SetYDT1363(NULL,TYPE_ONEBYTE,&nomal ,1);//电池组温度告警
						SetYDT1363(NULL,TYPE_ONEBYTE,&nomal ,1);//PCB温度告警
						SetYDT1363(NULL,TYPE_ONEBYTE,&nomal ,1);//电量告警
						SetYDT1363(NULL,TYPE_ONEBYTE,&nomal ,1);//电池失效告警
						SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cid4a44[12] ,4);//电池单体扩展
						SetYDT1363(NULL,TYPE_ONEBYTE,battCellTAlarm ,4);//电池单体温度告警
						END_SET_YDT1363//结束标志，用以计算长度 
						
						//////////////////////电池单体扩展项/////////////////////////////
							SetYDT1363(NULL,TYPE_ONEBYTE,battCellVoltAlarm ,1);//电池单体电压告警
							SetYDT1363(NULL,TYPE_ONEBYTE,battCellFaultAlarm ,1);//电池单体失效告警
					    END_SET_YDT1363//结束标志，用以计算长度 
					
				}		
			pdat=Getdata(cid4a44,0,NULL,NULL);
				 vPortFree(cid4a44);	
				cid4a44=NULL;
		}
		else if(cmd[0]==0xE1)
		{  ytd1363data * cidE144=NULL;
//			if(predat!=NULL)
//			{//铁塔协议
				if(isTieta==1){//铁塔协议 
				 cidE144=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*5);	
			  u8 dat[8];
		
			  for(u8 i=0;i<8;i++)
			{
				 dat[i]=((((u8)(pgh52c0->m_di._diData))^0xff)>>i)&0x01;
			}
			
			
			
			  if(cidE144!=NULL)
				{
					SetYDT1363(cidE144,TYPE_ONEBYTE,&dataflag ,1);//dataflag
					SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cidE144[3] ,8);
					END_SET_YDT1363//结束标志，用以计算长度 
					SetYDT1363(NULL,TYPE_ONEBYTE,dat,1);//电池单体温度告警
					END_SET_YDT1363;
				}
			}
			else
			{
				  cidE144=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*7);	
				  u8 dat[8];
				 if((gWarnbit&0x01000000)!=0)//温度低
					 {
						 dat[0]=1;
					 }
					 else  if((gWarnbit&0x02000000)!=0)//温度高
					 {
						  dat[0]=0;
					 }	else{dat[0]=0;}	
				dat[1]=0;
					 if((gWarnbit&0x10000000)!=0)//门禁
					 {
						 dat[2]=1;
					 }
					 else
					 {
						  dat[2]=0;
					 }
					 
					 	 if((gWarnbit&0x08000000)!=0)//烟雾
					 {
						 dat[3]=1;
					 }
					 else
					 {
						  dat[3]=0;
					 }
					 
					  	 if((gWarnbit&0x04000000)!=0)//水浸
					 {
						 dat[4]=1;
					 }
					 else
					 {
						  dat[4]=0;
					 }
					 
					 
				
				 if(cidE144!=NULL)
				{
					SetYDT1363(cidE144,TYPE_ONEBYTE,&dataflag ,1);//dataflag
					SetYDT1363(NULL,TYPE_ONEBYTE,&dat[0] ,1);//环境温度告警
					SetYDT1363(NULL,TYPE_ONEBYTE,&dat[1] ,1);//相对湿度告警
					SetYDT1363(NULL,TYPE_ONEBYTE,&dat[2] ,1);//门禁告警
					SetYDT1363(NULL,TYPE_ONEBYTE,&dat[3] ,1);//烟雾告警
					SetYDT1363(NULL,TYPE_ONEBYTE,&dat[4] ,1);//水浸告警
					END_SET_YDT1363;
				}
			}
				
				pdat=Getdata(cidE144,0,NULL,NULL);
				 vPortFree(cidE144);	
				 cidE144=NULL;
		}
		else if(cmd[0]==0xE2)
		{   
			
 
			
			 u8* pDC8data=gDCdistribution.pst_status;
			
			  u8 puserd[2]={0,0};//,0,0};
			  u8 puserf[2]={0,0};//,0,0};
				
				
				for(u8 i=0;i<2;i++)
				{
					if((pDC8data[i]&0x07)!=0)
								 {
										puserd[i]=0x80;
								 }
								 
									if((pDC8data[i]&0x80)==0x80)
								 {
										puserf[i]=0x03;
								 }
				}
				
			
				u8 command_groud=0;
			  AsciitoHex(&command_groud,&predat[0]);
			 ytd1363data * cidE244;
				
			
				if(isTieta==1){//铁塔协议
			  if(command_groud==0xff)
				{
								cidE244=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*8);	
							 if(cidE244!=NULL) 
							{
										SetYDT1363(cidE244,TYPE_ONEBYTE,&dataflag ,1);//dataflag
										SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cidE244[3] ,2);//模块数据扩展 用户数
										END_SET_YDT1363//结束标志，用以计算长度							
										SetYDT1363(NULL,TYPE_ONEBYTE, puserd ,1);//下电
										SetYDT1363(NULL,TYPE_ONEBYTE, puserf ,1);//熔丝
								    SetYDT1363(NULL,TYPE_ONEBYTE, NULL ,0);//用户数
								    SetYDT1363(NULL,TYPE_ONEBYTE, NULL ,0);//用户数
										END_SET_YDT1363//结束标志，用以计算长度
								

								  pdat=Getdata(cidE244,0,NULL,NULL);
							}
				}
		
			 }
				else
				{
						cidE244=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*8);	
							 if(cidE244!=NULL) 
							{
										SetYDT1363(cidE244,TYPE_ONEBYTE,&dataflag ,1);//dataflag
										SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cidE244[3] ,2);//模块数据扩展 用户数
										END_SET_YDT1363//结束标志，用以计算长度							
										SetYDT1363(NULL,TYPE_ONEBYTE, puserd ,1);//下电
										SetYDT1363(NULL,TYPE_ONEBYTE, puserf ,1);//熔丝
								   SetYDT1363(NULL,TYPE_ONEBYTE, NULL ,0);//用户数
								   // SetYDT1363(NULL,TYPE_ONEBYTE, NULL ,0);//用户数
										END_SET_YDT1363//结束标志，用以计算长度
								

								  pdat=Getdata(cidE244,0,NULL,NULL);
							}
				}

			 vPortFree(cidE244);
			 cidE244=NULL;
			
			
		}
	}
	else if(cmd[1]==0x45)//遥控
	{
		
		
		 if(predat==NULL)//处理网页请求
		{
              
		   if(cmd[2]==0x1F)//转浮充
			 {
	         pMonitor->m_workMode=FLOAT_MOD;	
           //gworkStatus=FLOAT_MOD;				 
			 }
			 else if(cmd[2]==0x10)//转均充
			 {
				  pMonitor->m_workMode=EQUAL_MOD;	
				  //gworkStatus=EQUAL_MOD;
			 }
		   else if(cmd[2]==0x11)//转测试
       {
				 pMonitor->m_workMode=TEST_MOD;	
				// gworkStatus=TEST_MOD;
				 
			 }
			 else if(cmd[2]==0x20)//开机
			 {
				   //pmodule->SendData(cmd[3],0);
				 pcanruleln->SetModuleOnOff(cmd[3],0);
			 }
	     else if(cmd[2]==0x2F)//关机
			{
				   //pmodule->SendData(cmd[3],1);
				pcanruleln->SetModuleOnOff(cmd[3],1);
			}
		}
		else//非网页请求 
		{
			    u8 cmd_type,cmd_id;
			   AsciitoHex(&cmd_type,&predat[0]);
			   AsciitoHex(&cmd_id,&predat[2]);
			
			if(cmd[0]==0x41)//整流模块遥控
			{
				 if(cmd_type==0x10)//转均充
				 {
					 pMonitor->m_workMode=EQUAL_MOD;	
				 // gworkStatus=EQUAL_MOD;
				 }
				 else if(cmd_type==0x1F)//转浮充
				 {
					 pMonitor->m_workMode=FLOAT_MOD;	
				  //gworkStatus=FLOAT_MOD;
				 }
				  else if(cmd_type==0x11)//转测试
        {
				 pMonitor->m_workMode=TEST_MOD;	
				// gworkStatus=TEST_MOD;
				 
			  }
				else if(cmd_type==0x20)//开机
				{
					 //pmodule->SendData(cmd_id,0);
					 pcanruleln->SetModuleOnOff(cmd_id,0);
				}
				else if(cmd_type==0x2F)//关机
				{
				   //pmodule->SendData(cmd_id,1);
					  pcanruleln->SetModuleOnOff(cmd_id,1);
				}
				 
			}
			else if(cmd[0]==0x43)//光伏模块遥控
			{
				if(cmd_type==0x20)//开机
				{
					 //pmodule->SendData(cmd_id,0);
					pcanruleln->SetModuleOnOff(cmd_id,0);
				}
				else if(cmd_type==0x2F)//关机
				{
				   //pmodule->SendData(cmd_id,1);
					pcanruleln->SetModuleOnOff(cmd_id,1);
				}
				
			}
		}
		
	}
	else if(cmd[1]==0x46) // 获取系统参数(浮点数)
	{
		if(cmd[0]==0x40)
		{float fdat[6];
			ytd1363data * cid4046;
			
			       fdat[0]=((float)gInOverVLimit)/100;
			       fdat[1]=((float)gInOwrVLimit)/100;
			       fdat[2]=((float)gInOverILimit)/100;
			       fdat[3]=((float)gOverFLimit)/100;
			       fdat[4]=((float)gOwrFLimit)/100;
			       fdat[5]=(float)_NONE;
			
			
			
			
			    	cid4046=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*9);
            		if(cid4046!=NULL)	
								{
									  
									   SetYDT1363(cid4046,TYPE_FOURBYTE_L,&fdat[0],1);//交流电压上限
									   SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[1],1);//交流电压下限
									   SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[2],1);//交流电流上限
									   SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[3],1);//频率上限
									   SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[4],1);//频率下限
									   SetYDT1363(NULL   ,TYPE_ONEBYTE,NULL ,1);//自定义数
									   SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[5],1);//油机功率
									   SetYDT1363(NULL   ,TYPE_ONEBYTE,NULL ,0);//厂家自定义
									   END_SET_YDT1363//结束标志，用以计算长度
									
								}
								 pdat=Getdata(cid4046,0,NULL,NULL);
			           vPortFree(cid4046);
			           cid4046=NULL;
								
		}
		else if(cmd[0]==0x41)
		{  float fdat[6];
			
			
			
			
			   ytd1363data * cid4146=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*6); 
          if(cid4146!=NULL)
					{   
						fdat[0]=(float)gMaxModuleCurr/10;
						fdat[1]=gsleepLoadRate;
						fdat[2]=gsleepWakeupLoadRate;
						fdat[3]=47;
						fdat[4]=gsleepStartDelay;
						
						SetYDT1363(cid4146,TYPE_FOURBYTE_L,&fdat[0],1);//模块限流值
						SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[1],1);//进入休眠负载率
						SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[2],1);//退出休眠负载率
						SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[3],1);//退出休眠电压
						SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat[4],1);//休眠启动延迟
						 END_SET_YDT1363//结束标志，用以计算长度
						
					}	
          pdat=Getdata(cid4146,0,NULL,NULL);
			           vPortFree(cid4146);
			           cid4146=NULL;					
			
		}
    else	if(cmd[0]==0x42)
		{
			    float fdat[25];
			    fdat[0]=((float)gOutOverVLimit)/100;
			    fdat[1]=((float)gOutOwrVLimit)/100;
			    fdat[2]=(float)1;//电池组数
			    fdat[3]=(float)gSetBattC;//电池容量
			    fdat[4]=((float)gSetfloatV)/100;//浮充电压
			    fdat[5]=((float)gSetBattLimitPerC)/100;///电池充电限流系数
    	    fdat[6]=((float)ghtemp)/100;//电池高温阈值
			    fdat[7]=((float)(*(s16 *)(&gltemp)))/100;//电池低温阈值
			    fdat[8]=(float)gSleepOnoff;//节能
			    fdat[9]=(float)gsleepMinCount;//开机数目
			    fdat[10]=(float)gsleepTurnPeriod/24;//轮转周期 网页中以天以单位，所以除以1440
			    fdat[11]=(float)gsleepBattTestTime;//电池测试时间 
			    fdat[12]=(float)gbattDownMod;//下电模式
			   // fdat[12]=1;//下电模式
			   // fdat[13]=(float)1;//下电使能
			   if(gbattDownMod==0)
				 {
					 fdat[13]=(float)0;//下电使能
				 }
				 else
				 {
					  fdat[13]=(float)1;//下电使能
				 }
			    fdat[14]=(float)gdownV/100;//下电电压
			    fdat[15]=(float)gbattDownTime;//下电时间（分钟）
			    fdat[16]=(float)gAutoBootEnable;//周期均充使能
			    fdat[17]=(float)gSetequalV/100;//均充值
			    fdat[18]=((float)gAutoPeriod);//均充周期
			    fdat[19]=(float)gtestPeriodEnable;//周期测试使能
			    fdat[20]=(float)gtestV/100;//测试终止电压
				  fdat[21]=(float)gtestPeriod;//电池测试周期，单位为天
				  fdat[22]=(float)gtestTimeout;//测试终止时间页面以小时表示
			    fdat[23]=(float)0;
				  fdat[24]=(float)0;
				 
				 //gtestTimeout
			//gtestPeriod
			  	ytd1363data * cid4246=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*27);	
			     if(cid4246!=NULL)	
				{					
			    SetYDT1363(cid4246,TYPE_FOURBYTE_L,&fdat[0],1);//电压上限
			    SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[1],1);//电压下限
			    SetYDT1363(NULL   ,TYPE_ONEBYTE,NULL ,22);//自定义数
			    SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[2],1);//电池组数
			    SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[3],1);//电池容量1
//					 SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[23],1);//电池容量2
//					 SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[23],1);//电池容量3
//					 SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[23],1);//电池容量4
//					 SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[23],1);//电池容量5
//					 SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[23],1);//电池容量6
//					 SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[23],1);//电池容量7
//					 SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[23],1);//电池容量8
			    SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[4],1);//浮充电压
			    SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[5],1);///电池充电限流系数
			    SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[6],1);//电池高温阈值
			    SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[7],1);//电池低温阈值
			    SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[8],1);//节能
			    SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[9],1);//开机最小数目
			    SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[10],1);//轮转周期
			    SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[11],1);//电池测试时间
			    SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[12],1);//下电模式
			    SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[13],1);//下电使能
					SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[14],1);//下电电压
					SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[15],1);//下电时间（分钟）
					SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[16],1);//周期均充使能
					SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[17],1);//均充值电压
					SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[18],1);//均充周期
					SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[19],1);//周期测试使能
					SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[20],1);//测试终止电压
					SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[21],1);//电池测试周期
					SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[22],1);//测试终止时间
					SetYDT1363(NULL   ,TYPE_FOURBYTE_L,&fdat[24],1);//电池备电
					SetYDT1363(NULL   ,TYPE_ONEBYTE,NULL ,0);//自定义数
			    END_SET_YDT1363//结束标志，用以计算长度
				}
				 pdat=Getdata(cid4246,0,NULL,NULL);
			   vPortFree(cid4246);
			   cid4246=NULL;
			
		}
		else if(cmd[0]==0xE1)
		{
			
		}
		else if(cmd[0]==0xE2)
		{
			  	
			    u8 command_groud=0;
			    AsciitoHex(&command_groud,&predat[0]);
			    ytd1363data * cidE246;
			 
					 float ftmp=0; 
					 float fdat[2]={1,1};//,1,1};
					 float tdowntime[2]={10,10};//,10,10}; 
					 float tdownVolit[2]={46.5,46.5};//,46.5,46.5};
					 u16 _year[2]={2121,2121};//,2121,2121};
					 u8 _mon[2]={5,5};//,5,5};
					 u8 _day[2]={5,5};//,5,5};
					 u8 _h[2]={4,4};//,4,4};
					 u8 _m[2]={4,4};//,4,4};	
           u8 _s[2]={4,4};//,4,4};						 
					 
       	for(u8 i=0 ;i<2;i++)
					 {
						  
						 if((float)gDcParam0[i].st_downModle>0)
						 fdat[i]=(float)1;
						 else
							fdat[i]=(float)0; 
						 
						 
 						  tdownVolit[i]= (float)gDcParam0[i].st_LDVoltage/100;
						  tdowntime[i]= (float)gDcParam1[i].st_LDDelay/10;	 
					 }
					 
					 
					 cidE246=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*20);//29
	
					       
									
											 if(cidE246!=NULL)
											 {
														 
														
														 SetYDT1363(cidE246,TYPE_EXTERN|TYPE_ONEBYTE,&cidE246[2] ,2);//模块数据扩展 用户数
														 
														 END_SET_YDT1363//结束标志，用以计算长度
														 SetYDT1363(NULL,TYPE_FOURBYTE_L ,fdat,1);//一次下电使能
														 SetYDT1363(NULL,TYPE_FOURBYTE_L ,tdowntime,1);//一次下电时间
														 SetYDT1363(NULL,TYPE_FOURBYTE_L ,tdownVolit,1);//一次下电时间
														 SetYDT1363(NULL   ,TYPE_ONEBYTE,NULL ,2);//自定义数
												     SetYDT1363(NULL,TYPE_FOURBYTE_L ,&ftmp,1);
												     SetYDT1363(NULL   ,TYPE_TWOBYTE, (u8 *)&_year ,1);
														 SetYDT1363(NULL   ,TYPE_ONEBYTE, (u8 *)&_mon ,1);
														 SetYDT1363(NULL   ,TYPE_ONEBYTE, (u8 *)&_day ,1);

															 END_SET_YDT1363//结束标志，用以计算长度
															
											 }	
											 

						pdat=Getdata(cidE246,0,NULL,NULL);
			      vPortFree(cidE246);
			      cidE246=NULL;

		}
		
		
		
	}
	else if(cmd[1]==0x48)//参数设置 
	{
		
		
		
		
		if(cmd[0]==0x40)
		{
			 u32 cmd_dat;
			 u8 cmd_type;
			  
			if(predat!=NULL){//A协议  H52C0F
			   AsciitoHex(&cmd_type,&predat[0]);
			   cmd_dat=bswap_32(AsciitoHex32(&predat[2]));
			}
			else//网页
			{
				   cmd_type=cmd[2];
				   cmd_dat=*((u32 *)&cmd[3]);
			}

			

			  
			if(cmd_type==0x80)//交流电压高阀值
			{
				  gInOverVLimit=*((float*)&cmd_dat)*100;
				  pgh52c0->savePara(&gInOverVLimit);
				
			}
			else if(cmd_type==0x81)//交流电压低阀值
			{
				  gInOwrVLimit=*((float*)&cmd_dat)*100;
				  pgh52c0->savePara(&gInOwrVLimit);
			}
			else if(cmd_type==0x82)//交流电流高阀值
			{
				   gInOverILimit=*((float*)&cmd_dat)*100;
				   pgh52c0->savePara(&gInOverILimit);
			}
			else if(cmd_type==0x83)//交流频率高阀值
			{
				  gOverFLimit=*((float*)&cmd_dat)*100;
				  pgh52c0->savePara(&gOverFLimit);
			}
			else if(cmd_type==0x84)//交流频率低阀值
			{
				  gOwrFLimit=*((float*)&cmd_dat)*100;
				  pgh52c0->savePara(&gOwrFLimit);
			}
			else if(cmd_type==0xA0)
			{
			}
			
		}
		
	  else if(cmd[0]==0x41)
		{    
			   u32 cmd_dat;
			   u8 cmd_type;
				
			  if(predat!=NULL){//A协议,H52C0F

			   AsciitoHex(&cmd_type,&predat[0]);
			   cmd_dat=bswap_32(AsciitoHex32(&predat[2]));
			}
			else//网页
			{
				   cmd_type=cmd[2];
				   cmd_dat=*((u32 *)&cmd[3]);
			}
			
			   	if(cmd_type==0x80)//模块限流值
					{
									gMaxModuleCurr=*((float*)&cmd_dat)*10;
						       pgh52c0->savePara(&gMaxModuleCurr);
								   
					}
			   else if(cmd_type==0x81)//进入休眠负载率
					{
									gsleepLoadRate=*((float*)&cmd_dat);
								   pgh52c0->savePara(&gsleepLoadRate);
					}
			   else if(cmd_type==0x82)//退出休眠负载率
					{
									gsleepWakeupLoadRate=*((float*)&cmd_dat);
								  pgh52c0->savePara(&gsleepLoadRate);
					}
			   else if(cmd_type==0x83)//退出休眠电压
				 {
									
				 }
			   else if(cmd_type==0x84)//启动休眠延迟
				 {
									gsleepStartDelay=*((float*)&cmd_dat);
							
				 }
			
			
		}
		else if(cmd[0]==0x42)
		{
			 u32 cmd_dat;
			 u8 cmd_type;
			 //u8 ptypy=0;
			  
			if(predat!=NULL){//A协议,H52C0F 
			   AsciitoHex(&cmd_type,&predat[0]);
			   cmd_dat=bswap_32(AsciitoHex32(&predat[2]));
				 //ptypy=0;
			}
			else//网页
			{
				   cmd_type=cmd[2];
				   cmd_dat=*((u32 *)&cmd[3]);
				    //ptypy=1;
			}

			
			      	if(cmd_type==0x80)//直流电压高阀值
							{
									gOutOverVLimit=*((float*)&cmd_dat)*100;
								   pgh52c0->savePara(&gOutOverVLimit);
							}
							
							else if(cmd_type==0xA0)//电池组1容量
							{
									gSetBattC=*((float*)&cmd_dat);
								  pgh52c0->savePara(&gSetBattC);
								   pbattCap->Init();
							}
							
							
							
							else if(cmd_type==0x81)//直流电压低阀值
							{
									gOutOwrVLimit=*((float*)&cmd_dat)*100;
								   pgh52c0->savePara(&gOutOwrVLimit);
							}
							else if(cmd_type==0xA8)//浮充电压
							{
									gSetfloatV=*((float*)&cmd_dat)*100;
								  pgh52c0->savePara(&gSetfloatV);
							}
							else if(cmd_type==0xA9)//电池充电系数
							{
									gSetBattLimitPerC=*((float*)&cmd_dat)*100;
								  pgh52c0->savePara(&gSetBattLimitPerC);
								
							}
							else if(cmd_type==0xAA)//电流温度高
							{
									ghtemp=*((float*)&cmd_dat)*100;
								  pgh52c0->savePara(&ghtemp);
							}
							else if(cmd_type==0xAB)//电流温度低
							{
								  *((s16 *)&gltemp)=*((float*)&cmd_dat)*100;
								   pgh52c0->savePara(&gltemp);
							}
							else if(cmd_type==0xAE)//节能
							{
								  gSleepOnoff=(u8)(*((float*)&cmd_dat));
								 pgh52c0->savePara(&gSleepOnoff);
							}
							else if(cmd_type==0xAF)//最小开机数
							{
								  gsleepMinCount=(u8)(*((float*)&cmd_dat));
								  pgh52c0->savePara(&gsleepMinCount);
							}
							else if(cmd_type==0xB0)//轮换周期
							{
								
								 gsleepTurnPeriod=(*((float*)&cmd_dat))*24;						
								 pMonitor->m_sleepTurnPeriodCount=gsleepTurnPeriod*TURN_TIME;
								 pgh52c0->savePara(&gsleepTurnPeriod);
							}
			        else if(cmd_type==0xB1)//电池测试时长
							{
								 gsleepBattTestTime=(u16)(*((float*)&cmd_dat));
								  pgh52c0->savePara(&gsleepBattTestTime);
							}
							 else if(cmd_type==0xB2)//下电模式
							{
								gbattDownMod=(u8)(*((float*)&cmd_dat));
								 pgh52c0->savePara(&gbattDownMod);
							}
							else if(cmd_type==0xB3)//下电使能
							{

							}
							else if(cmd_type==0xB4)//下电电压
							{
								 gdownV=*((float*)&cmd_dat)*100;
								 pgh52c0->savePara(&gdownV);
							}
							else if(cmd_type==0xB5)//下电时间
							{
								 gbattDownTime=(u16)(*((float*)&cmd_dat));
								 pgh52c0->savePara(&gbattDownTime);
							}
							else if(cmd_type==0xB6)//周期均充使能
							{
								gAutoBootEnable=(u8)(*((float*)&cmd_dat));
								  pgh52c0->savePara(&gAutoBootEnable);
							}
							else if(cmd_type==0xB7)//均充电压
							{
								   gSetequalV=*((float*)&cmd_dat)*100;
								  pgh52c0->savePara(&gSetequalV);
							}
							else if(cmd_type==0xB8)//均充周期
							{
								 gAutoPeriod=*((float*)&cmd_dat);
								 pMonitor->m_Autobootcount=86400*gAutoPeriod;
								  pgh52c0->savePara(&gAutoPeriod);
								
							}
								else if(cmd_type==0xB9)//电池周期测试使能
							{
								  gtestPeriodEnable=(u8)(*((float*)&cmd_dat));
								   pgh52c0->savePara(&gtestPeriodEnable);
							}
								else if(cmd_type==0xBA)//测试终止电压
							{
								   gtestV=*((float*)&cmd_dat)*100;
								   pgh52c0->savePara(&gtestV);
							}
							
							else if(cmd_type==0xBB)//测试周期
							{    
								   gtestPeriod=(*((float*)&cmd_dat));
								   pgh52c0->savePara(&gtestPeriod);

							}
			        else if(cmd_type==0xBC)
							{
								   gtestTimeout=*((float*)&cmd_dat); //页面以小时表示，因些"*60",变为分钟
									 pgh52c0->savePara(&gtestTimeout);
							}
			 
			
			
			
		}
		else if(cmd[0]==0xE2) //租户参数
		{
				u32 cmd_dat;
			  u8 cmd_type;
			  u8 commd_groud;
			  u8 setaddr;
			  
				
				       
						 if(predat!=NULL){//铁塔协议  非网页

									AsciitoHex(&commd_groud,&predat[0]);
									AsciitoHex(&cmd_type,&predat[2]);
									cmd_dat=bswap_32(AsciitoHex32(&predat[4]));
							 }
							 else//自定议协议
							 {
									commd_groud=cmd[2];
									cmd_type=cmd[3];
									cmd_dat=*((u32 *)&cmd[4]);
							 }
							 
							if ((commd_groud==0)||(commd_groud>2))return NULL;//有效地址范是1~2
							 for(setaddr=0;setaddr<10;setaddr++)
                { 
									if(commd_groud==tenant[setaddr])//找到对应租户
									{	           

								
														if(cmd_type==0x80)//铁塔A协议 通道号2453 本地下电1使能
											 {
															 
//												    if(*((float*)&cmd_dat)==0)//启用为电压下电
//														{
																gDcParam0[setaddr].st_downModle=(u8)(*((float*)&cmd_dat));//设置下电使能   0，禁能，>0使能
																 pgh52c0->savePara((u16 *)&gDcParam0[setaddr]+0);//指向st_downModle位置//写入E2ROM
														//}

											 }
											 else if(cmd_type==0x81)
											 {   
														

												 downDelayTimeMin=(u16)(*((float*)&cmd_dat)*10);
												 gDcParam1[setaddr].st_LDDelay=downDelayTimeMin;//设置下电时间							 
												  pgh52c0->savePara((u16 *)&gDcParam1[setaddr]+2);	//指st_LDDelay位置	//写入E2ROM
												
											 }
											 else if(cmd_type==0x82)
											{


													downVoltageLimit=*((float*)&cmd_dat)*100;
												 
												 gDcParam0[setaddr].st_LDVoltage=downVoltageLimit;//设置下电电压
												  pgh52c0->savePara((u16 *)&gDcParam0[setaddr]+3);		//指st_LDVoltage位置		//写入E2ROM	 
											}

			
												
									}
					  }		 
			}
		
	}
	
	else if(cmd[1]==0x4D) // 7.6	获取设备时间
	{
		        u16 Year=gTimer.year;
		        u8   Mon=gTimer.mon;
		        u8   Day=gTimer.day;
		        u8   Hour=gTimer.hour;
		        u8   Min=gTimer.min;
		        u8   Sec=gTimer.sec;
		
		   ytd1363data * cidXX4D=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*7);	
		     if(cidXX4D!=NULL)
				 {
					 SetYDT1363(cidXX4D,TYPE_TWOBYTE,&Year ,1);//年
					 SetYDT1363(NULL,   TYPE_ONEBYTE,&Mon ,1);//月
					 SetYDT1363(NULL,   TYPE_ONEBYTE,&Day ,1);//日 
					 SetYDT1363(NULL,   TYPE_ONEBYTE,&Hour ,1);//时
					 SetYDT1363(NULL,   TYPE_ONEBYTE,&Min ,1);//分
					 SetYDT1363(NULL,   TYPE_ONEBYTE,&Sec ,1);//秒
					 
				  END_SET_YDT1363//结束标志，用以计算长度
				}
				 pdat=Getdata(cidXX4D,0,NULL,NULL);
			   vPortFree(cidXX4D);
			   cidXX4D=NULL;				 
	}
	else if(cmd[1]==0x4E) //  7.7	设置设备时间
	{
		       u8  Mon=0;
					 u8  Day=0;
					 u8  Hour=0;
					 u8  Min=0;
					 u8  Sec=0;
					 u16 Year=0;
		
		
		     if(predat!=NULL){//A协议 H52C0F

		          Year=AsciitoHex16(&predat[0]);
					         //gTimer.Bits.year=Year-2000;
					    
					 
					         AsciitoHex(&Mon,&predat[4]);			         
					         AsciitoHex(&Day,&predat[6]);   
					         AsciitoHex(&Hour,&predat[8]);		       
					         AsciitoHex(&Min,&predat[10]);
					         AsciitoHex(&Sec,&predat[12]);
					 
					      RTC_Set(Year,Mon,Day,Hour,Min,Sec);
					        
					  
			   }
				 else//网页
				 {
					       Year =(cmd[2]<<8)|cmd[3];
					        Mon=cmd[4];
					        Day=cmd[5];
					       Hour=cmd[6];
					        Min=cmd[7];
					        Sec=cmd[8];
					 
					      RTC_Set(Year,Mon,Day,Hour,Min,Sec);
				 }
	}
		
	else if(cmd[1]==0x4F) //  7.8	获取协议版本号
	{
		
	 }
	else if(cmd[1]==0x50) // 7.9	获取地址
	{
		
	}
	else if(cmd[1]==0x51) //  7.10	获取厂家信息
	{
		
		if((cmd[2]==0x10)&&(predat!=NULL))//A协议
		{  	ytd1363data * cidXX51=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*71);	
			   u8 name[]="H52C0";
			     u8 sw[]="V1.0:2020-4-17";
			     u8 fm[]="Mentech Power";
			     u8 fill=0x20;
			   if(cidXX51!=NULL)
			     {					
								SetYDT1363(cidXX51,TYPE_ONEBYTE,&name[0] ,1);
								SetYDT1363(NULL,TYPE_ONEBYTE,&name[1] ,1);	
								SetYDT1363(NULL,TYPE_ONEBYTE,&name[2] ,1);
								SetYDT1363(NULL,TYPE_ONEBYTE,&name[3] ,1);	
								SetYDT1363(NULL,TYPE_ONEBYTE,&name[4] ,1);							 
									 for(u8 i=0;i<25;i++)
									SetYDT1363(NULL,TYPE_ONEBYTE,&fill,1);
								SetYDT1363(NULL,TYPE_ONEBYTE,&sw[0],1);
								SetYDT1363(NULL,TYPE_ONEBYTE,&sw[1],1);
								SetYDT1363(NULL,TYPE_ONEBYTE,&sw[2],1);  
								SetYDT1363(NULL,TYPE_ONEBYTE,&sw[3],1);	 
								SetYDT1363(NULL,TYPE_ONEBYTE,&sw[4],1);
								SetYDT1363(NULL,TYPE_ONEBYTE,&sw[5],1);	
								SetYDT1363(NULL,TYPE_ONEBYTE,&sw[6],1);	 
									 SetYDT1363(NULL,TYPE_ONEBYTE,&sw[7],1);	 
										SetYDT1363(NULL,TYPE_ONEBYTE,&sw[8],1);	 
										SetYDT1363(NULL,TYPE_ONEBYTE,&sw[9],1);	 
									 SetYDT1363(NULL,TYPE_ONEBYTE,&sw[10],1);	 
									 SetYDT1363(NULL,TYPE_ONEBYTE,&sw[11],1);	 
										SetYDT1363(NULL,TYPE_ONEBYTE,&sw[12],1);	
										 SetYDT1363(NULL,TYPE_ONEBYTE,&sw[13],1);	
											 for(u8 i=0;i<6;i++)
									SetYDT1363(NULL,TYPE_ONEBYTE,&fill,1);	
										SetYDT1363(NULL,TYPE_ONEBYTE,&fm[0],1);
								SetYDT1363(NULL,TYPE_ONEBYTE,&fm[1],1);
								SetYDT1363(NULL,TYPE_ONEBYTE,&fm[2],1);
								SetYDT1363(NULL,TYPE_ONEBYTE,&fm[3],1);	 
								SetYDT1363(NULL,TYPE_ONEBYTE,&fm[4],1);
								SetYDT1363(NULL,TYPE_ONEBYTE,&fm[5],1);	
								SetYDT1363(NULL,TYPE_ONEBYTE,&fm[6],1);	 
									 SetYDT1363(NULL,TYPE_ONEBYTE,&fm[7],1);	 
										SetYDT1363(NULL,TYPE_ONEBYTE,&fm[8],1);	
  								  SetYDT1363(NULL,TYPE_ONEBYTE,&fm[9],1);	
                    SetYDT1363(NULL,TYPE_ONEBYTE,&fm[10],1);	
                    SetYDT1363(NULL,TYPE_ONEBYTE,&fm[11],1);
                    SetYDT1363(NULL,TYPE_ONEBYTE,&fm[12],1);										
											 for(u8 i=0;i<7;i++)
									SetYDT1363(NULL,TYPE_ONEBYTE,&fill,1);	
								END_SET_YDT1363//结束标志，用以计算长度
				}
				 pdat=Getdata(cidXX51,0,NULL,NULL);
			   vPortFree(cidXX51);
			   cidXX51=NULL;
			
			
			
		}
		else
		{
			  	ytd1363data * cidXX51=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*71);	
			   u8 name[]="H52C0";
			     u8 sw[]={1,0};
			     u8 fm[]="Mentech Power";
			     u8 fill=0x20;
			   if(cidXX51!=NULL)
			     {	
						 SetYDT1363(cidXX51,TYPE_ONEBYTE,&name[0] ,1);
								SetYDT1363(NULL,TYPE_ONEBYTE,&name[1] ,1);	
								SetYDT1363(NULL,TYPE_ONEBYTE,&name[2] ,1);
								SetYDT1363(NULL,TYPE_ONEBYTE,&name[3] ,1);	
								SetYDT1363(NULL,TYPE_ONEBYTE,&name[4] ,1);							 
									 for(u8 i=0;i<5;i++)
						   SetYDT1363(NULL,TYPE_ONEBYTE,&fill,1);
						 
						   SetYDT1363(NULL,TYPE_ONEBYTE,&sw[0],1);
						   SetYDT1363(NULL,TYPE_ONEBYTE,&sw[1],1);
						 
						    SetYDT1363(NULL,TYPE_ONEBYTE,&fm[0],1);
								SetYDT1363(NULL,TYPE_ONEBYTE,&fm[1],1);
								SetYDT1363(NULL,TYPE_ONEBYTE,&fm[2],1);
								SetYDT1363(NULL,TYPE_ONEBYTE,&fm[3],1);	 
								SetYDT1363(NULL,TYPE_ONEBYTE,&fm[4],1);
								SetYDT1363(NULL,TYPE_ONEBYTE,&fm[5],1);	
								SetYDT1363(NULL,TYPE_ONEBYTE,&fm[6],1);	 
								SetYDT1363(NULL,TYPE_ONEBYTE,&fm[7],1);	 
								SetYDT1363(NULL,TYPE_ONEBYTE,&fm[8],1);	
  							SetYDT1363(NULL,TYPE_ONEBYTE,&fm[9],1);	
                SetYDT1363(NULL,TYPE_ONEBYTE,&fm[10],1);	
                SetYDT1363(NULL,TYPE_ONEBYTE,&fm[11],1);
                SetYDT1363(NULL,TYPE_ONEBYTE,&fm[12],1);	
										
										for(u8 i=0;i<7;i++)
									SetYDT1363(NULL,TYPE_ONEBYTE,&fill,1);	
								END_SET_YDT1363//结束标志，用以计算长度
						 
					 }
			
			   pdat=Getdata(cidXX51,0,NULL,NULL);
			   vPortFree(cidXX51);
			   cidXX51=NULL;
		}
		
	}
/*	
	else if(cmd[1]==0x80) //运行状态
	{
		if(cmd[0]==0x42)
		{
			 u8 len=7;
			 u8 command_groud=0;
			   AsciitoHex(&command_groud,&predat[0]);
			
			       u8 shavestatus=0;
				 
				    if(gWorkShiftMode==0)
						{
							shavestatus=gPeakShaveOnoff;
						}
						else
						{
//							 if(AC_ENERGY_Type_Global->Now_AC_run_mode==En_AC_Trough_Mode)//谷
//							 {
//								 shavestatus=0x03;
//							 }
//							 else if(AC_ENERGY_Type_Global->Now_AC_run_mode==En_AC_Peak_Mode)
//							 {
//								 shavestatus=0x07;
//							 }
//							 else if(AC_ENERGY_Type_Global->Now_AC_run_mode==En_AC_Normal_Mode)
//							 {
//								 shavestatus=0x05;
//							 }
							
							
						}
			
			
			
			
			     if(command_groud==0xff)
			       len=len+1;
					 
					 ytd1363data * cid4280=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*len);
							  if(cid4280!=NULL)
			    {			 
				 
					 SetYDT1363(cid4280,TYPE_ONEBYTE,&dataflag ,1);//dataflag
					 if(command_groud==0xff)
					 SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//瓶数
					 
					
						SetYDT1363(NULL,TYPE_ONEBYTE,&gcourrentWorkStatus,1);//充电状态
						SetYDT1363(NULL,TYPE_ONEBYTE,&gSleepOnoff ,1);//节能状态
					  SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//自定义数a
						SetYDT1363(NULL,TYPE_ONEBYTE,&shavestatus ,1);//削峰状态
					  SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,0);//自定义数b
						END_SET_YDT1363//结束标志，用以计算长度
			    }
		  pdat=Getdata(cid4280,0,NULL,NULL);
			 vPortFree(cid4280);	
			 cid4280=NULL;
    
					 
					 
			
		}
	}
	else if(cmd[1]==0xA0)//复位系统
	{
		  if(cmd[0]==0xE1)
			{
				
			 u8 cmd_type;
			  
			   AsciitoHex(&cmd_type,&predat[0]);
		
				if(cmd_type==0x80)
				{
					SoftReset();//复位系统
				}
				
			}
	}
	else if(cmd[1]==0xA1)//获取系统信息
	{
	
		  if(cmd[0]==0xE1)
			{
				
				ytd1363data * cidE1A1=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*35);
				   if(cidE1A1!=0)
					 {
						    u8 strSN1[]="H52C0";
						    u8 strSN2=0x20;
						    float fdat=(float)(50*ModuleOnlineMessage[1]);
						   
						  SetYDT1363(cidE1A1,TYPE_ONEBYTE,&strSN1[0],1);
						  SetYDT1363(NULL,TYPE_ONEBYTE,&strSN1[1],1);
						  SetYDT1363(NULL,TYPE_ONEBYTE,&strSN1[2],1);
						  SetYDT1363(NULL,TYPE_ONEBYTE,&strSN1[3],1);
						  SetYDT1363(NULL,TYPE_ONEBYTE,&strSN1[4],1);
						   for(u8 i=0;i<27;i++)
						  SetYDT1363(NULL,TYPE_ONEBYTE,&strSN2,1);
						  SetYDT1363(NULL,TYPE_FOURBYTE_L,&fdat,1);
						  SetYDT1363(NULL,TYPE_ONEBYTE,&ModuleOnlineMessage[1],1);  
						  END_SET_YDT1363//结束标志，用以计算长度
						 
					 }
				
				    pdat=Getdata(cidE1A1,0,NULL,NULL);
			      vPortFree(cidE1A1);
			      cidE1A1=NULL;			
				
				
				
			}
			
	}
	else if(cmd[1]==0xA3) 
	{
			if(cmd[0]==0xE2)
		{
			
         	
		     
		 
         float fuserI[2];

			     fuserI[0]=((float)gDCdistribution.pst_I[0])/10;//((float)usrI1[0])/10;//((float)(*(u16*)(&gpSysData[USER_CURR1])))/100;
			     fuserI[1]=((float)gDCdistribution.pst_I[1])/10;//((float)(*(u16*)(&gpSysData[USER_CURR2])))/100;
			
			
			
			
			
			

			

           float fenergy[2];
          fenergy[0]=(float)gpEnergy_100Wh[0]/10;	 
					fenergy[1]=(float)gpEnergy_100Wh[1]/10;

  
			
			
			
			u8 command_groud=0;
			AsciitoHex(&command_groud,&predat[0]);
			 ytd1363data * cidE2A3;
			  if(command_groud==0xff)
				{
							 cidE2A3=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*8);	
						 if(cidE2A3!=NULL) 
						{
							
									SetYDT1363(cidE2A3,TYPE_ONEBYTE,&dataflag ,1);//dataflag
									SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cidE2A3[3] ,2);//模块数据扩展
									END_SET_YDT1363//结束标志，用以计算长度
							
									SetYDT1363(NULL,TYPE_FOURBYTE_L,fuserI ,1);//模块数据扩展
									SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//铁塔定义数
									SetYDT1363(NULL,TYPE_FOURBYTE_L,fenergy ,1);//模块数据扩展
									SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,0);//厂家定义数
									END_SET_YDT1363//结束标志，用以计算长度
							
							pdat=Getdata(cidE2A3,0,NULL,NULL);
							
						}
					
			  }
				else
				{       
					   cidE2A3=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*6);
					    
            if(cidE2A3!=NULL) 
						{		if((command_groud<3)&&command_groud>0)	
								{	
								  SetYDT1363(cidE2A3,TYPE_ONEBYTE,&dataflag ,1);//dataflag	
					        SetYDT1363(NULL,TYPE_FOURBYTE_L,&fuserI[command_groud-1] ,1);//模块数据扩展
									SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,1);//铁塔定义数
									SetYDT1363(NULL,TYPE_FOURBYTE_L,&fenergy[command_groud-1] ,1);//模块数据扩展
									SetYDT1363(NULL,TYPE_ONEBYTE,NULL ,0);//厂家定义数
									END_SET_YDT1363//结束标志，用以计算长度
									
									pdat=Getdata(cidE2A3,0,NULL,NULL);
								}
						}
				}
				
				 
					 vPortFree(cidE2A3);
					 cidE2A3=NULL;
			
			
		}
	}
	else if(cmd[1]==0xA4)
	{
		 if(cmd[0]==0xE2)
		{   
				u8 command_groud=0;
			  AsciitoHex(&command_groud,&predat[0]);
			 ytd1363data * cidE2A4;
			
			    u8 *puserd=NULL,*puserf=NULL;
				  puserd=(u8 *)pvPortMalloc(sizeof(u8)*2);
				  if ( puserd==NULL) return NULL;
				  memset((u8 *)puserd,0,4);
				 
				  puserf=(u8 *)pvPortMalloc(sizeof(u8)*2);
				  if ( puserf==NULL) return NULL;
				  memset((u8 *)puserf,0,4);
			u8* pDC8data=gDCdistribution.pst_status;//(u8 *)gpDCdistribution->GetDataAddr(WRANNING);
			
			for(u8 i=0;i<2;i++)
			{

				
				 if((pDC8data[i]&0x07)!=0)
				 {
					  puserd[i]=0x80;
				 }
				 
				  if((pDC8data[i]&0x80)==0x80)
				 {
					  puserf[i]=0x03;
				 }
				 
			}
			
			
			  if(command_groud==0xff)
				{
								cidE2A4=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*8);	
							 if(cidE2A4!=NULL) 
							{
										SetYDT1363(cidE2A4,TYPE_ONEBYTE,&dataflag ,1);//dataflag
										SetYDT1363(NULL,TYPE_EXTERN|TYPE_ONEBYTE,&cidE2A4[3] ,2);//模块数据扩展 用户数
										END_SET_YDT1363//结束标志，用以计算长度							
										SetYDT1363(NULL,TYPE_ONEBYTE, puserd ,1);//模块数据扩展
										SetYDT1363(NULL,TYPE_ONEBYTE, puserf ,1);//模块数据扩展
								    SetYDT1363(NULL,TYPE_ONEBYTE, NULL ,0);//用户数
								    SetYDT1363(NULL,TYPE_ONEBYTE, NULL ,0);//用户数
										END_SET_YDT1363//结束标志，用以计算长度
								

								  pdat=Getdata(cidE2A4,0,NULL,NULL);
							}
				}
				else
				{
					  if(cidE2A4!=NULL) 
							{
								 if((command_groud>0)&&(command_groud<3))
									{
											cidE2A4=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*6);	
											SetYDT1363(cidE2A4,TYPE_ONEBYTE,&dataflag ,1);//dataflag
											SetYDT1363(NULL,TYPE_ONEBYTE, &puserd[command_groud-1] ,1);//模块数据扩展
											SetYDT1363(NULL,TYPE_ONEBYTE, &puserf[command_groud-1] ,1);//模块数据扩展
											SetYDT1363(NULL,TYPE_ONEBYTE, NULL ,0);//自定义数
											SetYDT1363(NULL,TYPE_ONEBYTE, NULL ,0);//自定义数
											END_SET_YDT1363//结束标志，用以计算长度
										 pdat=Getdata(cidE2A4,0,NULL,NULL);
									}
							}
					
					
				}
			
			 vPortFree(cidE2A4);
			 cidE2A4=NULL;
			
			
		}
	}
	else if(cmd[1]==0xA5) // 
	{	
		 if(cmd[0]==0xE2)
		{
			   	
			    u8 command_groud=0;
			    AsciitoHex(&command_groud,&predat[0]);
			    ytd1363data * cidE2A5;
			  
						 
					 float fdat[4]={1,1,1,1};
					 float tdowntime[4]={10,10,10,10}; 
					 float tdownVolit[4]={46.5,46.5,46.5,46.5};
					 
					   u16 Year[4]={2020,2020,2020,2020};
		        u8   Mon[4]={5,5,5,5};
		        u8   Day[4]={31,31,31,31};
		        u8   Hour[4]={17,17,17,17};
		        u8   Min[4]={50,50,50,50};
		        u8   Sec[4]={30,30,30,30};
					   float zuhu[4]={1,2,3,4};
					for(u8 i=0 ;i<4;i++)
					 {
						  fdat[i]=(float)gDcParam0[i].st_downModle;
 						  tdownVolit[i]= (float)gDcParam0[i].st_LDVoltage/100;
						  tdowntime[i]= (float)gDcParam1[i].st_LDDelay/10;
						  Year[i]=gDcParam1[i].st_stopDate.st_year;
						  Mon[i]=gDcParam1[i].st_stopDate.st_mon;
						  Day[i]=gDcParam1[i].st_stopDate.st_day;
						  Hour[i]=23;
						  Min[i]=59;
						  Sec[i]=59;
						  zuhu[i]=(float)tenant[i];
						 
					 }
					 
					

					 
			   if(command_groud==0xff)
					{
						cidE2A5=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*35);
					
						
                   if(cidE2A5!=NULL)
									 {
										     //SetYDT1363(cidE2A5,TYPE_ONEBYTE,&dataflag ,1);//dataflag
										     SetYDT1363(cidE2A5,TYPE_EXTERN|TYPE_ONEBYTE,&cidE2A5[2] ,4);//模块数据扩展 用户数
										     END_SET_YDT1363//结束标志，用以计算长度
										     SetYDT1363(NULL,TYPE_FOURBYTE_L ,fdat,1);//一次下电使能
										     SetYDT1363(NULL,TYPE_FOURBYTE_L ,tdowntime,1);//一次下电时间
										     SetYDT1363(NULL,TYPE_FOURBYTE_L ,tdownVolit,1);//一次下电时间
										     SetYDT1363(NULL   ,TYPE_ONEBYTE,NULL ,3);//自定义数
										       for(u8 i=0;i<20;i++)
										    SetYDT1363(NULL   ,TYPE_ONEBYTE, (u8 *)&userName[4*i] ,1);
										     		 SetYDT1363(NULL,TYPE_TWOBYTE,Year ,1);//年
												 SetYDT1363(NULL,   TYPE_ONEBYTE,Mon ,1);//月
												 SetYDT1363(NULL,   TYPE_ONEBYTE,Day ,1);//日 
												 SetYDT1363(NULL,   TYPE_ONEBYTE,Hour ,1);//时
												 SetYDT1363(NULL,   TYPE_ONEBYTE,Min ,1);//分
												 SetYDT1363(NULL,   TYPE_ONEBYTE,Sec ,1);//秒
										     SetYDT1363(NULL,TYPE_FOURBYTE_L ,zuhu,1);
										       
										      SetYDT1363(NULL   ,TYPE_ONEBYTE,NULL ,0);//自定义数
										       END_SET_YDT1363//结束标志，用以计算长度
										      pdat=Getdata(cidE2A5,0,NULL,NULL);
									 }										 
					}
			    else
					{
						  cidE2A5=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*35);
						    if(cidE2A5!=NULL)
								{
									      if((command_groud>0)&&(command_groud<5))
											  {
													   //SetYDT1363(cidE2A5,TYPE_ONEBYTE,&dataflag ,1);//dataflag
														 SetYDT1363(cidE2A5,TYPE_FOURBYTE_L ,&fdat[command_groud-1],1);//一次下电使能
														 SetYDT1363(NULL,TYPE_FOURBYTE_L ,&tdowntime[command_groud-1],1);//一次下电时间
														 SetYDT1363(NULL,TYPE_FOURBYTE_L ,&tdownVolit[command_groud-1],1);//一次下电时间
														 SetYDT1363(NULL   ,TYPE_ONEBYTE,NULL ,3);//自定义数
													     for(u8 i=0;i<20;i++)
										    SetYDT1363(NULL   ,TYPE_ONEBYTE, (u8 *)&userName[4*i+(command_groud-1)] ,1);
													     SetYDT1363(NULL,TYPE_TWOBYTE,  Year ,1);//年
															 SetYDT1363(NULL,   TYPE_ONEBYTE,Mon ,1);//月
															 SetYDT1363(NULL,   TYPE_ONEBYTE,Day ,1);//日 
															 SetYDT1363(NULL,   TYPE_ONEBYTE,Hour ,1);//时
															 SetYDT1363(NULL,   TYPE_ONEBYTE,Min ,1);//分
															 SetYDT1363(NULL,   TYPE_ONEBYTE,Sec ,1);//秒
															 SetYDT1363(NULL,TYPE_FOURBYTE_L ,zuhu,1);
															 SetYDT1363(NULL   ,TYPE_ONEBYTE,NULL ,0);//自定义数
													     END_SET_YDT1363//结束标志，用以计算长度
													  pdat=Getdata(cidE2A5,0,NULL,NULL);
												}
									 
								}
						
						
						
						
					}
			
			     
			       vPortFree(cidE2A5);
			       cidE2A5=NULL;
			
		}
	}
	else if(cmd[1]==0xA6)
	{
		 if(cmd[0]==0xE2)
			{
				u32 cmd_dat;
			  u8 cmd_type;
			  u8 commd_groud;
				u8 setaddr;
			   AsciitoHex(&commd_groud,&predat[0]);
				 AsciitoHex(&cmd_type,&predat[2]);
			   cmd_dat=bswap_32(AsciitoHex32(&predat[4]));
				
				 if(commd_groud!=0xff) //设置单个
						 { 
							  if ((commd_groud==0)||(commd_groud>10))return NULL;//有效地址范是1~10

								
								 setaddr=commd_groud-1;//有效地址范是0~9
								
								if(cmd_type==0x80)//铁塔A协议 通道号2453 本地下电1使能
							 {
											 
											gDcParam0[setaddr].st_downModle=(u8)(*((float*)&cmd_dat));//设置下电使能   0，禁能，>0使能
								    
								     pgh52c0->savePara((u16 *)&gDcParam0[setaddr]+0);//指向st_downModle位置
										
							    
							 }
							 else if(cmd_type==0x81)
							 {   
										

								 downDelayTimeMin=(u16)(*((float*)&cmd_dat)*10);
								 gDcParam1[setaddr].st_LDDelay=downDelayTimeMin;//设置下电时间							 
								 
								 pgh52c0->savePara((u16 *)&gDcParam1[setaddr]+2);	//指st_LDDelay位置	
							 }
							 else if(cmd_type==0x82)
							{


									downVoltageLimit=*((float*)&cmd_dat)*100;
								 
								 gDcParam0[setaddr].st_LDVoltage=downVoltageLimit;//设置下电电压
								 
								pgh52c0->savePara((u16 *)&gDcParam0[setaddr]+3);		//指st_LDVoltage位置		
							}
							else if(cmd_type==0xA0)
							{
								
								SetUserName(setaddr,&predat[4],1);
							}
							else if(cmd_type==0xA1)
							{ 
							 
								
							}
							else if(cmd_type==0xA2)
							{
								   tenant[setaddr]=(u8)*((float*)&cmd_dat);
							}
								

						}
						else if(commd_groud==0xff)//0xFF 设置所参数 
						{   
							  
									
							 if(cmd_type==0x80)
							 {
											 for(u8 i=0;i<10;i++)
								 {
											gDcParam0[i].st_downModle=(u8)cmd_dat;
								    
									   pgh52c0->savePara((u16 *)&gDcParam0[i]+0);//指向st_downModle位置
								 }
								  
							 }
							 else if(cmd_type==0x81)
							 {   
										

								 downDelayTimeMin=(u16)(*((float*)&cmd_dat)*10);
								 for(u8 i=0;i<10;i++)
								 {
								  gDcParam1[i].st_LDDelay=downDelayTimeMin;
								
									  pgh52c0->savePara((u16 *)&gDcParam1[i]+2);	//指st_LDDelay位置	
								 }
								 

							 }
							 else if(cmd_type==0x82)
								{


										downVoltageLimit=*((float*)&cmd_dat)*100;
									 for(u8 i=0;i<10;i++)
									{
									 gDcParam0[i].st_LDVoltage=downVoltageLimit;
								  
									 pgh52c0->savePara((u16 *)&gDcParam0[setaddr]+3);		//指st_LDVoltage位置		
									}
								
								}
							 else if(cmd_type==0xA1)
							 {
								
							 }
								
								
								
							
								
						}   
           
	  }
	}		
	else if(cmd[1]==0xA7)
	{  
							
		 if(cmd[0]==0x42)
		 {  
			  u8 tmp1=103;
		    //u8 tmp4=1;

		
		    u8 *tmpdata=(u8 *)pvPortMalloc(4*103);
			     for(u16 i=0;i<4*103;i++)
			        {tmpdata[i]=0;}
							
		    float * tmpfloatdata=(float *)tmpdata;
							
				tmpfloatdata[0]=(float)gSetBattLimitPerCSpike/100;
		    tmpfloatdata[1]=(float)gSetBattLimitPerCPeak/100;
		    tmpfloatdata[2]=(float)gSetBattLimitPerCNormal/100;
		    tmpfloatdata[3]=(float)gSetBattLimitPerCTrough/100;
		
		    tmpfloatdata[8]=3;
			 
			     ytd1363data *cid42A7=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*105);
			   
			            SetYDT1363(cid42A7,TYPE_ONEBYTE,&tmp1 ,1);//      1
			            SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[0] ,1);//尖峰时段充电系数   0
			            SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[1] ,1);//高峰时段充电系数   1
			            SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[2] ,1);//平段时段充电系数   2
			            SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[3] ,1);//低谷时段充电系数   3
			            SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[4] ,1);//尖峰时段电价       4
			            SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[5] ,1);//高峰时段电价       5
			            SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[6] ,1);//平段时段电价       6
			            SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[7] ,1);//低谷时段电价       7
			            SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[8] ,1);//电池充电模式   //时段模块
			 
			   
			   
					              u8 *tmp2=&tmpdata[4*9];
			            for(u8 i=0;i<5;i++)//日期
			           {
							
									  YeardayToDate(gsPeakTimeInteval[i].st_yday,&tmp2[4*i+2],0);
									  SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmp2[4*i] ,1);//起始时段       
			           
			           }//9~13
								       tmp2=&tmpdata[4*14];

								for(u8 i=0;i<4;i++)
								 {
									 
									  YeardayToDate((gsPeakTimeInteval[i+1].st_yday-1),&tmp2[4*i+2],0);
									  SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmp2[4*i] ,1);//结束时段 
									    
								 }//14~17
								 
								 {
									   tmp2=&tmpdata[4*18];
										YeardayToDate((gsPeakTimeInteval[0].st_yday-1),&tmp2[2],0);
									  SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmp2[0] ,1);//结束时段 
								
								 }//18
								 
								 
								 
								 
								 
								 
								 
								tmpfloatdata=(float*)&tmpdata[4*19];
								 for(u8 j=0;j<5;j++)//时段1选择  21
								 {
												for(u8 i=0;i<12;i++)//时点
      								{
													u8 tmptype=GetSpeakFlag(j,i);
													tmpfloatdata[12*j+i]=(float)(tmptype);
													SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[12*j+i] ,1);//时段1选择      
																
											 }//32
							  }//80


								
								
								
								
								
								tmp2=&tmpdata[4*(19+60)];
//								
//									
									    
										 for(u8 i=0;i<12;i++)//时段1起点时间 81
										{   
											  GetTimeInMin(gsPeakTimeInteval[0].st_time[i],&tmp2[48*0+4*i+2],0);
												SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmp2[48*0+4*i] ,1);//时段1起点时间     
															
										 }
						
										 tmp2=&tmpdata[4*(19+60+12)];//时段1结束时间 93
										  for(u8 i=0;i<11;i++)
										{   
											  GetTimeInMin(gsPeakTimeInteval[0].st_time[i+1]-1,&tmp2[48*0+4*i+2],0);
												SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmp2[48*0+4*i] ,1);//时段1起点时间     
															
										
										}
										 tmp2=&tmpdata[4*(19+60+12+11)];
										   GetTimeInMin(gsPeakTimeInteval[0].st_time[0]-1,&tmp2[2],0);
												SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmp2[0] ,1);//时段1起点时间  
										

			       END_SET_YDT1363//结束标志，用以计算长度 
			 
			    pdat=Getdata(cid42A7,0,NULL,NULL);
							 vPortFree(cid42A7);				
               vPortFree(tmpdata);									 
            		
				       cid42A7=NULL;
			
			 
			 
			 
			 
			 
			 
			 
			 
	   }
	}
	else if(cmd[1]==0xA8)
	{
		 
	
		 if(cmd[0]==0x42)
		 {    
			 u8 tmp3=98;
		
		      u8 *tmpdata=(u8 *)pvPortMalloc(4*98);
		     for(u16 i=0;i<4*98;i++)
			        {tmpdata[i]=0;}
			 
			 
			     ytd1363data *cid42A8=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*100);
			      SetYDT1363(cid42A8,TYPE_ONEBYTE,&tmp3 ,1);//dataflag      1
			 
			  
			 
			    for(u8 j=0;j<4;j++)
			 { 
				  for(u8 i=0;i<12;i++)//时段1起点时间 81
										{   
											  GetTimeInMin(gsPeakTimeInteval[j+1].st_time[i],&tmpdata[96*j+4*i+2],0);
												SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpdata[96*j+4*i] ,1);//时段1起点时间     
											
										 }
						

										  for(u8 i=0;i<11;i++)
										{   
											  GetTimeInMin(gsPeakTimeInteval[j+1].st_time[i+1]-1,&tmpdata[96*j+48+4*i+2],0);
												SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpdata[96*j+48+4*i] ,1);//时段1起点时间     
														
										
										}
									
										   GetTimeInMin(gsPeakTimeInteval[j+1].st_time[0]-1,&tmpdata[96*j+48+4*11+2],0);
												SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpdata[96*j+48+4*11] ,1);//时段1起点时间  
			 }
			 
			            SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpdata[4*96] ,1);//峰期错峰终止电压   0
			            SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpdata[4*97] ,1);//平段错峰终止电压  1
			 
			 
			  END_SET_YDT1363//结束标志，用以计算长度 
			 
			    pdat=Getdata(cid42A8,0,NULL,NULL);
							
               vPortFree(cid42A8);			 
               vPortFree(tmpdata);									 
            		
				       cid42A8=NULL;
			 
			 
			 
			 
			 
		 }
	}
	else if(cmd[1]==0xA9)
	{
		   if(cmd[0]==0x42)
		 { 
			  u8 tmp3=15;
			  float *tmpfloatdata=(float *)pvPortMalloc(4*98);
			 
			 tmpfloatdata[0]=2333;
			 tmpfloatdata[1]=2333;
			 
			 
			 
			 
			 
			 
			 
			 
			 
			  ytd1363data *cid42A9=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*17);
			     SetYDT1363(cid42A9,TYPE_ONEBYTE,&tmp3 ,1);//dataflag      1  
			 
			       SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[0] ,1);//尖峰时段交流限功率
			       SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[1] ,1);//高峰时段交流限功率
			       SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[2] ,1);//平段时段交流限功率
			       SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[3] ,1);//低谷时段交流限功率
			       SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[4] ,1);//尖峰时段交流限电流
			       SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[5] ,1);//高峰时段交流限电流
			       SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[6] ,1);//平段时段交流限电流
			       SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[7] ,1);//低谷时段交流限电流
			       SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[8] ,1);//空调额定电流
			       SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[9] ,1);//空调额定功率 
			       SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[10] ,1);//空调交流相位 
			       SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[11] ,1);//削峰功能异常告警阈值
			       SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[12] ,1);//峰期错峰终止容量
			       SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[13] ,1);//平段错峰终止容量
			       SetYDT1363(NULL,TYPE_FOURBYTE_L,&tmpfloatdata[14] ,1);//错峰最低市电等级

			   END_SET_YDT1363//结束标志，用以计算长度 
				 

			 
       pdat=Getdata(cid42A9,0,NULL,NULL);			 
			 vPortFree(cid42A9);
			 vPortFree(tmpfloatdata);
			 
		 }
		
	}
*/	
	else if(cmd[1]==0xD0) // 7.11	获取抄表记录
	{
		
	}
	else if(cmd[1]==0xD1) // 7.12	获取扩展参数
	{
		
	}
	else if(cmd[1]==0xD2) //  7.13	获取高级参数
	{
		 
		if(cmd[0]==0x40)
		{
			  u16 tmp16data[21];
			  tmp16data[0]=gSetBattLimitPerCSpike;//尖峰充电系数
				tmp16data[1]=gSetBattLimitPerCPeak;//高峰充电系数
				tmp16data[2]=gSetBattLimitPerCNormal;//平段充电系数
				tmp16data[3]=gSetBattLimitPerCTrough;//低谷充电系数
				tmp16data[4]=60;	//尖峰电价
				tmp16data[5]=60;  //高峰电价
				tmp16data[6]=60;  //平段电价
				tmp16data[7]=60;  //低谷电价
				
				tmp16data[8]=gPeakShavePowerSpike/10; //尖峰时段交流限功率
				tmp16data[9]=gPeakShavePowerPeak/10; //高峰时段交流限功率
				tmp16data[10]=gPeakShavePowerNormal/10; //平段时段交流限功率
				tmp16data[11]=gPeakShavePowerTrough/10; //低谷时段交流限功率
				
				tmp16data[12]=60; //尖峰时段交流限电流
				tmp16data[13]=60; //高峰时段交流限电流
				tmp16data[14]=60; //平段时段交流限电流
				tmp16data[15]=60; //低谷时段交流限电流
				
				tmp16data[16]=gAcRateP/10; //空调额定功率
				tmp16data[17]=gAcRateI; //空调额定电流
				tmp16data[18]=gAcPhase; //空调交流相位 
				tmp16data[19]=gsafedisV; //安全放电电压
				tmp16data[20]=gdisDeep; //安全放电电量 
			
			
			
			
			
			
			
			  ytd1363data *cid40D2=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*22);
			  if(cid40D2!=NULL){
			   SetYDT1363(cid40D2,TYPE_TWOBYTE,&tmp16data[0] ,1);//尖峰充电系数
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[1] ,1);//高峰充电系数
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[2] ,1);//平段充电系数
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[3] ,1);//低谷充电系数
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[4] ,1);//尖峰电价
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[5] ,1);//高峰电价
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[6] ,1);//平段电价
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[7] ,1);//低谷电价
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[8] ,1);//尖峰时段交流限功率
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[9] ,1);//高峰时段交流限功率
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[10] ,1);//平段时段交流限功率
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[11] ,1);//低谷时段交流限功率
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[12] ,1);//尖峰时段交流限电流
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[13] ,1);//高峰时段交流限电流
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[14] ,1);//平段时段交流限电流
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[15] ,1);//低谷时段交流限电流
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[16] ,1);//空调额定功率
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[17] ,1);//空调额定电流
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[18] ,1);//空调交流相位 
				 SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[19] ,1);//安全放电电压
			   SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[20] ,1);//安全放电电量 
				 END_SET_YDT1363//结束标志，用以计算长度 
			 }
			
       pdat=Getdata(cid40D2,0,NULL,NULL);
			 
			 //pdat=Getdata(cid40D2,0,NULL,NULL);异常测试用
			 vPortFree(cid40D2);
			 cid40D2=NULL;
			 
		}
		
		if(cmd[0]==0x41)
		{
			  u8 tmp8data=0;
			   if(gSinglePhase==0)//三相
				 {
					 tmp8data=2;
				 }
				 else if(gSinglePhase==1)//单相
				 {
					  tmp8data=1;
				 }
			
			   ytd1363data *cid41D2=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*2);
			    if(cid41D2!=NULL){
						   SetYDT1363(cid41D2,TYPE_ONEBYTE,&tmp8data ,1);//尖峰充电系数
						   END_SET_YDT1363//结束标志，用以计算长度
					}
					
					 
			 
       pdat=Getdata(cid41D2,0,NULL,NULL);			 
			 vPortFree(cid41D2);
					cid41D2=NULL;
		}
		
		
		
		
		
	  if(cmd[0]==0x42)
		{  u16 tmp16data[11];
			     tmp16data[0]=gbootBattCap*100;  //0,1,2,3
			     tmp16data[1]=gSetStartBRI;//4,5,6,7
			     tmp16data[2]=gstartdelay*60;//8,9,10,11
			     tmp16data[3]=5600;//12,13,14,15
			     tmp16data[4]=gSetEndBRI;//16,17,18,19
			     tmp16data[5]=genddelay*60;//20,21,22,23
			     tmp16data[6]=10;//24,25,26,27
			
			     tmp16data[7]=0;//28,29,30,31
			     tmp16data[8]=gequalTimeMax*60;//32,33,34,35
			     tmp16data[9]=5350;//36;37,38,39
			     tmp16data[10]=gMaxModuleCurr;//40,41,42,43
			
			
			
			  ytd1363data *cid42D2=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*15);
			   if(cid42D2!=NULL){
						SetYDT1363(cid42D2,TYPE_TWOBYTE,NULL ,0x81);//均充开始电压
					     SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[1] ,1);//均充开始电流
					     SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[0] ,1);//均充开始SOC
					     SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[2] ,1);//均充开始延迟
					    
					     SetYDT1363(NULL,TYPE_TWOBYTE,NULL ,0x81);//均充结束电压
					     SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[4] ,1);//均充结束电流
					     SetYDT1363(NULL,TYPE_TWOBYTE,NULL ,0x81);//均充结束SOC
					     SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[5] ,1);//均充结束延迟
					 
					     SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[6] ,1);//放电测试电流
					 
					     SetYDT1363(NULL,TYPE_TWOBYTE,NULL ,0x81);//周期均充时刻
					     SetYDT1363(NULL,TYPE_TWOBYTE,NULL ,0x81);//周期测试时刻
					     SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[8] ,1);//最长均充时长
					     SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[9] ,1);//系统额定电压
					     SetYDT1363(NULL,TYPE_TWOBYTE,&tmp16data[10] ,1);//系统额定电流
						   END_SET_YDT1363//结束标志，用以计算长度
					}
				  pdat=Getdata(cid42D2,0,NULL,NULL);
			 
      	 
			 vPortFree(cid42D2);
				cid42D2=NULL;	
		}
	
	
	
	
	   if(cmd[0]==0xE1)
		{  u8 tmp8data[35];
			   tmp8data[0]=1;//直流电压通道数 M
			   tmp8data[1]=1;//系统母线电压
			   tmp8data[2]=3;//直流电流通道数 N
			   tmp8data[3]=1;//电池电流
			   tmp8data[4]=2;//负载分路电流
			   tmp8data[5]=2;//负载分路电流
			   tmp8data[6]=12;//数字输入通道数 P
			   tmp8data[7]=InputDItoWeb[gInPutAlarm[0].st_AlarmType]|(gInPutAlarm[0].st_AlarmTrigger<<7);//数字输入通道数 1
			   tmp8data[8]=InputDItoWeb[gInPutAlarm[1].st_AlarmType]|(gInPutAlarm[1].st_AlarmTrigger<<7);//数字输入通道数 2                  
			   tmp8data[9]=InputDItoWeb[gInPutAlarm[2].st_AlarmType]|(gInPutAlarm[2].st_AlarmTrigger<<7);//数字输入通道数 3    
			   tmp8data[10]=InputDItoWeb[gInPutAlarm[3].st_AlarmType]|(gInPutAlarm[3].st_AlarmTrigger<<7);//数字输入通道数 4    
			   tmp8data[11]=InputDItoWeb[gInPutAlarm[4].st_AlarmType]|(gInPutAlarm[4].st_AlarmTrigger<<7);//数字输入通道数 5    
			   tmp8data[12]=InputDItoWeb[gInPutAlarm[5].st_AlarmType]|(gInPutAlarm[5].st_AlarmTrigger<<7);//数字输入通道数 6    
			   tmp8data[13]=InputDItoWeb[gInPutAlarm[6].st_AlarmType]|(gInPutAlarm[6].st_AlarmTrigger<<7);//数字输入通道数 7 
			   tmp8data[14]=InputDItoWeb[gInPutAlarm[7].st_AlarmType]|(gInPutAlarm[7].st_AlarmTrigger<<7);//数字输入通道数 8 
			   tmp8data[15]=InputDItoWeb[gInPutAlarm[8].st_AlarmType]|(gInPutAlarm[8].st_AlarmTrigger<<7);//数字输入通道数 9 
			   tmp8data[16]=InputDItoWeb[gInPutAlarm[9].st_AlarmType]|(gInPutAlarm[9].st_AlarmTrigger<<7);//数字输入通道数 10 
			   tmp8data[17]=InputDItoWeb[gInPutAlarm[10].st_AlarmType]|(gInPutAlarm[10].st_AlarmTrigger<<7);//数字输入通道数 11 
			   tmp8data[18]=InputDItoWeb[gInPutAlarm[11].st_AlarmType]|(gInPutAlarm[11].st_AlarmTrigger<<7);//数字输入通道数 12 
	       tmp8data[19]=9;// 数字输出通道数 Q 
			
			    tmp8data[20]=gInPutAlarm[0].st_behavior;
			    tmp8data[21]=gInPutAlarm[1].st_behavior;
			    tmp8data[22]=gInPutAlarm[2].st_behavior;
			    tmp8data[23]=gInPutAlarm[3].st_behavior;
					tmp8data[24]=gInPutAlarm[4].st_behavior;
					tmp8data[25]=gInPutAlarm[5].st_behavior;
					
					tmp8data[26]=gInPutAlarm[6].st_behavior;
					tmp8data[27]=gInPutAlarm[7].st_behavior;
					tmp8data[28]=gInPutAlarm[8].st_behavior;
			
			   tmp8data[29]=1;//温度传感器数 R
			   tmp8data[30]=1;//电池温度
				   tmp8data[31]=3;//整流模块类型
				   tmp8data[32]=3;//光伏模块类型
				   tmp8data[33]=0;//风机管理类型
				   tmp8data[34]=0;//燃料电池类型
			
			 ytd1363data *cidE1D2=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*36);
			   if(cidE1D2!=NULL){
					 SetYDT1363(cidE1D2,TYPE_ONEBYTE,&tmp8data[0] ,1);//直流电压通道数 M
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[1] ,1);//直流电压 1 用途
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[2] ,1);//直流电流通道数 N
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[3] ,1);//直流电流 1 用途
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[4] ,1);//直流电流 2 用途
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[5] ,1);//直流电流 3 用途
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[6] ,1);//数字输入通道数 P
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[7] ,1);//数字输入通道数 1
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[8] ,1);//数字输入通道数 2
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[9] ,1);//数字输入通道数 3
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[10] ,1);//数字输入通道数 4
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[11] ,1);//数字输入通道数 5
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[12] ,1);//数字输入通道数 6
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[13] ,1);//数字输入通道数 7
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[14] ,1);//数字输入通道数 8
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[15] ,1);//数字输入通道数 9
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[16] ,1);//数字输入通道数 10
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[17] ,1);//数字输入通道数 11
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[18] ,1);//数字输入通道数 12
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[19] ,1);//数字输出通道数 Q 
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[20] ,1);//温度传感器数 R
//							 SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[21] ,1);//电池温度
//					     SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[22] ,1);//整流模块类型
//							 SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[23] ,1);//光伏模块类型
//							 SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[24] ,1);//风机管理类型
//							 SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[25] ,1);//燃料电池类型
        for(u8 i=1;i<35;i++)
           SetYDT1363(NULL,TYPE_ONEBYTE,&tmp8data[i] ,1);//燃料电池类型
								
					   END_SET_YDT1363//结束标志，用以计算长度
				 }
				 pdat=Getdata(cidE1D2,0,NULL,NULL);
			 
      	 
			 vPortFree(cidE1D2);
					cidE1D2=NULL;	 
		}
	   
	
	
	  if(cmd[0]==0xE2)
		{ u8 *tmpv8data;
      u8 *ptmv8=(u8 *)pvPortMalloc(sizeof(u8)*97);
			    if(ptmv8==NULL) return NULL;
		
		
			 ytd1363data *cidE2D2=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*180);
			   if(cidE2D2!=NULL){
					  ptmv8[0]=2;//负载分路数
					  tmpv8data=&ptmv8[1];
					 	SetYDT1363(cidE2D2,TYPE_ONEBYTE,&ptmv8[0] ,1);//负载分路数
					 for(u8 j=0;j<2;j++)
					 {
							
							    tmpv8data=&ptmv8[1+24*j];
													
									tmpv8data[0]=gDcParam0[j].st_downModle;
								 * ((u16*)&tmpv8data[1])= LittleToBig(gDcParam0[j].st_LDVoltage);  //1 2
								 * ((u16*)&tmpv8data[3])= LittleToBig(gDcParam1[j].st_LDDelay/10);    //3 4
								 * ((u16*)&tmpv8data[5])= LittleToBig(gDcParam1[j].st_LDEnergy);	//5 6
									 
									* ((u16*)&tmpv8data[7])=LittleToBig(gDcParam1[j].st_stopDate.st_year);//7 8
									tmpv8data[9]=gDcParam1[j].st_stopDate.st_mon;//月
									tmpv8data[10]=gDcParam1[j].st_stopDate.st_day;//日
									tmpv8data[11]=0;//时
									tmpv8data[12]=0;//分
									tmpv8data[13]=0;//秒
									tmpv8data[14]=j+1;//所属用户
									tmpv8data[15]=gDcParam2[j].st_TimingDownElecStarHour;//下电开始时
									tmpv8data[16]=gDcParam2[j].st_TimingDownElecStarMin;//下电开始分
									tmpv8data[17]=gDcParam2[j].st_TimingDownElecStopHour;//下电结束时
									tmpv8data[18]=gDcParam2[j].st_TimingDownElecStopMin;//下电结束分
									tmpv8data[19]=gDcParam3[j].st_ExemptionStarHour;//免责开始时
									tmpv8data[20]=gDcParam3[j].st_ExemptionStarMin;//免责开始分
									tmpv8data[21]=gDcParam3[j].st_ExemptionStopHour;//免责结束时
									tmpv8data[22]=gDcParam3[j].st_ExemptionStopMin;//免责结束分
									tmpv8data[23]=gDcParam3[j].st_OilMachineExemption; 
									 
									 
									 
									 
									 for(u8 i=0;i<7;i++)
									 SetYDT1363(NULL,TYPE_ONEBYTE,&tmpv8data[i] ,1);
			
									 for(u8 i=0;i<20;i++)
									 SetYDT1363(NULL   ,TYPE_ONEBYTE, (u8 *)&userName[4*i+j] ,1);
	
							     for(u8 i=7;i<24;i++)
							     SetYDT1363(NULL,TYPE_ONEBYTE,&tmpv8data[i] ,1);
								
							   
						 }
					 END_SET_YDT1363//结束标志，用以计算长度
						 
					 pdat=Getdata(cidE2D2,0,NULL,NULL); 
					 vPortFree(cidE2D2);
					 cidE2D2=NULL; 
				 }
				 
			 
      	 
			 
				 vPortFree(ptmv8);
					
		}

	}
	

  else if(cmd[1]==0xD3) //  7.13	设置高级参数
	{
		
		if(cmd[0]==0x40)
		{
					//由于返回数较多借用 predat 指针数据
					if(isTieta!=2){//网页 ,协议无相关指令
						  //尖峰充电系数
							 gSetBattLimitPerCSpike=(predat[0]<<8)+predat[1];
						  	pgh52c0->savePara(&gSetBattLimitPerCSpike);
				  		//高峰充电系数
							gSetBattLimitPerCPeak=(predat[2]<<8)+predat[3];
							pgh52c0->savePara(&gSetBattLimitPerCPeak);
						  //平段充电系数
							 gSetBattLimitPerCNormal=(predat[4]<<8)+predat[5];
							pgh52c0->savePara(&gSetBattLimitPerCNormal);
							 //低谷充电系数
							gSetBattLimitPerCTrough=(predat[6]<<8)+predat[7];
						 pgh52c0->savePara(&gSetBattLimitPerCTrough);
				//			tmp16data[4]=60;	//尖峰电价
				//			tmp16data[5]=60;  //高峰电价
				//			tmp16data[6]=60;  //平段电价
				//			tmp16data[7]=60;  //低谷电价
				//			
				//			//尖峰时段交流限功率
								gPeakShavePowerSpike=(predat[16]<<8)+predat[17];
								pgh52c0->savePara(&gPeakShavePowerSpike);
				//			 //高峰时段交流限功率
								gPeakShavePowerPeak=(predat[18]<<8)+predat[19];
								 pgh52c0->savePara(&gPeakShavePowerPeak);
				//			//平段时段交流限功率
								gPeakShavePowerNormal=(predat[20]<<8)+predat[21];
							  pgh52c0->savePara(&gPeakShavePowerNormal);
				//			 //低谷时段交流限功率
								gPeakShavePowerTrough=(predat[22]<<8)+predat[23];
							  pgh52c0->savePara(&gPeakShavePowerTrough);
				//			tmp16data[12]=60; //尖峰时段交流限电流
				//			tmp16data[13]=60; //高峰时段交流限电流
				//			tmp16data[14]=60; //平段时段交流限电流
				//			tmp16data[15]=60; //低谷时段交流限电流
				//			
				//		//空调额定功率
								gAcRateP=(predat[32]<<8)+predat[33];
						   pgh52c0->savePara(&gAcRateP);
							 //空调额定电流
								//gAcRateI=(predat[34]<<8)+predat[35];
						
				//		 //空调交流相位 

								gAcPhase=predat[37];
								pgh52c0->savePara(&gAcPhase);
					
				//	    //安全放电电压
								gsafedisV=(predat[38]<<8)+predat[39];
								pgh52c0->savePara(&gsafedisV);
						
				//			//安全放电电量 
								gdisDeep=(predat[40]<<8)+predat[41];
								 pgh52c0->savePara(&gdisDeep);
						
	
		}
	 else if(isTieta==2)
		{
			u8 tmp1,tmp2;
			
			      AsciitoHex(&tmp1,&predat[0]);
			      AsciitoHex(&tmp2,&predat[2]);
			      gSetBattLimitPerCSpike=(tmp1<<8)+tmp2;
			      	
			
			      
			        AsciitoHex(&tmp1,&predat[4]);
			        AsciitoHex(&tmp2,&predat[6]);
			      gSetBattLimitPerCPeak=(tmp1<<8)+tmp2;
			     
			
			      AsciitoHex(&tmp1,&predat[8]);
			      AsciitoHex(&tmp2,&predat[10]);
			      gSetBattLimitPerCNormal=(tmp1<<8)+tmp2;
			
			
			
			      AsciitoHex(&tmp1,&predat[12]);
			      AsciitoHex(&tmp2,&predat[14]);
			      gSetBattLimitPerCTrough=(tmp1<<8)+tmp2;
			
			
			
			      AsciitoHex(&tmp1,&predat[32]);
			      AsciitoHex(&tmp2,&predat[34]);
			      gPeakShavePowerSpike=((tmp1<<8)+tmp2)*10;
						
						
						AsciitoHex(&tmp1,&predat[36]);
			      AsciitoHex(&tmp2,&predat[38]);
			      gPeakShavePowerPeak=((tmp1<<8)+tmp2)*10;
						
						
						AsciitoHex(&tmp1,&predat[40]);
			      AsciitoHex(&tmp2,&predat[42]);
			      gPeakShavePowerNormal=((tmp1<<8)+tmp2)*10;
						
						
						AsciitoHex(&tmp1,&predat[44]);
			      AsciitoHex(&tmp2,&predat[46]);
			      gPeakShavePowerTrough=((tmp1<<8)+tmp2)*10;
						
						AsciitoHex(&tmp1,&predat[64]);
			      AsciitoHex(&tmp2,&predat[66]);
			      gAcRateP=((tmp1<<8)+tmp2)*10;
						
						
						AsciitoHex(&tmp1,&predat[72]);
			      AsciitoHex(&tmp2,&predat[74]);
			      gAcPhase=((tmp1<<8)+tmp2);
						
						AsciitoHex(&tmp1,&predat[76]);
			      AsciitoHex(&tmp2,&predat[78]);
			      gsafedisV=((tmp1<<8)+tmp2);
						
						AsciitoHex(&tmp1,&predat[80]);
			      AsciitoHex(&tmp2,&predat[82]);
			      gdisDeep=((tmp1<<8)+tmp2);
						
						
					s16	 offset=pgh52c0->GetOffSet(&gsafedisV);
	       	pgh52c0->writeI2C(SYS_PARA+offset,(u8 *)&gsafedisV,32);
			      
			
		}
					
	}
	  if(cmd[0]==0x41)
		{
			u8 tmp1;
			 if(isTieta==2)//h52c0f
			 {
				    	AsciitoHex(&tmp1,&predat[0]);
				    
				   if(tmp1==0x02)//三相
					 {
						    gSinglePhase=0;
					 }
					 else  if(tmp1==0x01)
					 {
						  gSinglePhase=1;//单相
					 }
				 pgh52c0->savePara(&gSinglePhase);
					 
			 }
			
		}
		
		if(cmd[0]==0x42)
		{
			
			  
			     
			gSetStartBRI=AsciitoHex16(&predat[4]);
			pgh52c0->savePara(&gSetStartBRI);
			
			gbootBattCap=AsciitoHex16(&predat[8])/100;
			pgh52c0->savePara(&gbootBattCap);
			
			gstartdelay=AsciitoHex16(&predat[12])/60;
			
			
	  	pgh52c0->savePara(&gstartdelay);
			
		  gSetEndBRI=AsciitoHex16(&predat[20]);
		   pgh52c0->savePara(&gSetEndBRI);
			
      genddelay=AsciitoHex16(&predat[28])/60;
		   pgh52c0->savePara(&genddelay);
			
      gequalTimeMax=AsciitoHex16(&predat[44])/60;
			pgh52c0->savePara(&gequalTimeMax);
					 

			
		}
	
	  if(cmd[0]==0xE1)
		{
			 // if(predat!=NULL){//在网页请求时，此处非铁塔协议，由于返回数较多借用 predat 指针数据
			if(isTieta!=2){//铁塔协议 
	     u8 tmptype;
					
					for(u8 i=0;i<12;i++)
					{
						tmptype=WebtoInputDI[0x7F&predat[i+7]];
						
						
						if((bitAlarmTypeList[tmptype]!=0xFF)&&tmptype<12)
						{
							bitAlarmTypeList[gInPutAlarm[i].st_AlarmType]&=(~((u8)1<< (gInPutAlarm[i].st_InputNb%8)));
							
							  u8 j;
							for( j=0;j<8;j++)
							{
								if(((1<<j)&bitAlarmTypeList[tmptype])==0)
								{
									break;
								}
							}
							
							
							
							
							  gInPutAlarm[i].st_InputNb=j;
								gInPutAlarm[i].st_AlarmType=tmptype ;
								gInPutAlarm[i].st_AlarmTrigger=(predat[i+7]&0x80)>>7;
							  bitAlarmTypeList[gInPutAlarm[i].st_AlarmType]|=1<<(gInPutAlarm[i].st_InputNb%8);
							
							
							
							if((i<6)&&(predat[i+20]<7))//只有6个继电器其它忽略,另参数暂时只取0~6其它忽略
							{
								gInPutAlarm[i].st_behavior=predat[i+20];
							}
							
												
						}
						
					}
					  
					  saveE1D3=1;     
				
				}
			else if(isTieta==2)
			{
			u8 tmp1;
				 u8 tmptype;
				     for(u8 i=0;i<12;i++)
				{
				       AsciitoHex(&tmp1,&predat[2*i+14]);
				     tmptype=WebtoInputDI[0x7F&tmp1];
					   
					   if((bitAlarmTypeList[tmptype]!=0xFF)&&tmptype<12)
						{
							bitAlarmTypeList[gInPutAlarm[i].st_AlarmType]&=(~((u8)1<< (gInPutAlarm[i].st_InputNb%8)));
							
							  u8 j;
							for( j=0;j<8;j++)
							{
								if(((1<<j)&bitAlarmTypeList[tmptype])==0)
								{
									break;
								}
							}
							
							    AsciitoHex(&tmp1,&predat[2*i+14]);
							
							  gInPutAlarm[i].st_InputNb=j;
								gInPutAlarm[i].st_AlarmType=tmptype ;
								gInPutAlarm[i].st_AlarmTrigger=(tmp1&0x80)>>7;
							  bitAlarmTypeList[gInPutAlarm[i].st_AlarmType]|=1<<(gInPutAlarm[i].st_InputNb%8);
							
							
							   AsciitoHex(&tmp1,&predat[2*i+40]);
							  if((i<9)&&(tmp1<10))//9个继电器其它忽略,另参数暂时只取0~8其它忽略
							{
								gInPutAlarm[i].st_behavior=tmp1;
							}
							
				    }
			}
				 saveE1D3=1; 
     }
			
		}
	  if(cmd[0]==0xE2)
		{
			 
			   	if(isTieta!=2){//网页 
					for(u8 i=0;i<2;i++)
					{
					 u8 *ptem8data=&predat[1+44*i];
						gDcParam0[i].st_downModle=ptem8data[0];
					  gDcParam0[i].st_LDVoltage=LittleToBig(*((u16*)(&ptem8data[1])));
						gDcParam1[i].st_LDDelay=LittleToBig(*((u16*)(&ptem8data[3])));
						gDcParam1[i].st_LDEnergy=LittleToBig(*((u16*)(&ptem8data[5])));
						
						gDcParam1[i].st_stopDate.st_year=LittleToBig(*((u16*)(&ptem8data[27])));
						gDcParam1[i].st_stopDate.st_mon=ptem8data[29];
					  gDcParam1[i].st_stopDate.st_day=ptem8data[30];
						
						gDcParam2[i].st_TimingDownElecStarHour=ptem8data[35];//下电开始时
						gDcParam2[i].st_TimingDownElecStarMin=ptem8data[36];//下电开始分
						gDcParam2[i].st_TimingDownElecStopHour=ptem8data[37];//下电结束时
						gDcParam2[i].st_TimingDownElecStopMin=ptem8data[38];//下电结束分
						gDcParam3[i].st_ExemptionStarHour=ptem8data[39];//免责开始时
						gDcParam3[i].st_ExemptionStarMin=ptem8data[40];//免责开始分
						gDcParam3[i].st_ExemptionStopHour=ptem8data[41];//免责结束时
						gDcParam3[i].st_ExemptionStopMin=ptem8data[42];//免责结束分
						gDcParam3[i].st_OilMachineExemption=ptem8data[43];
						
						
					}
					
                 saveE2D3=1;
				}
			 else if(isTieta==2)//H52C0F协试
			 {
				   isTieta=0;
				 u16 tmp16;
				 u8 tmp8;
				 u8 lentmp;
				 u8 *pdata; 
				      AsciitoHex(&lentmp,&predat[0]);
				        pdata=predat+2;
				 if(lentmp<3)//2分路
				 {
				         for(u8 i=0;i<lentmp;i++)
				      {
								
								     AsciitoHex(&tmp8,&pdata[0+88*i]);//下电模式
				           gDcParam0[i].st_downModle=tmp8;
								   
								   tmp16= AsciitoHex16(&pdata[2+88*i]);//下电电压
								   gDcParam0[i].st_LDVoltage=tmp16;
								
								     tmp16= AsciitoHex16(&pdata[6+88*i]);//下电时间
								   gDcParam1[i].st_LDDelay=tmp16;
								
								
								        AsciitoHex(&tmp8,&pdata[70+88*i]);
								   gDcParam2[i].st_TimingDownElecStarHour=tmp8;//定时下电开始时
								
								       AsciitoHex(&tmp8,&pdata[72+88*i]);
								   gDcParam2[i].st_TimingDownElecStarMin=tmp8;//定时下电开始分
								
								       AsciitoHex(&tmp8,&pdata[74+88*i]);
								  gDcParam2[i].st_TimingDownElecStopHour=tmp8;//定时下电结束时
								        
								        AsciitoHex(&tmp8,&pdata[76+88*i]);
					      	gDcParam2[i].st_TimingDownElecStopMin=tmp8;//定时下电结束分
									
									
									
									if((gDcParam2[i].st_TimingDownElecStarHour==gDcParam2[i].st_TimingDownElecStopHour)&&
										(gDcParam2[i].st_TimingDownElecStarMin==gDcParam2[i].st_TimingDownElecStopMin))
									{
										gDcParam2[i].st_TimingDownElecEnable=0;
									}
									else
									{
										  gDcParam2[i].st_TimingDownElecEnable=1;
									}
									
								
							}
							
							saveE2D3=1;
						}
				 
				 
				 
				 
				 
			 }
		}
	
	}
	else if(cmd[1]==0xD4) //  7.13	告警记录
  { u8 tmp8=0;
		if(cmd[0]==0x40)
		{   
        tmp8=0;		//交流瓶	
		}
		else if((cmd[0]==0x41)||(cmd[0]==0x43))
		{
			 tmp8=3;		//模块
		}
		else if(cmd[0]==0x42)	
		{
		  tmp8=1;		//直流瓶
		}
		else if(cmd[0]==0xE1)	
		{
			tmp8=2;		 //系统
		}
		else if(cmd[0]==0xE2)	
		{
			tmp8=4;		 //用户配电
		}			
			u8 tmpwarn[11];
			         tmpwarn[0]=0;
			         tmpwarn[1]=1;
						   tmpwarn[2]=30;
			         tmpwarn[3]=15;
			         tmpwarn[4]=20;
			         tmpwarn[5]=33;
			         tmpwarn[6]=3;
			         tmpwarn[7]=0x10;
			         tmpwarn[8]=1;
			     u16 _year=2021;
			
			
			
			
			
			     if(cmd[2]==0)//第一条记录
					 {
						 gAlarmRecord[tmp8]=alarmhead[tmp8];
						 if(gAlarmRecord[tmp8]==0xFFFF) return NULL;//首条记录为空，直接返回
		
						 
					 }
					
			      if(gAlarmRecord[tmp8]==0xFFFF) return NULL;//首条记录为空，直接返回
			      pgh52c0->readI2C(ALARM_DATA_STAR+12*gAlarmRecord[tmp8],&tmpwarn[6],4);//获取当记录时间
						       _year=((uTIME *)(&tmpwarn[6]))->year;
						        tmpwarn[1]=((uTIME *)(&tmpwarn[6]))->mon;
						        tmpwarn[2]=((uTIME *)(&tmpwarn[6]))->day;
						        tmpwarn[3]=((uTIME *)(&tmpwarn[6]))->hour;
						        tmpwarn[4]=((uTIME *)(&tmpwarn[6]))->min;
						        tmpwarn[5]=((uTIME *)(&tmpwarn[6]))->sec;
						 
						 pgh52c0->readI2C(ALARM_DATA_STAR+6+12*gAlarmRecord[tmp8],&tmpwarn[9],2);//获取告警数据
						 
						 
						 warnChange(tmpwarn,(WarnStruct *)&tmpwarn[9]);//告警数据映射转换
					 
						 //////////////////////////////////将告警记录指针指向下一条记录//////////////////////////////////////
					  if(cmd[2]<2)// 0,1
						  pgh52c0->readI2C(ALARM_DATA_STAR+8+12*gAlarmRecord[tmp8],(u8 *)&gAlarmRecord[tmp8],2);//获取后向索引
					 else if(cmd[2]==2)
						   pgh52c0->readI2C(ALARM_DATA_STAR+10+12*gAlarmRecord[tmp8],(u8 *)&gAlarmRecord[tmp8],2);//获取前向索引
						 
						 if(gAlarmRecord[tmp8]==0xffff)//指针为0xFFFF 表示为最后一条记录，后面无记录
						 {
							 tmpwarn[0]=0x01;
						 }
						 
			
			
			   ytd1363data *cidD440=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*11);
						
							if(cidD440!=NULL)
							{
								    SetYDT1363(cidD440,TYPE_ONEBYTE,&tmpwarn[0] ,1);// DATATYPE
								    SetYDT1363(NULL,TYPE_TWOBYTE,&_year ,1);//DATATIME1
								    SetYDT1363(NULL,TYPE_ONEBYTE,&tmpwarn[1] ,1);//DATATIME3
								    SetYDT1363(NULL,TYPE_ONEBYTE,&tmpwarn[2] ,1);//DATATIME4
								    SetYDT1363(NULL,TYPE_ONEBYTE,& tmpwarn[3] ,1);//DATATIME5
								    SetYDT1363(NULL,TYPE_ONEBYTE,&tmpwarn[4] ,1);//DATATIME6
								    SetYDT1363(NULL,TYPE_ONEBYTE,&tmpwarn[5] ,1);//DATATIME7
								    SetYDT1363(NULL,TYPE_ONEBYTE,& tmpwarn[6] ,1);//WARNTYPE
								    SetYDT1363(NULL,TYPE_ONEBYTE,&tmpwarn[7] ,1);//WRANPARA
								    SetYDT1363(NULL,TYPE_ONEBYTE,&tmpwarn[8] ,1);//EVENTFLAG
								     END_SET_YDT1363//结束标志，用以计算长度 
								
								 pdat=Getdata(cidD440,0,NULL,NULL);
							}
							
							
							 vPortFree(cidD440);
			       cidD440=NULL;
							  
		//}
	}

	else if(cmd[1]==0xD5)//产品信息
	{
		 if(cmd[0]==0xE1)
		 {  // u8 tmp8[2]={0x14,0xE6};//额定电压
			  u8 *tmpv8data;
			  u8 *ptmpv8=(u8 *)pvPortMalloc(sizeof(u8)*62);
			     
			     if(ptmpv8==NULL) return NULL;
			      tmpv8data=ptmpv8;
			 
			 
			 
			 
			    ytd1363data *cidE1D5=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*63);
			    if(cidE1D5!=NULL)
					{  
						     * ((u16*)&tmpv8data[0])= LittleToBig(5350);//12
                 * ((u16*)&tmpv8data[2])= LittleToBig(gMaxModuleCurr);//34
                      tmpv8data[4]=0;//保留//5
						          tmpv8data[5]=0;//保留//6
						          tmpv8data[6]=VerNB/100;//版本
						          tmpv8data[7]=VerNB%100;//版本

							 
						  	SetYDT1363(cidE1D5,TYPE_ONEBYTE,&tmpv8data[0],1);//半个额定电压
						       for(u8 i=1;i<8;i++)
					    	SetYDT1363(NULL,TYPE_ONEBYTE,&tmpv8data[i],1);//半个额定电压，系统额定电流 ,主版本号，次版本号
						
						  
						    
						
						 tmpv8data=&tmpv8data[8];
						// tmpv8data=(u8 *)"H52c0";
						memcpy(tmpv8data,(const u8 *)"MER048-600",10);
						  for(u8 i=10;i<16;i++)
						  tmpv8data[i]=' ';
						   for(u8 i=0;i<16;i++)
					    SetYDT1363(NULL,TYPE_ONEBYTE,&tmpv8data[i],1);//系统型号
						
						    tmpv8data=&tmpv8data[16];
						 memcpy(tmpv8data,(const u8 *)gmSN,16);
						for(u8 i=0;i<16;i++)
					    SetYDT1363(NULL,TYPE_ONEBYTE,&tmpv8data[i],1);//监控模块序列号
							
							 tmpv8data=&tmpv8data[16];
						 memcpy(tmpv8data,(const u8 *)gsSN,16);
						for(u8 i=0;i<16;i++)
					    SetYDT1363(NULL,TYPE_ONEBYTE,&tmpv8data[i],1);//系统序列号
							
//							 tmpv8data=&tmpv8data[16];
//						 memcpy(tmpv8data,(const u8 *)"123456",6);
						for(u8 i=0;i<6;i++)
					    SetYDT1363(NULL,TYPE_ONEBYTE,&gMAC[i],1);//MAC
							
							END_SET_YDT1363//结束标志，用以计算长度
							
							 pdat=Getdata(cidE1D5,0,NULL,NULL); 
					    vPortFree(cidE1D5);
					    cidE1D5=NULL; 
						
					}
					vPortFree(ptmpv8);
		 }
	}
	
	else if(cmd[1]==0xD6) // 时刻表
	{
			if(cmd[0]==0x40)
			{
				u8 *ptmpTimeTable=(u8 *)pvPortMalloc(sizeof(u8)*36*5);
				  if(ptmpTimeTable!=NULL) 
					{
							 ytd1363data *cid40D6=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*122);
							if(cid40D6!=NULL)
							{ 
											 SetYDT1363(cid40D6,TYPE_ONEBYTE,NULL ,5);//时间表数量5   
										 for(u8 i=0;i<5;i++ )	
									 { 				
										 
										u16 *ptmp16=(u16 *)&ptmpTimeTable[i*36]; 
										u8  *ptmp8=(u8 *)&ptmp16[12];
											 
										 
												YeardayToDate(gsPeakTimeInteval[i].st_yday,(u8*)&ptmp16[0],1);
											 SetYDT1363(NULL,TYPE_TWOBYTE,&ptmp16[0] ,1);//时刻表生效日期
										 
											for(u8 j=1;j<12;j++)//时段2~12
										 {
											 
													 GetTimeInMin(gsPeakTimeInteval[i].st_time[j],(u8*)&ptmp16[j],1);
													SetYDT1363(NULL,TYPE_TWOBYTE,&ptmp16[j] ,1);//时段开始时刻 ，时段1默认为0不用发
										 }
										 
										 
											for(u8 j=0;j<12;j++)//时段类型1~12
										 {
															ptmp8[j]=GetSpeakFlag(i,j);
													SetYDT1363(NULL,TYPE_ONEBYTE,&ptmp8[j] ,1);//时段开始时刻
										 }
										 
										 
						
									 }
										END_SET_YDT1363//结束标志，用以计算长度 
											pdat=Getdata(cid40D6,0,NULL,NULL);		
									 
												 vPortFree(cid40D6);	
								}				 
               vPortFree(ptmpTimeTable);
							}								
            		
				       ptmpTimeTable=NULL;
				
			}
	}

	 else if(cmd[1]==0xD7)//时刻表设置
	{
		 if(cmd[0]==0x40)
		 {
			 if(isTieta!=2){//网页 ,协议无相关指令
					if(predat[0]==5) {//总共为5个列表
						
							for(u8 i=0;i<5;i++)
								{
									u8 *ptmp=&predat[i*36+1];
									
								
									SetSPeakData(i,ptmp[0],ptmp[1]);
										for(u8 j=1;j<12;j++)
									{
										SetIimeInteval(i,j,ptmp[2*j],ptmp[2*j+1]);
									}
									
										 ptmp=&ptmp[24];
									
									for(u8 j=0;j<12;j++)
									{
										SetSpeakFlag(i,j,(SpeakFlag)ptmp[j]);
									}
									
									
									
									
								}

					}
				   
				}
        else if(isTieta==2)
				{
					u8 tmp1,tmp2,tmp3;
					   AsciitoHex(&tmp1,&predat[0]);//第几大段
					   tmp1=tmp1-1;
					    AsciitoHex(&tmp2,&predat[2]);
					    AsciitoHex(&tmp3,&predat[4]);
					
					  SetSPeakData(tmp1,tmp2,tmp3);//设置大段日期
					
					  SetIimeInteval(tmp1,0,0,0);//第一个时段默认为0时0分
					  for(u8 i=0;i<11;i++)
					{
						
						  AsciitoHex(&tmp2,&predat[6+4*i]);
					    AsciitoHex(&tmp3,&predat[6+4*i+2]);
						 
						 SetIimeInteval(tmp1,i+1,tmp2,tmp3);
					}
					
					
					 for(u8 i=0;i<12;i++)
					{
						
						  AsciitoHex(&tmp2,&predat[50+2*i]);
					  
						 
						 SetSpeakFlag(tmp1,i,(SpeakFlag)tmp2);
					}
					
					
					
				}		

          save40D7=1;				
		 }
	}
	else if(cmd[1]==0xD8)//定义数校准
	{
		 u8 _type;
		AsciitoHex(&_type,&predat[0]);
		AsciitoHex(&CalibrationI_ch,&predat[2]);
	 CalibrationI_val=bswap_32(AsciitoHex32(&predat[4])) ;
	
		if(_type==1)
		{
			setCalibrationI=1;
		}
		else if(_type==0)
		{
			setCalibrationV=1;
		}
		
		
	}
	else if(cmd[1]==0xD9)//定义数校准
	{
		// int a=2;
	}

  else if(cmd[1]==0xDA)//身份认证
	{
		
		if(cmd[0]==0xE1)
		{
			  u8 auser=0;
			 ytd1363data * cid42DA=NULL;
			   for(u8 i=0;i<8;i++)
			{
				     if(predat[i]>0x30)
						 {
							   predat[i]=(~(predat[i]-0x30))&0x0F;
						 }
			}
			 
			
			                                       //  <- 
			if((predat[0]==2)&&(predat[1]==1)&&    //  2   1
				  (predat[2]==4)&&(predat[3]==3)&&   //  4   3
          (predat[4]==6)&&(predat[5]==5)&&   //  6   5
			   (predat[6]==0x2F)                        
		     )//123456
			{
				   auser=1; //L1
			}                                          //    <-
			else if((predat[0]==5)&&(predat[1]==6)&&   //   5   6
				       (predat[2]==3)&&(predat[3]==4)&&   //  3   4
               (predat[4]==1)&&(predat[5]==2)&&  //   1   2
			        (predat[6]==0x2F)                   //  
		     )//123457
			{
				   auser=2;  //L2
			}
			else {
				       if((predat[6]==0x2F)|| (predat[7]==0x2F))
							 {
								 auser=0;//第 7 8位为空时不用再作判断，返回无效密码即可
							 }
							 else
							 {
									 u8 _mon=predat[1]*10+predat[0];
									 u8 _day=predat[3]*10+predat[2];
									 u8 _hour=predat[5]*10+predat[4];
									 u8 _min=predat[7]*10+predat[6];
								
								if( (_mon==gTimer.mon)&&
										(_day==gTimer.day)&&
										(_hour==gTimer.hour)&&
										(_min==gTimer.min)
									 )
									 {
									 auser=3;  //L3
									 }
								 }
				
				
				
			}
			
			
			
			
			
			  cid42DA=(ytd1363data *)pvPortMalloc(sizeof(ytd1363data)*2);	
			if(cid42DA!=NULL)
			{
			   	SetYDT1363(cid42DA,TYPE_ONEBYTE,&auser ,1);//dataflag
			   END_SET_YDT1363//结束标志，用以计算长度
			   pdat=Getdata(cid42DA,0,NULL,NULL);
				 vPortFree(cid42DA);
				
			}
		}
	}
	else if(cmd[1]==0xDD)//序列号获取
	{
		 	if(cmd[0]==0xE1)
		{
			 u8 cmd_type;
			 AsciitoHex(&cmd_type,&predat[0]);
			
			if(cmd_type==0x80)
			{
				for(u8 i=0;i<16;i++)
				{
					//gmSN[i]=predat[i+2];
						AsciitoHex(&gmSN[i],&predat[(i+1)*2]);
				}
				gmSN[16]=0;
					pgh52c0->writeI2C(SYS_INFO_START,gmSN,17);
			}
			else if(cmd_type==0x81)
			{
				  for(u8 i=0;i<16;i++)
					{
						//gsSN[i]=predat[i+2];
						AsciitoHex(&gsSN[i],&predat[(i+1)*2]);
					}
					gsSN[16]=0;
					pgh52c0->writeI2C(SYS_INFO_START+17,gsSN,17);
			}
			else if(cmd_type==0x82)
			{
				   for(u8 i=0;i<6;i++)
					{
						///gMAC[i]=predat[i+2];
						AsciitoHex(&gMAC[i],&predat[(i+1)*2]);
					}
					
					pgh52c0->writeI2C(SYS_INFO_START+34,gMAC,6);
			}
		}
	}
	
	return  pdat;
}


u8 * protocol_TieTa_1363(u8 Ver, u8 COMMAND_GROUP, u8 ADDR_Temp,u8 CID1_Temp,u8 CID2_Temp,u8 * Info_Data )//生成1363协议包头
{
	
   u8 * Point;
	u16 Info_Data_Length;  //Info长度
	u16 Data_Length_TOT;

	u16 Info_Data_Length_S;  //转换后

 
	u16 CheckSum;
	
  u8 LCHKSUM;
  u8 temp;
	
	u8 L1=0;
	u8 L2=0;
	u8 L3=0;
	//u8 myaddr=monitor_addr;
 

 if((CID2_Temp==0x4F)||(CID2_Temp==0x50))//请求版本号，或地址，或用无效地址请求
  {
	   Info_Data_Length=0;
		 CID2_Temp=0;
		 ADDR_Temp=monitor_addr;
	}
 else
 {
	 if(Info_Data!=NULL)
	  {
	   Info_Data_Length = strlen((const char *)Info_Data);//获取字据段长度
	    if( Info_Data_Length <=0  )
			 return 0;
			CID2_Temp=0;
		}
		else
		{
			Info_Data_Length=0;
		 


			
		}
		
		 if(ADDR_Temp!=monitor_addr)	//地址不是本机，且不是查询地址指令不返回任何东西
		 return 0;		
		
 }
			
			 
			
	
	Data_Length_TOT=Info_Data_Length+18;//计算总帧长
  
//   if(COMMAND_GROUP==0xFF)
//	 Data_Length_TOT=Data_Length_TOT+2;//若COMMAND_GROUP为0xFF，再插入2个字节长度	 
			
   Point = (u8*)pvPortMalloc(Data_Length_TOT+1);//获取空间，预留一个空字节
	  if( Point == NULL )
		return 0;		
			

    Point[0] = SOI ; //帧头  
    HextoAscii(&Point[1],&Ver);//版本号
    HextoAscii(&Point[3],&ADDR_Temp);//地址
    HextoAscii(&Point[5],&CID1_Temp);//CID1
    HextoAscii(&Point[7],&CID2_Temp);//CID2



	/******************** Length = LENID + LCHKSUM *******************/
	 L1 =    (u8)(Info_Data_Length>>8)&0x0F;    
	 L2 =  (((u8)Info_Data_Length) &0xF0)>>4;
   L3 =    (u8)Info_Data_Length &0x0F;
	 LCHKSUM =  ~((L1 + L2 + L3)%16) +1  ;
	 LCHKSUM<<=4;
   Info_Data_Length_S = (LCHKSUM<<8)| Info_Data_Length;

     temp=(Info_Data_Length_S&0xff00)>>8;
	   HextoAscii(&Point[9],&temp);//Len1
		 temp=(u8)Info_Data_Length_S;
	   HextoAscii(&Point[11],&temp);//Len2
	
	
	
	 u16 base=13;//数据段开始
	
    //Info 数据
	 if(Info_Data!=NULL)//数据指针不为空
	 {
	   memcpy( (char*)&Point[base],(const char *)Info_Data,Info_Data_Length );
     vPortFree(Info_Data);//释放 Info_Data 所占用的内存
	 }
	 CheckSum = Check_Sum(Point,Data_Length_TOT-6);//扣除SOI 校验和 EOI所占的长度
   base=Data_Length_TOT-5;//第一个校验字节的位置
    
	 temp=(CheckSum&0xff00)>>8;
	 HextoAscii(&Point[base],&temp);//校验字节1
	 base+=2;
	 temp=(u8)CheckSum;
	 HextoAscii(&Point[base],&temp);//校验字节2
	 base+=2;
   Point[base]=EOI;
	 Point[base+1]='\0';
	 return Point;
}








#include "powercan.h"
#include "globalval.h"
u32 gAcStopTime[2]={5,5};//,5,5,5};
u8 ticktimeDelay[2]={20,20};//,20,20,20};
u8 ticktimeAC[2]={0,0};//,0,0,0};
//u8 delayDownFlag[2]={0,0};//,0,0,0};
extern u16 gVac[7];
extern u16 TOT_SOC;
u8 acdelay=140;
u8 usart3ConnetTimeOut=0;
void DownElectronicOnTick(void) //每秒调用1次
{
	for(u8 i=0;i<2;i++)
	{
		   if(gAcFlag==0)//停电交流 
			 {

				 
				     if(gAcStopTime[i]>0)
							gAcStopTime[i]--;
				 
			}
			 
			
			if((*((u16 *)&gpSysData[DCVOLTAGE])<gDcParam0[i].st_LDVoltage))		//系统电压小于用户下电电压
			{
				 if(ticktimeDelay[i]>0)
				  ticktimeDelay[i]--;
			}
			else
			{
				  ticktimeDelay[i]=20;//重置延时计数
			}
			
			
			
			 if((gVac[0]==0)&&(gVac[1]==0)&&(gVac[2]==0))
			{
				if(acdelay>0)
					acdelay--;
			}
			else
			{
				 acdelay=140;
			}
		
			
			
			
			
			
	}
					
}


void ADMonlineDetect(void)
{
	if(gAcmOnLineCount<250)
				      gAcmOnLineCount++;
           if(gAcmOnLineCount==249)
					 {//交流模块掉失

						 
						 gAcOnLineFlag=0;//
					 
					  }	 
}




extern s32 RealTimeBatcur;
void DownElectronicDetectAC(void)
{
    if((gAcOnLineFlag==0)&&(usart3ConnetTimeOut==0)) //交流配电单元及电能表不在线，取整流模块输入电压   usart3ConnetTimeOut没用
		{
			  


//			   gSPD=0XFF;
				    

			 u16 tmp16=0;
			  u8 tmp8=0;
			
			for(u8 i=0;i<3;i++)//求三相电压和
			{
				if(gVac[i]>0)
				{
				 tmp16+=gVac[i];
					tmp8++;
				}
			}
			
			if(tmp8>0)//求三相电压平均值
			{
				tmp16=tmp16/tmp8;
			}
			
			

			if(gVac[1]>0)						//若模块A相电压存在
			pgACmointor->st_Ua=gVac[1];
			else
			pgACmointor->st_Ua=tmp16;//若不存在用三相平均电压代替	
			
		
			if(gVac[2]>0)          //若模块B相电压存在
			pgACmointor->st_Ub=gVac[2];
			else
			pgACmointor->st_Ub=tmp16;//若不存在用三相平均电压代替		
		 
	 
			if(gVac[0]>0)         //若模块C相电压存在
			pgACmointor->st_Uc=gVac[0];
			else
			pgACmointor->st_Uc=tmp16;//若不存在用三相平均电压代替		
			
			
			if((gmoduleInputLowV&0x01)==0x01)//A相缺相
			 pgACmointor->st_Ua=0;	
					
			if((gmoduleInputLowV&0x02)==0x02)//B相缺相
			 pgACmointor->st_Ub=0;		 
					 
      if((gmoduleInputLowV&0x04)==0x04)//c相缺相
			 pgACmointor->st_Uc=0;
					 
					 


			    
			pgACmointor->st_Frq=gVac[3];//用模频率替代交流单元测试的C相

			
			
			    pgACmointor->st_Ia=*(u16 *)&gpSysData[INA_CURR];
			     
			    pgACmointor->st_Ib=*(u16 *)&gpSysData[INB_CURR];
				
					pgACmointor->st_Ic=*(u16 *)&gpSysData[INC_CURR];
					
					
					
				pgACmointor->st_Pa=0;	
				
			pgACmointor->st_totalenergy=0;;
				
				//(*(s16*)(&gpSysData[TOTAL_BATTI])
				
				 if( 
							  ((gVac[0]==0)&&(gVac[1]==0)&&(gVac[2]==0)&&((*(u16*)(&gpSysData[DCVOLTAGE])<(5305)))&&(acdelay==0))||//少53.05V才触发停电,以停止模块通信故障，引起交流停电告警。
						    ((gVac[0]==0)&&(gVac[1]==0)&&(gVac[2]==0)&&(RealTimeBatcur<-50))//有放电电流大于5A,三相电压为0 可认为停电
						  )
						{
							 if(gAcFlag==1){
									gAcStopTime[0]=gDcParam1[0].st_LDDelay*6;//gDcParam1[n].st_LDDelay单位为0.1min 为6秒   用户设置的下电时间 在市电存在时才可以设置时间
									gAcStopTime[1]=gDcParam1[1].st_LDDelay*6;
										
                   gAcFlag=0;
							}

						}
						else
						{
							  if(gAcFlag==0)
								{
							    gAcFlag=1;							
								}
						}
					
			
			
			
		}
		else 
		{
			
		
						if(
									((pgACmointor->st_Ua<5000)&& (pgACmointor->st_Ub<5000)&&(pgACmointor->st_Uc<5000)&&(gSinglePhase==0))||////交流停电 三相电压都小于50v
									((pgACmointor->st_Ua<5000)&&(gSinglePhase==1))//单相
							)
							 {
									
									
								 
								 if(gAcFlag==1){
											gAcStopTime[0]=gDcParam1[0].st_LDDelay*6;//gDcParam1[n].st_LDDelay单位为0.1min 为6秒   用户设置的下电时间
											gAcStopTime[1]=gDcParam1[1].st_LDDelay*6;
				
                     gAcFlag=0;		//标记市电停电
									}
								 
									
									 
									
									
								
								 
								}
								else//交流有电
								{
									
									if(gAcFlag==0)
									
									gAcFlag=1;
									
								}
		}

	   
	


       *((s16 *)&gpSysData[PHA_VOLTAGE])=pgACmointor->st_Ua;
		   *((s16 *)&gpSysData[PHB_VOLTAGE])=pgACmointor->st_Ub;
		   *((s16 *)&gpSysData[PHC_VOLTAGE])=pgACmointor->st_Uc;
       *((s16 *)&gpSysData[FREQ])=pgACmointor->st_Frq;

}
void setRelay(u8 ch,u8 act)
{
	       if(ch==1)
	        pgh52c0->m_do._doBit.output0=act;//   b0-OC9 
				 else if(ch==2)
					pgh52c0->m_do._doBit.output1=act;//   b1-OC10 
   				
}

void DownElectronicCtrl(void)
{
	 u8 i;
	u16 *precoverV=&recoverV1;
	u16* precoverSOC=&RecoverySOC;
	u8* pDC8data=gDCdistribution.pst_status;//(u8 *)gpDCdistribution->GetDataAddr(WRANNING);

   if(genableTimeFlag==0)return;
		u8 tmp=1;
	  for(i=0;i<2;i++)
	{
	
		   
			 switch( gDcParam0[i].st_downModle)		//下电模式
			 {
				 //禁用下电
				 case LD_NONE:
				 {
				       if( (locdDownFlag&tmp)!=0)
							 {
								 
														if((pDC8data[i]&0x0F)==0x08)  //取低位 判断有无触发时间下电
																{
																	pDC8data[i]&=0xF0;			//清除低位电压下电标志
																	
																	switch(pDC8data[i]&0xF0)
																			{
																				case 0x10:
																					gDcParam0[i].st_downModle = LD_VOL;
																				break;
																				case 0x40:
																					gDcParam0[i].st_downModle = LD_SOC;
																				break;
																				case 0x20:
																					gDcParam0[i].st_downModle = LD_STOP_V_TIM;
																					break;
																   
																			}
																}
																
														if(((pDC8data[i]&0xF0)>>4)==0x08)  //取高位 判断有无触发时间下电
																{
																	pDC8data[i]&=0x0F;			//清除高位电压下电标志
																  
																	switch(pDC8data[i]&0x0F)
																	{
																		case 0x01:
																			gDcParam0[i].st_downModle = LD_VOL;
																		break;
																		case 0x04:
																			gDcParam0[i].st_downModle = LD_SOC;
																		break;
																		case 0x08:
																			gDcParam0[i].st_downModle = LD_STOP_V_TIM;
																			break;
																	}
																}
																
															if( gAcFlag==0 || pDC8data[i]==0 )
																	{
																		locdDownFlag&=~tmp;
																		setRelay(i+1,0);// 接上接触器，恢复供电
																		if(gAcFlag==0) 
																			pDC8data[i]=0;
														
																	}
															minusAlarm(MONITOR_BRANCH,i+1,DOWNELE);
																	
								 
//							   setRelay(i+1,0);// 接上接触器，恢复供电
//								 minusAlarm(MONITOR_BRANCH,i+1,DOWNELE);
//								 pDC8data[i]=0;// 表示恢复供电
							 }
//							 locdDownFlag&=~tmp;
//				       delayDownFlag[i]=0;
				     
				     break;
						 }
					
					//电压下电 
				 case LD_VOL:
				 {
										if( ((gAcFlag==0)&&((*((u16 *)&gpSysData[DCVOLTAGE])<gDcParam0[i].st_LDVoltage))&&(ticktimeDelay[i]==0)))		//系统下电电压小于用户设置的下电电压
											 {
												      if((locdDownFlag&tmp)==0)//下电操作
																{
																	  locdDownFlag|=tmp;	
																	  pDC8data[i]|=0x01;// 表示电压下电
																	
																	   setRelay(i+1,1);// 断开接触器，下电操作  
																		addAlarm(MONITOR_BRANCH,i+1,DOWNELE);
																}
																pDC8data[i]&=0x0F;//将上一个值清除
																pDC8data[i]|=0x10;//第二次下电
																 
											 }
											 
											 										 //&&((pDC8data[i]&0x01)==0x01)||(pDC8data[i]&0x10)==0x10)
											 if((gAcFlag==1)&&(*((u16 *)&gpSysData[DCVOLTAGE])>precoverV[i]))			//系统电压大于恢复电压  存在电压下电
											 {
												     if( (locdDownFlag&tmp)!=0)
															{
																  																   																
																if((pDC8data[i]&0x0F)==0x01)  //取低位 判断有无触发电压下电
																{
																	
																	pDC8data[i]&=0xF0;			//清除低位电压下电标志
																	switch(pDC8data[i]&0xF0)
																			{
																				case 0x20:
																					gDcParam0[i].st_downModle = LD_STOP_V_TIM;
																				break;
																				case 0x40:
																					gDcParam0[i].st_downModle = LD_SOC;
																				break;
																				case 0x80:
																					gDcParam0[i].st_downModle = LD_NONE;
																					break;
																   
																			}
																}
																
																if(((pDC8data[i]&0xF0)>>4)==0x01)  //取高位 判断有无触发电压下电
																{
																	pDC8data[i]&=0x0F;			//清除高位电压下电标志
																	
																			switch(pDC8data[i]&0x0F)
																			{
																				case 0x02:
																					gDcParam0[i].st_downModle = LD_STOP_V_TIM;
																				break;
																				case 0x04:
																					gDcParam0[i].st_downModle = LD_SOC;
																				break;
																				case 0x08:
																					gDcParam0[i].st_downModle = LD_NONE;
																					break;
																   
																			}
																}
																
																
																   
																	if(pDC8data[i]==0)
																	{
																		locdDownFlag&=~tmp;//下电标志清0
																		setRelay(i+1,0);// 接上接触器，恢复供电
																	}
																minusAlarm(MONITOR_BRANCH,i+1,DOWNELE);
//																if(((pDC8data[i]&0x70)>>4)==(pDC8data[i]&0x07))//无其它下电时
//																    setRelay(i+1,0);// 接上接触器，恢复供电
//																   pDC8data[i]&=0xF8;// 表示恢复供电
//																	 minusAlarm(MONITOR_BRANCH,i+1,DOWNELE);
															}
																
											 }
											 
											 break;
											 
											 
											 
											 
				 }
				 case LD_STOP_V_TIM:
         {
					  u16 ctimer=0;
					  u16 stimer=0;
					  u16 etimer=0;
					 
											if(gDcParam2[i].st_TimingDownElecEnable==1)
                      {												
											  ctimer=gTimer.hour*60+gTimer.min;
											  stimer=gDcParam2[i].st_TimingDownElecStarHour*60+gDcParam2[i].st_TimingDownElecStarMin;
											  etimer=gDcParam2[i].st_TimingDownElecStopHour*60+gDcParam2[i].st_TimingDownElecStopMin;
	                     }
											
											if(stimer==etimer)
											{gDcParam2[i].st_TimingDownElecEnable=0;}
											
											
											//时间下电
											 if(((gAcFlag==0)&&( gAcStopTime[i]==0)&&(gDcParam0[i].st_downModle==LD_STOP_V_TIM)))		//交流停电 延时结束 
											 {
												        if((locdDownFlag&tmp)==0)//下电操作
																{
																	  locdDownFlag|=tmp;	
																	   pDC8data[i]|=0x02;// 表示延时下电
																	
																	   setRelay(i+1,1);// 断开接触器，下电操作  
																		addAlarm(MONITOR_BRANCH,i+1,DOWNELE);
																	
																	
																}
																pDC8data[i]&=0x0F;//将高位清除，保留第一次触发的下电值
																pDC8data[i]|=0x20;//第二次下电
																
											 }
											 
											 
										
/*											 	 
											 //定时下电
//											 else if(  ((ctimer>=stimer)&&(ctimer<etimer)&&(gDcParam2[i].st_TimingDownElecEnable==1))||//定时切断负载  stimer<etimer
//											     (((ctimer>=stimer)||(ctimer<etimer))&&(gDcParam2[i].st_TimingDownElecEnable==1)&&(stimer>etimer))//定时切断负载  stimer>etimer
//											 )
//											 {
//												      if((locdDownFlag&tmp)==0)//下电操作
//																{
//																	  locdDownFlag|=tmp;	
//																	   pDC8data[i]|=0x04;// 表示定时下电
//																	   setRelay(i+1,1);// 断开接触器，下电操作  
//																		addAlarm(MONITOR_BRANCH,i+1,DOWNELE);
//																}
//																pDC8data[i]&=0x8F;//将上一个值清除
//																pDC8data[i]|=0x40;//第二次下电
//											 }
*/											 
											 
											 
											 
											 
											 
											 
	
											  //&&((pDC8data[i]&0x02)==0x02)||(pDC8data[i]&0x20)==0x20)
											 if((gAcFlag==1)&&(*((u16 *)&gpSysData[DCVOLTAGE])>precoverV[i]))
												{
													   if( (locdDownFlag&tmp)!=0)
															{
																
																if((pDC8data[i]&0x0F)==0x02)  //取低位 判断有无触发时间下电
																{
																	pDC8data[i]&=0xF0;			//清除低位电压下电标志
																	
																	switch(pDC8data[i]&0xF0)
																			{
																				case 0x10:
																					gDcParam0[i].st_downModle = LD_VOL;
																				break;
																				case 0x40:
																					gDcParam0[i].st_downModle = LD_SOC;
																				break;
																				case 0x80:
																					gDcParam0[i].st_downModle = LD_NONE;
																					break;
																   
																			}
																}
																	
																if(((pDC8data[i]&0xF0)>>4)==0x02)  //取高位 判断有无触发时间下电
																{
																	pDC8data[i]&=0x0F;			//清除高位电压下电标志
																  
																	switch(pDC8data[i]&0x0F)
																	{
																		case 0x01:
																			gDcParam0[i].st_downModle = LD_VOL;
																		break;
																		case 0x04:
																			gDcParam0[i].st_downModle = LD_SOC;
																		break;
																		case 0x08:
																			gDcParam0[i].st_downModle = LD_NONE;
																			break;
																	}
																}
																
																  if(pDC8data[i]==0)
																	{
																		locdDownFlag&=~tmp;
																		setRelay(i+1,0);// 接上接触器，恢复供电
																	}
															minusAlarm(MONITOR_BRANCH,i+1,DOWNELE);
//																	if(((pDC8data[i]&0x70)>>4)==(pDC8data[i]&0x07))//无其它下电时
//																   setRelay(i+1,0);// 接上接触器，恢复供电
//																	pDC8data[i]&=0xF8;// 表示恢复供电
//																   minusAlarm(MONITOR_BRANCH,i+1,DOWNELE);
																
															}
												}
												
//												else if(
//													      (
//                                (gDcParam2[i].st_TimingDownElecEnable==1)&&((pDC8data[i]&0x04)==0x04)//使能定时下电
//																&&((ctimer<stimer)||(ctimer>=etimer))&&(stimer<etimer))|| //不在下电时间段内 定时恢复负载  stimer<etimer
//																((gDcParam2[i].st_TimingDownElecEnable==1)&&((pDC8data[i]&0x04)==0x04)//
//																 &&(ctimer>=etimer)&&(ctimer<stimer))//不在下电时间段内 定时恢复负载  stimer>etimer
//												       )
//												{
//													     if( (locdDownFlag&tmp)!=0)
//															{
//																  locdDownFlag&=~tmp;
//																  
//																  if(((pDC8data[i]&0x70)>>4)==(pDC8data[i]&0x07))//无其它下电时
//																   setRelay(i+1,0);// 接上接触器，恢复供电
//																	 pDC8data[i]&=0xF8;// 表示恢复供电
//																	 minusAlarm(MONITOR_BRANCH,i+1,DOWNELE);
//															}
//												}
											 
												
			 
					 
					 break;
				 }
					
					case LD_SOC:
					{
						if((gAcFlag==0)&&(TOT_SOC < gDcParam0[i].st_LDSoc))
						{
							if((locdDownFlag&tmp)==0)//下电操作
								{
									locdDownFlag|=tmp;	
									pDC8data[i]|=0x04;// 表示soc下电
																	
									setRelay(i+1,1);// 断开接触器，下电操作  
									addAlarm(MONITOR_BRANCH,i+1,DOWNELE);
								}
									pDC8data[i]&=0x0F;//将上一个值清除
									pDC8data[i]|=0x40;//第二次下电
						}
						
						
								if((gAcFlag==1)&&( TOT_SOC > precoverSOC[i] ))			//系统电压大于恢复SOC  存在SOC下电
											 {
												     if( (locdDownFlag&tmp)!=0)
															{
																  																   																
																if((pDC8data[i]&0x0F)==0x04)  //取低位 判断有无触发SOC下电
																{
																	
																	pDC8data[i]&=0xF0;			//清除低位SOC下电标志
																	switch(pDC8data[i]&0xF0)
																			{
																				case 0x10:
																					gDcParam0[i].st_downModle = LD_VOL;
																				break;
																				case 0x20:
																					gDcParam0[i].st_downModle = LD_STOP_V_TIM;
																				break;
																				case 0x80:
																					gDcParam0[i].st_downModle = LD_NONE;
																					break;

																			}
																}
																
																if(((pDC8data[i]&0xF0)>>4)==0x04)  //取高位 判断有无触发SOC下电
																{
																	pDC8data[i]&=0x0F;			//清除高位电压下电标志
																	
																			switch(pDC8data[i]&0x0F)
																			{
																				case 0x01:
																					gDcParam0[i].st_downModle = LD_VOL;
																				break;
																				case 0x02:
																					gDcParam0[i].st_downModle = LD_STOP_V_TIM;
																				break;
																				case 0x08:
																					gDcParam0[i].st_downModle = LD_NONE;
																					break;
																   
																			}
																}
																
																
																   
																	if(pDC8data[i]==0)
																	{
																		locdDownFlag&=~tmp;//下电标志清0
																		setRelay(i+1,0);// 接上接触器，恢复供电
																	}
																minusAlarm(MONITOR_BRANCH,i+1,DOWNELE);

															}
																
											 }
											 
											 break;
						
					}
			 
				 //手动下电
				 case LD_STOP_POWER: 
				 {
				               if((locdDownFlag&tmp)==0)
														 {
																locdDownFlag|=tmp;	
																setRelay(i+1,1);// 断开接触器，下电操作  
																addAlarm(MONITOR_BRANCH,i+1,DOWNELE);
															  pDC8data[i]|=0x08;// 表示手动下电
														 }
														 else
														{
																pDC8data[i]&=0x0F;//将高位清除，保留第一次触发的下电值
																pDC8data[i]|=0x80;//第二次下电
														 }
														
														 if(gAcFlag == 0)
														 {
															 gDcParam0[i].st_downModle = LD_STOP_V_TIM;//市电来电时按照时间下电方式恢复接触器
														 }
													
														 
/*												 
//											if((gAcFlag==1)&&(*((u16 *)&gpSysData[DCVOLTAGE])>precoverV[i]))			//市电恢复 系统电压大于恢复电压  存在手动下电
//											 {
//												     if( (locdDownFlag&tmp)!=0)
//															{
//																 
//																   
//																
//																
//																if((pDC8data[i]&0x0F)==0x08)  //取低位 判断有无触发手动下电
//																{
//																	pDC8data[i]&=0xF0;			//清除低位手动下电标志
//																	switch(pDC8data[i]&0xF0)
//																	{
//																		case 0x10:
//																			gDcParam0[i].st_downModle = LD_VOL;
//																		break;
//																		case 0x20:
//																			gDcParam0[i].st_downModle = LD_STOP_V_TIM;
//																			break;
//																	}
//																}
//																	
//																if(((pDC8data[i]&0xF0)>>4)==0x08)  //取高位 判断有无触发手动下电
//																{
//																	pDC8data[i]&=0x0F;			//清除高位电压下电标志
//																	
//																	switch(pDC8data[i]&0x0F)
//																	{
//																		case 0x01:
//																			gDcParam0[i].st_downModle = LD_VOL;
//																		break;
//																		case 0x02:
//																			gDcParam0[i].st_downModle = LD_STOP_V_TIM;
//																			break;
//																	}
//																}
//																
//																	if(pDC8data[i]==0)
//																	{
//																		locdDownFlag&=~tmp;
//																		setRelay(i+1,0);// 接上接触器，恢复供电
//																	}
//																   
//																	 minusAlarm(MONITOR_BRANCH,i+1,DOWNELE);
//																
//																
//															}
//											 }
*/
				       break;
					}
				 default:break;
														 
			 }
			 tmp<<=1;
			 
			
			 
	}
	
}

u8 downloadstatus[2]={0,0};		//用于保存下电方式
extern u16 TD_Standby_DischarAh;
///////////   后续修改版本        /////////////////////////////////////////
// PE12 下电1  PE14下电2
void DownElectronicCtrl2(void)
{
	 u8 i;
	u16 *precoverV=&recoverV1;
	u16* precoverSOC=&RecoverySOC;

   if(genableTimeFlag==0)return;
		u8 tmp=1;
	  for(i=0;i<2;i++)
	{
	
		   
			 switch( gDcParam0[i].st_downModle)		//下电模式
			 {
				 //禁用下电
				 case LD_NONE:
				 {
				       if( (locdDownFlag&tmp)!=0)
							 {
									downloadstatus[i]=0;
									locdDownFlag&=~tmp;
									setRelay(i+1,0);// 接上接触器，恢复供电							
									minusAlarm(MONITOR_BRANCH,i+1,DOWNELE);																	
							 }
				     break;
						 }
					
					//电压下电 
				 case LD_VOL:
				 {
										if( ((gAcFlag==0)&&((*((u16 *)&gpSysData[DCVOLTAGE])<gDcParam0[i].st_LDVoltage))&&(ticktimeDelay[i]==0)))		//系统下电电压小于用户设置的下电电压
											 {
												      if((locdDownFlag&tmp)==0)//下电操作
																{
																	  locdDownFlag|=tmp;	
																	  //pDC8data[i]|=0x01;// 表示电压下电
																		downloadstatus[i]|=0x01;// 表示电压下电
																	
																	   setRelay(i+1,1);// 断开接触器，下电操作  
																		addAlarm(MONITOR_BRANCH,i+1,DOWNELE);
																}
																 
											 }
											 
											 										 //&&((pDC8data[i]&0x01)==0x01)||(pDC8data[i]&0x10)==0x10)
											 if((gAcFlag==1)&&(*((u16 *)&gpSysData[DCVOLTAGE])>precoverV[i]))			//系统电压大于恢复电压  存在电压下电
											 {
												     if( (locdDownFlag&tmp)!=0)
															{																  																   																																
																	downloadstatus[i]=0;			//清除低位电压下电标志
																	locdDownFlag&=~tmp;//下电标志清0
																	setRelay(i+1,0);// 接上接触器，恢复供电
																	minusAlarm(MONITOR_BRANCH,i+1,DOWNELE);																																
															}
																
											 }											 
											 break;
							 
				 }
				 case LD_STOP_V_TIM:
         {
					  u16 ctimer=0;
					  u16 stimer=0;
					  u16 etimer=0;
					 
											if(gDcParam2[i].st_TimingDownElecEnable==1)
                      {												
											  ctimer=gTimer.hour*60+gTimer.min;
											  stimer=gDcParam2[i].st_TimingDownElecStarHour*60+gDcParam2[i].st_TimingDownElecStarMin;
											  etimer=gDcParam2[i].st_TimingDownElecStopHour*60+gDcParam2[i].st_TimingDownElecStopMin;
	                     }
											
											if(stimer==etimer)
											{gDcParam2[i].st_TimingDownElecEnable=0;}
											
											
											//时间下电
											 if((gAcFlag==0)&&((( gAcStopTime[i]==0)&&(gDcParam0[i].st_downModle==LD_STOP_V_TIM))||(*((u16 *)&gpSysData[DCVOLTAGE])<gDcParam0[i].st_LDVoltage)))		//交流停电 延时结束  添加保底下电电压43.2V
											 {
												        if((locdDownFlag&tmp)==0)//下电操作
																{
																	  locdDownFlag|=tmp;	
																	   //pDC8data[i]|=0x02;// 表示延时下电
																	
																		downloadstatus[i]|=0x02;// 表示延时下电
																	   setRelay(i+1,1);// 断开接触器，下电操作  
																		addAlarm(MONITOR_BRANCH,i+1,DOWNELE);

																}	
											 }
											 

											 if((gAcFlag==1)&&(*((u16 *)&gpSysData[DCVOLTAGE])>precoverV[i]))//i=0 一次下电恢复电压 i=1 二次下电恢复电压
												{
													   if( (locdDownFlag&tmp)!=0)
															{
																	downloadstatus[i]=0;			//清除低位电压下电标志						pDC8data[i]																								
																	locdDownFlag&=~tmp;
																	setRelay(i+1,0);// 接上接触器，恢复供电
																	minusAlarm(MONITOR_BRANCH,i+1,DOWNELE);																
															}
												}
					 break;
				 }
					
					case LD_SOC:
					{
						if((gAcFlag==0)&&(TOT_SOC < gDcParam0[i].st_LDSoc ||(*((u16 *)&gpSysData[DCVOLTAGE])<gDcParam0[i].st_LDVoltage)))
						{
							if((locdDownFlag&tmp)==0)//下电操作
								{
									locdDownFlag|=tmp;	
									//pDC8data[i]|=0x04;// 表示soc下电
										downloadstatus[i]|=0x04;// 表示soc下电
									
									setRelay(i+1,1);// 断开接触器，下电操作  
									addAlarm(MONITOR_BRANCH,i+1,DOWNELE);
								}
						}
						
						
								if((gAcFlag==1)&&( TOT_SOC > precoverSOC[i] ))			//系统电压大于恢复SOC  存在SOC下电
											 {
												     if( (locdDownFlag&tmp)!=0)
															{
																downloadstatus[i]=0;  																   																															
																locdDownFlag&=~tmp;//下电标志清0
																setRelay(i+1,0);// 接上接触器，恢复供电	
																minusAlarm(MONITOR_BRANCH,i+1,DOWNELE);
															}
																
											 }											 
											 break;
						
					}
					
					case LD_AH:
					{
						if((gAcFlag==0)&&((TD_Standby_DischarAh * 10) >= gDcParam0[i].st_LDAh ||(*((u16 *)&gpSysData[DCVOLTAGE])<gDcParam0[i].st_LDVoltage)))
						{
							if((locdDownFlag&tmp)==0)//下电操作
								{
									locdDownFlag|=tmp;	
									downloadstatus[i]|=0x05;// 表示容量下电
									
									setRelay(i+1,1);// 断开接触器，下电操作  
									addAlarm(MONITOR_BRANCH,i+1,DOWNELE);
								}
						}
						
						
								if((gAcFlag==1)&&(*((u16 *)&gpSysData[DCVOLTAGE])>precoverV[i]))			//系统电压大于恢复SOC  存在SOC下电
											 {
												     if( (locdDownFlag&tmp)!=0)
															{
																downloadstatus[i]=0;  																   																															
																locdDownFlag&=~tmp;//下电标志清0
																setRelay(i+1,0);// 接上接触器，恢复供电	
																minusAlarm(MONITOR_BRANCH,i+1,DOWNELE);
															}
																
											 }											 
											 break;
						
					}
			 
				 //手动下电
				 case LD_STOP_POWER: 
				 {
				               if((locdDownFlag&tmp)==0)
														 {
																locdDownFlag|=tmp;	
																setRelay(i+1,1);// 断开接触器，下电操作  
																addAlarm(MONITOR_BRANCH,i+1,DOWNELE);
															  downloadstatus[i]|=0x08;// 表示手动下电
														 }

														
														 if(gAcFlag == 0)
														 {
															 gDcParam0[i].st_downModle = LD_STOP_V_TIM;//市电来电时按照时间下电方式恢复接触器
														 }
													
														
				       break;
					}
				 default:break;
														 
			 }
			 tmp<<=1;
			 
			
			 
	}
	
}

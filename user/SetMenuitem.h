#ifndef SET_MENUITEM_H
#define SET_MENUITEM_H

#include "globalval.h"
#include "powercan.h"

void setOnRemoteCtrl(Screen *pCurrentScreen);
void SetDCDMenu(Screen *pCurrentScreen);
void SetModuleTP(Screen * pCurrentScreen);
void setSMRONOFF(Screen *pCurrentScreen);
void SetBootMenu(Screen *pCurrentScreen);
void SetBattTestMenu(Screen *pCurrentScreen);
void SetBattDownPara(Screen *pCurrentScreen);
void SetSleepPara(Screen *pCurrentScreen);
void SetPeakShiftPara(Screen *pCurrentScreen);
void SetPeakPara(Screen *pCurrentScreen);
void SetPeakShavePara(Screen *pCurrentScreen);
void SetCalibrationBattI(Screen *pCurrentScreen);
void SetCalibrationBattV(Screen *pCurrentScreen);
void ShowALARM(Screen *pCurrentScreen);
void setDiPara(Screen *pCurrentScreen);
void setDoPara(Screen *pCurrentScreen);
void SetUserDownPara(Screen *pCurrentScreen); // 设置用户下电
void SetTimePara(Screen *pCurrentScreen);
void SetAlarmPara(Screen *pCurrentScreen);
void SetOter(Screen *pCurrentScreen);
void GetAlarmRecordMenu(Screen *pCurrentScreen);
void GetEenergyRecordMenu(Screen *pCurrentScreen);
void GetBattTestRecordMenu(Screen *pCurrentScreen);
void ComparaPassWord(Screen *pCurrentScreen);
void FactorySettingPara(Screen *pCurrentScreen);
void SetUSRPara(Screen *pCurrentScreen);
void SetBranchDownParaMenu(Screen *pCurrentScreen);
void SetBranchBroadMenu(Screen *pCurrentScreen);
void SetBranchParaMenu(Screen *pCurrentScreen);
void SetBttCalibration(Screen *pCurrentScreen);
void Update_BattData(void);
void SetStaggerPeak(Screen *pCurrentScreen);
void SetBrainBatt(Screen *pCurrentScreen);
void Libatt_TotalElectricity_CharOrDis(void);
void SetBADCDC(Screen *pCurrentScreen);
void SetREC(Screen *pCurrentScreen);
void SetBattCoMenu(Screen *pCurrentScreen);
void GetBat(Screen *pCurrentScreen);
void GetElectriAccu(Screen *pCurrentScreen);
void GetIncomeAnalyse(Screen *pCurrentScreen);
void GetElectriAccu_12(Screen *pCurrentScreen);
void GetElectriAccu_30(Screen *pCurrentScreen);
void GetIncomeAnalyse_12(Screen *pCurrentScreen);
void GetIncomeAnalyse_30(Screen *pCurrentScreen);
void SetSysPara(Screen *pCurrentScreen);
void SetCapCalPara(Screen *pCurrentScreen);

extern u8 setPeakKey0;
extern u8 setPeakKey1;
extern u8 saveDayProfitSu;
extern u8 save_day_record_flag;
extern u8 Day_Record_Flag;
extern u8 saveDaySu;

void SaveE1D3(void);
void SaveE2D3(void);
void Save40D7(void);

void SetCalibrationI(void);
void SetCalibrationV(void);
void overHaulFlag();

extern u8 gDcmStatus[8];
#endif

#ifndef _SP_ECCFGPARA_H
#define _SP_ECCFGPARA_H

#include "SpEcComDef.h"

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************/
#if (EC_ADDFFMicNum == 2)

/* 定义通道顺序 */
#define TOP_TALK_MIC_IDX    (0)
#define BOTTOM_TALK_MIC_IDX (1)
#define LEFT_FF_MIC_IDX     (2)
#define RIGHT_FF_MIC_IDX    (3)
#define LEFT_FB_MIC_IDX     (4)
#define RIGHT_FB_MIC_IDX    (5)

/* 麦克风前置增益 */
#define INPUT_GAIN_TOP_TALK    (1.0f)
#define INPUT_GAIN_BOTTOM_TALK (1.0f)
#define INPUT_GAIN_LEFT_FF     (1.0f)
#define INPUT_GAIN_RIGHT_FF    (1.0f)
#define INPUT_GAIN_LEFT_FB     (1.0f)
#define INPUT_GAIN_RIGHT_FB    (1.0f)

#elif (EC_ACMic_DblSide_Enable == 1)

/**********************************
*    左边双麦阵列+右边双麦阵列    *
***********************************/
/* 定义通道顺序 */
#define LEFT_FF_MIC_IDX   (0)
#define LEFT_FB_MIC_IDX   (1)
#define RIGHT_FF_MIC_IDX  (2)
#define RIGHT_FB_MIC_IDX  (3)

/* 麦克风前置增益 */
#define INPUT_GAIN_LEFT_FF  (1.0f)
#define INPUT_GAIN_LEFT_FB  (1.0f)
#define INPUT_GAIN_RIGHT_FF (1.0f)
#define INPUT_GAIN_RIGHT_FB (1.0f)

#else

/* 定义通道顺序 */
#define TALK_MIC_IDX (1)
#define FF_MIC_IDX   (1)
#define FB_MIC_IDX   (2)
#define VPU_MIC_IDX  (3)
#define BACKFF_MIC_IDX (0)


/* 麦克风前置增益 */
#define INPUT_GAIN_TALK (13.0f)
#define INPUT_GAIN_FF   (1.0f)
#define INPUT_GAIN_FB   (1.0f)
#define INPUT_GAIN_VPU  (1.0f)
#define INPUT_GAIN_BACKFF (13.0f)

#endif

/* 定义anc模式 */
typedef enum {
    ANC_MODE_OFF = 0,
    ANC_MODE_ON,
    ANC_MODE_TRANSPARENCY,
    EQ_ForANC_ModeNum /* the last : number of ANC mode supporting */
} SNDP_ANC_MODE;

/*****************************************/

typedef struct {
    int   tap;
    float mu;
    float alpha;
    float weight;
    int   Flag;
    float para0;
    float para1;
} s_Cfg_SpEc_FCBProc;

typedef struct {
    short sys_delay;
    short sys_delayNb;
#if (NumOfACMic_AEC > 0)
    short AECTap[NumOfACMic_AEC];
#endif
    float AECMu;
    float WeightFactor[NumOfACMic_AEC];
    float para0;
#if (NumOfACMic_AEC > 0)
    float pAECFilterCoef[NumOfACMic_AEC][AEC_InitCoefs_Taps];
    float pAECFilterCoefNb[NumOfACMic_AEC][AEC_InitCoefs_Taps];
#endif
} g_Cfg_SpEc_TxAec;

typedef struct {
    float gc_MIN_NonLinearGain;
    float gc_Tx_FdEQ_Tbl_16k[SPX_FrmLen_16k / 2 + 1];
    float gc_Tx_FdEQ_Tbl_8k[SPX_FrmLen_8k / 2 + 1];

    float gc_Tx_FdEQ_Tbl_compensation[SPX_FrmLen_16k / 2 + 1];

#if (EC_ACMicNum == 2)
#if (DM_AdaptiveBeamforming_Enable == 1)
    float              gc_micD;
    s_Cfg_SpEc_FCBProc gc_BlkInit;
    s_Cfg_SpEc_FCBProc gc_AncInit;

    float gc_BeamAngleSet[3]; /*startAngle:EndAngel:transitionAngleBan*/
    float gc_BF_SpaFilterInit[BF_SpaFilter_InitTap];
#endif
    float gc_FixedBeamFilter[2*512];
    int   gc_FixedBeamUpperBin;
#if (EC_ACMic_DblSide_Enable == 0) 
    float gc_WindNoiseMoreGain[6];
#else
    float gc_WindNoiseMoreGain_bothside;
#endif
    float gc_WindNoiseDnnAtt[5];
    float gc_WindNoiseMonoAtt[5];
#endif

#if (EC_BCMicEn >= 1)
    s_Cfg_SpEc_FCBProc gc_FCBInit;
    float              gc_BcAecPfMinGain;
    float              gc_BcMicAecPfWeight;
    float              gc_BcMicThratt;
    int                gc_EQ_QValue;
    short              gc_Tx_BcMicEQ_Tbl[EQ_ForANC_ModeNum][EQ_BcSigUppBin];
#endif

#if (EC_BCGenVpuEn == 1)
    float gc_BcVpuAecPfMinGain;
    float gc_BcVpuAecPfWeight;
#if (EC_BCMicEn == 0)
    float gc_BcVpuThratt;
#endif
    int   gc_VPU_EQ_QValue;
    short gc_Tx_BcGenVPUEQ_Tbl[EQ_BCGenVpuSigUppBin];
#endif

#if (EC_BCMicEn >= 1 || EC_BCGenVpuEn == 1)
    float gc_NoiseRMSdB_TH0;
    float gc_BCAdaTuneMaxGain;
    float gc_BCAdaTuneMinGain;
#endif

#if AEC_NonLP_Enable == 1
    float gc_AecPfMinGain[2];
    float gc_AecPfRefPwrWeight[2];
    int   gc_AecPfUppBin[2];
    int   gc_AecPfLowBin[2];
#endif

    float gc_DnnPreProGain[MAX_MS_BinNum];
    int   gc_Tx_EmptyFrame;

    int vadthr;

    float tx_Drc_Pregain;
    float tx_TgtLevelUpp;
    float tx_Drc_Att;
    float tx_Drc_Decay; 
#if (DRC_Mode == 1)
    float tx_Drc_Ratio;
    float tx_TgtLevelSup;
#endif
} g_Cfg_SpEc_TxEnc;

typedef struct {
    float rx_PostGmin;
    float rx_Drc_Pregain;
    float rx_TgtLevelUpp;
    float rx_Drc_Att;
    float rx_Drc_Decay;
#if (DRC_Mode == 1)
    float rx_Drc_Ratio;
    float rx_TgtLevelSup;
#endif
    float gc_Rx_FdEQ_Tbl_16k[SPX_FrmLen_16k / 2 + 1];
    float gc_Rx_FdEQ_Tbl_8k[SPX_FrmLen_8k / 2 + 1];
} g_Cfg_SpEc_Rx;

extern const g_Cfg_SpEc_TxAec gc_Para_TxAecInit;

extern const g_Cfg_SpEc_TxEnc gc_Para_TxEncCfg;

extern const g_Cfg_SpEc_Rx    gc_Para_RxCfg;

#ifdef __cplusplus
}
#endif

#endif

#ifndef _SP_SVEMODEDEF_H
#define _SP_SVEMODEDEF_H

#ifdef __cplusplus
extern "C" {
#endif

//compile config
#define ARCH_BUILD  arm
#define PLATFORM    bes2500
#define TAG_BUILD   debug

#define PRJLIB_VERSION "3.2.0"

#define SNDP_AUTH_MODE 0  // 0:license 1:usbkey

// channel Pre-Define
#define EC_ACMicNum 1  // Number of  Air conduct mic <=2
#define EC_BCMicEn 0  // FB mic enable Flag 0/1
#define EC_BCGenVpuEn 0  // WB Gsensor(VPU) enable Flag 0/1
#define EC_ADDFFMicNum 0 // FF mic 

#define EC_BACKACMicNum 1 // back FF mic 

#define EC_ACMic_DblSide_Enable 0  // Left/Right signals with dual mic can be combined to make SE

#if (EC_ACMic_DblSide_Enable == 1)  // when bothside enable , FB mic/VPU can't be supported
#define EC_BCMicEn 0  // FB mic enable Flag 0/1
#define EC_BCGenVpuEn 0  // WB Gsensor(VPU) enable Flag 0/1
#endif

#define TOT_ChnNum (EC_ACMicNum + EC_ACMic_DblSide_Enable * EC_ACMicNum + EC_BCMicEn + EC_BCGenVpuEn + EC_ADDFFMicNum + EC_BACKACMicNum)

// AEC Pre-Define
#define AEC_MaxTaps 64
#define AEC_InitCoefs_Taps 32
#define NumOfACMic_AEC TOT_ChnNum
#define AEC_NonLP_Enable 1

// Adaptive beamforming Enable
#define DM_AdaptiveBeamforming_Enable 1
#define BF_SpaFilter_InitTap 16  // the taps beam forming filter initilized
#define EffectMicSig_MinPwr (SPX_0dBLevel * SPX_0dBLevel * 1.0e-4f)  //-40dB

// DNN Postfiltering Model Config
#define NonLinear_Process_Mode 4  // 1/2/3 Attention DNN / Gccrn DNN / GCCRN_New   4: include 1+1
//#if (NonLinear_Process_Mode == 1)
#define ATTDNN_COEF_Q7_VERSION_4_arm
#define ATTDNN_MODEL_SIZE_58K
//#endif

//#if (NonLinear_Process_Mode == 3)
#define GCCRN_MODEL_SIZE_57K
//#endif

// PRE_Processing Enable
#define DNN_PrePro_Enable 1  // only Enable when  NonLinear_Process_Mode>0

// FB mixing Configuration
// the upper bin of FB mic signal
#define EQ_BcSigUppBin 64  // 2000Hz

// the upper bin of VPU or gsensor signal
#define EQ_BCGenVpuSigUppBin 24
#define EQ_BCGenVpuMixedByWindNoise 1

#define PostProcessing_Enable   0

#define DRC_Mode 1 //0:linear 1:db
// RX Process Support
#define SP_RX_SUPPORT 0

#ifdef __cplusplus
}
#endif

#endif

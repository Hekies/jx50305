#ifndef _SP_ECCOMDEF_H
#define _SP_ECCOMDEF_H

#ifdef __cplusplus
extern "C" {
#endif

#include "SVE_ModeDef.h"

// DAC bitLength Pre-Define:support 16bit INPUT
#define SPX_0dBLevel 32768

// Fs Pre-Define:support 8k & 16kHz Fs
#define SPX_Fs_16K 16000  // just support 16k data
#define SPX_Fs_8K 8000  // just support 8k data

// Frm shift Pre-Define:support the max Frame Shift and Frame Len
#define SPX_FrmShf_16k 240
#define SPX_FrmLen_16k 512
#define SPX_OlaLen_16k (SPX_FrmLen_16k - SPX_FrmShf_16k)

#define SPX_FrmShf_8k 120
#define SPX_FrmLen_8k 256
#define SPX_OlaLen_8k (SPX_FrmLen_8k - SPX_FrmShf_8k)

#define MAX_MS_BinNum 81

// EPS Pre-Define
#define EPS_MinPwr (SPX_0dBLevel * SPX_0dBLevel * 1.0e-8f)  //-80dB


#define CMA_FFTLEN      SPX_FrmLen_16k
#define CMA_FREQSIZE    (CMA_FFTLEN/2 + 1)
#define CNNEPS    (2.2204e-16f)

#define C_SOUND 340  // m/s
#define MY_PI 3.1415926535897932f
#define MY_TWO_PI (2 * MY_PI)

#ifdef __cplusplus
}
#endif

#endif

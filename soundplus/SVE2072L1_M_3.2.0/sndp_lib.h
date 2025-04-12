#ifndef _SNDP_LIB_H
#define _SNDP_LIB_H

#include "stdint.h"

#if defined (PLAT_HIFI)
#define SVE_ALIGNED_BYTES 16
#else
#define SVE_ALIGNED_BYTES 4
#endif
#define SVE_ALIGN_MEMORY(x) ((x) + (SVE_ALIGNED_BYTES - 1))
#define SVE_ALIGN_POINTER(x) (((x) + (SVE_ALIGNED_BYTES - 1)) & (~(SVE_ALIGNED_BYTES - 1)))

#ifdef __cplusplus
extern "C" {
#endif


/***************************************************************
    FunctionName:	sndp_get_auth_random
    Purpose:		get auth random send to BTH core
    Parameter:		

    Return:			return the auth random
****************************************************************/
int sndp_get_auth_random(void);
/***************************************************************
    FunctionName:	sndp_set_auth_code
    Purpose:		algorithm authorization use auth code
    Parameter:		in_code: auth code buffer, the length
							is 4 byte

    Return:			return 1 if authorization sucess
****************************************************************/
int sndp_set_auth_code(uint8_t *in_code);
/***************************************************************
    FunctionName:	sndp_license_auth
    Purpose:		soundplus algorithm authorization
    Parameter:		[IN] license_key: license byte array
                    [IN] Key_len: byte array length

    Return:			return 1 if sucess,else return error code
****************************************************************/
int sndp_license_auth(uint8_t* license_key, int Key_len);

/***************************************************************
    FunctionName:   sndp_license_status_get
    Purpose:        get soundplus algorithm license status
    Parameter:
                    [IN] void
    Return:         return 1 if Auth sucess,else return error code
****************************************************************/
int sndp_license_status_get(void);

/******************************************************************************
    FunctionName:   sndp_get_lib_version
    Purpose:        get soundplus algorithm lib version
    Parameter:
                    void

    Return:         unsigned char *:  point to version string
******************************************************************************/
unsigned char* sndp_get_lib_version(void);

/******************************************************************************
    FunctionName:   sndp_get_lib_built_datetime
    Purpose:        get soundplus algorithm lib built_datetime
    Parameter:
                    void

    Return:         char *:  point to built datetime string
******************************************************************************/
unsigned char* sndp_get_lib_built_datetime(void);

/******************************************************************************
    FunctionName:   Sndp_SpxEnh_Init
    Purpose:        soundplus algorithm init
    Parameter:
                    void *membuf : the memory giving to alg
    Return:         void
******************************************************************************/

typedef void(*AncModeEqCallBack)(void**, int, int);
int  SndpEc_TxSpxEnh_MemBufSizeInBytes_Aec(int* memsize_TdAEC, int* memsize_ScratchBuffer);
void SndpEc_TxSpxEnh_Init_Aec(void* membuf, int NrwFlag);

int SndpEc_TxSpxEnh_MemBufSizeInBytes_Enc(int *memsize_TxSpEcEnh_FW,
                                          int *memsize_DM_Process,
                                          int *memsize_DNN,
                                          int *memsize_DNN_Scratch,
                                          int *memsize_DNN_Params,
                                          int *memsize_ScratchBuffer,
										  int NrwFlag);
void SndpEc_TxSpxEnh_Init_Enc(void *membuf_TxSpEcEnh_FW,
                              void *membuf_DM_Process,
                              void *membuf_DNN,
                              void *membuf_DNN_Scratch,
                              void *membuf_DNN_Params,
                              void *membuf_ScratchBuffer, int NrwFlag,
                              AncModeEqCallBack callback, int NbRefFlag);

/******************************************************************************
    FunctionName:	Sndp_SpxEnh_Tx
    Purpose:		soundplus algorithm process main-function
    Parameter:
                    float *outY : one-channel output data
                    float *inX 	: two-channel de-interleaved input data
                    float *ref  : ref data
                    int numsamples_mic : frame len of mic
                                     set 120 when BTIF_HF_SCO_CODEC_CVSD
                                     set 240 when BTIF_HF_SCO_CODEC_MSBC
                    int numsamples_ref : frame len of ref
                                     set 120 when BTIF_HF_SCO_CODEC_CVSD
                                     set 240 when BTIF_HF_SCO_CODEC_MSBC
                    int AncFlag	: the State of the ANC, 0 - ANC off; 1 - ANC on;
                    winddegree : wind detect probability
                    snr : snr
                    nbrefflag: nb ref flag
    Return: 		void
******************************************************************************/
void SndpEC_Tx_AecFrame(float* out, float* out_echos, float* pMic_In, float* pRef_In);
float SndpEC_Tx_MMicSpxEhnFrame(float* out, float* AecedX, float* echos, float* pMic_In, int AncFlag);

int  SndpEc_RxSpxEnh_MemBufSizeInBytes(int* memsize);
void SndpEC_RxSpxEnh_Init(void* membuf, int rxNrwFlag, AncModeEqCallBack callback);
/******************************************************************************
    FunctionName:	SndpEC_Rx_Frame
    Purpose:		soundplus algorithm process main-function for Rx
    Parameter:
                    float *outY : one-channel output data
                    float *inX	: one-channel input  data
                    int numsamples : frame len
                                     set 120 when BTIF_HF_SCO_CODEC_CVSD
                                     set 240 when BTIF_HF_SCO_CODEC_MSBC
                    int AncFlag	: the State of the ANC, 0 - ANC off; 1 - ANC on;
    Return: 		void
******************************************************************************/
void SndpEC_Rx_Frame(float* outY, float* inX, int numsamples, int AncFlag);


#ifdef __cplusplus
}
#endif

#endif  // _SNDP_LIB_H

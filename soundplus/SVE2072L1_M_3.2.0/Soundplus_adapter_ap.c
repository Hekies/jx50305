#include "Soundplus_adapter.h"
#include "SpEcCfgParaSt.h"
#include "SpEcComDef.h"
#include "sndp_lib.h"
#include <assert.h>

#if defined _MSC_VER || defined __ICCARM_ || defined __linux__ // add for Xtensa
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define med_malloc malloc
#define med_free free
typedef unsigned char bool;
#define true 1
#define false 0
#define TRACE printf
#else
#include "hal_trace.h"
#include "heap_api.h"
#endif

typedef struct {
    short micIdx[TOT_ChnNum];
    float inputGain[TOT_ChnNum];
    float fMicIn[SPX_FrmShf_16k * TOT_ChnNum];
    float fRefIn[SPX_FrmShf_16k];
    short *sRef_Align;
    void  *pBuff_AecCore;
#if SP_RX_SUPPORT
    float fRxIn[SPX_FrmShf_16k];
    void  *pBuff_Rx;
#endif
} AecBuffer_st;

static bool soundplus_keyReadFlag = false;
static bool soundplus_inited      = false;

static AecBuffer_st *pBuff_Aec = NULL;

#if SP_RX_SUPPORT
void soundplus_ancRxEq_handle(void **pEQ_Tab, int ancFlag, int nrwFlag)
{
    switch (ancFlag)
    {
        case ANC_MODE_OFF:
        {
            if (nrwFlag)
                *pEQ_Tab = gc_Para_RxCfg.gc_Rx_FdEQ_Tbl_8k;
            else
                *pEQ_Tab = gc_Para_RxCfg.gc_Rx_FdEQ_Tbl_16k;
        }
        break;
        default:
        {
            if (nrwFlag)
                *pEQ_Tab = gc_Para_RxCfg.gc_Rx_FdEQ_Tbl_8k;
            else
                *pEQ_Tab = gc_Para_RxCfg.gc_Rx_FdEQ_Tbl_16k;
        }
        break;
    }
}
#endif

int soundplus_auth(uint8_t *key, int Key_len)
{
    int ret = 0;

    if (soundplus_keyReadFlag == false)
    {
        ret = sndp_license_auth(key, Key_len);
        soundplus_keyReadFlag = true;
    }

    return ret;
}

int soundplus_auth_status()
{
    return sndp_license_status_get();
}

int soundplus_init_ap(int aecNrwFlag, int rxNrwFlag)
{
    int totalsize_aec   = 0;
    int memsize_aecCore = 0;
    int memsize_scratched = 0;

    if (soundplus_inited)
    {
        return -1;
    }

    pBuff_Aec = (void*)med_malloc(sizeof(AecBuffer_st));
    if (pBuff_Aec == NULL)
    {
        return -1;
    }
    memset(pBuff_Aec, 0, sizeof(AecBuffer_st));

    //SpEcCfgPara_Convert(rxNrwFlag);
#if (EC_ADDFFMicNum == 2)
    int n = 1;
    pBuff_Aec->micIdx[0] = TOP_TALK_MIC_IDX;
    pBuff_Aec->inputGain[0] = INPUT_GAIN_TOP_TALK;
#if (EC_ACMicNum >= 2)
    pBuff_Aec->micIdx[n] = BOTTOM_TALK_MIC_IDX;
    pBuff_Aec->inputGain[n++] = INPUT_GAIN_BOTTOM_TALK;
#endif
    pBuff_Aec->micIdx[n] = LEFT_FF_MIC_IDX;
    pBuff_Aec->inputGain[n++] = INPUT_GAIN_LEFT_FF;
    pBuff_Aec->micIdx[n] = RIGHT_FF_MIC_IDX;
    pBuff_Aec->inputGain[n++] = INPUT_GAIN_RIGHT_FF;
    pBuff_Aec->micIdx[n] = LEFT_FB_MIC_IDX;
    pBuff_Aec->inputGain[n++] = INPUT_GAIN_LEFT_FB;
    pBuff_Aec->micIdx[n] = RIGHT_FB_MIC_IDX;
    pBuff_Aec->inputGain[n++] = INPUT_GAIN_RIGHT_FB;
#elif (EC_ACMic_DblSide_Enable == 1)
    pBuff_Aec->micIdx[0] = LEFT_FF_MIC_IDX;
    pBuff_Aec->inputGain[0] = INPUT_GAIN_LEFT_FF;
    pBuff_Aec->micIdx[1] = LEFT_FB_MIC_IDX;
    pBuff_Aec->inputGain[1] = INPUT_GAIN_LEFT_FB;
    pBuff_Aec->micIdx[2] = RIGHT_FF_MIC_IDX;
    pBuff_Aec->inputGain[2] = INPUT_GAIN_RIGHT_FF;
    pBuff_Aec->micIdx[3] = RIGHT_FB_MIC_IDX;
    pBuff_Aec->inputGain[3] = INPUT_GAIN_RIGHT_FB;
#else
#if (TOT_ChnNum > 1)
    POSSIBLY_UNUSED int n = 1;
#endif
    pBuff_Aec->micIdx[0] = TALK_MIC_IDX;
    pBuff_Aec->micIdx[1] = BACKFF_MIC_IDX;
    pBuff_Aec->inputGain[0] = INPUT_GAIN_TALK;
    pBuff_Aec->inputGain[1] = INPUT_GAIN_FF;

#if (EC_ACMicNum >= 2)
    pBuff_Aec->micIdx[n] = FF_MIC_IDX;
    pBuff_Aec->inputGain[n++] = INPUT_GAIN_FF;
#endif
#if (EC_BCMicEn > 0)
    pBuff_Aec->micIdx[n] = FB_MIC_IDX;
    pBuff_Aec->inputGain[n++] = INPUT_GAIN_FB;
#endif
#if (EC_BCGenVpuEn > 0)
    pBuff_Aec->micIdx[n] = VPU_MIC_IDX;
    pBuff_Aec->inputGain[n++] = INPUT_GAIN_VPU;
#endif
#endif

    int s_delay = gc_Para_TxAecInit.sys_delay;
    if (aecNrwFlag)
        s_delay = gc_Para_TxAecInit.sys_delayNb;
    if (s_delay > 0) {
        pBuff_Aec->sRef_Align = (short *)med_malloc(s_delay * sizeof(short));
        if (pBuff_Aec->sRef_Align == NULL) {
            return -1;
        }
        memset(pBuff_Aec->sRef_Align, 0, s_delay * sizeof(short));
    }
    else if (s_delay < 0) {
        pBuff_Aec->sRef_Align = (short *)med_malloc(-s_delay * TOT_ChnNum * sizeof(short));
        if (pBuff_Aec->sRef_Align == NULL) {
            return -1;
        }
        memset(pBuff_Aec->sRef_Align, 0, -s_delay * TOT_ChnNum * sizeof(short));
    }

    totalsize_aec = SndpEc_TxSpxEnh_MemBufSizeInBytes_Aec(&memsize_aecCore, &memsize_scratched);
    pBuff_Aec->pBuff_AecCore = (void*)med_malloc(totalsize_aec);
    if (pBuff_Aec->pBuff_AecCore == NULL)
    {
        return -1;
    }
    memset(pBuff_Aec->pBuff_AecCore, 0, totalsize_aec);

    SndpEc_TxSpxEnh_Init_Aec(pBuff_Aec->pBuff_AecCore, aecNrwFlag);

#if SP_RX_SUPPORT
    int memsize_monoSE = 0;
    SndpEc_RxSpxEnh_MemBufSizeInBytes(&memsize_monoSE);
    pBuff_Aec->pBuff_Rx = (void*)med_malloc(memsize_monoSE);
    if (!pBuff_Aec->pBuff_Rx)
    {
        return -1;
    }
    memset(pBuff_Aec->pBuff_Rx, 0, memsize_monoSE);
    SndpEC_RxSpxEnh_Init(pBuff_Aec->pBuff_Rx, rxNrwFlag, soundplus_ancRxEq_handle);
#endif

    soundplus_inited = true;

    return 0;
}

int soundplus_deal_Aec(float *out, float* out_echos, short *in, short *ref, int buf_len, int ref_len)
{
    int i;
    int numsamples = buf_len / TOT_ChnNum;

    // align the ref and mic in order to erect the system delay
    int s_delay = gc_Para_TxAecInit.sys_delay;
    if (numsamples == SPX_FrmShf_8k)
        s_delay = gc_Para_TxAecInit.sys_delayNb;

    if (s_delay < 0) {
        for (i = 0; i < ref_len; i++)
            pBuff_Aec->fRefIn[i] = (float)ref[i];

        for (i = 0; i < -s_delay && i < numsamples; i++)
        {
            for (int j = 0; j < TOT_ChnNum; j++)
                pBuff_Aec->fMicIn[numsamples * j + i] = pBuff_Aec->sRef_Align[TOT_ChnNum * i + pBuff_Aec->micIdx[j]] * pBuff_Aec->inputGain[j];
        }
        for (; i < numsamples; i++)
        {
            for (int j = 0; j < TOT_ChnNum; j++)
                pBuff_Aec->fMicIn[numsamples * j + i] = in[TOT_ChnNum * (i + s_delay) + pBuff_Aec->micIdx[j]] * pBuff_Aec->inputGain[j];
        }
        if (-s_delay <= numsamples) {
            memcpy(pBuff_Aec->sRef_Align, in + (buf_len + s_delay * TOT_ChnNum), sizeof(short) * (-s_delay * TOT_ChnNum));
        } else {
            memmove(pBuff_Aec->sRef_Align, pBuff_Aec->sRef_Align + buf_len, sizeof(short) * (-s_delay * TOT_ChnNum - buf_len));
            memcpy(pBuff_Aec->sRef_Align + (-s_delay * TOT_ChnNum - buf_len), in, sizeof(short) * buf_len);
        }
    } else {
        if (s_delay == 0) {
            for (i = 0; i < ref_len; i++) {
                pBuff_Aec->fRefIn[i] = (float)ref[i];
            }
        } else if (s_delay <= ref_len) {
            for (i = 0; i < s_delay; i++) {
                pBuff_Aec->fRefIn[i] = (float)pBuff_Aec->sRef_Align[i];
            }
            for (; i < ref_len; i++) {
                pBuff_Aec->fRefIn[i] = (float)ref[i - s_delay];
            }
            memcpy(pBuff_Aec->sRef_Align, ref + (ref_len - s_delay), sizeof(short) * s_delay);
        } else {
            for (i = 0; i < ref_len; i++) {
                pBuff_Aec->fRefIn[i] = (float)pBuff_Aec->sRef_Align[i];
            }
            memmove(pBuff_Aec->sRef_Align, pBuff_Aec->sRef_Align + ref_len, sizeof(short) * (s_delay - ref_len));
            memcpy(pBuff_Aec->sRef_Align + (s_delay - ref_len), ref, sizeof(short) * ref_len);
        }

        for (i = 0; i < numsamples; i++)
        {
            for (int j = 0; j < TOT_ChnNum; j++)
                pBuff_Aec->fMicIn[numsamples * j + i] = in[TOT_ChnNum * i + pBuff_Aec->micIdx[j]] * pBuff_Aec->inputGain[j];
        }
    }

    SndpEC_Tx_AecFrame(out, out_echos, pBuff_Aec->fMicIn, pBuff_Aec->fRefIn);

    return 0;
}

int soundplus_deal_Rx(short* inX, int len, int AncFlag)
{
#if SP_RX_SUPPORT
    int   i;
    float tmpAbs;

    for (i = 0; i < len; i++)
    {
        pBuff_Aec->fRxIn[i] = inX[i];
    }

    SndpEC_Rx_Frame(pBuff_Aec->fRxIn, pBuff_Aec->fRxIn, len, AncFlag);

    for (i = 0; i < len; i++)
    {
        tmpAbs = pBuff_Aec->fRxIn[i];
        if (tmpAbs < -32768)
            tmpAbs = -32768;
        if (tmpAbs > 32767)
            tmpAbs = 32767;
        inX[i] = (short)tmpAbs;
    }
#endif
    return 0;
}

int soundplus_deinit_ap(void)
{
    if (pBuff_Aec->pBuff_AecCore)
    {
        med_free(pBuff_Aec->pBuff_AecCore);
        pBuff_Aec->pBuff_AecCore = NULL;
    }
    if (pBuff_Aec->sRef_Align)
    {
        med_free(pBuff_Aec->sRef_Align);
        pBuff_Aec->sRef_Align = NULL;
    }
#if SP_RX_SUPPORT
    if (pBuff_Aec->pBuff_Rx)
    {
        med_free(pBuff_Aec->pBuff_Rx);
        pBuff_Aec->pBuff_Rx = NULL;
    }
#endif
    if (pBuff_Aec)
    {
        med_free(pBuff_Aec);
        pBuff_Aec = NULL;
    }
    soundplus_inited = false;

    return 0;
}

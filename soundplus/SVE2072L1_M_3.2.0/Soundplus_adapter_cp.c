#include "Soundplus_adapter.h"
#include "SpEcCfgParaSt.h"
#include "SpEcComDef.h"
#include "sndp_lib.h"
#include <assert.h>

#if defined _MSC_VER || defined __ICCARM__ || defined __linux__  // add for Xtensa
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

static bool  soundplus_inited        = false;
static void *pBuff_TX                = NULL;
static void *membuf_DM_Process       = NULL;
static void *membuf_DNN              = NULL;
static void *membuf_DNN_Scratch      = NULL;
static void *membuf_DNN_Params       = NULL;
static void *membuf_ScratchBuffer    = NULL;

#if (EC_BCMicEn >= 1)
void soundplus_ancBcEq_handle(void** pEQ_Tab, int ancFlag, int nrwFlag)
{
    if (ancFlag >= 0 && ancFlag < EQ_ForANC_ModeNum)
        *pEQ_Tab = (void *)gc_Para_TxEncCfg.gc_Tx_BcMicEQ_Tbl[ancFlag];
    else
        *pEQ_Tab = (void *)gc_Para_TxEncCfg.gc_Tx_BcMicEQ_Tbl[0];
}
#endif

int soundplus_init_cp(int NrwFlag, int NbRefFlag)
{
    int memsize_TxSpEcEnh_FW;
    int memsize_DM_Process;
    int memsize_DNN;
    int memsize_DNN_Scratch;
    int memsize_DNN_Params;
    int memsize_ScratchBuffer;

    if (soundplus_inited)
    {
        return -1;
    }
    // memory init, get number, malloc memory
    SndpEc_TxSpxEnh_MemBufSizeInBytes_Enc(&memsize_TxSpEcEnh_FW, 
                                          &memsize_DM_Process,
                                          &memsize_DNN,
                                          &memsize_DNN_Scratch,
                                          &memsize_DNN_Params,
                                          &memsize_ScratchBuffer,NrwFlag);
    // TRACE("<%s> memsize=%d version=%s built datetime=%s", __func__,memsize, sndp_get_lib_version(), sndp_get_lib_built_datetime());
    
    TRACE(1,"memsize_TxSpEcEnh_FW ret = ,%d",memsize_TxSpEcEnh_FW);
    TRACE(1,"memsize_DM_Process ret = ,%d",memsize_DM_Process);
    TRACE(1,"memsize_DNN ret = ,%d",memsize_DNN);
    TRACE(1,"memsize_DNN_Scratch ret = ,%d",memsize_DNN_Scratch);
    TRACE(1,"memsize_DNN_Params ret = ,%d",memsize_DNN_Params);
    TRACE(1,"memsize_ScratchBuffer ret = ,%d",memsize_ScratchBuffer);

    if (memsize_TxSpEcEnh_FW > 0) {
        pBuff_TX = (void*)med_malloc(memsize_TxSpEcEnh_FW);
        if (!pBuff_TX)
            return -1;
    }
    if (memsize_DM_Process > 0) {
        membuf_DM_Process = (void*)med_malloc(memsize_DM_Process);
        if (!membuf_DM_Process)
            return -1;
    }
    if (memsize_DNN > 0) {
        membuf_DNN = (void*)med_malloc(memsize_DNN);
        if (!memsize_DNN)
            return -1;
    }
    if (memsize_DNN_Scratch > 0) {
        membuf_DNN_Scratch = (void*)med_malloc(memsize_DNN_Scratch);
        if (!memsize_DNN_Scratch)
            return -1;
    }
#if 1
    if (memsize_DNN_Params > 0) {
        membuf_DNN_Params = (void*)med_malloc(memsize_DNN_Params);
        if (!membuf_DNN_Params)
            return -1;
    }
#else
    membuf_DNN_Params = NULL;
#endif

    if (memsize_ScratchBuffer > 0) {
        membuf_ScratchBuffer = (void*)med_malloc(memsize_ScratchBuffer);
        if (!membuf_ScratchBuffer)
            return -1;
    }

    AncModeEqCallBack callback = NULL;
#if (EC_BCMicEn >= 1)
    callback = soundplus_ancBcEq_handle;
#endif
    SndpEc_TxSpxEnh_Init_Enc(pBuff_TX, membuf_DM_Process, membuf_DNN, membuf_DNN_Scratch, membuf_DNN_Params, membuf_ScratchBuffer, NrwFlag, callback, NbRefFlag);
    soundplus_inited = true;

    return 0;
}

void soundplus_deal_Tx(short *out, float *in, float *in_echos, int AncFlag, int numsamples)
{
    int   i;
    float tmpAbs;
    POSSIBLY_UNUSED float phaseVar;

    phaseVar = SndpEC_Tx_MMicSpxEhnFrame(in, in, in_echos, NULL, AncFlag);
    for (i = 0; i < numsamples; i++)
    {
        tmpAbs = in[i];
        if (tmpAbs < -32768)
            tmpAbs = -32768;
        else if (tmpAbs > 32767)
            tmpAbs = 32767;
        out[i] = (short)tmpAbs;
    }

    return;
}

int soundplus_deinit_cp(void)
{
    if (pBuff_TX)
    {
        med_free((void*)pBuff_TX);
        pBuff_TX = NULL;
    }
    if (membuf_DM_Process)
    {
        med_free((void*)membuf_DM_Process);
        membuf_DM_Process = NULL;
    }
    if (membuf_DNN)
    {
        med_free((void*)membuf_DNN);
        membuf_DNN = NULL;
    }
    if (membuf_DNN_Scratch)
    {
        med_free((void*)membuf_DNN_Scratch);
        membuf_DNN_Scratch = NULL;
    }
    if (membuf_DNN_Params)
    {
        med_free((void*)membuf_DNN_Params);
        membuf_DNN_Params = NULL;
    }
    if (membuf_ScratchBuffer)
    {
        med_free((void*)membuf_ScratchBuffer);
        membuf_ScratchBuffer = NULL;
    }
    soundplus_inited = false;

    return 0;
}

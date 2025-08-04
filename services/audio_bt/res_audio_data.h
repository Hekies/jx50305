/***************************************************************************
 *
 * Copyright 2015-2019 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#ifndef __RES_AUDIO_DATA_H__
#define __RES_AUDIO_DATA_H__

#ifdef MEDIA_PLAYER_SUPPORT
#ifdef PRODUCT_PM136
const uint8_t EN_POWER_ON [] = {
#include "res/en/SOUND_POWER_ON.txt"
};

const uint8_t EN_POWER_OFF [] = {
#include "res/en/SOUND_POWER_OFF.txt"
};

const uint8_t EN_SOUND_ZERO[] = {
#include "res/en/SOUND_ZERO.txt"
};

const uint8_t EN_SOUND_ONE[] = {
#include "res/en/SOUND_ONE.txt"
};

const uint8_t EN_SOUND_TWO[] = {
#include "res/en/SOUND_TWO.txt"
};

const uint8_t EN_SOUND_THREE[] = {
#include "res/en/SOUND_THREE.txt"
};

const uint8_t EN_SOUND_FOUR[] = {
#include "res/en/SOUND_FOUR.txt"
};

const uint8_t EN_SOUND_FIVE[] = {
#include "res/en/SOUND_FIVE.txt"
};

const uint8_t EN_SOUND_SIX[] = {
#include "res/en/SOUND_SIX.txt"
};

const uint8_t EN_SOUND_SEVEN [] = {
#include "res/en/SOUND_SEVEN.txt"
};

const uint8_t EN_SOUND_EIGHT [] = {
#include "res/en/SOUND_EIGHT.txt"
};

const uint8_t EN_SOUND_PROMPT_ADAPTIVE_ANC [] = {
#include "res/adapt_anc/SOUND_PROMPT_ADAPTIVE_ANC.txt"
};

const uint8_t EN_SOUND_CUSTOM_LEAK_DETECT [] = {
#include "res/ld/SOUND_PROMPT_CUSTOM_LEAK.txt"
};

const uint8_t EN_SOUND_NINE [] = {
#include "res/en/SOUND_NINE.txt"
};

const uint8_t EN_BT_PAIR_ENABLE[] = {
#include "res/en/SOUND_PAIR_ENABLE.txt"
};

const uint8_t EN_BT_PAIRING[] = {
#include "res/en/SOUND_PAIRING.txt"
};

const uint8_t EN_BT_PAIRING_FAIL[] = {
#include "res/en/SOUND_PAIRING_FAIL.txt"
};

const uint8_t EN_BT_PAIRING_SUCCESS[] = {
#include "res/en/SOUND_PAIRING_SUCCESS.txt"
};

const uint8_t EN_BT_REFUSE[] = {
#include "res/en/SOUND_REFUSE.txt"
};

const uint8_t EN_BT_OVER[] = {
#include "res/en/SOUND_OVER.txt"
};

const uint8_t EN_BT_ANSWER[] = {
#include "res/en/SOUND_ANSWER.txt"
};

const uint8_t EN_BT_HUNG_UP[] = {
#include "res/en/SOUND_HUNG_UP.txt"
};

const uint8_t EN_BT_CONNECTED [] = {
#include "res/en/SOUND_CONNECTED.txt"
};

const uint8_t EN_BT_DIS_CONNECT [] = {
#include "res/en/SOUND_DIS_CONNECT.txt"
};

const uint8_t EN_BT_INCOMING_CALL [] = {
#include "res/en/SOUND_INCOMING_CALL_BASEUS.txt"
};

const uint8_t EN_CHARGE_PLEASE[] = {
#include "res/en/SOUND_CHARGE_PLEASE.txt"
};

const uint8_t EN_CHARGE_FINISH[] = {
#include "res/en/SOUND_CHARGE_FINISH.txt"
};

const uint8_t EN_LANGUAGE_SWITCH[] = {
#include "res/en/SOUND_LANGUAGE_SWITCH.txt"
};

const uint8_t EN_BT_WARNING[] = {
#include "res/en/SOUND_WARNING.txt"
};

const uint8_t EN_BT_ALEXA_START[] = {
#include "res/en/SOUND_ALEXA_START.txt"
};

const uint8_t EN_BT_ALEXA_STOP[] = {
#include "res/en/SOUND_ALEXA_STOP.txt"
};

const uint8_t EN_BT_GSOUND_MIC_OPEN[] = {
#include "res/en/SOUND_GSOUND_MIC_OPEN.txt"
};

const uint8_t EN_BT_GSOUND_MIC_CLOSE[] = {
#include "res/en/SOUND_GSOUND_MIC_CLOSE.txt"
};

const uint8_t EN_BT_GSOUND_NC[] = {
#include "res/en/SOUND_GSOUND_NC.txt"
};


const uint8_t EN_POWER_ON_DU[] = {
#include "res/en/SOUND_DUDUDUDU_UP.txt"
};

const uint8_t EN_CONNECTED_DU[] = {
#include "res/en/SOUND_DU.txt"
};

const uint8_t EN_DIS_CONNECT_DI[] = {
#include "res/en/SOUND_DIDI.txt"
};

const uint8_t EN_LOW_LATENCY_ON_DU[] = {
#include "res/en/SOUND_DUDUDU.txt"
};

const uint8_t EN_LOW_LATENCY_OFF_DU[] = {
#include "res/en/SOUND_DUDU.txt"
};

const uint8_t EN_BASS_ENHANCER_DU[] = {
#include "res/en/SOUND_DU.txt"
};

const uint8_t EN_BAT_LOW_DI[] = {
#include "res/en/SOUND_DIDI.txt"
};

const uint8_t EN_POWER_OFF_DU[] = {
#include "res/en/SOUND_DUDUDUDU_DOWN.txt"
};

const uint8_t EN_BT_WHERE_AM_I[] = {
#include "res/en/SOUND_WHERE_AM_I.txt"
};


#ifdef __INTERACTION__
const uint8_t EN_BT_FINDME[] = {
#include "res/en/SOUND_FINDME.txt"
};
#endif

const uint8_t EN_BT_MUTE[] = {
#include "res/SOUND_MUTE.txt"
};

#else /*SANUO*/

const uint8_t EN_POWER_ON [] = {
#include "res/en/PowerON_8000.txt"
};

const uint8_t EN_POWER_OFF [] = {
#include "res/en/Power off_16000.txt"
};

const uint8_t EN_SOUND_ZERO[] = {
#include "res/en/SOUND_ZERO.txt"
};

const uint8_t EN_SOUND_ONE[] = {
#include "res/en/SOUND_ONE.txt"
};

const uint8_t EN_SOUND_TWO[] = {
#include "res/en/SOUND_TWO.txt"
};

const uint8_t EN_SOUND_THREE[] = {
#include "res/en/SOUND_THREE.txt"
};

const uint8_t EN_SOUND_FOUR[] = {
#include "res/en/SOUND_FOUR.txt"
};

const uint8_t EN_SOUND_FIVE[] = {
#include "res/en/SOUND_FIVE.txt"
};

const uint8_t EN_SOUND_SIX[] = {
#include "res/en/SOUND_SIX.txt"
};

const uint8_t EN_SOUND_SEVEN [] = {
#include "res/en/SOUND_SEVEN.txt"
};

const uint8_t EN_SOUND_EIGHT [] = {
#include "res/en/SOUND_EIGHT.txt"
};

const uint8_t EN_SOUND_PROMPT_ADAPTIVE_ANC [] = {
#include "res/adapt_anc/SOUND_PROMPT_ADAPTIVE_ANC.txt"
};

const uint8_t EN_SOUND_CUSTOM_LEAK_DETECT [] = {
#include "res/ld/SOUND_PROMPT_CUSTOM_LEAK.txt"
};

const uint8_t EN_SOUND_NINE [] = {
#include "res/en/SOUND_NINE.txt"
};

const uint8_t EN_BT_PAIR_ENABLE[] = {
#include "res/en/SOUND_PAIR_ENABLE.txt"
};

const uint8_t EN_BT_PAIRING[] = {
#include "res/en/SOUND_PAIRING.txt"
};

const uint8_t EN_BT_PAIRING_FAIL[] = {
#include "res/en/SOUND_PAIRING_FAIL.txt"
};

const uint8_t EN_BT_PAIRING_SUCCESS[] = {
#include "res/en/SOUND_PAIRING_SUCCESS.txt"
};

const uint8_t EN_BT_REFUSE[] = {
#include "res/en/Tone_16000.txt"
};

const uint8_t EN_BT_OVER[] = {
#include "res/en/SOUND_OVER.txt"
};

const uint8_t EN_BT_ANSWER[] = {
#include "res/en/Tone_16000.txt"
};

const uint8_t EN_BT_HUNG_UP[] = {
#include "res/en/Tone_16000.txt"
};

const uint8_t EN_BT_CONNECTED [] = {
#include "res/en/connect_16000.txt"
};

const uint8_t EN_BT_DIS_CONNECT [] = {
#include "res/en/disconnected_16000.txt"
};

const uint8_t EN_BT_INCOMING_CALL [] = {
#include "res/en/SOUND_INCOMING_CALL.txt"
};

const uint8_t EN_CHARGE_PLEASE[] = {
#include "res/en/SOUND_CHARGE_PLEASE.txt"
};

const uint8_t EN_CHARGE_FINISH[] = {
#include "res/en/SOUND_CHARGE_FINISH.txt"
};

const uint8_t EN_LANGUAGE_SWITCH[] = {
#include "res/en/SOUND_LANGUAGE_SWITCH.txt"
};

const uint8_t EN_BT_WARNING[] = {
#include "res/en/SOUND_WARNING.txt"
};

const uint8_t EN_BT_ALEXA_START[] = {
#include "res/en/SOUND_ALEXA_START.txt"
};

const uint8_t EN_BT_ALEXA_STOP[] = {
#include "res/en/SOUND_ALEXA_STOP.txt"
};

const uint8_t EN_BT_GSOUND_MIC_OPEN[] = {
#include "res/en/SOUND_GSOUND_MIC_OPEN.txt"
};

const uint8_t EN_BT_GSOUND_MIC_CLOSE[] = {
#include "res/en/SOUND_GSOUND_MIC_CLOSE.txt"
};

const uint8_t EN_BT_GSOUND_NC[] = {
#include "res/en/SOUND_GSOUND_NC.txt"
};


const uint8_t EN_POWER_ON_DU[] = {
#include "res/en/Power ON_16000.txt"
};

const uint8_t EN_CONNECTED_DU[] = {
#include "res/en/connect_8000.txt"
};

const uint8_t EN_DIS_CONNECT_DI[] = {
#include "res/en/disconnect_8000.txt"
};

const uint8_t EN_LOW_LATENCY_ON_DU[] = {
#include "res/en/gameMode_8000.txt"
};

const uint8_t EN_LOW_LATENCY_OFF_DU[] = {
#include "res/en/exitGameMode_8000.txt"
};

const uint8_t EN_BASS_ENHANCER_DU[] = {
#include "res/en/SOUND_DU.txt"
};

const uint8_t EN_BAT_LOW_DI[] = {
#include "res/en/batteryLow_8000.txt"
};

const uint8_t EN_POWER_OFF_DU[] = {
#include "res/en/PowerOff_8000.txt"
};

const uint8_t EN_BT_WHERE_AM_I[] = {
#include "res/en/SOUND_WHERE_AM_I.txt"
};


const uint8_t EN_BT_WEAR_ON[] = {
#include "res/en/in ear_16000.txt"
};
const uint8_t EN_BT_SM_TONE[] = {
#include "res/en/Tone_16000.txt"
};
const uint8_t EN_PUMP_WATER[] = {
#include "res/en/pumpWater_16000.txt"
};



#ifdef __INTERACTION__
const uint8_t EN_BT_FINDME[] = {
#include "res/en/SOUND_FINDME.txt"
};
#endif

const uint8_t EN_BT_MUTE[] = {
#include "res/SOUND_MUTE.txt"
};

const uint8_t JP_POWER_ON_DU[] = {
#include "res/en/PowerON_Jp_8000.txt"
};
const uint8_t JP_CONNECTED_DU[] = {
#include "res/en/connect_Jp_8000.txt"
};
const uint8_t JP_DIS_CONNECT_DI[] = {
#include "res/en/disconnect_Jp_8000.txt"
};
const uint8_t JP_BAT_LOW_DI[] = {
#include "res/en/batteryLow_Jp_8000.txt"
};
const uint8_t JP_POWER_OFF_DU[] = {
#include "res/en/PowerOff_Jp_8000.txt"
};
const uint8_t JP_LOW_LATENCY_ON_DU[] = {
#include "res/en/gameMode_Jp_8000.txt"
};
const uint8_t JP_LOW_LATENCY_OFF_DU[] = {
#include "res/en/exitGameMode_Jp_8000.txt"
};
#endif /*SANUO*/

#endif /*MEDIA_PLAYER_SUPPORT*/

#endif /* __RES_AUDIO_DATA_H__ */

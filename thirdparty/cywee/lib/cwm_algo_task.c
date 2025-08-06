#include "stdint.h"
#include "string.h"
#include <stdio.h>
#include "cmsis_os.h"
//#include "task.h"
//#include "queue.h"
#include "cwm_customio.h"
#include "cwm_common.h"
#include "cwm_port.h"
#include "cwm_test.h"
#include "cwm_config.h"
#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
/*平台相关*/
#include "cwm_private_common.h"
#endif
#include "hal_timer.h"
#include "cwm_lib.h"
#include "cmsis_os.h"
#include "hal_trace.h"

/****************************************************task************************************************/


static uint8_t algo_running = 1;

#ifdef PRODUCT_BO1165
#define ALGO_STACK_SIZE (6*1024)
static uint32_t period_ms;/*算法运行周期*/

osThreadId cwm_algo_tid;
static void cwm_algo_task(void const *argument);
osThreadDef(cwm_algo_task, osPriorityAboveNormal7, 1, ALGO_STACK_SIZE, "cwm_algo_task");
/****************************************************task************************************************/
void cwm_algo_task_init(void)
{
    /*消息队列初始化*/
    algo_message_init();
    cwm_algo_tid = osThreadCreate(osThread(cwm_algo_task), NULL);
}
void cwm_algo_task_suspend(void)
{
    osThreadSuspend(cwm_algo_tid);
}
void cwm_algo_task_resume(void)
{
    osThreadResume(cwm_algo_tid);
}

#endif
/****************************************************task************************************************/

/****************************************************message************************************************/
void algo_message_handle(uint32_t id,uint8_t* data)
{
    TRACE(0,"[algo]algo_message_handle %u %u\n",id,*((uint32_t*)data));
    switch (id){
        case E_ALGO_MSG_LOG_DEBUG_CTL:{
            uint32_t* ctr = (uint32_t*)data;
            algo_state_handle(E_ALGO_FUNC_LOG_CTL,0,ctr);
        }            
        break;
        case E_ALGO_MSG_ALGO_OPEN:{
            uint32_t* ctr = (uint32_t*)data;
            algo_state_handle(E_STATE_ALGO,E_ALGO_EVENT_OPEN,ctr);
        }
        break;
        case E_ALGO_MSG_ALGO_CLOSE:{
            uint32_t* ctr = (uint32_t*)data;
            algo_state_handle(E_STATE_ALGO,E_ALGO_EVENT_CLOSE,ctr);
        }
        break;
        case E_ALGO_MSG_SPV_CALI_EN:{
            uint32_t* mode = (uint32_t*)data;
            switch(*mode){
                case E_CALI_SPV_WHOLE:
                    algo_state_handle(E_STATE_SPV_WHOLE,E_ALGO_EVENT_OPEN,mode);
                break;
                case E_CALI_SPV_PCBA:
                    algo_state_handle(E_STATE_SPV_PCBA,E_ALGO_EVENT_OPEN,mode);
                break;
                case E_CALI_SIX_FACE:
                    algo_state_handle(E_STATE_SPV_SIX_FACE,E_ALGO_EVENT_OPEN,mode);
                break;
            }
        }
        break;
        case E_ALGO_MSG_SPV_CALI_DIS:{
            algo_spv_cali_disable_mode();
        }
        break;
        case E_ALGO_MSG_ORI_EUL_CALI_EN:{
            uint32_t* steps = (uint32_t*)data;
            algo_state_handle(E_STATE_ORIG_EUL_CALI,E_ALGO_EVENT_OPEN,steps);
        }
        break;
        case E_ALGO_MSG_ORI_EUL_CALI_DIS:{
            algo_state_handle(E_STATE_ORIG_EUL_CALI,E_ALGO_EVENT_CLOSE,NULL);
        }
        break;
        case E_ALGO_MSG_AVG_AG_VALUE_EN:{
            algo_state_handle(E_ALGO_FUNC_AG_AVG_VALUE,0,NULL);
        }
        break;
        case E_ALGO_MSG_SAVE_BEFORE_POWEROFF:{
            algo_state_handle(E_ALGO_FUNC_SAVE_BEFORE_POWEROFF,0,NULL);
        }
        break;
        case E_ALGO_MSG_SET_PHONE_INFO:{    
            struct rel_phone_info* phone_info = (struct rel_phone_info*)data;
            algo_set_phone_info(phone_info);
        }
        break;
        case E_ALGO_MSG_SEND_WEAR_STATE:{
            uint32_t state = *(uint32_t*)data;
            algo_send_wear_state(state);
        }
        break;

		case E_ALGO_MSG_MASTER_GET:{
			uint32_t sync_mode = *(uint32_t*)data;
			algo_master_get_sync_mas_val(sync_mode);
		}
		break;
		case E_ALGO_MSG_SLAVE:{
			struct sync_mas_val* mas_val = (struct sync_mas_val*)data;
			algo_slave_set_sync_mas_val(mas_val);
		}
		break;
		case E_ALGO_MSG_MASTER_SET:{
			struct sync_sla_val* sla_val = (struct sync_sla_val*)data;
			algo_master_set_sync_sla_val(sla_val);
		}
		break;
        
        case E_ALGO_MSG_SET_EARSIDE_SYNC_VAL:{
            unsigned char earside_buffer[50] = {0};
            memcpy(earside_buffer, data, 50);
            algo_set_earside_sync_val(earside_buffer);
        }
		break;

        //DML INTERFACE
        case E_DML_ENABLE:{
            uint32_t* id = (uint32_t*)data;
            #if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
            cwm_sensor_enable(*id);
            #else
            CWM_Sensor_Enable(*id);
            #endif
        }
        break;
        case E_DML_DISABLE:{
            uint32_t* id = (uint32_t*)data;
            #if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
            cwm_sensor_disable(*id);
            #else
            CWM_Sensor_Disable(*id);
            #endif
        }
        break;
        case E_DML_SETING_CONTROL:{
            uint32_t* id = (uint32_t*)&data[0];
            SettingControl_t* scl = (SettingControl_t*)&data[4];
            #if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
            cwm_settingcontrol(*id,scl);
            #else 
            CWM_SettingControl(*id,scl);
            #endif
        }
        break;


        default:
        break;
    }
}
/****************************************************message************************************************/
#ifdef PRODUCT_BO1165
// extern void Os_algo_clk_do (void);
static void cwm_algo_task(void const *pvParameters){

    /*不同平台之间有差异，在这里提供差异化的初始化接口*/
    customio_init();

    algo_init();

    /*初始化默认输入不佩戴状态*/
    cwm_send_wear_state(0);

    period_ms = 1000/algo_get_odr();
    //TickType_t xLastWakeTime;
    //xLastWakeTime = xTaskGetTickCount();
    for(;;){
        // Os_algo_clk_do();
        //TRACE(0, "%s",__func__);
#if defined(SIM_CUSTOMIO_FOR_TEST) && (SIM_CUSTOMIO_FOR_TEST)
        /*W03 项目需求：用于更新时间*/
        cwm_systickUpdate();
#endif
        //TRACE(0, "cwm_algo_task 0 %d", hal_sys_timer_get());
        struct algo_msg_t msg;
        while(!get_msg((uint8_t*)&msg)){
            algo_message_handle(msg.id,&msg.data[0]);
        }
        //TRACE(0, "cwm_algo_task 1 %d", hal_sys_timer_get());
        //if(1 == algo_running){
            CWM_Dml_process();            
        //}
        algo_data_handle();

        #if defined(ALGO_TEST_EN) && (1 == ALGO_TEST_EN)
        //algo_test();
        #endif

        //period_ms = 1000/algo_get_odr()+1;
        // TRACE(0,"[CWM_ALG]algo_get_odr : %d\n",algo_get_odr());
        //vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(period_ms));
        
        //TRACE(0, "cwm_algo_task 2 %d", hal_sys_timer_get());
        //osDelayUntil(MS_TO_TICKS(100));
        osDelay(50);
    }
}
#endif


void cwm_algo_init(void)
{
#ifdef PRODUCT_BO1165
    cwm_algo_task_init();
#endif
#ifdef PRODUCT_PM136
    algo_message_init();
    algo_init();//stk8327 driver init
#endif
#ifdef PRODUCT_BO1165
    // cwm_send_wear_state(1);
    // cwm_algo_open(E_ALGO_IDX_EARSIDE_SYNC);
    // cwm_algo_open(E_ALGO_IDX_TAP);
    cwm_algo_open(E_ALGO_IDX_FALL);
    //cwm_dml_disable(IDX_ACCEL);
#endif
}

void cwm_algo_runing(void)
{
    struct algo_msg_t msg;
    while (!get_msg((uint8_t*)&msg)) {
        algo_message_handle(msg.id,&msg.data[0]);
    }
    if (1 == algo_running) {
        CWM_Dml_process();
    }
    algo_data_handle();
}

/****************************************************外部调用接口************************************************/
/* LOG_DEBUG 开关
ctr=1:enable; 0:disable
*/
void cwm_log_debug_ctl(uint32_t ctr)
{
    message_to_algo(E_ALGO_MSG_LOG_DEBUG_CTL,ctr);
}

/*开启算法功能
ctr: 设置参数，参考 E_ALGO_IDX 值
当设置 id = E_ALGO_IDX_HS_ORIT 时，开启头戴耳机角度算法
typedef enum{
    E_ALGO_IDX_HS_ORIT = 0,   //耳机方向
    E_ALGO_IDX_AR,            //耳机活动识别
    E_ALGO_IDX_FALL,          //耳机跌倒
    E_ALGO_IDX_NECK_HLTH,     //颈椎侦测
    E_ALGO_IDX_REL,           //耳机相对方向
    E_ALGO_IDX_EARSIDE,       //左右耳识别（单耳独立运行）
    E_ALGO_IDX_TAP,           //耳机敲击
    E_ALGO_IDX_EARSIDE_SYNC,  //左右耳识别（双耳同步运行）
    E_ALGO_IDX_HS_GESTURE,    //耳机特定动作识别
    E_ALGO_IDX_MAX,
    //最大 32 个算法
} E_ALGO_IDX;
*/
void cwm_algo_open(uint32_t id)
{
TRACE(0,"%s %d",__func__,id);
    message_to_algo(E_ALGO_MSG_ALGO_OPEN,id);
}

/*关闭算法功能
ctr: 设置参数，参考 E_ALGO_IDX 值
当设置 id = E_ALGO_IDX_HS_ORIT 时，关闭头戴耳机角度算法
typedef enum{
    E_ALGO_IDX_HS_ORIT = 0,   //耳机方向
    E_ALGO_IDX_AR,            //耳机活动识别
    E_ALGO_IDX_FALL,          //耳机跌倒
    E_ALGO_IDX_NECK_HLTH,     //颈椎侦测
    E_ALGO_IDX_REL,           //耳机相对方向
    E_ALGO_IDX_EARSIDE,       //左右耳识别（单耳独立运行）
    E_ALGO_IDX_TAP,           //耳机敲击
    E_ALGO_IDX_EARSIDE_SYNC,  //左右耳识别（双耳同步运行）
    E_ALGO_IDX_HS_GESTURE,    //耳机特定动作识别
    E_ALGO_IDX_MAX,
    //最大 32 个算法
} E_ALGO_IDX;
*/
void cwm_algo_close(uint32_t id)
{
TRACE(0,"%s %d",__func__,id);
    message_to_algo(E_ALGO_MSG_ALGO_CLOSE,id);
}

/*开启 SPV 校正
enum{
    E_CALI_SPV_WHOLE = 1,
    E_CALI_SPV_PCBA = 2,
    E_CALI_SIX_FACE = 5,
};
mode=1:E_CALI_SPV_WHOLE; 2:E_CALI_SPV_PCBA; 5:E_CALI_SIX_FACE
*/
void cwm_spv_cali_en(uint32_t mode)
{
    message_to_algo(E_ALGO_MSG_SPV_CALI_EN,mode);
}

/*关闭 SPV 校正*/
void cwm_spv_cali_dis(void)
{
    message_to_algo(E_ALGO_MSG_SPV_CALI_DIS,0);
}

/*开启佩戴校正
enum{
    E_ANGLE_INIT_STEP1,
    E_ANGLE_INIT_STEP2,
    E_ANGLE_INIT_STEP3,
};
steps=0:E_ANGLE_INIT_STEP1; 1:E_ANGLE_INIT_STEP2; 2:E_ANGLE_INIT_STEP3
*/
void cwm_ori_eul_cali_en(uint32_t steps)
{
    message_to_algo(E_ALGO_MSG_ORI_EUL_CALI_EN,steps);
}

/*关闭佩戴校正*/
void cwm_ori_eul_cali_dis(void)
{
    message_to_algo(E_ALGO_MSG_ORI_EUL_CALI_DIS,0);
}
u8 cwmDataRdy;
/*获取 AG 1s 内平均值*/
void cwm_avg_ag_value_en(void)
{
    message_to_algo(E_ALGO_MSG_AVG_AG_VALUE_EN,0);
    cwmDataRdy = 0;
}

/*关机前调用*/
void cwm_save_before_poweroff(void)
{
    message_to_algo(E_ALGO_MSG_SAVE_BEFORE_POWEROFF,0);
}

/*主耳开启定时或不定时同步
sync_mode； 1 == 定时同步模式  2 == 非定时同步模式
*/
void cwm_master_get(uint32_t sync_mode)
{
	
//	TRACE(0,"===================================\n");
//	TRACE(0,"[algo]cwm_master_get sync mode = %d\n",sync_mode);
//	TRACE(0,"===================================\n");
	
	message_to_algo(E_ALGO_MSG_MASTER_GET,sync_mode);
}

/*从耳接收主耳发送的 sync_mas_val 
struct sync_mas_val{
	uint32_t mode;
	int32_t ori_buff[11];
	uint64_t time;
};
*/
void cwm_slave(const uint8_t *data, uint16_t len)
{
	
//	struct sync_mas_val* mas_val = (struct sync_mas_val*)data;
//	TRACE(0,"===================================\n");
//	TRACE(0,"[algo]cwm_slave get mas_val\n");
//	TRACE(0,"[algo]mas_val len = %d\n",len);
//	TRACE(0,"[algo]mas_val.mode = %d\n",mas_val->mode);
//	for(int i = 0; i < 11; i++){
//		TRACE(0,"[algo]mas_val.ori_buff[%d] = %d\n",i,mas_val->ori_buff[i]);
//	}
//	TRACE(0,"[algo]mas_val.time = %lld\n",mas_val->time);
//	TRACE(0,"===================================\n");
	
	uint8_t tmp_data[len];
	memcpy(tmp_data,data,len);
	data_to_algo(E_ALGO_MSG_SLAVE,tmp_data,len);
}

/*主耳接收从耳发送的 sync_sla_val 
struct sync_sla_val{
	uint32_t mode;
	int32_t update_buff[11];
};
*/
void cwm_master_set(const uint8_t *data, uint16_t len)
{
	
//	struct sync_sla_val* sla_val = (struct sync_sla_val*)data;
//	TRACE(0,"===================================\n");
//	TRACE(0,"[algo]cwm_master_set sla_val\n");
//	TRACE(0,"[algo]sla_val len = %d\n",len);
//	TRACE(0,"[algo]sla_val.mode = %d\n",sla_val->mode);
//	for(int i = 0; i < 11; i++){
//		TRACE(0,"[algo]sla_val.update_buff[%d] = %d\n",i,sla_val->update_buff[i]);
//	}
//	TRACE(0,"===================================\n");
	
	uint8_t tmp_data[len];
	memcpy(tmp_data,data,len);
	data_to_algo(E_ALGO_MSG_MASTER_SET,tmp_data,len);
}

/*设置手机 aar 库的数据*/
void cwm_set_phone_info(const uint8_t *data, uint16_t len)
{  
    // struct rel_phone_info* phone_info = (struct rel_phone_info*)data;
    // TRACE(0,"aar_len = %d\n",len);
    // TRACE(0,"aar_num0 = %d\n",phone_info->num0);
    // TRACE(0,"aar_num1 = %d\n",phone_info->num1);
    // TRACE(0,"aar_num2 = %d\n",phone_info->num2);
    // TRACE(0,"aar_num3 = %d\n",phone_info->num3);
    // TRACE(0,"aar_num4 = %d\n",phone_info->num4);
    // TRACE(0,"aar_num5 = %d\n",phone_info->num5);

    uint8_t tmp_data[len];
    memcpy(tmp_data,data,len);
    data_to_algo(E_ALGO_MSG_SET_PHONE_INFO,tmp_data,len);
}

/*输入佩戴状态
佩戴 status=1；
未佩戴 status=0；
*/
void cwm_send_wear_state(uint32_t state)
{
    message_to_algo(E_ALGO_MSG_SEND_WEAR_STATE,state);
}

/*主/从耳接收 另一只耳机发送的 左右耳识别同步信息 
unsigned char earside_buffer[50];
*/
void cwm_set_earside_sync_val(const uint8_t *data, uint16_t len)
{
	
	uint8_t tmp_data[len];
	memcpy(tmp_data,data,len);
	data_to_algo(E_ALGO_MSG_SET_EARSIDE_SYNC_VAL,tmp_data,len);
}

//DML INTERFACE
void cwm_dml_enable(uint32_t id)
{
    message_to_algo(E_DML_ENABLE,id);
}
void cwm_dml_disable(uint32_t id)
{
    message_to_algo(E_DML_DISABLE,id);
}
void cwm_dml_seting_control(uint32_t id, SettingControl_t* scl)
{
    uint8_t tmp_data[4+4*16];
    memcpy(&tmp_data[0],&id,4);
    memcpy(&tmp_data[4],(uint8_t*)scl,4*16);
    data_to_algo(E_DML_SETING_CONTROL,tmp_data,4+4*16);
}








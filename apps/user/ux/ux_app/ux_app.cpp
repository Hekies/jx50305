/***********************
处理app模块各指令对应业务

********************************/
#include "ux_app.h"
#include "ble_datapath.h"
#include "ux_box.h"
#include "app_spp_nothing_app.h"
#include "ux_key.h"
#include "apps.h"
#include "earbud_ux_api.h"
#include "log_section.h"
#include "app_user.h"
#include "app_ibrt_internal.h"
#include "app_bt.h"
#include "app_bt_media_manager.h"
#ifdef MASS_DATA_DOT_ENABLED
#include "../ux_mass_data_dot/mass_data_dot.h"
#endif
#include "app_tws_ibrt.h"
#include "system.h"
#include "tws_msg_sync.h"
#include "bt.h"
#include "ux_tone.h"
#include "app_user.h"
#include "audio_freq.h"
#include "user_audio.h"
#include "audio_anc.h"
#include "ux_sdk_adapt.h"
#include "ux_main.h"
#include "adapter_audio.h"
#include "ux_gfps_features.h"
#include "bt.h"
#include "app_audio_active_device_manager.h"
#include "ux_bt.h"
#include "app_ibrt_middleware.h"

void bt_audio_updata_eq(uint8_t index);
static uint8_t ble_conneted = 0;
static uint32_t spp_rfcomm_handle[3];
static uint8_t local_ear_result = 1;  //0 成功  1失败
static int32_t local_energy = 0;
static int32_t play_cnt = 0;
static uint8_t check_quit = 0;
static uint8_t check_tws_quit = 0;
//xqd static memory_anc_mode_t check_memory_anc = MEM_ANC_MODE_OFF;
static bool ear_reboot_flag = false; //APP重启耳机标志，用于限制重启断连提示音的播放
static uint8_t local_version[32] = {0};
static uint8_t peer_version[32] = {0};
static uint16_t peer_length = 0;
static uint8_t version_sync = 0; //0 未同步  1已同步
static uint32_t running_rfcomm = 0;
static uint8_t cur_ble_condix;
static uint8_t app_gatt_condix[2] = {0, 1}; //gatt condix通道
static uint8_t app_ble_condix[2] = {0x30, 0x31}; //ble condix通道
static uint8_t check_cancel_key = 0; // 1 开启屏蔽 0 取消屏蔽
static uint8_t clean_cnt = 0;
uint8_t g_frame_data_buff[IOT_APP_FRAME_LENGTH_MAX]={0};
static uint8_t init_status = 0; //app初始化状态
static uint8_t latency_mode = LAG_MODE_NOAMAL;  //0x01 低延迟 0x02普通模式
static uint8_t app_gatt_status[2] = {0, 0}; //APP的gatt notify状态, 0 断连， 1 连接
static bool is_notified = false;            // connected/disconnected info is_notified flag
#define BT_ADDR_STR_LEN 18
static uint8_t switch_stat = 0;  // 0 未在切换 1 正在切换

#ifdef DUMP_NORMAL_LOG
static bool masterLogUploaded = false; // 用来标记主耳日志是否上传完成
static bool slaveLogUploaded = false; // 用来标记从耳日志是否上传完成
void set_master_log_flag(bool flag)
{
    masterLogUploaded = flag;
}

bool get_master_log_flag(void)
{
    return masterLogUploaded;
}

void reset_log_dump_all_flags(void)
{
    IOT_PROTOCOL_DBG(0, "reset_log_dump_all_flags \n");
    masterLogUploaded = false;
    slaveLogUploaded = false;
}
#endif

/***********
app业务 封装功能
*************/

int ux_app_printf_bt_addr(const bt_bdaddr_t *addr, char *buffer, size_t buffer_size)
{
    if (addr == NULL || buffer == NULL)
    {
        IOT_PROTOCOL_DBG(0, "ux_app_printf_bt_addr invalid parameter");
        return -1;
    }

    if (buffer_size < BT_ADDR_STR_LEN)
    {
        IOT_PROTOCOL_DBG(0, "ux_app_printf_bt_addr buffer too small");
        return -1;
    }

    int ret = snprintf(buffer, buffer_size, "%02X:%02X:%02X:%02X:%02X:%02X",
                       addr->address[0], addr->address[1],
                       addr->address[2], addr->address[3],
                       addr->address[4], addr->address[5]);

    if (ret < 0 || ret >= (int)buffer_size)
    {
        IOT_PROTOCOL_DBG(0, "ux_app_printf_bt_addr snprintf failed");
        return -1;
    }

    return 0;
}

void ux_app_printf_all_device_info(void)
{
    int mobile_record_cnt = 0;
    uint8_t connected = 0;
    uint8_t nameLen = 0;
    ibrt_link_type_e link_type = NO_LINK_TYPE;
    btif_device_record_t record = {0};
    char paired_device_name[32] = {0};
    char print_addr_str[18] = {0};
    struct BT_ADAPTER_DEVICE_T *curr_device = NULL;
    int paired_dev_count = bt_ibrt_nvrecord_get_mobile_record(); // get mobile link count

    for (int i = 0; i < 8; i++) // nv record 8 max
    {
        nv_record_enum_dev_records(i, &record);
        link_type = app_tws_ibrt_get_link_type_by_addr(&record.bdAddr);
        app_ui_get_remote_name(&record.bdAddr, paired_device_name, &nameLen);
        connected = bt_is_hfp_connected_byaddr(&record.bdAddr) || bt_is_a2dp_connected_byaddr(&record.bdAddr);

        if (ux_app_printf_bt_addr(&record.bdAddr, print_addr_str, sizeof(print_addr_str)) == 0)
        {
            if (link_type == MOBILE_LINK)
            {
                curr_device = bt_adapter_get_connected_device_byaddr(&record.bdAddr);
                if (curr_device != NULL)
                {
                    // if acl connected, print device id and acl conn handle
                    IOT_PROTOCOL_DBG(0, "ott dev[%d] connected:%d d[%d] hdl:%04x %s %s \n", i, connected, curr_device->device_id, curr_device->acl_conn_hdl, print_addr_str, paired_device_name);
                }
                else
                {
                    IOT_PROTOCOL_DBG(0, "ott dev[%d] connected:%d %s %s \n", i, connected, print_addr_str, paired_device_name);
                }
            }
        }

        if (MOBILE_LINK == link_type)
        {
            mobile_record_cnt++;
        }

        if (mobile_record_cnt == paired_dev_count)
        {
            break; // all mobile info has been printed
        }
    }
}

bool ux_app_get_notify_flag(void)
{
    return is_notified;
}

void ux_app_set_notify_flag(bool flag)
{
    is_notified = flag;
}

uint8_t ux_app_get_init_status(void)
{
	return init_status;
}

uint8_t ux_app_get_ble_status(void)
{
	return ble_conneted;
}

void ux_app_set_ble_status(uint8_t en)
{
	ble_conneted = en;
}


bool ux_app_get_conneted_app(void)
{
	if(app_nt_server_is_connected() == false && bt_get_ble_gatt_connect() == false)
	{
		return false;
	}
	return true;
}

void ux_app_set_gatt_notify_status(uint8_t conidx, bool enable)
{
	if(enable)
	{
		app_gatt_status[conidx] = 1;
	}else
	{
		app_gatt_status[conidx] = 0;
	}
}

bool ux_app_get_gatt_notify_status(uint8_t conidx)
{
	if(app_gatt_status[conidx] == 1)
	{
		return true;
	}else
	{
		return false;
	}	
}


//获取当前APP界面设置的低延迟模式
uint8_t ux_app_get_latency_mode(void)
{
	return latency_mode;
}

void ux_app_handle_switch_start_callback(void)
{
	IOT_PROTOCOL_DBG(1,"ux_app role switch callback, start... \n");
	switch_stat = 1;
}

void ux_app_handle_switch_complete_callback(void)
{
	IOT_PROTOCOL_DBG(1,"ux_app role switch callback, complete... \n");
	switch_stat = 0;
}

uint8_t ux_app_get_local_switch_stat()
{
	return switch_stat;
}



void iot_ctrl_app_ble_rx_data(uint8_t conidx, uint8_t* ptrData, uint16_t dataLength)
{
    ibrt_mobile_info_t *p_mobile_info = NULL;
	//xqd
    bt_bdaddr_t *mobile_addr = (bt_bdaddr_t*)ux_app_datapath_server_get_peer_resolved_address(); //ble
    p_mobile_info = (ibrt_mobile_info_t *)app_ibrt_conn_get_mobile_info_by_addr(mobile_addr);
    if ((NULL != p_mobile_info) && (p_mobile_info->mobile_mode == IBRT_SNIFF_MODE)) {
        IOT_PROTOCOL_DBG(1,"app_tws_ibrt_exit_sniff_with_mobile \n");
        app_tws_ibrt_exit_sniff_with_mobile(mobile_addr);
    }

	cur_ble_condix = conidx;
	ble_conneted = 1;
	app_ble_sync_t ble_data = {0};
	ble_data.conidx = conidx;
	if(dataLength <= sizeof(ble_data.ptrData))
	{
		memcpy(ble_data.ptrData, ptrData, dataLength);
		ble_data.dataLength = dataLength;
	}else
	{
		IOT_PROTOCOL_DBG(1,"ble ux_app iot_ctrl_app_ble_rx_data len is oversize\n");
		memcpy(ble_data.ptrData, ptrData, sizeof(ble_data.ptrData));
		ble_data.dataLength = sizeof(ble_data.ptrData);
	}
	DUMP8("ble0x%02x ", ptrData, dataLength);
	DUMP8("ble0x%02x ", ble_data.ptrData, ble_data.dataLength);
	if(cur_ble_condix <= 1)
	{
		ux_app_set_gatt_notify_status(cur_ble_condix, true);
	}
#ifndef USER_STEREO_CFG
    if(bt_tws_is_connected()) {
        if(TWS_MASTER_ROLE == bt_get_tws_role())
        {
            // app_ibrt_customif_action_status_send(IOT_CTEL_APP_DATA_SYNC, Buff, length);
            //app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_BLE_DATA_SYNC, ptrData, dataLength);
			user_tws_msg_send(TWS_MSG_APP, (uint8_t)(sizeof(app_ble_sync_t)), (uint8_t *)&ble_data);
            IOT_PROTOCOL_DBG(1,"ble ux_app send,total=%d conidx=%d length=%d \n",(uint8_t)(sizeof(uint8_t)+sizeof(uint16_t)+ble_data.dataLength), ble_data.conidx, ble_data.dataLength);
            iot_ctrl_app_receive(ptrData, dataLength, (conidx|1<<31));
        }
    } else 
#endif
    {
        iot_ctrl_app_receive(ptrData, dataLength, (conidx|1<<31));
    }
	IOT_PROTOCOL_DBG(1,"*ble ux_app iot_ctrl_app_ble_rx_data cur_ble_condix = %d\n", cur_ble_condix);
    // iot_ctrl_app_data_sync_send(0, ptrData, dataLength);
}

void iot_ctrl_app_spp_rx_data(uint8_t* ptrData, uint16_t dataLength, uint32_t rfcomm_handle)
{
        iot_ctrl_app_receive(ptrData, dataLength, rfcomm_handle);
}

void iot_app_contrl_send_quit_check_ear(iot_ctrl_packet_format*receive_packet, uint8_t reason)
{
	IOT_PROTOCOL_DBG(1,"***check iot_app_contrl_send_quit_check_ear, reason is %d\n", reason);
	if(!receive_packet)
    {
        return;
    }
	receive_packet->length = 2;
	if(reason == 2 || reason == 3)
	{
   		receive_packet->payload[0] = reason;
		receive_packet->payload[1] = reason;
	}
	else
	{
		IOT_PROTOCOL_DBG(1,"***check iot_app_contrl_send_quit_check_ear, reason is not right\n");
	}

}


static void deviceVertoStr(int n, const uint8_t* src_ver_int ,char* dest_ver_str)
{
	uint8_t i = 0;
	uint8_t j = 0;
	uint8_t c = 0;
	while(i < n)
	{
		c = src_ver_int[i];
		if(c/100)
		{
			dest_ver_str[j] = '0' + c/100;
			j ++;
			
			dest_ver_str[j] = '0' + (c%100)/10;
			j ++;

			dest_ver_str[j] = '0' + c%10;
			j ++;
		}
		else if(c/10)
		{
			dest_ver_str[j] = '0' + c/10;
			j ++;
			
			dest_ver_str[j] = '0' + c%10;
			j ++;
		}
		else
		{
			dest_ver_str[j] = '0' + c;
			j ++;
		}
		if(i < (n-1)) dest_ver_str[j] = '.';
		
		j ++;
		i ++;
	}
	dest_ver_str[j] = '\0';
}

void ux_app_notify_news_widget_button_event(void)
{
    struct BT_DEVICE_T* curr_device = NULL;
    uint8_t a2dp_id = app_audio_adm_get_bt_active_device();
    HFCALL_MACHINE_ENUM hfcall_machine = app_get_hfcall_machine();
    
    IOT_PROTOCOL_DBG(1,"curr a2dp device %x \n", a2dp_id);
    
    IOT_PROTOCOL_DBG(1,"curr hfcall_machine:%d \n", hfcall_machine);

    if(hfcall_machine != HFCALL_MACHINE_CURRENT_IDLE_ANOTHER_IDLE)
    {
        IOT_PROTOCOL_DBG(1,"is hfp not news report");
        return;
    }

    curr_device = app_bt_get_device(a2dp_id);

	if(curr_device == NULL)
	{
		IOT_PROTOCOL_DBG(1,"no device is connected:curr_device = NULL");
        return;
	}

    if(!curr_device->a2dp_conn_flag)
    {
        IOT_PROTOCOL_DBG(1,"a2dp is not connected:a2dp_conn_flag=0");
        return;
    }

    if (!btif_avrcp_is_control_channel_connected(curr_device->avrcp_channel))
    {
        IOT_PROTOCOL_DBG(1, "the channel is not connected");
        return;
    }
    
    
    iot_ctrl_packet_format packet = {0};
    packet.command = NEWS_WIDGET_EVENT_IOT_CTRL_EVENT;
    packet.length = 1;
    packet.payload[0] = WEARSDK_NT_NEWS_WIDGET;
    packet.sof = PACKET_SOF;
    packet.control = 0x0120;
    packet.fsn = 0x00;
    // iot_ctrl_notification_commands(&packet);

    if(app_spp_nt_get_rfcomm_handle(a2dp_id))
    {
        iot_ctrl_send_data(&packet, app_nt_spp_send_data, app_spp_nt_get_rfcomm_handle(a2dp_id));
    }
}

void handle_send_fw_version_handle(uint8_t *data, uint16_t length)
{
	memset(peer_version, 0, sizeof(peer_version));
	memcpy(peer_version, data, length);
	peer_length = strlen((char *)peer_version);
	IOT_PROTOCOL_DBG(1,"*version peer is [%s], len=%d\n", peer_version, peer_length);
	version_sync = 1;
}

char* iot_app_get_sw_version(void){
	uint8_t fw_ver[4] = {0};
	bt_get_system_info(&fw_ver[0], &fw_ver[1], &fw_ver[2], &fw_ver[3]);
	memset(g_frame_data_buff, 0, sizeof(g_frame_data_buff));
	deviceVertoStr(4, fw_ver, (char*)g_frame_data_buff);
	strcat((char*)g_frame_data_buff,"\n\0");
	return (char*)g_frame_data_buff;
}

//xqd
void iot_app_handle_update_battery(iot_ctrl_packet_format*receive_packet, uint8_t local_level, uint8_t peer_level, uint8_t box_level)
{
	IOT_PROTOCOL_DBG(1,"***ux battery iot_app_handle_update_battery, %d, %d, %d\n", local_level, peer_level, box_level);
	if(!receive_packet)
    {
        return;
    }
    receive_packet->length = 0;
	
    uint8_t local_battery = local_level;   // local //xqd
    if(local_battery == 0)
    {
        return;
    }
#ifndef USER_STEREO_CFG
    if(bt_tws_is_connected() && peer_level != 0xff) //two ears
    {
        uint8_t peer_battery = peer_level;   // local
        if(peer_battery == 0)
        {
            return;
        }
        if((ux_get_ear_inbox_local_state() == true || ux_get_ear_inbox_peer_state() == true) &&  box_level != 0xff)
        {
            receive_packet->length = 7;
            receive_packet->payload[0] = 0x03;
            receive_packet->payload[1] = 0x02;
            
            receive_packet->payload[3] = 0x03;
            
            receive_packet->payload[5] = 0x04;
            receive_packet->payload[6] = box_level;
            //receive_packet->payload[6] |= pre_box_charging; //bit7 1:充电中 0:未充电

            if(!ux_get_ear_side())
            {
                receive_packet->payload[2] = local_battery; //local
                receive_packet->payload[4] = peer_battery;   // peer
            }else
            {
                receive_packet->payload[2] = peer_battery;  // peer
                receive_packet->payload[4] = local_battery;  // local
            }
        }else
        {
            receive_packet->length = 5;
            receive_packet->payload[0] = 0x02;
            receive_packet->payload[1] = 0x02;
            receive_packet->payload[3] = 0x03;
            if(!ux_get_ear_side())
            {
                receive_packet->payload[2] = local_battery;   // local
                receive_packet->payload[4] = peer_battery;   // peer
            }else
            {
                receive_packet->payload[2] = peer_battery;  // peer
                receive_packet->payload[4] = local_battery;  // local
            }
        }
    }else
#endif
    {
        if(ux_get_ear_inbox_local_state() == true && box_level != 0xff)
        {
            receive_packet->length = 5;
            receive_packet->payload[0] = 0x02;
            if(!ux_get_ear_side())
            {
                receive_packet->payload[1] = 0x02;           
            }else
            {
                receive_packet->payload[1] = 0x03;
                
            }
            receive_packet->payload[2] = local_battery;   // local
            receive_packet->payload[3] = 0x04;
            receive_packet->payload[4] = box_level;
            //receive_packet->payload[4] |= pre_box_charging; //bit7 1:充电中 0:未充电
        }else{
            receive_packet->length = 3;
            receive_packet->payload[0] = 0x01;
            if(!ux_get_ear_side())
            {
                receive_packet->payload[1] = 0x02;     
            }else
            {
                receive_packet->payload[1] = 0x03;
               
            }
            receive_packet->payload[2] = local_battery;   // local
        }
    }

}
//xqd
void iot_app_contrl_device_battery_updata(iot_ctrl_packet_format*receive_packet)
{
	IOT_PROTOCOL_DBG(1,"***ux battery iot_app_contrl_device_battery_updata\n");
	uint8_t local_battery = ux_get_battery_level_local();
	uint8_t peer_battery = 0xFF;
	uint8_t box_battery = 0xFF;
#ifndef USER_STEREO_CFG
    peer_battery = ux_get_battery_level_peer();
	box_battery = ux_get_battery_level_box();
#endif
	iot_app_handle_update_battery(receive_packet, local_battery, peer_battery, box_battery);
}

void iot_ctrl_notification_commands(iot_ctrl_packet_format*packet)
{
    if(TWS_SLAVE_ROLE == bt_get_tws_role()) //从设备不发数据
    {
         IOT_PROTOCOL_DBG(0,"ux_app notify slave not send data \n");
         return;
    }

	if (bt_get_tws_role() != TWS_UNKNOW_ROLE)
    {
        if (ux_app_get_local_switch_stat()) // 进入到这个状态 说明正在发生主从切换等稳定后再处理
        {
            IOT_PROTOCOL_DBG(0, "ux_app role switch event trigger delay 3s to handle(commands)\n");
            // 等待3秒后主从切换完成后新主耳处理命令和回复
            user_timer_ctrl_stop(uint32_t(iot_ctrl_notification_commands));
            user_timer_ctrl_start(3000, (uint32_t)iot_ctrl_notification_commands, (uint32_t)packet, 0, 0); // 2s有失败的可能
			return;
		}
    }
    //IOT_PROTOCOL_DBG(1,"iot_ctrl_notification_commands_format: command[%x] \n",packet->command);
    //IOT_PROTOCOL_DBG(1,"spp_conneted %d: spp_rfcomm_handle[%d  %d] \n",spp_conneted,spp_rfcomm_handle[0],spp_rfcomm_handle[1]);
    packet->sof = PACKET_SOF;
    packet->control = 0x0120;
    packet->fsn = 0x00;
   
    if(app_spp_nt_get_rfcomm_handle(0))
    {
        iot_ctrl_send_data(packet, app_nt_spp_send_data, app_spp_nt_get_rfcomm_handle(0));
    }

    if(app_spp_nt_get_rfcomm_handle(1))
    {
        iot_ctrl_send_data(packet, app_nt_spp_send_data, app_spp_nt_get_rfcomm_handle(1));
    }
    
    iot_ctrl_send_data(packet, iot_app_ble_send_data, app_gatt_condix[0]); //gatt 
    iot_ctrl_send_data(packet, iot_app_ble_send_data, app_gatt_condix[1]); //gatt 

    /*if(cur_ble_condix != app_gatt_condix[0] && cur_ble_condix != app_gatt_condix[1]) //ble
    {
        iot_ctrl_send_data(packet, iot_app_ble_send_data, cur_ble_condix); 
    }*/
    iot_ctrl_send_data(packet, iot_app_ble_send_data, app_ble_condix[0]); //ble
	iot_ctrl_send_data(packet, iot_app_ble_send_data, app_ble_condix[1]); //ble
   
}

void iot_app_respond_application(iot_ctrl_packet_format*receive_packet, uint32_t rfcomm_handle)
{
    if(TWS_SLAVE_ROLE == bt_get_tws_role()) //从设备不发数据
    {
         IOT_PROTOCOL_DBG(0,"ux_app respond slave not send data \n");
         return;
    }

    if(!receive_packet)
    {
        IOT_PROTOCOL_DBG(0,"ux_app respond receive_packet is NULL \n");
        return;
    }
    IOT_PROTOCOL_DBG(1,"*ux_app iot_app_respond_packet:rfcomm_handle[%d] \n",rfcomm_handle);
    receive_packet->command &= 0x7fff;
    if(rfcomm_handle&(1<<31)) //ble
    {
    	ble_conneted = 1;
        iot_ctrl_send_data(receive_packet, iot_app_ble_send_data, rfcomm_handle);
        //cur_ble_condix = rfcomm_handle&0x7f;
    }else //spp
    { 
	    iot_ctrl_send_data(receive_packet, app_nt_spp_send_data, rfcomm_handle);
    }

}

void iot_app_update_anc_mode_to_app(uint8_t ancmode)
{
    IOT_PROTOCOL_DBG(1,"*iot_app_anc_mode_to_app: *noise mode[%d]\n", ancmode);
    iot_ctrl_packet_format packet = {0};
    packet.command = NOISE_REDUCTION_LEVEL_CHANGED_EVENT_IOT_CTRL_EVENT;
    packet.length = 6;

    packet.payload[0] = 0x01;
    packet.payload[1] = audio_anc_mode_converted_to_app(ancmode);
    packet.payload[2] = 0x00;
    packet.payload[3] = 0x02;
    packet.payload[4] = app_user_nv_get_audio_cfg(APP_AUDIO_ANC_ON_LEVEL, NULL, 0);
    packet.payload[5] = 0x00;
    iot_ctrl_notification_commands(&packet);
}

void iot_ctrl_app_notify_connected_state(uint8_t * bdaddr, uint8_t connect_state)
{
    uint8_t data[7] = {0};
    memcpy(data, bdaddr, 6);
    data[6] = connect_state;
    handle_msg_connected_change(data, 7);
}

void iot_ctrl_app_notify_connected_state_to_app(uint8_t *bdaddr, uint8_t connect_state)
{
    IOT_PROTOCOL_DBG(1, "ott iot_ctrl_app_notify_connected_state_to_app connect_state:%d\n", connect_state);
    uint8_t *address = bdaddr;
    iot_ctrl_packet_format packet;
    packet.command = DEVICE_CONNECTED_STATUS_CHANGE_EVENT_IOT_CTRL_EVENT; // notify to app when profile connected or disconnected
    packet.length = 8;
    memcpy(packet.payload + 1, address, 6);
    packet.payload[7] = 0x01;
    packet.payload[0] = connect_state;

    ux_app_printf_all_device_info();
    is_notified = true;
    iot_ctrl_notification_commands(&packet);
}

void sync_set_one_bring_two_enable(bool mode)
{
    IOT_PROTOCOL_DBG(0, "ott sync_set_one_bring_two_enable \n");
    if (mode)
    {
        nv_userdata_set_connect_type(1);
    }
    else
    {
        nv_userdata_set_connect_type(0);
    }

    if (bt_get_tws_role() == TWS_SLAVE_ROLE)
    {
        IOT_PROTOCOL_DBG(0, "ott sync_set_one_bring_two_enable slave not change mode \n");
    }
    else if (bt_get_tws_role() == TWS_MASTER_ROLE)
    {
        IOT_PROTOCOL_DBG(0, "ott sync_set_one_bring_two_enable master change mode \n");
        // app_ui_change_mode_ext(1, nv_userdata_get_connect_type(), NULL);
    }
    else if (bt_get_tws_role() == TWS_UNKNOW_ROLE)
    {
        IOT_PROTOCOL_DBG(0, "ott sync_set_one_bring_two_enable unkown change mode \n");
    }
}

void set_check_ear_cancel_key(uint8_t mode)
{
	check_cancel_key = mode;
}

uint8_t get_check_ear_cancel_key(void)
{
	return check_cancel_key;
}

bool iot_ctrl_app_get_ear_reboot_flag(void)
{
    return ear_reboot_flag;
}

void app_clear_handler(void)
{
	memset(spp_rfcomm_handle,0,sizeof(spp_rfcomm_handle));
}

#ifdef A2DP_LDAC_ON
static uint8_t hires_codec_mode = app_user_nv_get_audio_cfg(APP_AUDIO_HIRSE, NULL, 0);//xqd nv_userdata_get_hires_codec_mode(); //默认打开为LDAC格式。0 AAC 1 LHDC 2 LDAC
#endif

void app_set_latency_mode(uint8_t mode)
{
    IOT_PROTOCOL_DBG(1,"*lag app_set_latency_mode 0x%02x\n", mode);
    latency_mode = (LAG_MODE_T)mode;
    if (LAG_MODE_DELAY == latency_mode) {
        audio_set_app_latency_mode(true);
    } else if (LAG_MODE_NOAMAL == latency_mode) {
        audio_set_app_latency_mode(false);
    }
    
    //APP设置才更新延迟模式状态给app
    iot_ctrl_packet_format packet = {0};
    packet.length = 1;
    packet.command = (GET_LAG_MODE_IOT_CTRL_EVENT & 0x7fff);
    packet.payload[0] = latency_mode;
    iot_ctrl_notification_commands(&packet);
    IOT_PROTOCOL_DBG(1,"***lag update mode:%d\n", packet.payload[0]);
}

void iot_app_contrl_compactness_event(iot_ctrl_packet_format*receive_packet, uint8_t num)
{
	IOT_PROTOCOL_DBG(1,"***check send event, local result is %d, peer result is %d\n",
		local_ear_result, num);
	if(!receive_packet)
    {
        return;
    }
	if(local_energy > 25000)
	{
		local_ear_result = 0;
	}else
	{
		local_ear_result = 1;
	}
	receive_packet->length = 2;
	//xqd 
	if(!ux_get_ear_side())
	{
   		receive_packet->payload[0] = local_ear_result;
		receive_packet->payload[1] = num;
	}else
	{
		receive_packet->payload[0] = num;
		receive_packet->payload[1] = local_ear_result;
	}

}

void ux_app_check_ear_rev_handler(uint8_t* Buff, uint16_t length)
{
	IOT_PROTOCOL_DBG(1,"*check ear ux_app_check_ear_rev_handler\n");
	app_check_sync_t *peer_result = (app_check_sync_t *)Buff;
	if(length == 0 || peer_result->is_quit == true)
	{
		check_tws_quit = 1;
		set_check_ear_cancel_key(0);
		adapter_audio_app_stop_both_prompt_playing();
		IOT_PROTOCOL_DBG(1,"*check ear ux_app_check_ear_rev_handler, now is stop sync...\n");
		return;
	}

	IOT_PROTOCOL_DBG(1,"*check ear ux_app_check_ear_rev_handler peer is:[%d] \n", peer_result->result);
	if(bt_tws_is_connected())
    {
        if(TWS_MASTER_ROLE == bt_get_tws_role())
        {			
	        IOT_PROTOCOL_DBG(1, "*check ear running_rfcomm is %d\n", running_rfcomm);
			iot_ctrl_packet_format packet_get = {0};
			iot_app_contrl_compactness_event(&packet_get, peer_result->result); 
			packet_get.sof = PACKET_SOF;
			packet_get.control = 0x0120;
			packet_get.fsn = 0x00;
			packet_get.command = EAR_LEAK_DETECT_RESULT_EVENT_IOT_CTRL_EVENT;
			if(!(running_rfcomm&(1<<31))) //0 spp  1 ble
			{
				IOT_PROTOCOL_DBG(1, "*check ear MASTER send spp to app!!\n");
				iot_ctrl_send_data(&packet_get, app_nt_spp_send_data, running_rfcomm);
			}else
			{
				IOT_PROTOCOL_DBG(1, "*check ear MASTER send ble to app!!%d\n", running_rfcomm&(0x7f));
				iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, (running_rfcomm&(0x7f)));
			}
		}else
	        {
				IOT_PROTOCOL_DBG(1,"*check ear local is not IBRT_MASTER...\n");
			}
    }else
    {
        IOT_PROTOCOL_DBG(1,"*check ear error, tws is unconnected...\n");
    }
	set_check_ear_cancel_key(0);
	local_energy = 0;
	play_cnt = 25;
}

/*
void iot_ctrl_app_data_sync_send(uint8_t* Buff, uint16_t length)
{
    
}
void iot_ctrl_app_data_sync_rev_handler(uint16_t rsp_seq, uint8_t* Buff, uint16_t length)
{
    IOT_PROTOCOL_DBG(1,"iot_ctrl_app_data_sync_rev_handler:rsp_seq[%d] length[%d] \n",rsp_seq, length);
    DUMP8("0x%02x ", Buff, length);
    iot_ctrl_app_receive(Buff, length, (1<<7));
}*/

void ux_app_set_anc_mass_data(uint8_t index)
{
	IOT_PROTOCOL_DBG(1, "ux_app_set_anc_switch_list mode: %d", index);
#ifdef MASS_DATA_DOT_ENABLED
	if(index == WEARSDK_PASSTHROUGH_OFF_NOISE_REDUCTION)
	{
		mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_APP,EVENT_INFO2_ANC_MODE_SETTING,EVENT_INFO3_ANC_MODE_SETTING_AOC);
	}
	else if(index == WEARSDK_OFF_NOISE_REDUCTION)
	{
		mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_APP,EVENT_INFO2_ANC_MODE_SETTING,EVENT_INFO3_ANC_MODE_SETTING_AC);
	}
	else if(index == WEARSDK_PASSTHROUGH_OFF)
	{
		mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_APP,EVENT_INFO2_ANC_MODE_SETTING,EVENT_INFO3_ANC_MODE_SETTING_OC);
	}
	else if(index == WEARSDK_PASSTHROUGH_NOISE_REDUCTION)
	{
		mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_APP,EVENT_INFO2_ANC_MODE_SETTING,EVENT_INFO3_ANC_MODE_SETTING_AO);
	}
#endif
}


void ux_app_ble_sync_process(uint8_t* p_buff, uint16_t length)
{
	IOT_PROTOCOL_DBG(1,"ble ux_app ux_app_ble_sync_process:total length[%d] \n",length);
    app_ble_sync_t *ble_data = (app_ble_sync_t *)p_buff;
	cur_ble_condix = ble_data->conidx;
	DUMP8("ble0x%02x ", ble_data->ptrData, ble_data->dataLength);
	IOT_PROTOCOL_DBG(1,"ble ux_app recive data: conidx=%d length=%d \n",ble_data->conidx, ble_data->dataLength);
    iot_ctrl_app_receive(ble_data->ptrData, ble_data->dataLength, (uint32_t)ble_data->conidx|(1<<31));
}

#ifdef DUMP_NORMAL_LOG

#define LOD_DUMP_TRANSPORT_MTU 0xff                              // 总的最大传输单元，包括报文编号
#define HEADER_SIZE 1                        // 报文编号的大小
#define MAX_PAYLOAD_SIZE (MTU - HEADER_SIZE) // 实际数据最大长度
#define SINGLE_FILE_SIZE (200*1024)
static uint32_t dump_log_conindex;
static uint32_t totalBytesRead = 0;

void ux_app_dump_log_send_packet(uint8_t *data, uint16_t length)
{
    IOT_PROTOCOL_DBG(1, "ux_app_dump_log_send_packet\n");

    iot_ctrl_packet_format packet;
    packet.command = LOG_DUMP_DEVICE_SEND_DATA_EVENT;
    packet.length = length;
    packet.sof = PACKET_SOF;
    packet.control = 0x0120;
    packet.fsn = 0xFF;
    memcpy(packet.payload, data, length);

    // iot_ctrl_notification_commands(&packet);
    if(dump_log_conindex&(1<<31))
    {
        iot_ctrl_send_data(&packet, iot_app_ble_send_data, dump_log_conindex&0x7f);
    }else{
        iot_ctrl_send_data(&packet, app_nt_spp_send_data, dump_log_conindex);
    }
    
}

void ux_app_dump_log_update2app(void)
{

    uint8_t dataBuffer[LOD_DUMP_TRANSPORT_MTU];
    
    IOT_PROTOCOL_DBG(1, "ux_app_dump_log_update2app totalBytesRead = %d \n",totalBytesRead);
    if(totalBytesRead < (SINGLE_FILE_SIZE - LOD_DUMP_TRANSPORT_MTU))
    {
        uint32_t bytesToRead = LOD_DUMP_TRANSPORT_MTU - HEADER_SIZE;
        log_dump_read_nvinfo(totalBytesRead, dataBuffer + HEADER_SIZE, bytesToRead);
        ux_app_dump_log_send_packet(dataBuffer, sizeof(dataBuffer));
        totalBytesRead += bytesToRead;
    }else
    {
        user_timer_ctrl_stop((uint32_t)handle_msg_send_dump);
        log_dump_temporarily_enable(true);
        // totalBytesRead = 0;
        // if (bt_tws_is_connected() && (TWS_MASTER_ROLE == bt_get_tws_role()))
        // {
        //     app_ui_user_role_switch(false);
           
        // }
    }
}
#endif
/*********************************************************
HANDLE函数 app各业务
***************************************************************************/

void handle_defaut(iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling handle_defaut\n");
    // ... (your implementation)
}

void handle_get_protocol_version(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_PROTOCOL_VERSION_IOT_CTRL_EVENT\n");
    memcpy(receive_packet->payload, PROTOCOL_VERSION, sizeof(PROTOCOL_VERSION));
    receive_packet->length = sizeof(PROTOCOL_VERSION);
}

void handle_get_remote_configuration(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_REMOTE_CONFIGURATION_IOT_CTRL_EVENT\n");
    uint8_t config_tx_buff[IOT_APP_FRAME_LENGTH_MAX] ={0};
	IOT_REMOTE_CONFIGURATION_T cfgInfo;
	uint8_t itemLen = 0;
	uint8_t snStrLen = strlen(app_odm_facotry_get_sn());
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx(); //xqd
    IOT_PROTOCOL_DBG(1,"Handling snStrLen1:%d\n", snStrLen);
	
	if(snStrLen > 17) snStrLen = 17;
	
	memset(&cfgInfo,  0, sizeof(IOT_REMOTE_CONFIGURATION_T));
	config_tx_buff[0] = 4;
    if(rfcomm_handle&(1<<31))
    {
        config_tx_buff[0] = 6;
    }
	itemLen = 1;

	//left
	cfgInfo.cfgDevice = IOT_DEV_IS_LEFT_EAR;
	cfgInfo.cfgType = REMOTE_TYPE_SW_VERSION;
	memset(&cfgInfo.cfgValue,  0, sizeof(cfgInfo.cfgValue));
	memcpy(cfgInfo.cfgValue,  iot_app_get_sw_version(), strlen(iot_app_get_sw_version()));
	sprintf((char *)&config_tx_buff[itemLen],"%c,%c,%s\n",(cfgInfo.cfgDevice+'0'),(cfgInfo.cfgType+'0'),cfgInfo.cfgValue);
    itemLen = itemLen + 2 + 2 + strlen(cfgInfo.cfgValue) + 1;
	
	cfgInfo.cfgDevice = IOT_DEV_IS_LEFT_EAR;
	cfgInfo.cfgType = REMOTE_TYPE_SN;
	memset(&cfgInfo.cfgValue,  0, sizeof(cfgInfo.cfgValue));
	memcpy(cfgInfo.cfgValue,  app_odm_facotry_get_sn(), snStrLen);
	sprintf((char *)&config_tx_buff[itemLen],"%c,%c,%s\n",(cfgInfo.cfgDevice+'0'),(cfgInfo.cfgType+'0'),cfgInfo.cfgValue);
    itemLen = itemLen + 2 + 2 + strlen(cfgInfo.cfgValue) + 1;

    if(rfcomm_handle&(1<<31))
    {
        cfgInfo.cfgDevice = IOT_DEV_IS_LEFT_EAR;
        cfgInfo.cfgType = DEVE_BT_ADDR;
        sprintf((char *)&config_tx_buff[itemLen],"%c,%c,%02X%02X%02X%02X%02X%02X\n",(cfgInfo.cfgDevice+'0'),(cfgInfo.cfgType+'0'),
        p_ibrt_ctrl->local_addr.address[0],p_ibrt_ctrl->local_addr.address[1],p_ibrt_ctrl->local_addr.address[2],
        p_ibrt_ctrl->local_addr.address[3],p_ibrt_ctrl->local_addr.address[4],p_ibrt_ctrl->local_addr.address[5]);
        itemLen = itemLen + 2 + 2 + 12 + 1;
    }

	//right
	cfgInfo.cfgDevice = IOT_DEV_IS_RIGHT_EAR;
	cfgInfo.cfgType = REMOTE_TYPE_SW_VERSION;
	memset(&cfgInfo.cfgValue,  0, sizeof(cfgInfo.cfgValue));
	memcpy(cfgInfo.cfgValue,  iot_app_get_sw_version(), strlen(iot_app_get_sw_version()));
	sprintf((char *)&config_tx_buff[itemLen],"%c,%c,%s\n",(cfgInfo.cfgDevice+'0'),(cfgInfo.cfgType+'0'),cfgInfo.cfgValue);
    itemLen = itemLen + 2 + 2 + strlen(cfgInfo.cfgValue) + 1;

	cfgInfo.cfgDevice = IOT_DEV_IS_RIGHT_EAR;
	cfgInfo.cfgType = REMOTE_TYPE_SN;
	memset(&cfgInfo.cfgValue,  0, sizeof(cfgInfo.cfgValue));
	memcpy(cfgInfo.cfgValue,  app_odm_facotry_get_sn(), snStrLen);
	sprintf((char *)&config_tx_buff[itemLen],"%c,%c,%s\n",(cfgInfo.cfgDevice+'0'),(cfgInfo.cfgType+'0'),cfgInfo.cfgValue);
    itemLen = itemLen + 2 + 2 + strlen(cfgInfo.cfgValue) + 1;

    if(rfcomm_handle&(1<<31))
    {
        cfgInfo.cfgDevice = IOT_DEV_IS_LEFT_EAR;
        cfgInfo.cfgType = DEVE_BT_ADDR;
        sprintf((char *)&config_tx_buff[itemLen],"%c,%c,%02X%02X%02X%02X%02X%02X\n",(cfgInfo.cfgDevice+'0'),(cfgInfo.cfgType+'0'),
        p_ibrt_ctrl->local_addr.address[0],p_ibrt_ctrl->local_addr.address[1],p_ibrt_ctrl->local_addr.address[2],
        p_ibrt_ctrl->local_addr.address[3],p_ibrt_ctrl->local_addr.address[4],p_ibrt_ctrl->local_addr.address[5]);
        itemLen = itemLen + 2 + 2 + 12 + 1;
    }

	memcpy(receive_packet->payload, config_tx_buff, itemLen);
	receive_packet->length = itemLen;
	IOT_PROTOCOL_DBG(1,"\n%s\n", config_tx_buff + 1);
    IOT_PROTOCOL_DBG(1,"IOT_DEV_IS_LEFT_EAR ver snStrLen6:%d\n", itemLen);
}

void handle_get_remote_battery_level(uint32_t rfcomm_handle,iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_REMOTE_BATTERY_LEVEL_IOT_CTRL_EVENT\n");
    iot_app_contrl_device_battery_updata(receive_packet);
}

void handle_get_upgrade_capability(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_UPGRADE_CAPABILITY_IOT_CTRL_EVENT\n");
    // ... (your implementation)
}

void handle_get_device_status(uint32_t rfcomm_handle, iot_ctrl_packet_format *receive_packet)
{
	IOT_PROTOCOL_DBG(1,"Handling GET_DEVICE_STATUS_IOT_CTRL_EVENT\n");
    ibrt_mobile_info_t *p_mobile_info = app_ibrt_conn_get_mobile_info_ext(); //xqd
    uint8_t IsInBox = ux_get_ear_inbox_local_state(); 
    uint8_t IsPrInBox = ux_get_ear_inbox_peer_state(); 
    memset(receive_packet->payload, 0, sizeof(receive_packet->payload));
    receive_packet->length = 7;
    receive_packet->payload[0] = 0x03;
	HFCALL_MACHINE_ENUM hfcall_machine = bt_get_hfcall_machine();
	uint8_t call_stat = 0;
	if(hfcall_machine != HFCALL_MACHINE_CURRENT_IDLE && hfcall_machine != HFCALL_MACHINE_CURRENT_IDLE_ANOTHER_IDLE)
	{
		call_stat = 1;
	}
	IOT_PROTOCOL_DBG(1, "*get handle call is %d", call_stat);
   
    if(!ux_get_ear_side())
    {
        receive_packet->payload[1] = 0x02;
        receive_packet->payload[2] = IsInBox;
        receive_packet->payload[2] |= (ux_app_get_bes_status() << 5);
        if(!IsInBox)
        {
            if(ux_get_ear_wear_local_state()) //xqd
            {
                receive_packet->payload[2] |= (1 << 2);  //bit 2为仓外佩戴
            }else
            {
                receive_packet->payload[2] |= (1 << 1);  //bit 1为仓外未佩戴
            }
            
        }else
        {
            receive_packet->payload[5] |= (1 << 2);
            receive_packet->payload[6] |= 1;
        }

        receive_packet->payload[3] = 0x03;
        receive_packet->payload[4] = IsPrInBox;
        receive_packet->payload[4] |= (ux_app_get_bes_status() << 5);
        if(!IsPrInBox)
        {
            if(ux_get_ear_wear_peer_state())  //xqd
            {
                receive_packet->payload[4] |= (1 << 2);
            }else
            {
                receive_packet->payload[4] |= (1 << 1);
            }
            
        }else
        {
            receive_packet->payload[5] |= (1 << 2);
            receive_packet->payload[6] |= 1;
        }
#ifndef USER_STEREO_CFG
        if(bt_tws_is_connected())
        {
            if(TWS_MASTER_ROLE == bt_get_tws_role())
            {
                receive_packet->payload[2] |= (bt_is_hfp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7) | (bt_is_a2dp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7);
                receive_packet->payload[4] |= (bt_is_hfp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7) | (bt_is_a2dp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7);
            }else
            {
                receive_packet->payload[2] |= (bt_is_hfp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7) | (bt_is_a2dp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7);
                receive_packet->payload[4] |= (bt_is_hfp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7) | (bt_is_a2dp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7);
            }
        }else
#endif
        {
            receive_packet->payload[2] |= (bt_is_hfp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7) | (bt_is_a2dp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7);
		}
    }else
    {
        
        receive_packet->payload[3] = 0x02;
        receive_packet->payload[4] = IsInBox;
        receive_packet->payload[4] |= (ux_app_get_bes_status() << 5);
        if(!IsInBox)
        {
            if(ux_get_ear_wear_local_state())
            {
                receive_packet->payload[4] |= (1 << 2);
            }else
            {
                receive_packet->payload[4] |= (1 << 1);
            }
            
        }else
        {
            receive_packet->payload[5] |= (1 << 2);
            receive_packet->payload[6] |= 1;
        }
        
        receive_packet->payload[1] = 0x03;
        receive_packet->payload[2] = IsPrInBox;
        receive_packet->payload[2] |= (ux_app_get_bes_status() << 5);
        if(!IsPrInBox)
        {
            if(ux_get_ear_wear_peer_state())
            {
                receive_packet->payload[2] |= (1 << 2);
            }else
            {
                receive_packet->payload[2] |= (1 << 1);
            }
            
        }else
        {
            receive_packet->payload[5] |= (1 << 2);
            receive_packet->payload[6] |= 1;
        }
#ifndef USER_STEREO_CFG
        if(bt_tws_is_connected())
        {
            if(TWS_MASTER_ROLE == bt_get_tws_role())
            {
                receive_packet->payload[2] |= (bt_is_hfp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7) | (bt_is_a2dp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7);
                receive_packet->payload[4] |= (bt_is_hfp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7) | (bt_is_a2dp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7);
            }else
            {
                receive_packet->payload[2] |= (bt_is_hfp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7) | (bt_is_a2dp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7);
                receive_packet->payload[4] |= (bt_is_hfp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7) | (bt_is_a2dp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7);
            }
        }else
#endif
        {
            // receive_packet->payload[2] |= (uint8_t)app_tws_ibrt_mobile_link_connected((&p_mobile_info->mobile_addr)) << 7;
            receive_packet->payload[2] |= (bt_is_hfp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7) | (bt_is_a2dp_connected_byaddr((&p_mobile_info->mobile_addr)) << 7);
        }
    }

    struct BT_DEVICE_T* curr_device0 = bt_get_device_info(0);

    if(curr_device0->avrcp_playback_status == 0x01)
    {
        receive_packet->payload[2] |= 0x08;
        receive_packet->payload[4] |= 0x08;
    }else 
    {
        // bit3 0:pause 1:play
        receive_packet->payload[2] &= 0xf7;
        receive_packet->payload[4] &= 0xf7;
    }
   if(curr_device0->hf_audio_state == 0x01)
    {
       // bit4 0:pause 1:play
        receive_packet->payload[2] |= 0x10;
        receive_packet->payload[4] |= 0x10;
    }else
    {
        // bit4 0:pause 1:play
        receive_packet->payload[2] &= 0xef;
        receive_packet->payload[4] &= 0xef;
    } 

	//增加上报通话状态
 	receive_packet->payload[2] |= (call_stat << 4);
	receive_packet->payload[4] |= (call_stat << 4);
	IOT_PROTOCOL_DBG(1, "*get handle L is 0x%02x, R is 0x%02x\n", receive_packet->payload[2], receive_packet->payload[4]);

}

void handle_get_remote_extra_version_code(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_REMOTE_EXTRA_VERSION_CODE_IOT_CTRL_EVENT\n");
    // ... (your implementation)
}

void handle_get_remote_color_id(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_REMOTE_COLOR_ID_IOT_CTRL_EVENT\n");
    receive_packet->length = 1;
    receive_packet->payload[0] = commu_get_colour_handle();//xqd app_user_get_colour_handle();
}

void handle_get_supported_feature(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_SUPPORTED_FEATURE_IOT_CTRL_EVENT\n");
    // ... (your implementation)
    receive_packet->length = 3;
    receive_packet->payload[0] = 1;
    receive_packet->payload[0] |= 1<<1;
    receive_packet->payload[0] |= 1<<6;

    receive_packet->payload[1] = 1<<5;
    receive_packet->payload[1] |= 1<<6;

    receive_packet->payload[2] = 1<<1;
    receive_packet->payload[2] |= 1<<4;
    receive_packet->payload[2] |= 1<<7;
}

void handle_get_extra_feature_status(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"***ears Handling GET_EXTRA_FEATURE_STATUS_IOT_CTRL_EVENT\n");
    // ... (your implementation)
	receive_packet->length = 3;
	receive_packet->payload[0] = 0x01;
	receive_packet->payload[1] = 0x01;	
	receive_packet->payload[2] = app_user_nv_get_audio_cfg(APP_AUDIO_CHECK_EAR, NULL, 0);
	IOT_PROTOCOL_DBG(1, "***ears handle_get_extra_feature_status : 0x%02x\n", receive_packet->payload[2]);
}


void handle_get_key_configuration(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_KEY_CONFIGURATION_IOT_CTRL_EVENT\n");
    // ... (your implementation) //xqd key
    receive_packet->length = 33;
    receive_packet->payload[0] = 8;
	receive_packet->payload[1] = 3;	//右耳
	receive_packet->payload[2] = 0x1;	//功能建
	receive_packet->payload[3] = 0x02;	//双击
	receive_packet->payload[4] = nv_userdata_get_key_val(1, KEY_DOUBLECLICK_EVENT);

	receive_packet->payload[5] = 3;
	receive_packet->payload[6] = 0x1;	//功能建
	receive_packet->payload[7] = 0x03;	//三击
	receive_packet->payload[8] = nv_userdata_get_key_val(1, KEY_TRIPLECLICK_EVENT);

	receive_packet->payload[9] = 3;
	receive_packet->payload[10] = 0x1;	//功能建
	receive_packet->payload[11] = 0x07;	//长按
	receive_packet->payload[12] = nv_userdata_get_key_val(1, KEY_LONGPRESS_EVENT);

	receive_packet->payload[13] = 3;
	receive_packet->payload[14] = 0x1;	//功能建
	receive_packet->payload[15] = 0x09;	//单击后长按
	receive_packet->payload[16] = nv_userdata_get_key_val(1, KEY_EVENT_REPEAT_EVNET);

	receive_packet->payload[17] = 2;	//左耳
	receive_packet->payload[18] = 0x1;	//功能建
	receive_packet->payload[19] = 0x02;	//双击
	receive_packet->payload[20] = nv_userdata_get_key_val(0, KEY_DOUBLECLICK_EVENT);
	
	receive_packet->payload[21] = 2;
	receive_packet->payload[22] = 0x1;	//功能建
	receive_packet->payload[23] = 0x03;	//三击
	receive_packet->payload[24] = nv_userdata_get_key_val(0, KEY_TRIPLECLICK_EVENT);

	receive_packet->payload[25] = 2;
	receive_packet->payload[26] = 0x1;	//功能建
	receive_packet->payload[27] = 0x07;	//长按
	receive_packet->payload[28] = nv_userdata_get_key_val(0, KEY_LONGPRESS_EVENT);
	
	receive_packet->payload[29] = 2;
	receive_packet->payload[30] = 0x1;	//功能建
	receive_packet->payload[31] = 0x09;	//单击后长按
	receive_packet->payload[32] = nv_userdata_get_key_val(0, KEY_EVENT_REPEAT_EVNET);
/*
    receive_packet->payload[33] = 4;	//充电盒
	receive_packet->payload[34] = 0x1;	//功能建
	receive_packet->payload[35] = 0x01;	//单击
	receive_packet->payload[36] = 2;//nv_userdata_get_case_click();	//播放暂停

    receive_packet->payload[37] = 4;	//充电盒
	receive_packet->payload[38] = 0x1;	//功能建
	receive_packet->payload[39] = 0x02;	//双击
	receive_packet->payload[40] = 2;//nv_userdata_get_case_double();	//播放暂停
	
	receive_packet->payload[41] = 4;
	receive_packet->payload[42] = 0x1;	//功能建
	receive_packet->payload[43] = 0x03;	//三击
	receive_packet->payload[44] = 2;//nv_userdata_get_case_triple();	//播放暂停

	receive_packet->payload[45] = 4;
	receive_packet->payload[46] = 0x1;	//功能建
	receive_packet->payload[47] = 0x07;	//长按
	receive_packet->payload[48] = 2;//nv_userdata_get_case_longpress();	//播放暂停

	receive_packet->payload[49] = 4;
	receive_packet->payload[50] = 0x1;	//功能建
	receive_packet->payload[51] = 0x0A;	//旋转
	receive_packet->payload[52] = 2;//nv_userdata_get_case_rotary();	//播放暂停

	receive_packet->payload[53] = 4;
	receive_packet->payload[54] = 0x9;	//通话键
	receive_packet->payload[55] = 3;//WEARSDK_DOUBLE_CLICK;	//双击
	receive_packet->payload[56] = 2;//nv_userdata_get_case_call_double();	//通话双击

	receive_packet->payload[57] = 4;
	receive_packet->payload[58] = 0x9;	//通话键
	receive_packet->payload[59] = 3;//WEARSDK_TRIPLE_CLICK;	//三击
	receive_packet->payload[60] = 2;//nv_userdata_get_case_call_triple();	//通话三击
	*/
	for(uint8_t i = 4;i <= 32;i=i + 4)
	{
		IOT_PROTOCOL_DBG(1,"***key get [%d] = %d\n", i, receive_packet->payload[i]);
	}
}

void handle_get_device_name(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_DEVICE_NAME_IOT_CTRL_EVENT\n");
    // ... (your implementation)
}

void handle_get_device_model(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_DEVICE_MODEL_IOT_CTRL_EVENT\n");
	uint8_t model_id[3] ={};//{72 b1}
	model_id[1] = (PROJ_MODEL_ID >> 8);
    model_id[0] = (PROJ_MODEL_ID & 0xff);
    receive_packet->payload[0] = model_id[0];
    receive_packet->payload[1] = model_id[1];
    receive_packet->length = 2;
	IOT_PROTOCOL_DBG(1,"model_id[0]=%d,model_id[1]=%d\n",model_id[0],model_id[1]);
}

void handle_get_noise_reduction_configuration(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_NOISE_REDUCTION_CONFIGURATION_IOT_CTRL_EVENT\n");
    // ... (your implementation)
}

void handle_get_current_noise_reduction(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"*Handling GET_CURRENT_NOISE_REDUCTION_IOT_CTRL_EVENT\n"); 

	IOT_PROTOCOL_DBG(2,"[%s] app_noise:%d\n", __func__, audio_anc_get_mode_to_app());
    receive_packet->length = 6;
    receive_packet->payload[0] = 0x01;
    receive_packet->payload[1] = audio_anc_get_mode_to_app();
    receive_packet->payload[2] = 0x00;

    receive_packet->payload[3] = 0x02;
    receive_packet->payload[4] = app_user_nv_get_audio_cfg(APP_AUDIO_ANC_ON_LEVEL, NULL, 0);
    receive_packet->payload[5] = 0x00;
}

void handle_get_eq_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_EQ_MODE_IOT_CTRL_EVENT\n");
    // ... (your implementation)
    receive_packet->length = 1;
    receive_packet->payload[0] = 0;//xqd nv_userdata_get_eq_mode();
}

void handle_get_one_bring_two_enable(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1, "ott Handling GET_ONE_BRING_TWO_ENABLE_IOT_CTRL_EVENT connect_type:%d \n", nv_userdata_get_connect_type());
    iot_ctrl_packet_format packet = {0};
    receive_packet->length = 1;
    receive_packet->payload[0] = nv_userdata_get_connect_type();

    packet.command = (GET_ONE_BRING_TWO_ENABLE_IOT_CTRL_EVENT & 0x7fff);
    packet.length = 1;
    packet.payload[0] = nv_userdata_get_connect_type();//xqd  nv_userdata_get_connect_type();
    iot_ctrl_notification_commands(&packet);
	
}

void handle_get_paired_device_list(uint32_t rfcomm_handle, iot_ctrl_packet_format *receive_packet)
{
    uint8_t pkge_seq = receive_packet->payload[0];
    uint8_t connected = 0;
    uint8_t nameLen = 0;
    uint8_t mobile_record[8] = {0};
    bt_bdaddr_t *addr = NULL;
    ibrt_link_type_e link_type = NO_LINK_TYPE;
    btif_device_record_t record = {0};
    int paired_dev_count = bt_ibrt_nvrecord_get_mobile_record(); // mobile count
    int mobile_record_cnt = 0;
    char paired_device_name[32] = {0};
    char print_addr_str[18] = {0};
    struct BT_ADAPTER_DEVICE_T *curr_device = NULL;

    IOT_PROTOCOL_DBG(0, "ott GET_PAIRED_DEVICE_LIST_IOT_CTRL_EVENT paired_dev_count:%d rf_handle:%u\n", paired_dev_count, rfcomm_handle);

    for (int i = 0; i < 8; i++)
    {
        nv_record_enum_dev_records(i, &record);
        link_type = app_tws_ibrt_get_link_type_by_addr(&record.bdAddr);
        app_ui_get_remote_name(&record.bdAddr, paired_device_name, &nameLen);
        connected = bt_is_hfp_connected_byaddr(&record.bdAddr) || bt_is_a2dp_connected_byaddr(&record.bdAddr);

        if (pkge_seq == 0)
        {
            if (ux_app_printf_bt_addr(&record.bdAddr, print_addr_str, sizeof(print_addr_str)) == 0)
            {
                curr_device = bt_adapter_get_connected_device_byaddr(&record.bdAddr);
                if (curr_device != NULL)
                {
                    IOT_PROTOCOL_DBG(0, "ott dev[%d] link_type:%d connected:%d d[%d] hdl:%04x %s %s \n", i, link_type, connected, curr_device->device_id, curr_device->acl_conn_hdl, print_addr_str, paired_device_name);
                }
                else
                {
                    IOT_PROTOCOL_DBG(0, "ott dev[%d] link_type:%d connected:%d %s %s \n", i, link_type, connected, print_addr_str, paired_device_name);
                }
            }
        }

        if (MOBILE_LINK == link_type)
        {
            mobile_record[mobile_record_cnt] = i;
            mobile_record_cnt++;
        }

        if (mobile_record_cnt == paired_dev_count)
        {
            break;
        }
    }

    receive_packet->payload[0] = paired_dev_count; // 总包数
    receive_packet->payload[1] = pkge_seq;         // 当前包序号
    receive_packet->payload[2] = 1;                // 本包上报设备数量

    // 拿到每一包对应的设备信息
    nv_record_enum_dev_records(mobile_record[pkge_seq], &record);
    connected = bt_is_hfp_connected_byaddr((bt_bdaddr_t *)record.bdAddr.address) | bt_is_a2dp_connected_byaddr((bt_bdaddr_t *)record.bdAddr.address);
    receive_packet->payload[3] = connected;

    if (!(rfcomm_handle & (1 << 31)))
    {
        addr = app_spp_nt_get_curr_remote_bt_addr(); // SPP
    }
    else
    {
        addr = (bt_bdaddr_t *)ux_app_datapath_server_get_peer_resolved_address(); // BLE
    }

    if (addr)
    {
        app_ui_get_remote_name(addr, paired_device_name, &nameLen);
        if (ux_app_printf_bt_addr(addr, print_addr_str, sizeof(print_addr_str)) == 0)
        {
            IOT_PROTOCOL_DBG(0, "ott send_cmd_device %s %s \n", print_addr_str, paired_device_name); // 打印下发命令的设备
        }

        if (memcmp(addr->address, record.bdAddr.address, 6) == 0) // 发送命令的设备与当前包对应的设备地址一致
        {
            if (ux_app_printf_bt_addr(&record.bdAddr, print_addr_str, sizeof(print_addr_str)) == 0)
            {
                IOT_PROTOCOL_DBG(0, "ott cur_phone %s %s \n", print_addr_str, record.remote_dev_name); // 打印app列表显示的“当前设备”
            }
            receive_packet->payload[3] |= (1 << 4);
        }
    }

    app_ui_get_remote_name(&record.bdAddr, paired_device_name, &nameLen);
    if (ux_app_printf_bt_addr(&record.bdAddr, print_addr_str, sizeof(print_addr_str)) == 0)
    {
        IOT_PROTOCOL_DBG(0, "ott mobile_record_cnt:%d pkge_seq:%d connected:%d %s %s \n", mobile_record_cnt, pkge_seq, connected, print_addr_str, paired_device_name); // 打印每一包的设备信息
    }

    memcpy(receive_packet->payload + 4, record.bdAddr.address, 6);
    receive_packet->payload[10] = strlen((char *)paired_device_name);
    memcpy(receive_packet->payload + 11, paired_device_name, receive_packet->payload[10]);
    receive_packet->length = 11 + receive_packet->payload[10];
}

void handle_get_hires_codec_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
#ifdef A2DP_LDAC_ON
		IOT_PROTOCOL_DBG(1,"Handling GET_HIRES_CODEC_EVENT\n");
		receive_packet->length = 1;
		uint8_t tmp = app_user_nv_get_audio_cfg(APP_AUDIO_HIRSE, NULL, 0);
		receive_packet->payload[0] = tmp;
		IOT_PROTOCOL_DBG(1,"***hires get modec is %d\n", receive_packet->payload[0]);
#else
        receive_packet->length = 1;
        receive_packet->payload[0] = 0;
#endif

}

void handle_get_lag_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_LAG_MODE_IOT_CTRL_EVENT\n");
    receive_packet->length = 1;
    receive_packet->payload[0] = latency_mode;
	IOT_PROTOCOL_DBG(1,"***lag get delay app_mode is %d\n", receive_packet->payload[0]);
}

void handle_get_fw_version(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_FW_VERSION_IOT_CTRL_EVENT\n");
    uint8_t fw_rev_0, fw_rev_1, fw_rev_2, fw_rev_3;
    bt_get_system_info(&fw_rev_0, &fw_rev_1, &fw_rev_2, &fw_rev_3);
	memset(local_version, 0, sizeof(local_version));
    sprintf((char*)local_version, "%d.%d.%d.%d", fw_rev_0, fw_rev_1, fw_rev_2, fw_rev_3);
	IOT_PROTOCOL_DBG(1,"*version fw_rev[0~3]: %d %d %d %d\n",
		fw_rev_0, fw_rev_1, fw_rev_2, fw_rev_3);
#ifndef USER_STEREO_CFG
	uint8_t fw_flag = 0; // 0 local  1 peer
	uint8_t ver_length = strlen((char *)local_version);
	IOT_PROTOCOL_DBG(1,"*version local ver_length is %d, [%s]\n",ver_length, local_version);
	if(bt_tws_is_connected()) //tws连接下同步比对版本信息后再发送给app
	{
		if(TWS_MASTER_ROLE == bt_get_tws_role())
		{
			if(!version_sync) //没有同步，使用local
			{
				fw_flag = 0;
			}else   //已经同步，比对信息
			{	
				for(int i = 0; i < ver_length; i++)
				{
					if(peer_version[i] < local_version[i])
					{
						fw_flag = 1;
						break;
					}else if(peer_version[i] > local_version[i])
					{
						fw_flag = 0;
						break;
					}
				}
			}
			
			if(fw_flag)
			{
				receive_packet->length = peer_length;
				IOT_PROTOCOL_DBG(1,"*version choose peer.\n");	
				memcpy(&receive_packet->payload[0], peer_version, peer_length);
				IOT_PROTOCOL_DBG(1,"*version send to app is [%s]\n",
				peer_version);
			}else
			{
				receive_packet->length = ver_length;
				IOT_PROTOCOL_DBG(1,"*version choose local.\n");
				memcpy(&receive_packet->payload[0], local_version, ver_length);
				IOT_PROTOCOL_DBG(1,"*version send to app is [%s]\n",
				local_version);
			}
		}
		
	}else //单耳佩戴直接发送给app
#endif
	{
		receive_packet->length = ver_length;
		memcpy(&receive_packet->payload[0], local_version, ver_length);
		IOT_PROTOCOL_DBG(1,"*version send to app is [%s]\n",
			local_version);
	}
}

void handle_get_adaptive_eq_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_ADAPTIVE_EQ_MODE_IOT_CTRL_EVENT\n");
    // ... (your implementation)
}

void handle_get_custom_eq_value(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_CUSTOM_EQ_VALUE_IOT_CTRL_EVENT\n");
    app_user_nv_get_audio_cfg(APP_AUDIO_CUSTOM_EQ, &receive_packet->payload[0], sizeof(APP_IIR_CFG_CUSTOM_T));
    receive_packet->length = sizeof(APP_IIR_CFG_CUSTOM_T);
}

void handle_get_dynamic_bass_boost_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_DYNAMIC_BASS_BOOST_MODE_IOT_CTRL_EVENT\n");
    receive_packet->length = 2;
    receive_packet->payload[0] = app_user_nv_get_audio_cfg(APP_AUDIO_DYNAMIC_ONOFF, NULL, 0);
    receive_packet->payload[1] = app_user_nv_get_audio_cfg(APP_AUDIO_DYNAMIC_LEVEL, NULL, 0);
    IOT_PROTOCOL_DBG(1,"dynamic onoff:0x%x, level:0x%x\n", receive_packet->payload[0], receive_packet->payload[1]);
}

void handle_get_virtual_surround_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_VIRTUAL_SURROUND_MODE_IOT_CTRL_EVENT\n");
    // ... (your implementation)
    receive_packet->length = 1;
    receive_packet->payload[0] = app_user_nv_get_audio_cfg(APP_AUDIO_VIRTUAL, NULL, 0);
	IOT_PROTOCOL_DBG(1,"***vs get virtual surround is %d\n", receive_packet->payload[0]);
}

void handle_get_dirac_opteo_eq_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GET_DIRAC_OPTEO_EQ_MODE_IOT_CTRL_EVENT\n");
    receive_packet->length = 1;
    receive_packet->payload[0] = app_user_nv_get_audio_cfg(APP_AUDIO_EQ, NULL, 0);
#ifdef DIRAC_AUDIO_ENABLE
    ux_tone_set_dirac_onoff();
#endif
}

void handle_battery_changed_event(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling BATTERY_CHANGED_EVENT_IOT_CTRL_EVENT\n");
    // ... (your implementation)
}

void handle_device_status_changed_event(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling DEVICE_STATUS_CHANGED_EVENT_IOT_CTRL_EVENT\n");
    // ... (your implementation)
}

void handle_noise_reduction_level_changed_event(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling NOISE_REDUCTION_LEVEL_CHANGED_EVENT_IOT_CTRL_EVENT\n");
    // ... (your implementation)
}

void handle_compactness_detection_event(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling COMPACTNESS_DETECTION_EVENT_IOT_CTRL_EVENT\n");
    // ... (your implementation)
}

void handle_game_mode_changed_event(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling GAME_MODE_CHANGED_EVENT_IOT_CTRL_EVENT\n");
    // ... (your implementation)
}

void handle_working_status_change_even(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling WORKING_STATUS_CHANGE_EVEN_IOT_CTRL_EVENT\n");
    // ... (your implementation)
}

void handle_tws_connected_status_change_even(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling TWS_CONNECTED_STATUS_CHANGE_EVEN_IOT_CTRL_EVENT\n");
    // ... (your implementation)
    receive_packet->length = 1;
    receive_packet->command = TWS_CONNECTED_STATUS_CHANGE_EVEN_IOT_CTRL_EVENT;
    if(bt_tws_is_connected())
    {
        receive_packet->payload[0] = 0x01;
    }else
    {
        receive_packet->payload[0] = 0x00;
    }
}


void handle_set_protocol_activated(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling SET_PROTOCOL_ACTIVATED_IOT_CTRL_EVENT\n");
    // ... (your implementation)
}

void handle_set_where_am_i(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling SET_WHERE_AM_I_IOT_CTRL_EVENT\n");
#ifdef MASS_DATA_DOT_ENABLED
    if(receive_packet->payload[1] == 1)
    {
    	mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_APP, EVENT_INFO2_FIND_ME, EVENT_INFO3_FINDME_TURN_ON);
    }
#endif
	handle_msg_sound_where(receive_packet->payload, sizeof(receive_packet->payload));
}

void handle_set_key_configuration(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling SET_KEY_CONFIGURATION_IOT_CTRL_EVENT\n");
	DUMP8("%02x ", receive_packet->payload, receive_packet->length);
	//xqd
	
	for (uint8_t i = 0; i < receive_packet->payload[0] ; i++)
	{
	    if (receive_packet->payload[1 + 4*i] == 3)	//右耳
	    {
			if (receive_packet->payload[3 + 4*i] == WEARSDK_DOUBLE_CLICK)
			{
				IOT_PROTOCOL_DBG(1,"Handling WEARSDK_DOUBLE_CLICK %d\n", receive_packet->payload[4 + 4*i]);
				user_key_set_click_mode(RIGHT_KEY, KEY_DOUBLECLICK_EVENT, receive_packet->payload[4 + 4*i]);
			}
			else if (receive_packet->payload[3 + 4*i] == WEARSDK_TRIPLE_CLICK)
			{
				IOT_PROTOCOL_DBG(1,"Handling WEARSDK_TRIPLE_CLICK %d\n", receive_packet->payload[4 + 4*i]);
				user_key_set_click_mode(RIGHT_KEY, KEY_TRIPLECLICK_EVENT, receive_packet->payload[4 + 4*i]);
			}
			else if (receive_packet->payload[3 + 4*i] == WEARSDK_LONGPRESS)
			{
				IOT_PROTOCOL_DBG(1,"Handling WEARSDK_LONGPRESS %d\n", receive_packet->payload[4 + 4*i]);
				user_key_set_long_mode(RIGHT_KEY, KEY_LONGPRESS_EVENT, receive_packet->payload[4 + 4*i]);
                audio_anc_set_anc_key_type(receive_packet->payload[4 + 4*i]);
				ux_app_set_anc_mass_data(receive_packet->payload[4 + 4*i]);
			}
			else if (receive_packet->payload[3 + 4*i] == WEARSDK_CLICK_AND_PRESS)
			{
				IOT_PROTOCOL_DBG(1,"Handling WEARSDK_CLICK_AND_PRESS %d\n", receive_packet->payload[4 + 4*i]);
				user_key_set_special_mode(RIGHT_KEY, KEY_EVENT_REPEAT_EVNET, receive_packet->payload[4 + 4*i]);
			}
		}
		else if (receive_packet->payload[1 + 4*i] == 2)	//左耳
		{
			if (receive_packet->payload[3 + 4*i] == WEARSDK_DOUBLE_CLICK)
			{
				IOT_PROTOCOL_DBG(1,"Handling left WEARSDK_DOUBLE_CLICK %d\n", receive_packet->payload[4 + 4*i]);
				user_key_set_click_mode(LEFT_KEY, KEY_DOUBLECLICK_EVENT, receive_packet->payload[4 + 4*i]);
			}
			else if (receive_packet->payload[3 + 4*i] == WEARSDK_TRIPLE_CLICK)
			{
				IOT_PROTOCOL_DBG(1,"Handling left WEARSDK_TRIPLE_CLICK %d\n", receive_packet->payload[4 + 4*i]);
				user_key_set_click_mode(LEFT_KEY, KEY_TRIPLECLICK_EVENT, receive_packet->payload[4 + 4*i]);
			}
			else if (receive_packet->payload[3 + 4*i] == WEARSDK_LONGPRESS)
			{
				IOT_PROTOCOL_DBG(1,"Handling left WEARSDK_LONGPRESS %d\n", receive_packet->payload[4 + 4*i]);
				user_key_set_long_mode(LEFT_KEY, KEY_LONGPRESS_EVENT, receive_packet->payload[4 + 4*i]);
                audio_anc_set_anc_key_type(receive_packet->payload[4 + 4*i]);
				ux_app_set_anc_mass_data(receive_packet->payload[4 + 4*i]);
			}
			else if (receive_packet->payload[3 + 4*i] == WEARSDK_CLICK_AND_PRESS)
			{
				IOT_PROTOCOL_DBG(1,"Handling left WEARSDK_CLICK_AND_PRESS %d\n", receive_packet->payload[4 + 4*i]);
				user_key_set_special_mode(LEFT_KEY, KEY_EVENT_REPEAT_EVNET, receive_packet->payload[4 + 4*i]);
			}
		}
        /*else if (receive_packet->payload[1 + 4*i] == 4)	//充电盒
		{
			if (receive_packet->payload[2 + 4*i] == KEY_FUNCTION)
			{
	            if (receive_packet->payload[3 + 4*i] == WEARSDK_CLICK)
				{
					IOT_PROTOCOL_DBG(1,"Handling case WEARSDK_CLICK\n");
					nv_userdata_set_case_click(receive_packet->payload[4 + 4*i]);
					//user_key_set_case_click(receive_packet->payload[4 + 4*i]);
				}else if (receive_packet->payload[3 + 4*i] == WEARSDK_DOUBLE_CLICK)
				{
					IOT_PROTOCOL_DBG(1,"Handling case WEARSDK_DOUBLE_CLICK\n");
					nv_userdata_set_case_double(receive_packet->payload[4 + 4*i]);
					//user_key_set_case_double(receive_packet->payload[4 + 4*i]);
				}
				else if (receive_packet->payload[3 + 4*i] == WEARSDK_TRIPLE_CLICK)
				{
					IOT_PROTOCOL_DBG(1,"Handling case WEARSDK_TRIPLE_CLICK\n");
					nv_userdata_set_case_triple(receive_packet->payload[4 + 4*i]);
	                //user_key_set_case_triple(receive_packet->payload[4 + 4*i]);
				}
				else if (receive_packet->payload[3 + 4*i] == WEARSDK_LONGPRESS)
				{
					IOT_PROTOCOL_DBG(1,"Handling case WEARSDK_LONGPRESS\n");
					nv_userdata_set_case_longpress(receive_packet->payload[4 + 4*i]);
	                nv_userdata_set_anc_switch_list(receive_packet->payload[4 + 4*i]);
				}
				else if (receive_packet->payload[3 + 4*i] == WEARSDK_CLICK_AND_PRESS)
				{
					IOT_PROTOCOL_DBG(1,"Handling case WEARSDK_CLICK_AND_PRESS\n");
					nv_userdata_set_case_click_and_press(receive_packet->payload[4 + 4*i]);
	                //user_key_set_case_click_and_press(receive_packet->payload[4 + 4*i]);
				}
	            else if (receive_packet->payload[3 + 4*i] == WEARSDK_ROTAY)
				{
					IOT_PROTOCOL_DBG(1,"Handling case WEARSDK_ROTAY\n");
					nv_userdata_set_case_rotary(receive_packet->payload[4 + 4*i]);
	                //user_key_set_case_rotary(receive_packet->payload[4 + 4*i]);
				}
			}
			else if (receive_packet->payload[2 + 4*i] == KEY_CALL)	//通话自定义键
			{
				if (receive_packet->payload[3 + 4*i] == WEARSDK_DOUBLE_CLICK)
				{
					IOT_PROTOCOL_DBG(1,"Handling case call WEARSDK_DOUBLE_CLICK\n");
					nv_userdata_set_case_call_double(receive_packet->payload[4 + 4*i]);
				}else if (receive_packet->payload[3 + 4*i] == WEARSDK_TRIPLE_CLICK)
				{
					IOT_PROTOCOL_DBG(1,"Handling case call WEARSDK_TRIPLE_CLICK\n");
					nv_userdata_set_case_call_triple(receive_packet->payload[4 + 4*i]);
				}
			}
		}*/
	}
	//app要求：set key流程里，主动get上报只发给另一个手机app
	iot_ctrl_packet_format packet_get = {0};
	packet_get.command = (GET_KEY_CONFIGURATION_IOT_CTRL_EVENT & 0x7fff);
	packet_get.sof = PACKET_SOF;
	packet_get.control = 0x0120;
	packet_get.fsn = 0x00;
	handle_get_key_configuration(rfcomm_handle, &packet_get);
	if(!(rfcomm_handle&(1<<31))) //0 spp  1 ble
	{ //当前为spp， 另一台为spp/ble gatt
		IOT_PROTOCOL_DBG(1, "*key rfcomm is spp, rfcomm_handle = %d\n", rfcomm_handle);
		uint8_t channel_local = app_spp_nt_get_channel(rfcomm_handle);
		uint8_t channel_peer = (channel_local == 0 ?  1 : 0);
		uint32_t rfcomm_peer = app_spp_nt_get_rfcomm_handle(channel_peer);
		IOT_PROTOCOL_DBG(1,"*key channel_local=%d,channel_peer=%d,rfcomm=%d,rfcomm_peer=%d,cur_ble=%d\n",
		channel_local, channel_peer, rfcomm_handle, rfcomm_peer, cur_ble_condix);
		if(rfcomm_peer)
		{
			IOT_PROTOCOL_DBG(1, "*key send spp to app\n");	
			iot_ctrl_send_data(&packet_get, app_nt_spp_send_data, rfcomm_peer);
		}else
		{
			IOT_PROTOCOL_DBG(1, "*key send ble to app\n");
			iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, app_gatt_condix[0]);
			iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, app_gatt_condix[1]);
		   	iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, app_ble_condix[0]);
			iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, app_ble_condix[1]);
		}
	}else
	{ //当前为ble, 另一台为spp/ble gatt
		IOT_PROTOCOL_DBG(1, "*key rfcomm is ios, rfcomm_handle = %d\n", rfcomm_handle);
		if(app_nt_channel_is_connected(0) || app_nt_channel_is_connected(1))
		{
			IOT_PROTOCOL_DBG(1, "*key send spp to app\n");	
			iot_ctrl_send_data(&packet_get, app_nt_spp_send_data, app_spp_nt_get_rfcomm_handle(0));
			iot_ctrl_send_data(&packet_get, app_nt_spp_send_data, app_spp_nt_get_rfcomm_handle(1));
		}else
		{
			IOT_PROTOCOL_DBG(1, "*key send ble to app\n");
			if(cur_ble_condix == app_gatt_condix[0]) 
			{
				iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, app_gatt_condix[1]);
				iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, app_ble_condix[0]);
				iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, app_ble_condix[1]);	
			}else if(cur_ble_condix == app_gatt_condix[1])
			{
				iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, app_gatt_condix[0]);
				iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, app_ble_condix[0]);
				iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, app_ble_condix[1]);
			}else if(cur_ble_condix == app_ble_condix[0])
			{
				iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, app_gatt_condix[0]);
				iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, app_gatt_condix[1]);
				iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, app_ble_condix[1]);
			}else if(cur_ble_condix == app_ble_condix[1])
			{
				iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, app_gatt_condix[0]);
				iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, app_gatt_condix[1]);
				iot_ctrl_send_data(&packet_get, iot_app_ble_send_data, app_ble_condix[0]);
			}
		}
	}
    receive_packet->length = 0;	
	
}


void handle_set_extra_feature_enable_disable(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"***ears Handling SET_EXTRA_FEATURE_ENABLE_DISABLE_IOT_CTRL_EVENT %d %d\n",
	receive_packet->payload[1], receive_packet->payload[2]);
    // ... (your implementation)
	if (0x1 == receive_packet->payload[1]) {   //0x1 == 入耳检测
        audio_anc_check_ear_process(receive_packet->payload[2]);
		app_user_nv_set_audio_cfg(APP_AUDIO_CHECK_EAR, &receive_packet->payload[2], 1);
		IOT_PROTOCOL_DBG(1,"***ears check_in_out = %02x\n", receive_packet->payload[2]);

		//及时更新上报给app
		iot_ctrl_packet_format packet = {0};
		packet.command = (GET_EXTRA_FEATURE_STATUS_IOT_CTRL_EVENT & 0x7fff);
		packet.length = 3;
		packet.payload[0] = 0x01;
		packet.payload[1] = 0x01;	
		packet.payload[2] = receive_packet->payload[2];
		iot_ctrl_notification_commands(&packet);
		IOT_PROTOCOL_DBG(1,"***ears send to app stat = %02x\n", packet.payload[2]);
	}
}

void handle_set_eq_id(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling SET_EQ_ID_IOT_CTRL_EVENT\n");
    // ... (your implementation)
}

void handle_set_device_name(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling SET_DEVICE_NAME_IOT_CTRL_EVENT\n");
    // ... (your implementation)
}

void handle_set_current_noise_reduction(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling SET_CURRENT_NOISE_REDUCTION_IOT_CTRL_EVENT:%02x %02x %02x\n",
	receive_packet->payload[0], receive_packet->payload[1],receive_packet->payload[2]);
    iot_app_noise_type_t app_noise = (iot_app_noise_type_t)receive_packet->payload[1];

    audio_anc_app_set_process(app_noise);
    receive_packet->payload[0] = 0x00;  //0x00 成功 0x01失败
    receive_packet->length = 1;
#ifdef MASS_DATA_DOT_ENABLED
    if(app_noise == IOT_APP_NOISE_STRONG)
    {
        mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_APP,EVENT_INFO2_ANC_SWITCH,EVENT_INFO3_ANC_MODE1);
    }
	if(app_noise == IOT_APP_NOISE_NORMAL)
    {
        mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_APP,EVENT_INFO2_ANC_SWITCH,EVENT_INFO3_ANC_MODE3);
    }
	if(app_noise == IOT_APP_NOISE_WEAK)
    {
        mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_APP,EVENT_INFO2_ANC_SWITCH,EVENT_INFO3_ANC_MODE4);
    }
	if(app_noise == IOT_APP_NOISE_ADAPT)
    {
        mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_APP,EVENT_INFO2_ANC_SWITCH,EVENT_INFO3_ANC_MODE5);
    }
	if(app_noise == IOT_APP_NOISE_OFF)
    {
        mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_APP,EVENT_INFO2_ANC_SWITCH,EVENT_INFO3_NO_ANC_MODE);
    }
	if(app_noise == IOT_APP_NOISE_THROUGH)
    {
        mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_APP,EVENT_INFO2_ANC_SWITCH,EVENT_INFO3_ANC_TURN_OFF);
    }
#endif
	
}


void handle_set_eq_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling SET_EQ_MODE_IOT_CTRL_EVENT\n");
    // ... (your implementation)
    //xqd nv_userdata_set_eq_mode(receive_packet->payload[0]);
    receive_packet->payload[0] = 0x01;
}

void handle_set_ear_leak_detect(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"*check ear SET_EAR_LEAK_DETECT_IOT_CTRL_EVENT,command is 0x%02x\n", receive_packet->payload[0]);
	receive_packet->length = 1;
	uint8_t flag = adapter_audio_app_get_detect_flag(); //xqd	
	IOT_PROTOCOL_DBG(1,"***check ear rfcomm_handle = %d, running_rfcomm = %d\n", rfcomm_handle, running_rfcomm);
	if(receive_packet->payload[0] == 0x01) 
	{ 
        IOT_PROTOCOL_DBG(1,"***check ear ready start\n");
        if(flag == 0)
        {
            IOT_PROTOCOL_DBG(1,"***check ear is still doing...\n");
            receive_packet->payload[0] = 0x01;
        }else
        {
            check_quit = 0;
            check_tws_quit = 0;
            play_cnt = 0;
			clean_cnt = 0;
			adapter_audio_app_set_detect_flag(0);
			running_rfcomm = rfcomm_handle;
            receive_packet->payload[0] = 0x00;
            IOT_PROTOCOL_DBG(1,"***check ear open #1\n");
            IOT_PROTOCOL_DBG(1,"***check ear is_on_ear_local = %d,is_on_ear_peer = %d\n", 
				ux_get_ear_wear_local_state(), ux_get_ear_wear_peer_state());
            if(ux_get_ear_wear_local_state() != 1 || ux_get_ear_wear_peer_state() != 1)
			{
				IOT_PROTOCOL_DBG(1,"***check ear : not wear on, quit play...\n");
				iot_ctrl_packet_format packet;
				packet.command = EAR_LEAK_DETECT_RESULT_EVENT_IOT_CTRL_EVENT;
				iot_app_contrl_send_quit_check_ear(&packet, 2);		 
				iot_ctrl_notification_commands(&packet);
				return;
			}
            audio_anc_close_anc_for_app(false);
			set_check_ear_cancel_key(1);
			if (TWS_MASTER_ROLE == bt_get_tws_role())
            {
                IOT_PROTOCOL_DBG(1,"***check ear play audio\n");
				ux_tone_play_leak_detect();
            }
#ifdef MASS_DATA_DOT_ENABLED
			mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_CUSTOM_LEAK, EVENT_INFO2_CUSTOM_LEAK_START, 0);
#endif
			user_timer_ctrl_stop((uint32_t)handle_msg_clean_key);
			user_timer_ctrl_start((uint32_t)9000, (uint32_t)handle_msg_clean_key, 0, 0, 0);
			user_timer_ctrl_start((uint32_t)50, (uint32_t)handle_msg_check_ear, (uint32_t)receive_packet, (uint32_t)sizeof(receive_packet), 0);
        }
	}
	else
	{
		if(flag == 0 && running_rfcomm != rfcomm_handle)
		{
			IOT_PROTOCOL_DBG(1,"***check ear running, now rfcomm is another, cannot quit!\n");
		}else
		{
			if(adapter_audio_app_get_detect_flag() != 1)
			{
				IOT_PROTOCOL_DBG(1,"***check ear close #1\n");
				adapter_audio_leak_detect_close();
			}
			adapter_audio_app_stop_both_prompt_playing();
			receive_packet->payload[0] = 0x00;
			check_quit = 1;
			set_check_ear_cancel_key(0);
			IOT_PROTOCOL_DBG(1,"***check ear stop\n");
		}
#ifdef MASS_DATA_DOT_ENABLED
			mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_CUSTOM_LEAK, EVENT_INFO2_CUSTOM_LEAK_FAILE, 0);
#endif
	}
	
}

void handle_set_one_bring_two_enable(uint32_t rfcomm_handle, iot_ctrl_packet_format *receive_packet)
{
    IOT_PROTOCOL_DBG(0, "ott Handling SET_ONE_BRING_TWO_ENABLE_IOT_CTRL_EVENT rf:%u set_mode:%d nv_mode:%d \n", rfcomm_handle, receive_packet->payload[0], nv_userdata_get_connect_type());
    IOT_PROTOCOL_DBG(0, "ott before set is_multipoint:%d \n", app_ui_support_multipoint());

    bool last_mode = app_ui_support_multipoint();

    if (receive_packet->payload[0] != last_mode)
    {
#ifdef PROVISIONAL_SYSFREQ_BOOST
        audio_freq_frequency_run_timer_start(HOLDFREQ_208M, 10);
#endif
        bt_bdaddr_t *addr = NULL;
        if (!(rfcomm_handle & (1 << 31)))
        {
            addr = app_spp_nt_get_curr_remote_bt_addr(); // spp
        }
        else
        {
            addr = (bt_bdaddr_t *)ux_app_datapath_server_get_peer_resolved_address(); // ble
        }

        if (addr)
        {
            IOT_PROTOCOL_DBG(0, "ott set_mode:%d nv_mode:%d rf_handle:%d send_cmd_addr:%02x:%02x:%02x:%02x:%02x:%02x need_remain \n", receive_packet->payload[0], nv_userdata_get_connect_type(), rfcomm_handle, addr->address[0], addr->address[1], addr->address[2], addr->address[3], addr->address[4], addr->address[5]);
        }

        if (TWS_SLAVE_ROLE == bt_get_tws_role())
        {
            IOT_PROTOCOL_DBG(0, "ott slave not change mode \n");
        }
        else if (TWS_MASTER_ROLE == bt_get_tws_role() || TWS_UNKNOW_ROLE == bt_get_tws_role())
        {
            IOT_PROTOCOL_DBG(0, "ott master/unkown change mode \n");
            if (app_ui_change_mode_ext(1, receive_packet->payload[0], addr))
            {
#ifdef MASS_DATA_DOT_ENABLED
                if (receive_packet->payload[0])
                {
                    mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_APP, EVENT_INFO2_ONE_BRING_TWO, EVENT_INFO3_ONE_BRING_TWO_TURN_ON);
                }
                else
                {
                    mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_APP, EVENT_INFO2_ONE_BRING_TWO, EVENT_INFO3_ONE_BRING_TWO_TURN_OFF);
                }
#endif
                receive_packet->payload[0] = 0x00; // swtich success
                receive_packet->length = 1;
            }
            else
            {
                IOT_PROTOCOL_DBG(0, "ott change mode fail \n");
                receive_packet->payload[0] = 0x02; // switch failed
                receive_packet->length = 1;
                return;
            }
        }

        if (last_mode != app_ui_support_multipoint()) // swtich success
        {
            nv_userdata_set_connect_type(app_ui_support_multipoint());
            ux_user_sync_tws_data(); // slave maybe not recv this cmd, so to need sync again
        }
#ifndef PRODUCT_PM136
        if (nv_userdata_get_connect_type() == false && app_bt_count_mobile_link() == 1 && bt_is_in_pairing_mode() == true && bt_get_tws_role() != TWS_SLAVE_ROLE)
        {
            IOT_PROTOCOL_DBG(1, "ott bt_exit_pairing_mode\n");
            bt_exit_pairing_mode();
        }
#endif
    }

    IOT_PROTOCOL_DBG(0, "ott after set is_multipoint:%d \n", app_ui_support_multipoint());
    if (receive_packet->payload[0] == 0) // print all device info if not multipoint
    {
        ux_app_printf_all_device_info();
    }
}

static void ux_app_device_connect_enable_set(bool flag)
{
    app_ui_config_t* config = app_ui_get_config();
    IOT_PROTOCOL_DBG(2,"ott ux_app_device_connect_enable_set: disallow[%d]--->[%d]\n", config->disallow_reconnect_in_streaming_state, flag);
    config->disallow_reconnect_in_streaming_state = flag;
}

#ifndef APP_DEVIEC_CONNECT_TIMEOUT_MS
#define APP_DEVIEC_CONNECT_TIMEOUT_MS (10000)
#endif
static void ux_app_device_connect_enable_set_timer_handle(void const *param);
osTimerDef(APP_DEVIEC_CONNECT_ENABLE_SET, ux_app_device_connect_enable_set_timer_handle);
static osTimerId app_device_connect_enable_set_timer = NULL;

static void ux_app_device_connect_enable_set_timer_start(void)
{
    if(app_device_connect_enable_set_timer == NULL)
    {
        app_device_connect_enable_set_timer = osTimerCreate(osTimer(APP_DEVIEC_CONNECT_ENABLE_SET), osTimerOnce, NULL);
        if(app_device_connect_enable_set_timer != NULL)
        {
            osTimerStop(app_device_connect_enable_set_timer);
            osTimerStart(app_device_connect_enable_set_timer, APP_DEVIEC_CONNECT_TIMEOUT_MS);
        }
    }
}

static void ux_app_device_connect_enable_set_timer_handle(void const *param)
{
    ux_app_device_connect_enable_set(true);
}

void handle_set_device_connect(uint32_t rfcomm_handle, iot_ctrl_packet_format *receive_packet)
{
    IOT_PROTOCOL_DBG(1, "ott Handling SET_DEVICE_CONNECT_IOT_CTRL_EVENT\n");
#ifdef PROVISIONAL_SYSFREQ_BOOST
    audio_freq_frequency_run_timer_start(HOLDFREQ_208M, 15);
#endif

    char device_name[32] = {0};
    char print_addr_str[18] = {0};
    bt_bdaddr_t *addr = NULL;
    uint8_t nameLen = 0;
    addr = (bt_bdaddr_t *)(receive_packet->payload + 1); // 需要连接断开的地址
    app_ui_get_remote_name(addr, device_name, &nameLen);

    if (ux_app_printf_bt_addr(addr, print_addr_str, sizeof(print_addr_str)) == 0)
    {
        IOT_PROTOCOL_DBG(0, "ott need to connect or disc:%s %s \n", device_name, print_addr_str);
    }

    if (receive_packet->payload[0])
    {
        ux_app_device_connect_enable_set(false);
        IOT_PROTOCOL_DBG(0, "ott allow connect \n");
        ux_app_device_connect_enable_set_timer_start();
        app_ibrt_if_choice_mobile_connect(addr, 3);
    }
    else
    {
        IOT_PROTOCOL_DBG(0, "ott set to disconnect \n");
        app_ibrt_if_disconnet_moblie_device(addr);
    }
    receive_packet->length = 0;
}

void ux_app_send_device_handle(const bt_bdaddr_t *addr)
{
	//IOT_PROTOCOL_DBG(1,"ott ux_app_send_device_handle\n");
	if(app_nt_server_is_connected() || ble_conneted)
	{
		handle_msg_detect_connet(addr, sizeof(addr));
	}
	
}

void handle_set_hires_codec_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet){
#ifdef A2DP_LDAC_ON
#ifdef PROVISIONAL_SYSFREQ_BOOST
    audio_freq_frequency_run_timer_start(HOLDFREQ_208M, 15);
#endif
	hires_codec_mode = app_user_nv_get_audio_cfg(APP_AUDIO_HIRSE, NULL, 0);
	IOT_PROTOCOL_DBG(1,"***hires nv_userdata_get_hires_codec_mode is %d\n", hires_codec_mode);
	if( hires_codec_mode != receive_packet->payload[0] )
	{
        ear_reboot_flag = true;
        adapter_audio_ldac_mute();
        if (adapter_audio_anc_work_status()) {
            audio_anc_close_anc_for_app(false);
        }
		hires_codec_mode = receive_packet->payload[0];
		#ifdef MASS_DATA_DOT_ENABLED
		if(0 == hires_codec_mode)
        {
            mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_APP, EVENT_INFO2_HiRES_SWITCH, EVENT_INFO3_HiRES_TURN_OFF);
        }
        else if(1 == hires_codec_mode)
        {
            mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_APP, EVENT_INFO2_HiRES_SWITCH, EVENT_INFO3_LHDC_TURN_ON);
        }
        else if(2 == hires_codec_mode)
        {
            mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_APP, EVENT_INFO2_HiRES_SWITCH, EVENT_INFO3_LDAC_TURN_ON);
        }
        #endif
		//send_message_delay(IOT_CTRL_APP_EVENT_SET_HIRES_LDAC, receive_packet, sizeof(receive_packet), 1000, iot_ctrl_app_handle);
		user_timer_ctrl_start((uint32_t)1000, (uint32_t)handle_msg_set_hires, (uint32_t)receive_packet, (uint32_t)sizeof(receive_packet), 0);
	}else
	{
		IOT_PROTOCOL_DBG(1,"***hires set mode is same [%d]\n", hires_codec_mode);
		return;
	}
#else
	return;
#endif
}


void handle_set_dirac_opteo_eq_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling SET_DIRAC_OPTEO_EQ_MODE_IOT_CTRL_EVENT\n");
	DUMP8("%02x ", receive_packet->payload, receive_packet->length);
    iot_ctrl_packet_format packet = {0};

    app_user_nv_set_audio_cfg(APP_AUDIO_EQ, &receive_packet->payload[0], 1);
#ifdef PROVISIONAL_SYSFREQ_BOOST
    audio_freq_frequency_run_timer_start(HOLDFREQ_208M, 4);
#endif
    adapter_audio_update_eq_cfg();
#ifdef DIRAC_AUDIO_ENABLE 
    ux_tone_play_dirac();
#endif
    audio_set_eq_mode_change(true);
#ifdef MASS_DATA_DOT_ENABLED
	switch(receive_packet->payload[0])
	{
		case 6: //自定义
		{
			IOT_PROTOCOL_DBG(1,"*mass set eq 6\n");
			mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_EQ, EVENT_INFO2_EQ_CUSTOM, 0);
			break;
		}
		case 3: //流行
		{
			IOT_PROTOCOL_DBG(1,"*mass set eq 3\n");
			mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_EQ, EVENT_INFO2_EQ_SET_STYLE, EVENT_INFO3_EQ_SYTLE_BANLANCED);
			break;
		}
		case 4: //人声
		{
			IOT_PROTOCOL_DBG(1,"*mass set eq 4\n");
			mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_EQ, EVENT_INFO2_EQ_SET_STYLE, EVENT_INFO3_EQ_SYTLE_VOICE);
			break;
		}
	}
#endif

    packet.length = 1;
    packet.command = (GET_DIRAC_OPTEO_EQ_MODE_IOT_CTRL_EVENT & 0x7fff);
    packet.payload[0] = receive_packet->payload[0];
    iot_ctrl_notification_commands(&packet);
    receive_packet->length = 0;
}


void handle_set_latency_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling SET_LATENCY_MODE_IOT_CTRL_EVENT\n");

    app_set_latency_mode(receive_packet->payload[0]);
    
    #ifdef MASS_DATA_DOT_ENABLED
    if(receive_packet->payload[0])
    {
        mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_KEY, EVENT_INFO2_LATENCY_SWITCH, EVENT_INFO3_LATENCY_TURN_ON);
    }
    #endif
}


void handle_set_custom_eq(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling SET_CUSTOM_EQ_IOT_CTRL_EVENT\n");
#ifdef PROVISIONAL_SYSFREQ_BOOST
    audio_freq_frequency_run_timer_start(HOLDFREQ_208M, 4);
#endif
    iot_ctrl_packet_format packet = {0};

    memcpy(&packet, receive_packet, sizeof(iot_ctrl_packet_format));
    packet.command = (GET_CUSTOM_EQ_VALUE_IOT_CTRL_EVENT & 0x7fff);
    iot_ctrl_notification_commands(&packet);

    app_user_nv_set_audio_cfg(APP_AUDIO_CUSTOM_EQ, &receive_packet->payload[0], sizeof(APP_IIR_CFG_CUSTOM_T));
    adapter_audio_update_eq_cfg();
    audio_set_eq_mode_change(true);
    receive_packet->payload[0] = 0x01;
    receive_packet->length = 1;
}


void handle_set_adaptive_eq_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling SET_ADAPTIVE_EQ_MODE_IOT_CTRL_EVENT\n");
    // ... (your implementation)
}


void handle_select_current_eq_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling SELECT_CURRENT_EQ_MODE_IOT_CTRL_EVENT\n");
    // ... (your implementation)
}


void handle_set_dynamic_bass_boost_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling SET_DYNAMIC_BASS_BOOST_MODE_IOT_CTRL_EVENT\n");
    audio_dynamic_level_set_process(receive_packet->payload[0], receive_packet->payload[1]);
#ifdef MASS_DATA_DOT_ENABLED
	uint16_t mode = 0;
	mode = receive_packet->payload[0]<< 8 | receive_packet->payload[1];
	if((mode >> 8) == 0x01)
    {
		mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_APP,EVENT_INFO2_BASS_BOOST,EVENT_INFO3_BASS_BOOST_TURN_ON);
		if((mode&0xff)/2 >= 1 && (mode&0xff)/2 <= 5)
		{
			mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_APP,EVENT_INFO2_BASS_BOOST,(mode&0xff)/2+2);
		}
    }else
    {
		mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_APP,EVENT_INFO2_BASS_BOOST,EVENT_INFO3_BASS_BOOST_TURN_OFF);
    }
#endif
	//及时更新动态低音状态给app
	iot_ctrl_packet_format packet = {0};	
    packet.length = 2;
    packet.payload[0] = receive_packet->payload[0];
    packet.payload[1] = receive_packet->payload[1];
	packet.command = (GET_DYNAMIC_BASS_BOOST_MODE_IOT_CTRL_EVENT & 0x7fff);
	iot_ctrl_notification_commands(&packet);
}


void handle_set_virtual_surround_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling SET_VIRTUAL_SURROUND_MODE_IOT_CTRL_EVENT\n");
    audio_virtual_surround_set_process(receive_packet->payload[0]);
	IOT_PROTOCOL_DBG(1,"***vs set virtual surround is %d\n", receive_packet->payload[0]);
#ifdef MASS_DATA_DOT_ENABLED
	if(receive_packet->payload[0])
	{
		mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_APP,EVENT_INFO2_SPACE_EFFECT,EVENT_INFO3_SPACE_EFFECT_OPEN);
	}
	else
	{
		mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_APP,EVENT_INFO2_SPACE_EFFECT,EVENT_INFO3_SPACE_EFFECT_CLOSE);
	}
#endif	

	//及时更新空间音频状态给app
	iot_ctrl_packet_format packet = {0};
	packet.length = 1;
    packet.command = (GET_VIRTUAL_SURROUND_MODE_IOT_CTRL_EVENT & 0x7fff);
   	packet.payload[0] = receive_packet->payload[0];
    iot_ctrl_notification_commands(&packet);
}

void ux_app_virtual_onoff_notify(uint8_t status)
{
    iot_ctrl_packet_format packet = {0};
	packet.length = 1;
    packet.command = (GET_VIRTUAL_SURROUND_MODE_IOT_CTRL_EVENT & 0x7fff);
   	packet.payload[0] = status;
    iot_ctrl_notification_commands(&packet);
}

#ifdef DUMP_NORMAL_LOG

//FC01
void handle_enter_test_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format *receive_packet)
{
	IOT_PROTOCOL_DBG(1, "Handling LOG_DUMP_ENTER_TEST_MODE_EVENT\n");
    uint8_t rspData[] = {0x01};
    memcpy(receive_packet->payload, rspData, sizeof(rspData));
    receive_packet->length = sizeof(rspData);
}


// FC02
void handle_parameter_negotiation(uint32_t rfcomm_handle, iot_ctrl_packet_format *receive_packet)
{
    IOT_PROTOCOL_DBG(1, "Handling LOG_DUMP_PARAMETER_NEGOTIATION_EVENT\n");
    uint8_t rspData[] = {
        '1', '.', '0', '.', '1', // 传输协议版本号 "1.0.1"
        0x01,                    // 支持重传
        0x0, LOD_DUMP_TRANSPORT_MTU,              // 单包最大frame长度 128
        0x05                     // 文件间等待时间 5秒
    };
    memcpy(receive_packet->payload, rspData, sizeof(rspData));
    receive_packet->length = sizeof(rspData);
}


// FC03
void handle_get_debug_file_list(uint32_t rfcomm_handle, iot_ctrl_packet_format *receive_packet)
{
    IOT_PROTOCOL_DBG(1, "Handling LOG_DUMP_GET_DEBUG_FILE_LIST_EVENT\n");
    char rspData[128] = {0};
    const char *fileName1 = "sys_master.log";
    const char *fileName2 = "sys_slave.log";

    if (strlen(fileName1) + strlen(fileName2) + 2 < 128)
    {
        strcat(rspData, fileName1);
        strcat(rspData, ";");
        strcat(rspData, fileName2);
    }
    else
    {
        IOT_PROTOCOL_DBG(1, "Buffer is too small.\n");
    }

    memcpy(receive_packet->payload, (uint8_t *)rspData, strlen(rspData) + 1);
    receive_packet->length = strlen(rspData);
}


// FC04
void handle_query_single_file_info(uint32_t rfcomm_handle, iot_ctrl_packet_format *receive_packet)
{
    IOT_PROTOCOL_DBG(1, "Handling LOG_DUMP_QUERY_SINGLE_FILE_INFO_EVENT\n");

    char fileName[128];
    uint8_t rspData[8];
    memcpy(fileName, receive_packet->payload, receive_packet->length);
    fileName[receive_packet->length] = '\0';

    // 定义文件大小和CRC的假设值
    uint32_t fileSize_master = SINGLE_FILE_SIZE; 
    uint32_t crc_master = 0x12345678;     // 假设 sys_master.log 的CRC为0x12345678

    uint32_t fileSize_slave = SINGLE_FILE_SIZE; 
    uint32_t crc_slave = 0x9ABCDEF0;     // 假设 sys_slave.log 的CRC为0x9ABCDEF0

    uint32_t fileSize;
    uint32_t fileCRC;

    if (strcmp(fileName, "sys_master.log") == 0)
    {
        fileSize = fileSize_master;
        fileCRC = crc_master;
    }
    else if (strcmp(fileName, "sys_slave.log") == 0)
    {
        fileSize = fileSize_slave;
        fileCRC = crc_slave;
    }
    else
    {
        IOT_PROTOCOL_DBG(1, "File not found.\n");
        return;
    }

    rspData[0] = (uint8_t)(fileSize >> 24);
    rspData[1] = (uint8_t)(fileSize >> 16);
    rspData[2] = (uint8_t)(fileSize >> 8);
    rspData[3] = (uint8_t)(fileSize);

    rspData[4] = (uint8_t)(fileCRC >> 24);
    rspData[5] = (uint8_t)(fileCRC >> 16);
    rspData[6] = (uint8_t)(fileCRC >> 8);
    rspData[7] = (uint8_t)(fileCRC);

    memcpy(receive_packet->payload, rspData, sizeof(rspData));
    receive_packet->length = sizeof(rspData);
}


// FC05
void handle_request_single_file_info(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet)
{
    IOT_PROTOCOL_DBG(1, "Handling LOG_DUMP_REQUEST_SINGLE_FILE_INFO_EVENT\n");
    dump_log_conindex = rfcomm_handle;
    char fileName[128];
    char rspData[128] = {0};
    uint8_t successFlag = 0x01;

    memcpy(fileName, receive_packet->payload, receive_packet->length);
    fileName[receive_packet->length] = '\0';

    strcpy((char *)rspData, fileName);
    size_t fileNameLength = strlen(fileName);
    rspData[fileNameLength] = successFlag;

    memcpy(receive_packet->payload, (uint8_t *)rspData, strlen(rspData) + 1);
    receive_packet->length = strlen(rspData);

    if(totalBytesRead >= (SINGLE_FILE_SIZE - LOD_DUMP_TRANSPORT_MTU))
    {
        totalBytesRead = 0;
        if(TWS_MASTER_ROLE == bt_get_tws_role())
        {
            app_ui_user_role_switch(false);
        }
    }else
    {
        user_timer_ctrl_stop((uint32_t)handle_msg_send_dump);
	    user_timer_ctrl_start((uint32_t)1000, (uint32_t)handle_msg_send_dump, 0, 0, 0);
        log_dump_temporarily_enable(false);
    }
	
}


// FC07
void handle_exit_test_mode(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet)
{
    IOT_PROTOCOL_DBG(1, "Handling LOG_DUMP_EXIT_TEST_MODE_EVENT\n");
    reset_log_dump_all_flags();
    uint8_t rspData[] = {0x00, 0x01};
    memcpy(receive_packet->payload, rspData, sizeof(rspData));
    receive_packet->length = sizeof(rspData);
}


// FC08
void handle_set_debug_info(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet)
{
    IOT_PROTOCOL_DBG(1, "Handling LOG_DUMP_SET_DEBUG_INFO_EVENT\n");
// /*xqd
    uint8_t rspData[] = {0x00};

    uint8_t current_status = app_userdata_get_log_dump_status();
    uint8_t current_level = app_userdata_get_log_dump_level();
    uint8_t current_module = app_userdata_get_log_dump_module();

    bool is_status_same = (current_status == receive_packet->payload[0]);
    bool is_level_same = (current_level == receive_packet->payload[1]);
    bool is_module_same = (current_module == receive_packet->payload[2]);

    if (is_status_same && is_level_same && is_module_same)
    {
        // 如果请求的设置与当前设置相同，返回0x02
        rspData[0] = 0x02;
    }
    else
    { 
        IOT_PROTOCOL_DBG(0,"handle_set_debug_info:%d",receive_packet->payload[0]);
        // 如果设置有变化，更新设置
        app_userdata_set_log_dump_status(receive_packet->payload[0]);

        log_dump_enable(receive_packet->payload[0]);
        
        app_userdata_set_log_dump_level(receive_packet->payload[1]);
        app_userdata_set_log_dump_module(receive_packet->payload[2]);
        // 更新成功，返回0x01
        rspData[0] = 0x01; 
    }

    memcpy(receive_packet->payload, rspData, sizeof(rspData));
    receive_packet->length = sizeof(rspData);
}


// FC09
void handle_get_debug_info(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet)
{
    IOT_PROTOCOL_DBG(1, "Handling LOG_DUMP_GET_DEBUG_INFO_EVENT\n");

    uint8_t current_status = app_userdata_get_log_dump_status();
    uint8_t current_level = app_userdata_get_log_dump_level();
    uint8_t current_module = app_userdata_get_log_dump_module();

    // 如果日志功能关闭，只包含状态信息
    if (current_status == 0x00)
    {
        receive_packet->payload[0] = current_status;
        receive_packet->length = 1; // 只发送状态信息
    }
    else
    {
        // 日志功能开启，发送所有信息
        receive_packet->payload[0] = current_status;
        receive_packet->payload[1] = current_level;
        receive_packet->payload[2] = current_module;
        receive_packet->length = 3; // 发送状态、等级和模块信息
    }
}
#endif

#ifdef MASS_DATA_DOT_ENABLED

#define TRACKING_DATA_MTU		256

void handle_enter_test_fc20(iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling enter_test_fc20\n");
    // ... (your implementation)
}
static int packet_size = 0;

void handle_enter_test_fc21(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling handle_enter_test_fc21\n");
    if(TWS_SLAVE_ROLE == bt_get_tws_role())
    {
        //主从都会收到上述命令，但上传数据时只有主耳响应，退出时主从都响应
        return;
    }
    uint32_t crc32 = 0;
    int packet_mtu = TRACKING_DATA_MTU;
    receive_packet->payload[0] = 0x01;
    memcpy(receive_packet->payload + 1, &packet_mtu, sizeof(int));
    packet_size = mass_data_dot_get_vaild_dataLen();
    IOT_PROTOCOL_DBG(1,"Handling handle_enter_test_fc21 packet_size %d\n",packet_size);
    memcpy(receive_packet->payload + 5, &packet_size, sizeof(int));
    memcpy(receive_packet->payload + 9, &crc32, sizeof(uint32_t));
    
    if(!ux_get_ear_side()) //xqd  0 left 1 right
    {
        receive_packet->payload[13] = 0x02;
    }else
    {
        receive_packet->payload[13] = 0x03;
    }
    receive_packet->length = 14;

}

void handle_enter_test_fc22(uint32_t rfcomm_handle, iot_ctrl_packet_format*receive_packet) {
    IOT_PROTOCOL_DBG(1,"Handling handle_enter_test_fc22\n");
    uint32_t packet_seq = 0;
    receive_packet->length = 0;
    if(TWS_SLAVE_ROLE == bt_get_tws_role())
    {
        //主从都会收到上述命令，但上传数据时只有主耳响应，退出时主从都响应
        return;
    }
    packet_seq |= receive_packet->payload[0];
    packet_seq |= receive_packet->payload[1] << 8;
    
    memcpy(receive_packet->payload, &packet_seq, sizeof(uint32_t));
    receive_packet->length += 4 ;
    IOT_PROTOCOL_DBG(1,"packet_seq %d \n",packet_seq);
    for(uint32_t i = 0; i < packet_size/sizeof(MASS_DATA_ITEM); i++)
    {
        MASS_DATA_ITEM* pmass_data = mass_data_dot_get_vaild_data();
        if(pmass_data)
        {
             memcpy(receive_packet->payload + receive_packet->length, pmass_data, sizeof(MASS_DATA_ITEM));
             memset(pmass_data, 0, sizeof(MASS_DATA_ITEM));
             receive_packet->length += sizeof(MASS_DATA_ITEM);    
        }else{
            memset(receive_packet->payload + receive_packet->length, 0, sizeof(MASS_DATA_ITEM));
            receive_packet->length += sizeof(MASS_DATA_ITEM);
        }

        if(receive_packet->length >= TRACKING_DATA_MTU + 4)
        {
            break;
        }
    }
    // memcpy(receive_packet->payload + 4, dataptr + packet_seq*TRACKING_DATA_MTU, TRACKING_DATA_MTU);
    // memset(dataptr + packet_seq*TRACKING_DATA_MTU, 0, TRACKING_DATA_MTU);
    // receive_packet->length = TRACKING_DATA_MTU + 4;
}

#endif



/**************************
msg timer处理

*****************************************/

void handle_msg_receive_data(void *data , uint16_t len)
{
	
}

void handle_msg_init(void *data , uint16_t len)
{
	//app_datapath_server_register_connected_done(iot_ctrl_app_condix_rx_data);
	app_datapath_server_register_rx_done(iot_ctrl_app_ble_rx_data);
    app_spp_nt_register_rx_handler(iot_ctrl_app_spp_rx_data);
	app_ibrt_middleware_register_role_switch_started_handler(ux_app_handle_switch_start_callback);
	app_ibrt_middleware_register_role_switch_complete_handler(ux_app_handle_switch_complete_callback);
	init_status = 1;
}
void handle_msg_get_battery(void *data , uint16_t len)
{

}
void handle_msg_send_data(void *data , uint16_t len)
{
	//uint8_t tmp[] = {0x55, 0x60, 0x01, 0x07, 0xc0, 0x00, 0x00, 0x02, 0xec, 0xde};
    //xqd app_datapath_server_send_data_via_notification_simple((uint8_t *)tmp, sizeof(tmp));
    //send_message_delay(IOT_CTRL_APP_EVENT_SEND_DATA, 0, 0, 300, iot_ctrl_app_handle);
	user_timer_ctrl_start((uint32_t)300, (uint32_t)handle_msg_send_data, 0, 0, 0);
}

void handle_msg_packet_decode(void *data , uint16_t len)
{

}
void handle_msg_sound_where(void *data , uint16_t len)
{
	static uint8_t sound_where_am_i_cnt = 0;
	bool hfcall_machine = bt_get_call_is_idle(); //xqd
	uint8_t *pdata = (uint8_t*)data;
	static uint8_t last_data[2] = {0};
	if(sound_where_am_i_cnt > 30)
	{
		IOT_PROTOCOL_DBG(1,"IOT_CTRL_APP_EVENT_SOUND_WHERE_AM_I 60s play time out\n");
	    sound_where_am_i_cnt = 0;
	    user_timer_ctrl_stop((uint32_t)handle_msg_sound_where);
		memset(last_data, 0, sizeof(last_data));
	    return;
	}

	if(!pdata) //both
	{
	  	return;
	}

	IOT_PROTOCOL_DBG(1,"IOT_CTRL_APP_EVENT_SOUND_WHERE_AM_I: 0x%x 0x%x, call_id is %d , on_ear is %d\n",
		pdata[0], pdata[1], hfcall_machine, ux_get_ear_wear_local_state());
	if((!ux_get_ear_side() && pdata[0] == 2) || (ux_get_ear_side() && pdata[0] == 3))
	{
	    if(pdata[1] == 0x00 )//stop
	    {
	    	IOT_PROTOCOL_DBG(1,"IOT_CTRL_APP_EVENT_SOUND_WHERE_AM_I command is stop\n");
			adapter_audio_app_stop_both_prompt_playing();
	        user_timer_ctrl_stop((uint32_t)handle_msg_sound_where);
			memset(last_data, 0, sizeof(last_data));
			sound_where_am_i_cnt = 0;
	        return;
	    }else  //play
	   	{
	   		IOT_PROTOCOL_DBG(1,"IOT_CTRL_APP_EVENT_SOUND_WHERE_AM_I command is play\n");
			if(ux_get_ear_wear_local_state() || hfcall_machine == false || !ux_app_get_conneted_app())
			{
				adapter_audio_app_stop_both_prompt_playing(); //xqd
				user_timer_ctrl_stop((uint32_t)handle_msg_sound_where);
				memset(last_data, 0, sizeof(last_data));
				sound_where_am_i_cnt = 0;
				IOT_PROTOCOL_DBG(1,"*where, spp=%d,ble=%d,\n",app_nt_server_is_connected(), bt_get_ble_gatt_connect());
				IOT_PROTOCOL_DBG(1,"IOT_CTRL_APP_EVENT_SOUND_WHERE_AM_I, now is calling/wear ear\n");
				return;
			}else
			{
				last_data[0] = pdata[0];
				last_data[1] = pdata[1];
				IOT_PROTOCOL_DBG(1,"IOT_CTRL_APP_EVENT_SOUND_WHERE_AM_I, play....\n");
	        	ux_tone_play_find_me();
				IOT_PROTOCOL_DBG(1,"IOT_CTRL_APP_EVENT_SOUND_WHERE_AM_I, sound_cnt is %d\n", sound_where_am_i_cnt);
				sound_where_am_i_cnt++;
			}
		}
	}else
	{
		IOT_PROTOCOL_DBG(1,"IOT_CTRL_APP_EVENT_SOUND_WHERE_AM_I command is not local ear\n");
		return;
	}
	user_timer_ctrl_stop((uint32_t)handle_msg_sound_where);
	user_timer_ctrl_start(2000, (uint32_t)handle_msg_sound_where, (uint32_t)last_data, 2, 0);
}

void handle_msg_check_ear(void *data , uint16_t len)
{
	local_energy = adapter_audio_leak_detect_get_energy();
	static uint8_t cur_flag = 1;
	static uint8_t pre_flag = 1;
	cur_flag = adapter_audio_app_get_detect_flag();
	app_check_sync_t check_data = {0};
	
	HFCALL_MACHINE_ENUM hfcall_machine = bt_get_hfcall_machine();
	bool cur_rf_connect;
	if(running_rfcomm&(1<<31)) // ble/gatt
 	{
 		if(cur_ble_condix >= 0x30) //ble
		{
			cur_rf_connect = bt_get_ble_condix_connect(cur_ble_condix);
 		}else   //gatt
 		{
			cur_rf_connect = ux_app_get_gatt_notify_status(cur_ble_condix);
		}
		IOT_PROTOCOL_DBG(1,"***check ear, rfcomm =%d,ble conidx=%d,rfcomm_connect=%d\n", running_rfcomm, cur_ble_condix, cur_rf_connect);
	}else
 	{
		cur_rf_connect = app_nt_rfcomm_is_connected(running_rfcomm);
		IOT_PROTOCOL_DBG(1,"***check ear, rfcomm running =%d, spp.rfcomm_connect =%d\n", running_rfcomm, cur_rf_connect);
	}
	IOT_PROTOCOL_DBG(1,"***check ear leak energy is%d,dectet_flag=%d,hfcall=%d,check_quit=%d\n", 
 		local_energy, cur_flag, hfcall_machine, check_quit);
	
	IOT_PROTOCOL_DBG(1,"***check ear is_on_ear_local = %d,is_on_ear_peer = %d\n", 
		ux_get_ear_wear_local_state(), ux_get_ear_wear_peer_state());

	//不在耳/通话中/退出界面/断开app连接就取消检测
	if(ux_get_ear_wear_local_state() != 1 || ux_get_ear_wear_peer_state() != 1 \
		|| (hfcall_machine != HFCALL_MACHINE_CURRENT_IDLE && hfcall_machine != HFCALL_MACHINE_CURRENT_IDLE_ANOTHER_IDLE) || check_quit == 1 || check_tws_quit == 1 || (!cur_rf_connect && TWS_MASTER_ROLE == bt_get_tws_role()))
	{
		IOT_PROTOCOL_DBG(1,"***check ear is (calling)/(not on ear)!!!!!quit!!\n");
		local_ear_result = 1;
		local_energy = 0;
		play_cnt = 0;
		check_tws_quit = 0;
		uint8_t reason = 0; 		
		//cancel_message(AUD_ID_CUSTOM_LEAK_DETECT);
		adapter_audio_app_stop_both_prompt_playing();
		if(cur_flag != 1)
		{
			IOT_PROTOCOL_DBG(1,"***check ear close, because#quit\n");
			adapter_audio_leak_detect_close();
		}

		if(ux_get_ear_wear_local_state() != 1 || ux_get_ear_wear_peer_state() != 1)
		{
			reason = 2;
		}else
		{
			reason = 3;
		}
		if(check_quit == 0)  //不在耳/通话中异常退出才需要上报
		{
			iot_ctrl_packet_format packet;
			packet.command = EAR_LEAK_DETECT_RESULT_EVENT_IOT_CTRL_EVENT;
			iot_app_contrl_send_quit_check_ear(&packet, reason);		 
			iot_ctrl_notification_commands(&packet);
#ifdef MASS_DATA_DOT_ENABLED
			if(ux_get_ear_wear_local_state() != 1 || ux_get_ear_wear_peer_state() != 1)
			{
				mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_CUSTOM_LEAK,EVENT_INFO2_CUSTOM_LEAK_FAILE,EVENT_INFO3_CUSTOM_LEAK_FAIL_NO_WEAR);
			}
			else if(hfcall_machine != HFCALL_MACHINE_CURRENT_IDLE && hfcall_machine != HFCALL_MACHINE_CURRENT_IDLE_ANOTHER_IDLE)
			{
				mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_CUSTOM_LEAK,EVENT_INFO2_CUSTOM_LEAK_FAILE,EVENT_INFO3_CUSTOM_LEAK_FAIL_SCO);
			}
			else
			{
				mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_CUSTOM_LEAK,EVENT_INFO2_CUSTOM_LEAK_FAILE,EVENT_INFO3_CUSTOM_LEAK_FAIL_LOOSE);
			}
#endif
		}
		check_quit = 0;
        audio_anc_resume_anc_for_app(false);
		pre_flag = cur_flag;
		set_check_ear_cancel_key(0);
		//app_ibrt_send_cmd_without_rsp(IOT_CTEL_APP_STOP_CHECK_EAR, &check_quit, (uint16_t)sizeof(check_quit));
#ifndef USER_STEREO_CFG
		IOT_PROTOCOL_DBG(1,"*check ear, tws send cancel sync...\n");
		check_data.is_quit = true;
        user_tws_msg_send(TWS_MSG_EAR_LEAK, (uint8_t)sizeof(app_check_sync_t), (uint8 *)&check_data);
#endif
		return;
	}		
	else if(play_cnt == 25 || (cur_flag == 1 && pre_flag == 0))
	{
		if(cur_flag != 1)
		{
			IOT_PROTOCOL_DBG(1,"***check ear close #2\n");
			adapter_audio_leak_detect_close();
		}
		//cancel_message(AUD_ID_CUSTOM_LEAK_DETECT);
		user_timer_ctrl_stop((uint32_t)handle_msg_check_ear);
		adapter_audio_app_stop_both_prompt_playing();
		if(local_energy > 25000) //声学要求正式固件用25000阈值
		{
			local_ear_result = 0;
		}else
		{
			local_ear_result = 1;
#ifdef MASS_DATA_DOT_ENABLED
			mass_data_dot_add_event_info(EVENT_ID_APP,EVENT_INFO1_CUSTOM_LEAK,EVENT_INFO2_CUSTOM_LEAK_FAILE,EVENT_INFO3_CUSTOM_LEAK_FAIL_LOOSE);
#endif
		}
		IOT_PROTOCOL_DBG(1,"***check ear complied!!local_ear_result is %d\n", local_ear_result);
		play_cnt = 0;
		audio_anc_resume_anc_for_app(false);
		pre_flag = cur_flag;
		//app_ibrt_send_cmd_without_rsp(IOT_CTEL_APP_DATA_CHECK_EAR, &local_ear_result, (uint16_t)sizeof(local_ear_result));
#ifndef USER_STEREO_CFG
		check_data.is_quit = false;
		check_data.result = local_ear_result;
        user_tws_msg_send(TWS_MSG_EAR_LEAK, (uint8_t)sizeof(app_check_sync_t), (uint8 *)&check_data);
#endif
		if(TWS_SLAVE_ROLE == bt_get_tws_role())
		{
			set_check_ear_cancel_key(0);
		}
		//send_message_delay(IOT_CTRL_APP_EVENT_DELAY_CLEAN_KEY, 0, 0, 50, iot_ctrl_app_handle);//耳道检测结束，进行按键屏蔽取消的超时判断
		user_timer_ctrl_start((uint32_t)50, (uint32_t)handle_msg_clean_key, 0, 0, 0);		
	}else
	{
		play_cnt++;
		pre_flag = cur_flag;
		IOT_PROTOCOL_DBG(1,"***check ear continue, count is %d\n", play_cnt);
		//send_message_delay(IOT_CTRL_APP_EVENT_EAR_LEAK_DETECT, 0, 0, 400, iot_ctrl_app_handle);
		user_timer_ctrl_start((uint32_t)400, (uint32_t)handle_msg_check_ear, 0, 0, 0);	
	}

}

void handle_msg_dev_status_change(void *data , uint16_t len)
{
	iot_ctrl_packet_format packet;
    packet.command = DEVICE_STATUS_CHANGED_EVENT_IOT_CTRL_EVENT;
    handle_get_device_status(0, &packet);
    iot_ctrl_notification_commands(&packet);
}

void handle_msg_tws_status(void *data , uint16_t len)
{
	iot_ctrl_packet_format packet;
    handle_tws_connected_status_change_even(0, &packet);
    iot_ctrl_notification_commands(&packet);
}

void ux_app_printf_debub_info(void)
{
#if 0
    IOT_PROTOCOL_DBG(0, "APP_DEBUG connect_type:%d role_switch:%d is_multipoint:%d is_notified:%d \n", nv_userdata_get_connect_type(), ux_bt_get_tws_role_switch_state(), app_ui_support_multipoint(), ux_app_get_notify_flag());
    user_timer_ctrl_start((uint32_t)5000, (uint32_t)ux_app_printf_debub_info, 0, 0, 0);
#endif
}

void handle_msg_detect_timer(void *data , uint16_t len)
{
	//iot_app_detect_ex_state_change();            
   	//send_message_delay(IOT_CTRL_APP_EVENT_DETECT_TIMER, 0, 0, 1000, iot_ctrl_app_handle);
	//user_timer_ctrl_start((uint32_t)1000, (uint32_t)handle_msg_detect_timer, 0, 0, 0);
}

void handle_msg_detect_tws(void *data , uint16_t len)
{

}


void handle_msg_detect_connet(const bt_bdaddr_t*data , uint16_t len)
{
    #if 0 //不重复上报两次状态修复配对列表勾选框显示异常问题，并且该调用在acl连接时调用上报，设备仍处于未连接状态
	uint8_t *address = (uint8_t *)data->address;
    iot_ctrl_packet_format packet;
    packet.command = DEVICE_CONNECTED_STATUS_CHANGE_EVENT_IOT_CTRL_EVENT;
    packet.length = 8;
    memcpy(packet.payload + 1 , address, 6);
    packet.payload[7] = 0x01;

    if(app_ibrt_conn_mobile_link_connected(data))
    {
        packet.payload[0] = 0x01;
        IOT_PROTOCOL_DBG(1,"*ott handle_msg_detect_connet, connect\n");        
    }else
    {
       packet.payload[0] = 0x00;
       IOT_PROTOCOL_DBG(1,"*ott handle_msg_detect_connet, disconnect\n");   
    }

	for(int i = 0; i < 6; i++)
	{
		IOT_PROTOCOL_DBG(1,"*ott handle_msg_detect_connet address[%d]=0x%02x\n",i, address[i]);
	}
    iot_ctrl_notification_commands(&packet);
    #endif 
}

void handle_msg_app_reset(void *data , uint16_t len)
{
	ux_power_reset(APP_RESET);
}

void handle_msg_set_hires(void *data , uint16_t len)
{
#ifdef A2DP_LDAC_ON
	HFCALL_MACHINE_ENUM hfcall_machine = bt_get_hfcall_machine();
	IOT_PROTOCOL_DBG(1,"***hires set coedc mode is %d, hfcall_machine is %d\n", 
		hires_codec_mode, hfcall_machine);
	if(hfcall_machine != HFCALL_MACHINE_CURRENT_IDLE && hfcall_machine != HFCALL_MACHINE_CURRENT_IDLE_ANOTHER_IDLE)
	{
		//xqd user_disconnected_all_mobile_link();
	}
	static uint8_t hires_cnt = 0;
	if( hires_cnt != 1)
	{
		hires_cnt++;
		//send_message_delay(IOT_CTRL_APP_EVENT_SET_HIRES_LDAC, 0, 0, 100, iot_ctrl_app_handle);
		user_timer_ctrl_start((uint32_t)100, (uint32_t)handle_msg_set_hires, 0, 0, 0);
		
	}else
	{
		IOT_PROTOCOL_DBG(1,"***hires set mode  start...\n");
		hires_cnt = 0;
		app_user_nv_set_audio_cfg(APP_AUDIO_HIRSE, &hires_codec_mode, 1);
        
        #ifdef MASS_DATA_DOT_ENABLED
        if(0 == hires_codec_mode)
        {
           mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_APP, EVENT_INFO2_HiRES_SWITCH, EVENT_INFO3_HiRES_TURN_OFF);
        }
        else if(1 == hires_codec_mode)
        {
            mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_APP, EVENT_INFO2_HiRES_SWITCH, EVENT_INFO3_LHDC_TURN_ON);
        }
        else if(2 == hires_codec_mode)
        {
           mass_data_dot_add_event_info(EVENT_ID_APP, EVENT_INFO1_APP, EVENT_INFO2_HiRES_SWITCH, EVENT_INFO3_LDAC_TURN_ON);
        }
        #endif
		//send_message_delay(IOT_CTRL_APP_EVENT_DELAY_RESET, 0, 0, 1000, iot_ctrl_app_handle);
		user_timer_ctrl_start((uint32_t)1000, (uint32_t)handle_msg_delay_reset, 0, 0, 0);
	}
#else
	return;
#endif
}

void handle_msg_connected_change(void *data , uint16_t len)
{
	uint8_t *bdaddr = (uint8_t*)data;
  	iot_ctrl_app_notify_connected_state_to_app(bdaddr, bdaddr[6]);
}


void handle_msg_bt_reconnect(void *data , uint16_t len)
{

}

void handle_msg_delay_reset(void *data , uint16_t len)
{
	//xqd user_box_close_box_event(NULL, NULL);
	//xqd user_disconnected_all_mobile_link();
	//send_message_delay(IOT_CTRL_APP_EVENT_APP_RESET, 0, 0, 2000, iot_ctrl_app_handle);
	user_timer_ctrl_start((uint32_t)2000, (uint32_t)handle_msg_app_reset, 0, 0, 0);
}

void handle_msg_delay_change_ot(void *data , uint16_t len)
{
	if(app_anc_work_status())
    {
        //xqd app_check_ear_switch_anc(MEM_ANC_MODE_OFF);
    }
	//send_message_delay(IOT_CTRL_APP_EVENT_DELAY_RESET, 0, 0, 1000, iot_ctrl_app_handle);
	user_timer_ctrl_start((uint32_t)1000, (uint32_t)handle_msg_delay_reset, 0, 0, 0);
}

void handle_msg_clean_key(void *data , uint16_t len)
{
	set_check_ear_cancel_key(0);
}

#ifdef DUMP_NORMAL_LOG
void handle_msg_send_dump(void *data , uint16_t len)
{
	// ux_app_dump_log_process_timer_start();
    
    if (TWS_MASTER_ROLE == bt_get_tws_role())
    {
        user_timer_ctrl_start((uint32_t)50, (uint32_t)handle_msg_send_dump, 0, 0, 0);
        ux_app_dump_log_update2app();
    }else
    {
        user_timer_ctrl_start((uint32_t)3000, (uint32_t)handle_msg_send_dump, 0, 0, 0);
    }
}
#endif


const app_receive_msg_type_t app_receive_msg_process[] = {
    {GET_PROTOCOL_VERSION_IOT_CTRL_EVENT, handle_get_protocol_version},
    {GET_REMOTE_CONFIGURATION_IOT_CTRL_EVENT, handle_get_remote_configuration},
    {GET_REMOTE_BATTERY_LEVEL_IOT_CTRL_EVENT, handle_get_remote_battery_level},
    {GET_UPGRADE_CAPABILITY_IOT_CTRL_EVENT, handle_get_upgrade_capability},

	{GET_DEVICE_STATUS_IOT_CTRL_EVENT, handle_get_device_status},
    {GET_REMOTE_EXTRA_VERSION_CODE_IOT_CTRL_EVENT, handle_get_remote_extra_version_code},
    {GET_REMOTE_COLOR_ID_IOT_CTRL_EVENT, handle_get_remote_color_id},
    {GET_SUPPORTED_FEATURE_IOT_CTRL_EVENT, handle_get_supported_feature},

	{GET_EXTRA_FEATURE_STATUS_IOT_CTRL_EVENT, handle_get_extra_feature_status},
    {GET_KEY_CONFIGURATION_IOT_CTRL_EVENT, handle_get_key_configuration},
    {GET_DEVICE_NAME_IOT_CTRL_EVENT, handle_get_device_name},
    {GET_DEVICE_MODEL_IOT_CTRL_EVENT, handle_get_device_model},

	{GET_NOISE_REDUCTION_CONFIGURATION_IOT_CTRL_EVENT, handle_get_noise_reduction_configuration},
    {GET_CURRENT_NOISE_REDUCTION_IOT_CTRL_EVENT, handle_get_current_noise_reduction},
    {GET_EQ_MODE_IOT_CTRL_EVENT, handle_get_eq_mode},
    {GET_ONE_BRING_TWO_ENABLE_IOT_CTRL_EVENT, handle_get_one_bring_two_enable},

	{GET_PAIRED_DEVICE_LIST_IOT_CTRL_EVENT, handle_get_paired_device_list},
    {GET_HIRES_CODEC_EVENT, handle_get_hires_codec_mode},
    {GET_LAG_MODE_IOT_CTRL_EVENT, handle_get_lag_mode},
    {GET_FW_VERSION_IOT_CTRL_EVENT, handle_get_fw_version},

	{GET_ADAPTIVE_EQ_MODE_IOT_CTRL_EVENT, handle_get_adaptive_eq_mode},
    {GET_CUSTOM_EQ_VALUE_IOT_CTRL_EVENT, handle_get_custom_eq_value},
    {GET_DYNAMIC_BASS_BOOST_MODE_IOT_CTRL_EVENT, handle_get_dynamic_bass_boost_mode},
    {GET_VIRTUAL_SURROUND_MODE_IOT_CTRL_EVENT, handle_get_virtual_surround_mode},

	{GET_DIRAC_OPTEO_EQ_MODE_IOT_CTRL_EVENT, handle_get_dirac_opteo_eq_mode},
    {SET_PROTOCOL_ACTIVATED_IOT_CTRL_EVENT, handle_set_protocol_activated},
    {SET_WHERE_AM_I_IOT_CTRL_EVENT, handle_set_where_am_i},
    {SET_KEY_CONFIGURATION_IOT_CTRL_EVENT, handle_set_key_configuration},

	{SET_EXTRA_FEATURE_ENABLE_DISABLE_IOT_CTRL_EVENT, handle_set_extra_feature_enable_disable},
    {SET_EQ_ID_IOT_CTRL_EVENT, handle_set_eq_id},
    {SET_DEVICE_NAME_IOT_CTRL_EVENT, handle_set_device_name},
    {SET_CURRENT_NOISE_REDUCTION_IOT_CTRL_EVENT, handle_set_current_noise_reduction},

	{SET_EQ_MODE_IOT_CTRL_EVENT, handle_set_eq_mode},
    {SET_EAR_LEAK_DETECT_IOT_CTRL_EVENT, handle_set_ear_leak_detect},
    {SET_ONE_BRING_TWO_ENABLE_IOT_CTRL_EVENT, handle_set_one_bring_two_enable},
    {SET_DEVICE_CONNECT_IOT_CTRL_EVENT, handle_set_device_connect},

	{SET_HIRES_CODEC_EVENT, handle_set_hires_codec_mode},
    {SET_DIRAC_OPTEO_EQ_MODE_IOT_CTRL_EVENT, handle_set_dirac_opteo_eq_mode},
    {SET_LATENCY_MODE_IOT_CTRL_EVENT, handle_set_latency_mode},
    {SET_CUSTOM_EQ_IOT_CTRL_EVENT, handle_set_custom_eq},

	{SET_ADAPTIVE_EQ_MODE_IOT_CTRL_EVENT, handle_set_adaptive_eq_mode},
    {SELECT_CURRENT_EQ_MODE_IOT_CTRL_EVENT, handle_select_current_eq_mode},
    {SET_DYNAMIC_BASS_BOOST_MODE_IOT_CTRL_EVENT, handle_set_dynamic_bass_boost_mode},
    {SET_VIRTUAL_SURROUND_MODE_IOT_CTRL_EVENT, handle_set_virtual_surround_mode},

#ifdef DUMP_NORMAL_LOG    
    //{LOG_DUMP_DEBUG_COMMANDS_EVENT, handle_set_adaptive_eq_mode},
    {LOG_DUMP_ENTER_TEST_MODE_EVENT, handle_enter_test_mode},
    {LOG_DUMP_PARAMETER_NEGOTIATION_EVENT, handle_parameter_negotiation},
    {LOG_DUMP_GET_DEBUG_FILE_LIST_EVENT, handle_get_debug_file_list},
    {LOG_DUMP_QUERY_SINGLE_FILE_INFO_EVENT, handle_query_single_file_info},
    {LOG_DUMP_REQUEST_SINGLE_FILE_INFO_EVENT, handle_request_single_file_info},
    //{LOG_DUMP_DEVICE_SEND_DATA_EVENT, handle_exit_test_mode},
    {LOG_DUMP_EXIT_TEST_MODE_EVENT, handle_exit_test_mode},
    {LOG_DUMP_SET_DEBUG_INFO_EVENT, handle_set_debug_info},
    {LOG_DUMP_GET_DEBUG_INFO_EVENT, handle_get_debug_info},
#endif
#ifdef MASS_DATA_DOT_ENABLED
	{ENTER_TEST_MODE_FC20, handle_enter_test_fc21},
    {ENTER_TEST_MODE_FC21, handle_enter_test_fc21},
    {ENTER_TEST_MODE_FC22, handle_enter_test_fc22},
#endif

};

const app_receive_msg_func_t app_msg_func[] = {
	{IOT_CTRL_APP_EVENT_RECEIVE_DATA, handle_msg_receive_data},
	{IOT_CTRL_APP_EVENT_INIT, handle_msg_init},
	{IOT_CTRL_APP_EVENT_GET_BARERY_LEVEL, handle_msg_get_battery},
	{IOT_CTRL_APP_EVENT_SEND_DATA, handle_msg_send_data},

	{IOT_CTRL_APP_EVENT_PACKET_DECODE, handle_msg_packet_decode},
	{IOT_CTRL_APP_EVENT_SOUND_WHERE_AM_I, handle_msg_sound_where},
	{IOT_CTRL_APP_EVENT_EAR_LEAK_DETECT, handle_msg_check_ear},
	//{IOT_CTRL_APP_EVENT_BATTERY_LEVEL_NOTIFY, handle_msg_battery_notify},

	{IOT_CTRL_APP_EVENT_DEV_STATUS_CHANGE_NOTIFY, handle_msg_dev_status_change},
	{IOT_CTRL_APP_EVENT_TWS_STATUS_NOTIFY, handle_msg_tws_status},
	{IOT_CTRL_APP_EVENT_DETECT_TIMER, handle_msg_detect_timer},
	{IOT_CTRL_APP_EVENT_DETECT_TWS_STATUS, handle_msg_detect_tws},

	//{IOT_CTRL_APP_EVENT_DETECT_CONNET_STATUS, handle_msg_detect_connet},
	{IOT_CTRL_APP_EVENT_APP_RESET, handle_msg_app_reset},
	{IOT_CTRL_APP_EVENT_SET_HIRES_LDAC, handle_msg_set_hires},
	{IOT_CTRL_APP_EVENT_CONNECTED_STATUS_CHANGE, handle_msg_connected_change},

	{IOT_CTRL_APP_EVENT_BT_RECONNECT, handle_msg_bt_reconnect},
	{IOT_CTRL_APP_EVENT_DELAY_RESET, handle_msg_delay_reset},
	{IOT_CTRL_APP_EVENT_DELAY_CHANGE_OT, handle_msg_delay_change_ot},
	{IOT_CTRL_APP_EVENT_DELAY_CLEAN_KEY, handle_msg_clean_key},
#ifdef DUMP_NORMAL_LOG
	{IOT_CTRL_APP_EVENT_SEND_DUMP_LOG, handle_msg_send_dump},
#endif

};

static void iot_app_handle_packet_and_respond(iot_ctrl_packet_format *packet_format, uint32_t rfcomm_handle)
{
    for (uint16_t i = 0; i < sizeof(app_receive_msg_process) / sizeof(app_receive_msg_type_t); i++)
    {
        if (packet_format->command == app_receive_msg_process[i].event_id)
        {
            app_receive_msg_process[i].tws_msg_process(rfcomm_handle, packet_format);
        }
    }

    iot_app_respond_application(packet_format, rfcomm_handle);
}

void iot_app_delay_respond_application(uint32_t packet_format, uint32_t rfcomm_handle)
{
    IOT_PROTOCOL_DBG(0, "ux_app iot_app_delay_respond_application \n");
    iot_app_handle_packet_and_respond((iot_ctrl_packet_format *)packet_format, rfcomm_handle);
}

/*********************************************/
//处理具体的app指令
void ux_app_receive_packet_application(uint32_t rfcomm_handle, iot_ctrl_packet_format *receive_packet)
{
    IOT_PROTOCOL_DBG(0, "*ux_app role:%d command:0x%04x rf:%u switch_state:%d \n", bt_get_tws_role(), receive_packet->command, rfcomm_handle, ux_app_get_local_switch_stat());
#ifdef DUMP_NORMAL_LOG_xx
    if (receive_packet->command == LOG_DUMP_GET_DEBUG_INFO_EVENT && TWS_SLAVE_ROLE == bt_get_tws_role())
    {
        // 主从都会收到上述命令，但上传数据时只有主耳响应，退出时主从都响应
        return;
    }
#endif

#ifdef NEED_EVENT_TRACKING
    if ((receive_packet->command == ENTER_TEST_MODE_FC21 || receive_packet->command == ENTER_TEST_MODE_FC22) && TWS_SLAVE_ROLE == bt_get_tws_role())
    {
        // 主从都会收到上述命令，但上传数据时只有主耳响应，退出时主从都响应
        return;
    }
#endif

    if (bt_get_tws_role() != TWS_UNKNOW_ROLE)
    {
        if (ux_app_get_local_switch_stat()) // 进入到这个状态 说明正在发生主从切换等稳定后再处理
        {
            IOT_PROTOCOL_DBG(0, "ux_app role switch event trigger delay 3s to handle(receive) \n");
            // 等待3秒后主从切换完成后新主耳处理命令和回复
            user_timer_ctrl_stop(uint32_t(iot_app_delay_respond_application));
            user_timer_ctrl_start(3000, (uint32_t)iot_app_delay_respond_application, (uint32_t)receive_packet, rfcomm_handle, 0); // 2s有失败的可能
        }
        else // 从耳也需要进处理流程虽然不会响应app
        {
            iot_app_handle_packet_and_respond(receive_packet, rfcomm_handle);
        }
    }else  // unkown role直接处理
    {
        iot_app_handle_packet_and_respond(receive_packet, rfcomm_handle);
    }
}

/*static void iot_ctrl_app_handle(uint32_t event, void*data , uint16_t len)
{
	
	for(uint16_t i = 0; i < sizeof(app_msg_func) / sizeof(app_receive_msg_func_t); i++) {
		if (event == app_msg_func[i].event_id) {
		    app_msg_func[i].tws_msg_process(data, len);
		}
	}

}*/


void ux_app_init(void)
{
	IOT_PROTOCOL_DBG(1,"*ux_app_init\n");
	handle_msg_init(0, 0);
    user_timer_ctrl_start((uint32_t)1000, (uint32_t)ux_app_printf_debub_info, 0, 0, 0);//use for debug
}


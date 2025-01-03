/***********************
处理app模块协议解析、数据发送和接收
对外提供指令传入接口

********************************/
#include "ux_app_api.h"
#include "ux_app_protocol.h"
#include "ux_app.h"
#include "ux_main.h"
#include "bt.h"

void ux_app_update_battery(uint8_t local_level, uint8_t peer_level, uint8_t box_level)
{
	IOT_PROTOCOL_DBG(1,"***ux battery ux_app_update_battery, %d, %d, %d\n", local_level, peer_level, box_level);
	iot_ctrl_packet_format receive_packet = {0};
	receive_packet.command = BATTERY_CHANGED_EVENT_IOT_CTRL_EVENT;
	if(local_level == 0 || ux_app_get_init_status() == 0 || bt_init_state_get() == 0)
    {
    	IOT_PROTOCOL_DBG(1,"***ux_app_update_battery cannot update\n");
        return;
    }
	if(!ux_app_get_conneted_app()) //过完初始化再判断是否连接上app
	{
		IOT_PROTOCOL_DBG(1,"***ux_app_update_battery cannot update 22\n");
      	return;
	}
    if(local_level != 0xff && peer_level != 0xff && box_level != 0xff) //3
    {
        receive_packet.length = 7;
        receive_packet.payload[0] = 0x03;
        receive_packet.payload[1] = 0x02;
        
        receive_packet.payload[3] = 0x03;
        
        receive_packet.payload[5] = 0x04;
        receive_packet.payload[6] = box_level;

        if(!ux_get_ear_side())
        {
            receive_packet.payload[2] = local_level; //local
            receive_packet.payload[4] = peer_level;   // peer
        }else
        {
            receive_packet.payload[2] = peer_level;  // peer
            receive_packet.payload[4] = local_level;  // local
        }
    }else if(box_level == 0xff) //无盒子电量
    {
        if(local_level != 0xff && peer_level != 0xff) //左右耳
        {
            receive_packet.length = 5;
            receive_packet.payload[0] = 0x02;
            if(!ux_get_ear_side())
            {
                receive_packet.payload[1] = 0x02;
				receive_packet.payload[2] = local_level;
				receive_packet.payload[3] = 0x03;
				receive_packet.payload[4] = peer_level;
            }else
            {
            	receive_packet.payload[1] = 0x03;
				receive_packet.payload[2] = local_level;
                receive_packet.payload[3] = 0x02;
				receive_packet.payload[4] = peer_level;
                
            }
        }else if(local_level != 0xff) //单耳
        {
            receive_packet.length = 3;
            receive_packet.payload[0] = 0x01;
            if(!ux_get_ear_side())
            {
                receive_packet.payload[1] = 0x02;     
            }else
            {
                receive_packet.payload[1] = 0x03;
               
            }
            receive_packet.payload[2] = local_level;   // local
        }else
        {
			receive_packet.length = 3;
            receive_packet.payload[0] = 0x01;
            if(!ux_get_ear_side())
            {
                receive_packet.payload[1] = 0x03;     
            }else
            {
                receive_packet.payload[1] = 0x02;
               
            }
            receive_packet.payload[2] = peer_level;   // peer
		}
    }else //单耳+盒子
   	{
			receive_packet.length = 5;
            receive_packet.payload[0] = 0x02;
			if(local_level != 0xff)
            {
	            if(!ux_get_ear_side())
	            {
	                receive_packet.payload[1] = 0x02;
					receive_packet.payload[2] = local_level;
					receive_packet.payload[3] = 0x04;
					receive_packet.payload[4] = box_level;
	            }else
	            {
	            	receive_packet.payload[1] = 0x03;
					receive_packet.payload[2] = local_level;
	                receive_packet.payload[3] = 0x04;
					receive_packet.payload[4] = box_level;
	                
	            }
			}else
	       	{
				if(!ux_get_ear_side())
	            {
	                receive_packet.payload[1] = 0x03;
					receive_packet.payload[2] = peer_level;
					receive_packet.payload[3] = 0x04;
					receive_packet.payload[4] = box_level;
	            }else
	            {
	            	receive_packet.payload[1] = 0x02;
					receive_packet.payload[2] = peer_level;
	                receive_packet.payload[3] = 0x04;
					receive_packet.payload[4] = box_level;
	                
	            }
			}
	}
	iot_ctrl_notification_commands(&receive_packet);
	//同步更新耳机状态图标，和电量显示保持一致
	iot_ctrl_packet_format packet;
	packet.command = DEVICE_STATUS_CHANGED_EVENT_IOT_CTRL_EVENT;
	handle_get_device_status(0, &packet);
	iot_ctrl_notification_commands(&packet);
}


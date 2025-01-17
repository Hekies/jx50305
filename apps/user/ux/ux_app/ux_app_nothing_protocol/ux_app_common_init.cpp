#include <string.h>
#include "hal_trace.h"
#include "bluetooth_bt_api.h"
#include "btapp.h"
#include "app_tws_ibrt.h"
#include "app_tws_ibrt_conn.h"
#include "app_ibrt_middleware.h"
#include "app_user.h"
#include "app_ui_api.h"
#include "tws_msg_sync.h"
#include "app_bt.h"
#include "bt.h"

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_service.h"
#include "ux_app_module_handler.h"

/****************************************************************************/
// SPP init

void ux_app_common_spp_recv_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    ux_app_common_parse_packet(remote, ptrData, length);
}

spp_client_config_t spp_client_config = {
    .max_packet_num = MAX_COMMON_PACKET_NUM,
    .max_packet_size = MAX_COMMON_PACKET_SIZE,
    .uuid = {0xEB, 0x33, 0xF1, 0x7C, 0x48, 0x34, 0x3A, 0x84, 0x8F, 0x49, 0xF5, 0xDF, 0x03, 0x4A, 0xAC, 0xAE},
    .rfcomm_channel = {RFCOMM_CHANNEL_RED, RFCOMM_CHANNEL_GREEN},
    .receive_cb = ux_app_common_spp_recv_data};

bool ux_app_common_spp_init(void)
{
    APP_LOG_DBG(0, "ux_app_common_spp_init connect_type:%d \n", nv_userdata_get_connect_type());

    uint8_t spp_chan_num = 0;

    if (nv_userdata_get_connect_type())
    {
        spp_chan_num = 2;
    }
    else
    {
        spp_chan_num = 1;
    }

    return ux_app_spp_client_init(&spp_client_config, spp_chan_num);
}

/****************************************************************************/
// GATT init

void ux_app_common_gatt_recv_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    ux_app_common_parse_packet(remote, ptrData, length);
}

gatt_service_config_t gatt_service_config = {
    .scan_uuid = {0},
    .service_uuid_16 = {0xFD, 0x90},
    .service_uuid_128 = {0},
    .tx_character_uuid_128 = {0xCE, 0x45, 0xBC, 0xA3, 0x8C, 0xFC, 0x26, 0x83, 0xE6, 0x45, 0x10, 0x18, 0x43, 0x59, 0x23, 0xCA},
    .rx_character_uuid_128 = {0x9b, 0x2c, 0x65, 0x1b, 0xb2, 0xc1, 0xa2, 0x83, 0x13, 0x4b, 0x10, 0x18, 0x53, 0x53, 0x74, 0x68},
    .receive_cb = ux_app_common_gatt_recv_data};

bool ux_app_common_gatt_init(void)
{
    APP_LOG_DBG(0, "ux_app_common_gatt_init connect_type:%d \n", nv_userdata_get_connect_type());

    uint8_t spp_chan_num = 0;

    if (nv_userdata_get_connect_type())
    {
        spp_chan_num = 2;
    }
    else
    {
        spp_chan_num = 1;
    }

    return ux_app_gatt_service_init(&gatt_service_config, spp_chan_num);
}

#ifndef __UX_BOX_ANALYSIS_H__
#define __UX_BOX_ANALYSIS_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SIDE_INVALID,
    SIDE_LEFT,
    SIDE_RIGHT,
    SIDE_BOTH,
}SIDE_TYPE_T;

#ifdef BOX_V3_BASEUS
typedef enum {
    ID_INVALID = 0,
    ID_BASEUS_BOX = 0xFF,
}ID_TYPE_T;

typedef enum {
    BOX_SEND_LEFT = 0x11,
    BOX_SEND_RIGHT = 0x22,
    BOX_SEND_RIGHT_LEFT = 0x53,
    LEFT_REPLY_BOX = 0x11,
    RIGHT_REPLY_BOX = 0x22,
    BOX_HEAD_NUM,
}user_box_uart_head;
#else
typedef enum {
    BOX_SEND_LEFT = 0x51,
    BOX_SEND_RIGHT = 0x52,
    BOX_SEND_RIGHT_LEFT = 0x53,
    LEFT_REPLY_BOX = 0x54,
    RIGHT_REPLY_BOX = 0x55,
    BOX_HEAD_NUM,
}user_box_uart_head;
#endif

#ifdef BOX_V3_BASEUS
typedef enum {
    UART_CMD_INVALID = 0,
    BOX_UART_VHOUSE_CMD_GET_VBAT = 0x01,//电量信息同步
    BOX_UART_VHOUSE_CMD_GET_PAIR = 0x02,//充电仓发配对指令
    BOX_UART_VHOUSE_CMD_GET_TWS_BTADDR = 0x03,//获取对耳地址信息
    BOX_UART_VHOUSE_CMD_CLEAR_PAIR = 0x04,//充电仓发清除配对指令
    BOX_UART_VHOUSE_CMD_PWROFF = 0x05,//充电仓发关机指令
    BOX_UART_VHOUSE_CMD_SUCCESS = 0x07,//发送成功指令给充电仓
    BOX_UART_VHOUSE_CMD_CLOSE_WINDOW = 0x08,//关盖指令
    BOX_UART_VHOUSE_CMD_OPEN_WINDOW = 0x09,//开盖指令
    BOX_UART_VHOUSE_CMD_CLOSE_WIN_GET_VBAT = 0x0A,//充电仓获取耳机电量
    BOX_UART_VHOUSE_CMD_SYS_RST = 0xFF,//充电仓给耳机发复位
    BOX_UART_VHOUSE_CMD_GET_COUNTRY_CODE = 0x90,//充电仓获取耳机国家码
    BOX_UART_VHOUSE_CMD_SET_COUNTRY_CODE = 0x91,//充电池设置耳机国家码
    BOX_UART_VHOUSE_CMD_CTRL_BOX_POWER_OFF = 0x92,//耳机控制耳机仓进入关机
    FACTORY_UART_CMD_START = 0x50,
    FACTORY_UART_DLD_CMD = 0x52,
    FACTORY_UART_CMD_END = 0x65,
    UART_CMD_NUM,
}user_box_uart_cmd;
#else
typedef enum {
    UART_CMD_INVALID = 0,
    BOX_UART_CMD_START = 0x11,
    BOX_UART_CLOSE = BOX_UART_CMD_START,
    BOX_UART_OPEN = 0x12,
    BOX_UART_POWEROFF = 0x13,
    BOX_UART_AG_PAIR = 0x14,
    BOX_UART_TWS_PAIR = 0x15,
    BOX_UART_BATTERY_INFO = 0x16,
    BOX_UART_BT_STATUS = 0x17,

    BOX_UART_SHIP_MODE = 0x1A,
    BOX_UART_CLEAR_RESET = 0x1B,
    BOX_UART_CHECK_BATT_FULL = 0X1C,
    
    BOX_UART_GET_LOCAL_MAC = 0x21,
    BOX_UART_SET_MAC = 0x22,
    BOX_UART_GET_PEER_ADDR = 0x23,
    BOX_UART_GET_LOCAL_ADDR = 0x24,
    BOX_UART_GET_TWS_ADDR = 0x25,  //读取耳机BLE地址
    BOX_UART_CMD_END,

    FACTORY_UART_CMD_START = 0x50,
    FACTORY_UART_DUT_CMD = FACTORY_UART_CMD_START,
    FACTORY_UART_FREEMAN_MODE,  //0x51
    FACTORY_UART_DLD_CMD,  //0x52
    BOX_UART_TWS_PAIRING_STATUS,
    BOX_UART_SOFTWARE_RESET,
    BOX_UART_CLEAR_MOBILE_DEVICCE_RECORD,
    BOT_UART_CHARGE_CURRENT,
    BOX_UART_CHARGE_CONTROL,

    FACTORY_UART_SET_TALK_MIC_CMD = 0x61,
    FACTORY_UART_SET_FF_MIC_CMD,
    FACTORY_UART_SET_FB_MIC_CMD,
    FACTORY_UART_SHIP_CMD,
    FACTORY_UART_CMD_END,

    FACTORY_LOG_UART_CMD_START = 0xA0,
    FACTORY_UART_CMD_SET_BAUDRATE = FACTORY_LOG_UART_CMD_START, //设置波特率
    FACTORY_UART_CMD_GET_BAUDRATE,        //查询波特率
    FACTORY_UART_CMD_GET_LOG_SIZE,        //获取日志数据量
    FACTORY_UART_CMD_LOG_START_TRANSIMT,  //开始传输数据
    FACTORY_UART_CMD_LOG_TRANSIMT,        //传输数据
    FACTORY_UART_CMD_LOG_END_TRANSIMT,    //结束传输数据

    FACTORY_LOG_UART_CMD_END = 0xAF,

    UART_CMD_NUM,
}user_box_uart_cmd;
#endif

typedef struct {
    SIDE_TYPE_T side;
#ifdef BOX_V3_BASEUS
    ID_TYPE_T id;
#endif
    user_box_uart_cmd cmd;
    uint8_t len;
    uint8_t *data;
}BOX_ANALYSIS_TYPE_T;

typedef enum
{
    BOX_CMD_OK = 1,
    BOX_CMD_CRC_ERROR,
    BOX_CMD_HEAD_ERROR,
    BOX_CMD_LEN_ERROR,
} BOX_ERROE_CODE_T;

BOX_ERROE_CODE_T ux_box_data_decode_handle(uint8_t *buf, uint8_t len, BOX_ANALYSIS_TYPE_T *box);
void ux_box_data_code_handle(uint8_t *buf, uint8_t *lenth, BOX_ANALYSIS_TYPE_T box);

#ifdef __cplusplus
}
#endif




#endif


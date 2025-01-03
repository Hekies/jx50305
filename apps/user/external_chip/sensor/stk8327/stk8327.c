#include "stk8327.h"

#if KEY_DRIVER_SELECTION == KEY_DRIVER_STK8327
#include "types.h"
#include "assert.h"
#include "i2c.h"


#if FACTORY_UART_SPP_MODE == 1
#include "factory_uart.h"
#include "app_wws.h"
#endif

uint8_t int_count = 0;   // store the int count
uint32_t time_start = 0;
uint32_t timer_de = 0;
int curr_fifo_data[fifo_level];
uint32_t tap_ratio = 0;
int data_delta[fifo_level];

int32_t max_front=0;
int32_t max_back=0;

static uint8_t int_gpio = 0;
static timer_id_t g_sensor_timer_id = 0;
static timer_id_t g_sensor_timer_check_id = 0;
static key_callback_t key_callback;
static uint8_t key_id = 0;

static bool sensor_is_active =0;
static bool sensor_timer_is_active =0;
static bool stk8327_init_is_success = 0;
static bool stk8327_is_initing = 0;

static uint8_t stk8327_is_quiet = 0;
static int16_t xyz_old_data[3]={0};
static uint16_t quiet_cnt = 0;

#define skt8327_abs(x) (((x) > 0) ? (x) : (-(x)))

static void app_skt8327_timer_start(void)
{
    if(g_sensor_timer_id){
        if(os_is_timer_active(g_sensor_timer_id)){
            os_stop_timer(g_sensor_timer_id);
        }
        os_start_timer(g_sensor_timer_id, STK8327_TIME_MS);
    }else{
        DBGLOG_KEY_SENSOR_INFO("app_stk8327_timer_start fail\n");
    }
}

static void app_skt8327_timer_stop(void)
{
    if(g_sensor_timer_id){
        if(os_is_timer_active(g_sensor_timer_id)){
            os_stop_timer(g_sensor_timer_id);
        }
    }
}

static void app_skt8327_timer_delete(void)
{
    if(g_sensor_timer_id){
        if(os_is_timer_active(g_sensor_timer_id)){
            os_stop_timer(g_sensor_timer_id);
        }
        os_delete_timer(g_sensor_timer_id);
        g_sensor_timer_id = 0; 
    }
}

static void app_skt8327_timer_check_start(uint8_t num)
{
    if(g_sensor_timer_check_id){
        if(os_is_timer_active(g_sensor_timer_check_id)){
            os_stop_timer(g_sensor_timer_check_id);
        }
        os_start_timer(g_sensor_timer_check_id, num*1000);
    }else{
        DBGLOG_KEY_SENSOR_INFO("skt8327_timer_check_start fail\n");
    }
}

static void app_skt8327_timer_check_stop(void)
{
    if(g_sensor_timer_check_id){
        if(os_is_timer_active(g_sensor_timer_check_id)){
            os_stop_timer(g_sensor_timer_check_id);
        }
    }
}

static void app_skt8327_timer_check_delete(void)
{
    if(g_sensor_timer_check_id){
        if(os_is_timer_active(g_sensor_timer_check_id)){
            os_stop_timer(g_sensor_timer_check_id);
        }
        os_delete_timer(g_sensor_timer_check_id);
        g_sensor_timer_check_id = 0; 
    }
}

static uint8_t skt8327_i2c_read(uint8_t reg_addr, uint8_t *data, uint8_t len)
{
    uint32_t ret = 0;
    ret = iot_i2c_master_receive_from_memory_poll(IOT_I2C_PORT_1, STK8327_READ_ADDR, reg_addr,IOT_I2C_MEMORY_ADDR_8BIT, data, len, 1000);
    if (ret != 0) {
        DBGLOG_KEY_SENSOR_INFO("stk8327_i2c_read fail :%d addr:0x%x\n",ret,reg_addr);
    }
    return len;
}

static uint8_t skt8327_i2c_write(uint8_t reg_addr, uint8_t data)
{
    uint8_t ret = 0;
    ret = iot_i2c_master_transmit_to_memory_poll(IOT_I2C_PORT_1, STK8327_WRITE_ADDR, reg_addr, IOT_I2C_MEMORY_ADDR_8BIT,&data, 1, 1000);
    if (ret != 0) {
        DBGLOG_KEY_SENSOR_INFO("stk8327_i2c_write fail :%d addr:0x%x\n",ret,reg_addr);
    }
    return ret;
}

static void send_key_callback(key_pressed_type_t type)
{
    key_pressed_info_t info;

    if (!key_callback) {
        return;
    }

    info.num = 1;
    info.id[0] = key_id;
    info.type[0] = type;

    key_callback(&info);
}

static void g_sensor_timer_handle(timer_id_t timer_id, void *arg)
{
    UNUSED(timer_id);
    UNUSED(arg);
    vendor_send_msg(VENDOR_MSG_TYPE_GSENSOR, MSGID_GPIO_TIMER, 0);
}

static void g_sensor_timer_check_handle(timer_id_t timer_id, void *arg)
{
    UNUSED(timer_id);
    UNUSED(arg);
    vendor_send_msg(VENDOR_MSG_TYPE_GSENSOR, MSGID_GPIO_TIMER_CHECK, 0);
}

static void stk8327_sensor_msg_timer_handler(void)
{
    DBGLOG_KEY_SENSOR_INFO("[stk8327]send_key=%d is_in_box=%d stk8327_is_quiet=%d\n",int_count,app_charger_is_in_box(),stk8327_is_quiet);
    switch (int_count) {
        case 1:
			factory_gsensor_test_num_up1();
            break;
        case 2:
            if((!app_charger_is_in_box())&&(!stk8327_is_quiet)){
                app_evt_send(EVTSYS_BUTTON_DOUBLE);//提示音
                send_key_callback(BTN_TYPE_DOUBLE);
            }
            break;
        case 3:
            if((!app_charger_is_in_box())&&(!stk8327_is_quiet)){
                app_evt_send(EVTSYS_BUTTON_LONG);//提示音
                send_key_callback(BTN_TYPE_LONG);
            }
            break;
    }
    int_count = 0; // reset count
    time_start = 0;
	sensor_timer_is_active =0;
}

static bool app_skt8327_is_no_active(void)
{
	if(sensor_is_active){
		return 0;
	}
	if(sensor_timer_is_active){
		return 0;
	}
	if(g_sensor_timer_id){
		if(os_is_timer_active(g_sensor_timer_id)){
			return 0;
		}
	}
	return 1;
}

static uint8_t timer_cnt = 0;
static void stk8327_sensor_msg_timer_check_handler(void)
{
	if((!stk8327_init_is_success)&&(!stk8327_is_initing))
	{
		stk8327_config();
	}else
	{
		timer_cnt ++;
		if(app_skt8327_is_no_active())
		{
			if(timer_cnt>=5){
				DBGLOG_KEY_SENSOR_INFO("[stk8327] reset\n");
				timer_cnt = 0;
				skt8327_i2c_write(0x21, 0x8F); //reset & set latched again
			}
			get_stk8327_getregister_data(0);
		}else{
			get_stk8327_getregister_data(1);
		}
		if(timer_cnt>200)
		{
			timer_cnt=5;
		}
	}
	app_skt8327_timer_check_start(2);
}

static int skt8327_GetTapRatio(void) 
{
    uint8_t i;
    uint8_t RegReadValue[2];

    float  ratio;
    uint8_t RegAddr=0x3f;

#if 0//FACTORY_UART_SPP_MODE == 1
    static uint8_t spp_send_num =0;
    uint8_t spp_data[fifo_level*2+3]={0};
#endif
    max_front=0;
    max_back=0;

    for(i=0; i<fifo_level; i++) {
        skt8327_i2c_read(RegAddr, RegReadValue, 2);
        curr_fifo_data[i] = (int16_t)((((int32_t)((int8_t)RegReadValue[1])) << 8) | (RegReadValue[0] & 0xF0))>> 4;
#if 0//FACTORY_UART_SPP_MODE == 1
        if((sensor_get_spp_send_state()==1)&&app_wws_is_master())
        {
            spp_data[i*2] = (RegReadValue[0] & 0xF0);
            spp_data[i*2+1] =RegReadValue[1];
        }
#endif
    }

    int temp;
    for (i = 0; i < fifo_level-1; i++)
    {
        data_delta[i] = curr_fifo_data[i]-curr_fifo_data[i+1];
    }

    for(i=0; i < FRONT_BACK_BOUNDARY; i++) {
        temp = skt8327_abs(data_delta[i]);
        if(temp > max_front)
            max_front=temp;
    }


    for(i=FRONT_BACK_BOUNDARY; i < fifo_level-1; i++) {
        temp = skt8327_abs(data_delta[i]);
        if(temp > max_back)
            max_back=temp;
    }
	
    if(max_back != 0 && max_front >= 0)
    {
        ratio = max_front/max_back;
    }
    else
    {
        ratio = 0;
    }
	factory_set_gsensor_test_xdata(max_front,max_back,ratio);
#if 0//FACTORY_UART_SPP_MODE == 1
    if((sensor_get_spp_send_state()==1)&&app_wws_is_master()){
        spp_data[fifo_level*2]= (uint8_t)(((uint16_t)ratio)&0X00FF);
        spp_data[fifo_level*2+1]= (uint8_t)((((uint16_t)ratio)&0XFF00)>>8);
        spp_data[fifo_level*2+2]= spp_send_num;
        spp_send_num ++;
        app_standard_spp_send_data(spp_data,fifo_level*2+3);
    }
#endif
    return (int)ratio;
}

static void skt8327_finish_irq_handler(void)
{
    uint32_t time = 0;
	uint8_t ratio_crit_num = 10;
#if 0//FACTORY_UART_SPP_MODE == 1
    uint8_t spp_key_data[4]={0};
    uint32_t time1 = 0;
#endif
    tap_ratio = skt8327_GetTapRatio();
	if((app_bt_get_sys_state()>=STATE_INCOMING_CALL)&&(app_bt_get_sys_state()<=STATE_TWC_CALL_ON_HELD))
	{
		ratio_crit_num = 22;
	}

    if(tap_ratio >= ratio_crit_num) 
    {
        int_count++;
		quiet_cnt =0;
        if(int_count == 1)
        {
            time_start = os_boot_time32();
            app_skt8327_timer_start();
        }
        else
        {
            timer_de = os_boot_time32();
	        time = timer_de - time_start;

            if(time < TOUCH_KEY_DEBOUNCE_MS)
            {
                int_count = int_count -1;
            }
            else
            {
                time_start = os_boot_time32();
                if(int_count>3){
                    int_count=3;
                }else{
                    app_skt8327_timer_start();
                }
            }
        }
    }
#if 0//FACTORY_UART_SPP_MODE == 1
    else if(int_count){
        time1 = os_boot_time32()-time_start;
    }
#endif

#if 0//FACTORY_UART_SPP_MODE == 1
    if((sensor_get_spp_send_state()==2)&&app_wws_is_master())
    {
        spp_key_data[0] = tap_ratio;
        spp_key_data[3] = int_count;
        if(time>255){
            spp_key_data[1]=255;
            spp_key_data[2]=time-255;
        }else if(time>0){
            spp_key_data[1] = 0;
            spp_key_data[2]=time;
        }else if(time1>255){
            spp_key_data[1]=255;
            spp_key_data[2]=time1-255;
        }else{
            spp_key_data[1] = 0;
            spp_key_data[2]=time1;
        }
        app_standard_spp_send_data(spp_key_data,4);
    }
#endif
}

static bool skt8327_Initialization(void)
{
    /* active mdoe*/
    skt8327_i2c_write(0x14, 0xB6); //software reset
    os_delay(30);

    /* mode settings */
    skt8327_i2c_write(0x34, 0x04); //Enable I2C WatchDog
    skt8327_i2c_write(0x11, 0x00); //active mode
    skt8327_i2c_write(0x0F, 0x03); //range = +-8g ->2g
    skt8327_i2c_write(0x10, 0x0E); //BW = 500Hz or ODR = 1kHz

    /* INT mode */
    skt8327_i2c_write(0x20, 0x05); //INT1 and INT2 active high
    skt8327_i2c_write(0x21, 0x0F); //interrupt latched

    /* slope settings */
    skt8327_i2c_write(0x16, 0x07); // enable slope on XYZ-axis
    skt8327_i2c_write(0x19, 0x20); // map any_motion(slop) to INT2 (INT2 pin is floating)
    skt8327_i2c_write(0x27, 0x01); // The actual number of samples SLP_DUR[1:0]+1
    skt8327_i2c_write(0x28, 0x4f); // SLP_THD[7:0]*15.6_mg-> 30*3.91mg//4f
    //skt8327_i2c_write(0x29, 0x05); 
    skt8327_i2c_write(0x2A, 0x04); // Enable significant and any_motion interrupt 
    //skt8327_i2c_write(0x2B, 0x0A);

    /* fifo settings */
    skt8327_i2c_write(0x17, 0x40); // enable fifo WM
    skt8327_i2c_write(0x1A, 0x02); // fifo WM to INT1
    skt8327_i2c_write(0x3D, fifo_level); // fifo WM 0x40 frames
    skt8327_i2c_write(0x3E, 0x81); // bypass to stream mode and z-axis data only//前两位XYZ数据采集选择
	return 1;
}

static bool skt8327_check_id(void)
{
    uint8_t ret = 0;
    uint8_t RegAddr = 0x00;
    skt8327_i2c_write(0x14, 0xB6); //software reset
    os_delay(30);
    for (uint8_t i = 0; i < 3; i++) {
		skt8327_i2c_read(RegAddr, &ret, 1);
		if(ret == STK8327_CHIPID){
			return true;
		}
    }
    DBGLOG_KEY_SENSOR_INFO("stk8327 check_id fail ret=0x%x\n",ret);
    return false;
}

void stk8327_config(void)
{
	bool ret1 = 0;
	stk8327_is_initing = 1;
    if(skt8327_check_id())
    {
        ret1 = skt8327_Initialization();
    }
	stk8327_init_is_success = ret1;
	stk8327_is_initing = 0;
	if(stk8327_init_is_success){
		DBGLOG_KEY_SENSOR_INFO("stk8327 config ok\n");
	}
}

static void stk8327_i2c_init(void)
{
    IOT_I2C_PORT port = IOT_I2C_PORT_1;

    iot_i2c_config_t cfg;
    cfg.i2c_busrt_mode = 1;
    cfg.baudrate = 200000;
    cfg.wait_nack_max_time = 100;

    if(iot_i2c_init(port, &cfg)){
        DBGLOG_KEY_SENSOR_INFO("stk8327 i2c_init fail\n");
    }
    iot_i2c_gpio_cfg_t gpio_cfg;
    gpio_cfg.scl = GSENSOR_STK8327_INT_SCL;
    gpio_cfg.sda = GSENSOR_STK8327_INT_SDA;
    if(iot_i2c_open(port, &gpio_cfg))
    {
        DBGLOG_KEY_SENSOR_INFO("stk8327 i2c_open fail\n");
    }
}

static void stk8327_handle_gpio_interrupt(void) IRAM_TEXT(stk8327_handle_gpio_interrupt);
static void stk8327_handle_gpio_interrupt(void)
{
    iot_gpio_int_disable(int_gpio);
    vendor_send_msg_from_isr(VENDOR_MSG_TYPE_GSENSOR, MSGID_GPIO_INT, 0);
}

static void stk8327_sensor_msg_inter_handler(void)
{
	if(stk8327_init_is_success){
    	skt8327_finish_irq_handler();
	}
	skt8327_i2c_write(0x21, 0x8F); //reset & set latched again
    iot_gpio_open_as_interrupt(int_gpio, IOT_GPIO_INT_LEVEL_HIGH, stk8327_handle_gpio_interrupt);
    iot_gpio_int_enable(int_gpio);
	sensor_is_active =0;
}

static void stk8327_sensor_msg_handler(uint8_t msg_id, uint16_t msg_value)//消息处理函数
{
    UNUSED(msg_value);
    switch (msg_id) {
    case MSGID_GPIO_INT:
		sensor_is_active =1;
        stk8327_sensor_msg_inter_handler();
        break;
    case MSGID_GPIO_TIMER:
		sensor_timer_is_active =1;
        stk8327_sensor_msg_timer_handler();
        break;
    case MSGID_GPIO_TIMER_CHECK:
		stk8327_sensor_msg_timer_check_handler();
        break;
    default:
        break;
    }
}

static void wakeup_isr(void)
{
    iot_gpio_int_disable(int_gpio);
    iot_gpio_open_as_interrupt(int_gpio, IOT_GPIO_INT_LEVEL_HIGH,stk8327_handle_gpio_interrupt);
    iot_gpio_int_enable(int_gpio);
}

static int8_t stk8327_gpio_intterrupt_init(void)
{
    int8_t ret = 0;

    int_gpio = STK8327_INT_GPIO_DEFAULT;
    iot_gpio_close(int_gpio);
    ret = iot_gpio_open_as_interrupt(int_gpio, IOT_GPIO_INT_LEVEL_HIGH, stk8327_handle_gpio_interrupt);
    iot_lpm_set_pmm_gpio_wakeup_src(STK8327_INT_GPIO_DEFAULT);
    assert(ret == RET_OK);
    iot_gpio_set_pull_mode(int_gpio, IOT_GPIO_PULL_DOWN);
    iot_gpio_int_enable(int_gpio);
    UNUSED(wakeup_isr);

    return ret;
}

void stk8327_init(key_callback_t callback)
{
    key_callback = callback;

	vendor_register_msg_handler(VENDOR_MSG_TYPE_GSENSOR, stk8327_sensor_msg_handler);
	if (stk8327_gpio_intterrupt_init()){
		DBGLOG_KEY_SENSOR_INFO("stk8327 intterrupt init fail!\n");
		return;
	}
	stk8327_i2c_init();
    g_sensor_timer_id = os_create_timer(MY_MID, 0, g_sensor_timer_handle, NULL);
    if(!g_sensor_timer_id){
        DBGLOG_KEY_SENSOR_INFO("stk8327 timer fail!\n");
    }
    g_sensor_timer_check_id = os_create_timer(MY_MID, 0, g_sensor_timer_check_handle, NULL);
    if(!g_sensor_timer_check_id){
        DBGLOG_KEY_SENSOR_INFO("stk8327 check timer fail!\n");
    }else{
		app_skt8327_timer_check_start(5);
	}
	stk8327_config();
}

static void skt8327_disable_mode(void)
{
   skt8327_i2c_write(0x11, 0x80); //disable mode 
}

void stk8327_deinit(bool_t wakeup_enable)
{
    UNUSED(wakeup_enable);

    DBGLOG_KEY_SENSOR_INFO("stk8327_deinit\n");
	IOT_I2C_PORT port = IOT_I2C_PORT_1;
    skt8327_disable_mode();
    app_skt8327_timer_delete();
	app_skt8327_timer_check_delete();
    iot_gpio_int_disable(int_gpio);
    iot_i2c_close(port);
    iot_gpio_close(int_gpio);

    iot_gpio_open(GSENSOR_STK8327_INT_SCL, IOT_GPIO_DIRECTION_OUTPUT);
    iot_gpio_set_pull_mode(GSENSOR_STK8327_INT_SCL, IOT_GPIO_PULL_UP);
    iot_gpio_write(GSENSOR_STK8327_INT_SCL, 0);

    iot_gpio_open(GSENSOR_STK8327_INT_SDA, IOT_GPIO_DIRECTION_OUTPUT);
    iot_gpio_set_pull_mode(GSENSOR_STK8327_INT_SDA, IOT_GPIO_PULL_UP);
    iot_gpio_write(GSENSOR_STK8327_INT_SDA, 0);

    iot_gpio_close(GSENSOR_STK8327_INT_SCL);
    iot_gpio_close(GSENSOR_STK8327_INT_SDA);
}

void stk8327_inbox_close_gsensor(void)
{
	skt8327_disable_mode();
	stk8327_init_is_success = 0;
	quiet_cnt =0;
	stk8327_is_quiet =0;
	app_skt8327_timer_stop();
	app_skt8327_timer_check_stop();
}

void stk8327_outbox_open_gsensor(void)
{
	app_skt8327_timer_check_start(5);
	quiet_cnt =0;
	stk8327_is_quiet =0;
}

void stk8327_set_param(const key_id_cfg_t *id_cfg, const key_time_cfg_t *time_cfg)
{
    UNUSED(time_cfg);

    for (int i = 0; i < id_cfg->num; i++) {
        key_id = id_cfg->id[i];
        break;
    }
}

void get_stk8327_getregister_data(bool state)
{
	uint8_t RegReadValue[6]={0};
	int16_t xyz_data[3]={0};
	int16_t xyz_data_xxx[3]={0};
	if(state)
	{
		quiet_cnt =0;
	}else{
		skt8327_i2c_read(0x02, &RegReadValue[0],1);
		skt8327_i2c_read(0x03, &RegReadValue[1],1);
		xyz_data[0] = ((int16_t)(RegReadValue[1] << 8 | RegReadValue[0]))>>4; 

		skt8327_i2c_read(0x04, &RegReadValue[2],1);
		skt8327_i2c_read(0x05, &RegReadValue[3],1);
		xyz_data[1] = ((int16_t)(RegReadValue[3] << 8 | RegReadValue[2]))>>4; 

		skt8327_i2c_read(0x06, &RegReadValue[4],1);
		skt8327_i2c_read(0x07, &RegReadValue[5],1);
		xyz_data[2] = ((int16_t)(RegReadValue[5] << 8 | RegReadValue[4]))>>4; 

		xyz_data_xxx[0]= skt8327_abs(xyz_data[0] - xyz_old_data[0]);
		xyz_data_xxx[1]= skt8327_abs(xyz_data[1] - xyz_old_data[1]);
		xyz_data_xxx[2]= skt8327_abs(xyz_data[2] - xyz_old_data[2]);

		if((xyz_data_xxx[0]<stk8327_QUIET_IN_NUM)&&(xyz_data_xxx[1]<stk8327_QUIET_IN_NUM)&&(xyz_data_xxx[2]<stk8327_QUIET_IN_NUM))
		{
			quiet_cnt ++;
		}else if((quiet_cnt>stk8327_QUIET_CNT)&&((xyz_data_xxx[0]<stk8327_QUIET_NO_OUT_NUM)&&(xyz_data_xxx[1]<stk8327_QUIET_NO_OUT_NUM)&&(xyz_data_xxx[2]<stk8327_QUIET_NO_OUT_NUM))){
			quiet_cnt ++;
		}else{
			quiet_cnt =0;
		}
		xyz_old_data[0] = xyz_data[0];
		xyz_old_data[1] = xyz_data[1];
		xyz_old_data[2] = xyz_data[2];
	}

	if(quiet_cnt > stk8327_QUIET_CNT)
	{
		stk8327_is_quiet = stk8327_QUIET_TIMER;
		if((quiet_cnt>=300)&&(quiet_cnt%300==0))
		{
			user_gsensor_quiet_stop_music();
		}
	}else{
		if(stk8327_is_quiet)
		{
			stk8327_is_quiet = stk8327_is_quiet-1;
		}
	}
	DBGLOG_KEY_SENSOR_INFO("stk8327 x=%d y=%d z=%d cnt=%d quiet=%d",xyz_data_xxx[0],xyz_data_xxx[1],xyz_data_xxx[2],quiet_cnt,stk8327_is_quiet);
#if 0//FACTORY_UART_SPP_MODE == 1
    if((sensor_get_spp_send_state()==2)&&app_wws_is_master())
    {
    	uint8_t spp_data_num[8]={0};
		
		for (uint8_t i = 0; i < 3; i++){
			if(xyz_data_xxx[i]>=1000){
				spp_data_num[i*2+1] = (uint8_t)(xyz_data_xxx[i]%10);
				spp_data_num[i*2+1] = ((((uint8_t)((xyz_data_xxx[i]/10)%10))<<4)|spp_data_num[i*2+1]);
				spp_data_num[i*2] = (uint8_t)((xyz_data_xxx[i]/100)%10);
				spp_data_num[i*2] = ((((uint8_t)(xyz_data_xxx[i]/1000))<<4)|spp_data_num[i*2]);
			}else if(xyz_data_xxx[i]>=100){
				spp_data_num[i*2+1] = (uint8_t)(xyz_data_xxx[i]%10);
				spp_data_num[i*2+1] = ((((uint8_t)((xyz_data_xxx[i]/10)%10))<<4)|spp_data_num[i*2+1]);
				spp_data_num[i*2] = (uint8_t)(xyz_data_xxx[i]/100);
			}else if(xyz_data_xxx[i]>=10){
				spp_data_num[i*2+1] = (uint8_t)(xyz_data_xxx[i]%10);
				spp_data_num[i*2+1] = ((((uint8_t)(xyz_data_xxx[i]/10))<<4)|spp_data_num[i*2+1]);
			}else{
				spp_data_num[i*2+1] = xyz_data_xxx[i];
			}
		}
		spp_data_num[6] =quiet_cnt;
		spp_data_num[7] =stk8327_is_quiet;
        app_standard_spp_send_data(spp_data_num,8);
    }
#endif
}

uint16_t stk8327_get_quiet_cnt(void)
{
	return quiet_cnt;
}

#ifdef OWS_ATE_TEST
#include "app_cli.h"
#include "cli.h"
void cli_get_stk8327_getregister_data(uint8_t *buffer, uint32_t bufferlen)
{
    UNUSED(buffer);
    UNUSED(bufferlen);

    uint8_t RegReadValue[8]={0};
	int16_t xyz_data[3];

	RegReadValue[0] = STK8327_CHIPID;
	RegReadValue[1] = stk8327_init_is_success;

	skt8327_i2c_read(0x02, &RegReadValue[2],1);
	skt8327_i2c_read(0x03, &RegReadValue[3],1);
	xyz_data[0] = (int16_t)(RegReadValue[3] << 8 | RegReadValue[2]); 

	skt8327_i2c_read(0x04, &RegReadValue[4],1);
	skt8327_i2c_read(0x05, &RegReadValue[5],1);
	xyz_data[1] = (int16_t)(RegReadValue[5] << 8 | RegReadValue[4]); 

	skt8327_i2c_read(0x06, &RegReadValue[6],1);
	skt8327_i2c_read(0x07, &RegReadValue[7],1);
	xyz_data[2] = (int16_t)(RegReadValue[7] << 8 | RegReadValue[6]); 
	
	xyz_data[0] >>= 4;   //resolution = 12 bit
	xyz_data[1] >>= 4;
	xyz_data[2] >>= 4;

	DBGLOG_KEY_SENSOR_INFO("stk8327 2CHIP_ID=0X%x init=%d X=%d Y=%d Z=%d",RegReadValue[0],RegReadValue[1],xyz_data[0],xyz_data[1],xyz_data[2]);

	RegReadValue[2] = (uint8_t)((xyz_data[0]>>8)&0xff);
	RegReadValue[3] = (uint8_t)(xyz_data[0]&0xff);

	RegReadValue[4] = (uint8_t)((xyz_data[1]>>8)&0xff);
	RegReadValue[5] = (uint8_t)(xyz_data[1]&0xff);

	RegReadValue[6] = (uint8_t)((xyz_data[2]>>8)&0xff);
	RegReadValue[7] = (uint8_t)(xyz_data[2]&0xff);

	cli_interface_msg_response(CLI_MODULEID_APPLICATION, APP_CLI_MSGID_USER_GSENSOR_INIT_STATU,RegReadValue, sizeof(RegReadValue), 0, RET_OK);
}
#endif

#endif



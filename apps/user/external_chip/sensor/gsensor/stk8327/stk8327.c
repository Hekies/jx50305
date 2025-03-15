#include "stk8327.h"
#include "cmsis_os.h"
#include "i2c.h"
#include "gpio_config.h"
#include "user_debug.h"
#include "gsensor.h"

#define GSENSOR_DEBUG_OPEN

#ifdef GSENSOR_DEBUG_OPEN
#define GSENSOR_TRACE(n, s, ...)    USER_TRACE(n, "[GSR]" s, ##__VA_ARGS__)
#else
#define GSENSOR_TRACE(...)
#endif

#define skt8327_abs(x) (((x) > 0) ? (x) : (-(x)))

// static int16_t g_xyz_data[3] = {0};
// static int16_t g_fifo_data[FIFO_LEVEL] = {0};

static int32_t skt8327_i2c_read(uint8_t reg_addr, uint8_t *data, uint8_t len)
{
    int32_t ret = 0;
    ret = i2c_read_data(STK8327_SLAVE_ADDR, reg_addr, data, len);
    // if (ret != 0) {
    //     GSENSOR_TRACE(0, "stk8327_i2c_read fail ret:%d addr:0x%x\n", ret, reg_addr);
    // }
    GSENSOR_TRACE(0, "stk8327_i2c_read ret:%d addr:0x%x data:0x%x \n", ret, reg_addr, data[0]);
    return ret;
}

static int32_t skt8327_i2c_write(uint8_t reg_addr, uint8_t data)
{
    int32_t ret = 0;
    ret = i2c_write_data(STK8327_SLAVE_ADDR, reg_addr, &data, 1);
    // if (ret != 0) {
    //     GSENSOR_TRACE(0, "stk8327_i2c_write fail ret:%d addr:0x%x\n", ret, reg_addr);
    // }
    GSENSOR_TRACE(0, "stk8327_i2c_write ret:%d addr:0x%x data:0x%x\n", ret, reg_addr, data);
    return ret;
}

static bool skt8327_check_id(void)
{
    int32_t ret = 0;
    uint8_t chip_id = 0;
    skt8327_i2c_write(STK8327_REG_SWRST, 0xB6); //software reset
    osDelay(30);

    for (uint8_t i = 0; i < 3; i++) {
        ret = skt8327_i2c_read(STK8327_REG_CHIPID, &chip_id, 1);
        if(ret == 0 && chip_id == STK8327_CHIPID) {
            return true;
        }
    }
    GSENSOR_TRACE(0, "stk8327 check_id fail ret=0x%x\n", ret);
    return false;
}

static void skt8327_Initialization(void)
{
    /* active mode*/
    skt8327_i2c_write(STK8327_REG_SWRST, 0xB6); //software reset
    osDelay(30);

    /* mode settings */
    skt8327_i2c_write(STK8327_REG_INTFCFG, 0x04); //Enable I2C WatchDog
    skt8327_i2c_write(STK8327_REG_POWMODE, 0x00); //active mode
    skt8327_i2c_write(STK8327_REG_RANGESEL, 0x03); //range = +-8g ->2g
    skt8327_i2c_write(STK8327_REG_BWSEL, 0x0E); //BW = 500Hz or ODR = 1kHz

    /* INT mode */
    skt8327_i2c_write(STK8327_REG_INTCFG1, 0x05); //INT1 and INT2 active high
    skt8327_i2c_write(STK8327_REG_INTCFG2, 0x0F); //interrupt latched

    /* slope settings */
    skt8327_i2c_write(STK8327_REG_INTEN1, 0x07); // enable slope on XYZ-axis
    skt8327_i2c_write(STK8327_REG_INTMAP1, 0x20); // map any_motion(slop) to INT2 (INT2 pin is floating)
    skt8327_i2c_write(STK8327_REG_SLOPEDLY, 0x01); // The actual number of samples SLP_DUR[1:0]+1
    skt8327_i2c_write(STK8327_REG_SLOPETHD, 0x4f); // SLP_THD[7:0]*15.6_mg-> 30*3.91mg//4f
    //skt8327_i2c_write(0x29, 0x05); 
    skt8327_i2c_write(STK8327_REG_SIGMOT2, 0x04); // Enable significant and any_motion interrupt 
    //skt8327_i2c_write(0x2B, 0x0A);

    /* fifo settings */
    skt8327_i2c_write(STK8327_REG_INTEN2, 0x40); // enable fifo WM INT
    skt8327_i2c_write(STK8327_REG_INTMAP2, 0x02); // fifo WM to INT1
    skt8327_i2c_write(STK8327_REG_FIFOCFG1, 0x40); // fifo WM 0x40 frames
    skt8327_i2c_write(STK8327_REG_FIFOCFG2, 0x81); // bypass to stream mode and x-axis data only//前两位XYZ数据采集选择
}

static int32_t stk8327_init(void)
{
    gsensor_i2c_init();

    osDelay(100);

    if (skt8327_check_id()) {
        skt8327_Initialization();
        GSENSOR_TRACE(0, "stk8327 int success\n");
    }

    return 0;
}

static int32_t stk8327_open(void)
{
    uint8_t reg_val = 0;

    skt8327_i2c_read(STK8327_REG_POWMODE, &reg_val, 1);
    if (reg_val & 0x80) {
        reg_val &= 0x7F;
        skt8327_i2c_write(STK8327_REG_POWMODE, reg_val); //active mode
    }
    return 0;
}

static int32_t stk8327_close(void)
{
    return skt8327_i2c_write(STK8327_REG_POWMODE, 0x80); //suspend mode
}

static int32_t stk8327_get_data(int16_t *xyz_data, int16_t len)
{
    uint8_t reg_val[6] = {0};

    skt8327_i2c_read(STK8327_REG_XOUT1, &reg_val[0], 1);
    skt8327_i2c_read(STK8327_REG_XOUT2, &reg_val[1], 1);
    xyz_data[0] = ((int16_t)(reg_val[1] << 8 | reg_val[0])) >> 4;

    skt8327_i2c_read(STK8327_REG_YOUT1, &reg_val[2], 1);
    skt8327_i2c_read(STK8327_REG_YOUT2, &reg_val[3], 1);
    xyz_data[1] = ((int16_t)(reg_val[3] << 8 | reg_val[2])) >> 4;

    skt8327_i2c_read(STK8327_REG_ZOUT1, &reg_val[4], 1);
    skt8327_i2c_read(STK8327_REG_ZOUT2, &reg_val[5], 1);
    xyz_data[2] = ((int16_t)(reg_val[5] << 8 | reg_val[4])) >> 4;

    GSENSOR_TRACE(0,"stk8327 x=%d y=%d z=%d", xyz_data[0], xyz_data[1], xyz_data[2]);
    return 0;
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

static int32_t stk8327_reset_interrupt(void)
{
    return skt8327_i2c_write(STK8327_REG_INTCFG2, 0x8F); //reset & set latched again
}

#define FIFO_LEVEL    48
#define FRONT_BACK_BOUNDARY    (FIFO_LEVEL / 2)
static int32_t skt8327_get_tap_ratio(void)
{
    uint8_t reg_val[2];
    int32_t ratio, temp;
    int32_t max_front = 0;
    int32_t max_back = 0;
    int32_t fifo_data[FIFO_LEVEL] = {0};    // unit:mg
    int32_t data_delta[FIFO_LEVEL] = {0};

    for (uint8_t i = 0; i < FIFO_LEVEL; i++) {
        skt8327_i2c_read(STK8327_REG_FIFODATA, reg_val, 2);
        fifo_data[i] = (int16_t)((reg_val[1] << 8) | reg_val[0]) >> 4;
    }

    for (uint8_t i = 0; i < FIFO_LEVEL - 1; i++) {
        data_delta[i] = fifo_data[i] - fifo_data[i + 1];
    }

    for (uint8_t i = 0; i < FRONT_BACK_BOUNDARY; i++) {
        temp = skt8327_abs(data_delta[i]);
        if (temp > max_front) {
            max_front = temp;
        }
    }

    for (uint8_t i = FRONT_BACK_BOUNDARY; i < FIFO_LEVEL - 1; i++) {
        temp = skt8327_abs(data_delta[i]);
        if (temp > max_back) {
            max_back = temp;
        }
    }

    if (max_back != 0 && max_front >= 0) {
        ratio = max_front / max_back;
    } else {
        ratio = 0;
    }

    return ratio;
}

GSENSOR_OPERATE_T gsensor_opt = {
    .init = stk8327_init,
    .open = stk8327_open,
    .close = stk8327_close,
    .get_data = stk8327_get_data,
    .get_state = NULL,
    .reset_interrupt = stk8327_reset_interrupt,
    .get_tap_ratio = skt8327_get_tap_ratio,
};

#ifdef OWS_ATE_TEST
#include "app_cli.h"
#include "cli.h"
void cli_get_stk8327_getregister_data(uint8_t *buffer, uint32_t bufferlen)
{
    UNUSED(buffer);
    UNUSED(bufferlen);

    uint8_t reg_val[8]={0};
	int16_t xyz_data[3];

	reg_val[0] = STK8327_CHIPID;
	reg_val[1] = stk8327_init_is_success;

	skt8327_i2c_read(0x02, &reg_val[2],1);
	skt8327_i2c_read(0x03, &reg_val[3],1);
	xyz_data[0] = (int16_t)(reg_val[3] << 8 | reg_val[2]); 

	skt8327_i2c_read(0x04, &reg_val[4],1);
	skt8327_i2c_read(0x05, &reg_val[5],1);
	xyz_data[1] = (int16_t)(reg_val[5] << 8 | reg_val[4]); 

	skt8327_i2c_read(0x06, &reg_val[6],1);
	skt8327_i2c_read(0x07, &reg_val[7],1);
	xyz_data[2] = (int16_t)(reg_val[7] << 8 | reg_val[6]); 
	
	xyz_data[0] >>= 4;   //resolution = 12 bit
	xyz_data[1] >>= 4;
	xyz_data[2] >>= 4;

	DBGLOG_KEY_SENSOR_INFO("stk8327 2CHIP_ID=0X%x init=%d X=%d Y=%d Z=%d",reg_val[0],reg_val[1],xyz_data[0],xyz_data[1],xyz_data[2]);

	reg_val[2] = (uint8_t)((xyz_data[0]>>8)&0xff);
	reg_val[3] = (uint8_t)(xyz_data[0]&0xff);

	reg_val[4] = (uint8_t)((xyz_data[1]>>8)&0xff);
	reg_val[5] = (uint8_t)(xyz_data[1]&0xff);

	reg_val[6] = (uint8_t)((xyz_data[2]>>8)&0xff);
	reg_val[7] = (uint8_t)(xyz_data[2]&0xff);

	cli_interface_msg_response(CLI_MODULEID_APPLICATION, APP_CLI_MSGID_USER_GSENSOR_INIT_STATU,reg_val, sizeof(reg_val), 0, RET_OK);
}
#endif


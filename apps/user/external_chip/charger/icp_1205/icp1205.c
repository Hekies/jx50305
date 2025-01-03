/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#include "icp1205.h"
#include <stdio.h>
#include <string.h>
#include "math.h"
#include "i2c.h"
#include "charge.h"
#include "gpio_config.h"

#define ICP1205_DVCID    0x61

/**
 *******************************************************************************
 ** \brief 使能直通透传模式,用于单线升级耳机
 **
 ** \param [in]  无
 **
 ** \retval void            返回无
 ******************************************************************************/
/*
static void ICP1205_SingleUpdateModeEnable(void)
{
    uint8_t data = 0x00;
    uint8_t ret = 0;

    ret = i2c_write_data(ICP1205_DVCID, ICP1205_COMM_CON, &data, 1);
    ret = i2c_read_data(ICP1205_DVCID, ICP1205_COMM_CON, &data, 1);
    ret = i2c_read_data(ICP1205_DVCID, ICP1205_REV_ANA1, &data, 1);
    TRACE(0,"Read, ICP1205_REV_ANA1=0x%02x,ret=%d.\n", data, ret);

    data = 0x2c;
    ret = i2c_write_data(ICP1205_DVCID, ICP1205_REV_ANA1, &data, 1);
    TRACE(0,"Write, ICP1205_REV_ANA1=0x%02x,ret=%d.\n", data, ret);

    data = 0;
    ret = i2c_read_data(ICP1205_DVCID, ICP1205_REV_ANA1, &data, 1);
    TRACE(0,"Read, ICP1205_REV_ANA1=0x%02x,ret=%d.\n", data, ret);

}
*/
/**
 *******************************************************************************
 ** \brief 1.失能直通透传模式,初始化退出直通透传模式
 **2.关闭出仓唤醒功能
 **
 ** \param [in]  无
 **
 ** \retval void            返回无
 ******************************************************************************/
/*
static void ICP1205_SingleUpdateModeDisable(void)
{
    uint8_t data = 0x24;
    uint8_t ret = 0;

    TRACE(0,"Write, ICP1205_REV_ANA1=0x%02x,ret=%d.\n", data, ret);
    ret = i2c_write_data(ICP1205_DVCID, ICP1205_REV_ANA1, &data, 1);

    ret = i2c_read_data(ICP1205_DVCID, ICP1205_REV_ANA1, &data, 1);
    TRACE(0,"Read, ICP1205_REV_ANA1=0x%02x,ret=%d.\n", data, ret);
}
*/
/**
 *******************************************************************************
 ** \brief 通过载波向ICP1106上传数据
 **ICP1106通过载波查询数据指令时，1205会自动把此寄存器的值上报
 **除了查询数据之外，ICP1106还能通过载波指令，得到ICP1205的各种状态
 **如充电状态
 ** \param [in]  功能参数
 **
 ** \retval void            返回无
 ******************************************************************************/
static void ICP1205_com_init(void)
{
    uint8_t data;
    data = 0x11;
    i2c_write_data(ICP1205_DVCID, 0x1d, &data, sizeof(data));
    data=0x10;
    i2c_write_data(ICP1205_DVCID, 0x1d, &data, sizeof(data));
    data=0x00;
    i2c_write_data(ICP1205_DVCID, 0x1d, &data, sizeof(data));
}

/**
 *******************************************************************************
 ** \brief ICP1205清除所有中断状态
 **
 ** \param [in]  功能参数
 **
 ** \retval void            返回无
 ******************************************************************************/
static void ICP1205_clear_int_flag(void)
{
    uint8_t u8dat[3]={0xff, 0xff, 0xff};

    i2c_write_data(ICP1205_DVCID, ICP1205_INT_STAT1, u8dat, sizeof(u8dat));
}

/**
 *******************************************************************************
 ** \brief 复位Ship模式,控制位清零
 **
 ** \param [in]  无
 **
 ** \retval void            返回无
 ******************************************************************************/
static void ICP1205_ship_reset(void)
{
    uint8_t data = 0x32;
    i2c_write_data(ICP1205_DVCID, ICP1205_SHIP_CON, &data, sizeof(data));
}

/**
 *******************************************************************************
 ** \brief 进入Ship模式,控制位需要先复位，再写1才能进入
 **
 ** \param [in]  无
 **
 ** \retval void            返回无
 ******************************************************************************/
 /*
static void ICP1205_shipmode_enter(void)
{
    uint8_t data;
    data= 0x11;
    i2c_write_data(ICP1205_DVCID, ICP1205_SHIP_CON, &data, 1);
}
*/
/**
 *******************************************************************************
 ** \brief 进入船运模式
 **
 ** \param [in]  只有高4位置1，对应的低4位才能进行写操作，船运模式bit0先写0再写1
 **
 ** \retval void            返回无
 ******************************************************************************/
static uint32_t ICP1205_shipmode_enter(void)
{
    uint8_t ret, data;

    for (uint8_t i = 0; i < 5; i++) {
        data = 0x32;
        ret = i2c_write_data(ICP1205_DVCID, ICP1205_SHIP_CON, &data, 1);
        TRACE(0,"Write, ICP1205_SHIP_CON=0x%02x,ret=%d.\n", data, ret);
        if (ret != 0) {
            continue;
        }

        data = 0x33;
        ret = i2c_write_data(ICP1205_DVCID, ICP1205_SHIP_CON, &data, 1);
        TRACE(0,"Write, ICP1205_SHIP_CON=0x%02x,ret=%d.\n", data, ret);
        if (ret != 0) {
            continue;
        }

        ret = i2c_read_data(ICP1205_DVCID, ICP1205_SHIP_CON, &data, 1);
        TRACE(0,"Read, ICP1205_SHIP_CON=0x%02x,ret=%d.\n", data, ret);
        if (ret != 0) {
            continue;
        }
        break;
    }
    return 0;
}

/**
 *******************************************************************************
 ** \brief PG1设置为输入模式,减少功耗
 **
 ** \param [in]  无
 **
 ** \retval void            返回无
 ******************************************************************************/
static void ICP1205_PG1_input_mode(void) {
    uint8_t data = 0x30;
    int ret = 0;

    ret = i2c_write_data(ICP1205_DVCID, ICP1205_REV_ANA1, &data, 1);
    ret = i2c_read_data(ICP1205_DVCID, ICP1205_REV_ANA1, &data, 1);
    TRACE(0,"Read, ICP1205_REV_ANA1=0x%02x,ret=%d.\n", data, ret);

    data = 0x20;
    ret = i2c_write_data(ICP1205_DVCID, ICP1205_REV_ANA1, &data, 1);
    ret = i2c_read_data(ICP1205_DVCID, ICP1205_REV_ANA1, &data, 1);
    TRACE(0,"Read, ICP1205_REV_ANA1=0x%02x,ret=%d.\n", data, ret);
}

static void ICP1205_set_charge_current(en_icp1205_normal_cc_sel_t normal_cc, en_icp1205_fast_cc_sel_t fast_cc, bool iterm_sel)
{
    int ret;
    uint8_t data;

    data = normal_cc | fast_cc;
    ret = i2c_write_data(ICP1205_DVCID,ICP1205_CHRG_CON2, &data, 1);
    TRACE(0,"Write ICP1205_CHRG_CON2: 0x%02x, ret=%d.\n", data, ret);

    if (iterm_sel) {
        data = 0;
        ret = i2c_read_data(ICP1205_DVCID, ICP1205_CHRG_CON1, &data, 1);
        data |= CHRG_CON1_ITERM_MASK;
        ret = i2c_write_data(ICP1205_DVCID,ICP1205_CHRG_CON1, &data, 1);
        TRACE(0,"Read ICP1205_CHRG_CON1= 0x%02x, ret=%d.\n", data, ret);
    }
}

static void ICP1205_set_charge_timeout(void)
{
    int ret;
    uint8_t data;

    data = 0x07; //充电超时时间180min,无充电延时
    ret = i2c_write_data(ICP1205_DVCID,ICP1205_CHRG_CON3, &data, 1);
    TRACE(0,"Write ICP1205_CHRG_CON3: 0x%02x, ret=%d.\n", data, ret);

    data = 0;
    ret = i2c_read_data(ICP1205_DVCID, ICP1205_CHRG_CON3, &data, 1);
    TRACE(0,"Read ICP1205_CHRG_CON3= 0x%02x, ret=%d.\n", data, ret);
}

static void ICP1205_set_charge_volt(en_icp1205_chrg_cv_sel_t chrg_cv)
{
    int ret;
    uint8_t data;

    data = chrg_cv | 0x03;
    ret = i2c_write_data(ICP1205_DVCID, ICP1205_CHRG_CON1, &data, 1);
    TRACE(0,"Write ICP1205_CHRG_CON1: 0x%02x, ret=%d.\n", data, ret);
    data = 0;
    ret = i2c_read_data(ICP1205_DVCID, ICP1205_CHRG_CON1, &data,1);
    TRACE(0,"Read ICP1205_CHRG_CON1= 0x%02x, ret=%d.\n", data, ret);
}

static void ICP1205_set_charge_disable(void)
{
    uint8_t data;
    i2c_read_data(ICP1205_DVCID, ICP1205_CHRG_CON1, &data, 1);
    data &= ~CHRG_CON1_CHRG_EN_MASK;
    i2c_write_data(ICP1205_DVCID, ICP1205_CHRG_CON1, &data, 1);
}

static void ICP1205_set_charge_enable(void)
{
    uint8_t data;
    i2c_read_data(ICP1205_DVCID, ICP1205_CHRG_CON1, &data, 1);
    data |= CHRG_CON1_CHRG_EN_MASK;
    i2c_write_data(ICP1205_DVCID, ICP1205_CHRG_CON1, &data, 1);
}

static uint32_t ICP1205_passthrough_enable(uint8_t dir)
{
    int ret;
    uint8_t data;
    uint8_t cnt = 0;
    uint8_t rcv_dat = 0;

    ret = i2c_read_data(ICP1205_DVCID, ICP1205_COMM_CON, &rcv_dat, 1);
    TRACE(0,"Read, ICP1205_COMM_CON = 0x%02x, ret=%d.\n", rcv_dat, ret);
    if (((rcv_dat & COMM_CON_DIR_MASK) >> 2) == dir) {
        return 0;
    }

    data = (dir == PASSTHROUGH_DIR_RECEIVE) ? 0x03 : 0x07;
    while (cnt < 5) {
        ret = i2c_write_data(ICP1205_DVCID, ICP1205_COMM_CON, &data, 1);
        TRACE(0,"Write, ICP1205_COMM_CON=0x%02x, PassthroughEnable dir:%d, ret:%d, .\n", data, dir, ret);
        ret = i2c_read_data(ICP1205_DVCID, ICP1205_COMM_CON, &rcv_dat, 1);
        TRACE(0,"ICP1205_COMM_CON = 0x%02x, data=0x%02x, ret=%d.\n", rcv_dat, data, ret);
        cnt ++;
        if((rcv_dat & data) == data) {
            return 0;
        }
    }
    return 0;
}

/**
 *******************************************************************************
 ** \brief ICP1205使能中断
 **
 ** \param [in]  功能参数
 **
 ** \retval void            返回无
 ******************************************************************************/
static void ICP1205_int_enable(void)
{
    uint8_t data = 0x01;
    i2c_write_data(ICP1205_DVCID, ICP1205_INT_EN, &data, 1);
}

/**
 *******************************************************************************
 ** \brief ICP1205中断屏蔽初始化
 **
 ** \param [in]  功能参数
 **
 ** \retval void            返回无
 ******************************************************************************/
static void ICP1205_interrupt_init(void)
{
    uint8_t data = 0x00;

    //置1清除中断相关标志位
    ICP1205_clear_int_flag();

    //拉高GP0，给中断高电平
    data = 0x01;
    i2c_write_data(ICP1205_DVCID, ICP1205_GPIO_CON, &data, 1);

    //屏蔽中断
    data = 0x7c;
    i2c_write_data(ICP1205_DVCID, ICP1205_INT_MASK1, &data, 1);
    data = 0xfe; //保留充电状态中断
    i2c_write_data(ICP1205_DVCID, ICP1205_INT_MASK2, &data, 1);
    data =0x03; //保留透传、载波错误与成功中断//data = 0xff;
    i2c_write_data(ICP1205_DVCID, ICP1205_INT_MASK3, &data, 1);

    ICP1205_int_enable();
}

static uint32_t ICP1205_init(void)
{
    TRACE(0,"init.\n");
    i2c_reset();
    ICP1205_com_init(); //初始化1205状态
    ICP1205_ship_reset(); // 复位 Ship 模式

    ICP1205_PG1_input_mode(); //PG1设置为输入模式,减少功耗,失能直通透传模式

    ICP1205_set_charge_volt(Cv4400mV);
    ICP1205_set_charge_current(NorCc30mA, FastCc120mA, false);
    ICP1205_set_charge_timeout(); //充电超时
    ICP1205_set_charge_enable();

    // ICP1205_SingleUpdateModeDisable(); //开机需要失能boot配置的直通模式
    ICP1205_passthrough_enable(PASSTHROUGH_DIR_SEND); // 设置为接收透传模式，？
    //ICP1205SingleUpdateModeEnable();
    ICP1205_interrupt_init();
    return 0;
}

static uint32_t ICP1205_charge_current_conver(uint8_t data)
{
    return (data <= ICP1205_FAST_CC_MID_SEL) ? (data * ICP1205_NORMAL_CC_STEP1 + ICP1205_FAST_CC_MIN) : \
        ((data - ICP1205_FAST_CC_MID_SEL) * ICP1205_NORMAL_CC_STEP2 + ICP1205_FAST_CC_MID);
}

static uint32_t ICP1205_get_charge_params(CHARGE_PARAMS_T *charge_params)
{
    uint8_t data1, data2;
    uint8_t data_temp;

    i2c_read_data(ICP1205_DVCID, ICP1205_CHRG_CON1, &data1, 1);
    charge_params->enable = data1 & CHRG_CON1_CHRG_EN_MASK;
    charge_params->voltage = ((data1 & CHRG_CON1_CV_MASK) >> 4) * ICP1205_CV_STEP + ICP1205_CV_MIN;

    i2c_read_data(ICP1205_DVCID, ICP1205_CHRG_CON2, &data2, 1);
    data_temp = (data2 & CHRG_CON2_FAST_CC_MASK) >> 4;
    charge_params->current = ICP1205_charge_current_conver(data_temp);
    data_temp = (data2 & CHRG_CON2_NOR_CC_MASK);
    charge_params->term_current = ICP1205_charge_current_conver(data_temp) / ((data1 & CHRG_CON1_ITERM_MASK) ? 5 : 10);

    return 0;
}

static uint32_t ICP1205_charger_cv_sel(uint32_t voltage)
{
    if (voltage < ICP1205_CV_MIN) {
        voltage = ICP1205_CV_MIN;
    } else if (voltage > ICP1205_CV_MAX) {
        voltage = ICP1205_CV_MAX;
    }

    return (voltage - ICP1205_CV_MIN) / ICP1205_CV_STEP;
}

static uint32_t ICP1205_charger_cc_sel(uint32_t current)
{
    if (current < ICP1205_FAST_CC_MIN) {
        current = ICP1205_FAST_CC_MIN;
    } else if (current > ICP1205_FAST_CC_MAX) {
        current = ICP1205_FAST_CC_MAX;
    }

    return (current <= ICP1205_FAST_CC_MID) ? ((current - ICP1205_FAST_CC_MIN) / ICP1205_NORMAL_CC_STEP1) : \
        ((current - ICP1205_FAST_CC_MID) / ICP1205_NORMAL_CC_STEP2 + ICP1205_FAST_CC_MID_SEL);
}

static uint32_t ICP1205_set_charge_params(CHARGE_PARAMS_T *charge_params)
{
    CHARGE_PARAMS_T chrg = *charge_params;
    en_icp1205_chrg_cv_sel_t chrg_cv;
    en_icp1205_fast_cc_sel_t fast_cc;
    en_icp1205_normal_cc_sel_t nor_cc;
    bool iterm_sel;

    ICP1205_set_charge_disable();
    if (!chrg.enable) {
        return 0;
    }

    chrg_cv = (en_icp1205_chrg_cv_sel_t)(ICP1205_charger_cv_sel(chrg.voltage) << 4);
    ICP1205_set_charge_volt(chrg_cv);

    fast_cc = (en_icp1205_fast_cc_sel_t)(ICP1205_charger_cc_sel(chrg.current) << 4);

    if (chrg.term_current > ICP1205_FAST_CC_MAX / 10) {
        iterm_sel = true;
        nor_cc = (en_icp1205_normal_cc_sel_t)ICP1205_charger_cc_sel(chrg.term_current * 5);
    } else {
        iterm_sel = false;
        nor_cc = (en_icp1205_normal_cc_sel_t)ICP1205_charger_cc_sel(chrg.term_current * 10);
    }

    ICP1205_set_charge_current(nor_cc, fast_cc, iterm_sel);

    ICP1205_set_charge_enable();

    return 0;
}

static uint32_t ICP1205_get_status(CHARGER_STATUS_T *charger_status)
{
    unsigned char data = 0;
    unsigned char temp;

    i2c_read_data(ICP1205_DVCID, ICP1205_CHRG_STS1, &data, 1);
    charger_status->charge_err = (data & CHRG_STS1_CHRG_ERR_MASK) ? true : false;

    temp = data & CHRG_STS1_CHRG_STS_MASK;
    if (temp == CHARGE_IDLE) {
        charger_status->charge_status = CHARGE_DISCHARGE;
    } else if (temp == CHARGE_PRE) {
        charger_status->charge_status = CHARGE_PRECHARGE;
    } else if (temp <= CHARGE_DELAY) {
        charger_status->charge_status = CHARGE_CHARGING;
    } else if (temp == CHARGE_DONE) {
        charger_status->charge_status = CHARGE_CHARGEDONE;
    }

    i2c_read_data(ICP1205_DVCID, ICP1205_CHRG_STS2, &data, 1);
    // TRACE(0,"icp1205 read, reg=0x%02x, data=0x%02x.\n", ICP1205_CHRG_STS2, data);
    charger_status->plug_inout = (data & CHRG_STS2_VIN_DET_MASK) ? true : false;

    if ((data & CHRG_STS2_VIN_3P3_CMP_MASK) && !(data & CHRG_STS2_OVP_STS_MASK)) {
        charger_status->power_status = CHARGER_POWER_GOOD;
    } else {
        charger_status->power_status = CHARGER_POWER_FAIL;
    }

    return 0;
}

CHARGER_OPERATE_T charger_opt = {
    .init = ICP1205_init,
    .get_charge_params = ICP1205_get_charge_params,
    .set_charge_params = ICP1205_set_charge_params,
    .get_state = ICP1205_get_status,
    .enter_shipmode = ICP1205_shipmode_enter,
    .feed_wtd = NULL,
    .pass_through = ICP1205_passthrough_enable,
};


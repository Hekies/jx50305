#ifndef __MASS_DATA_DOT_H__
#define __MASS_DATA_DOT_H__


#ifdef __cplusplus
extern "C" {
#endif

#ifdef MASS_DATA_DOT_ENABLED 
#include <stdint.h>
bool is_error_code_in_cp_crash(void);


typedef struct{
 uint8_t EventID;
 uint8_t Info1;
 uint8_t Info2;
 uint8_t Info3;
}MASS_EVENT_ITEM;
typedef struct{
 uint32_t FrameHead : 8;
 uint32_t Timestamp : 24;
 MASS_EVENT_ITEM e_item;
}MASS_DATA_ITEM;


#define ERROR_ID_MCU_STABILITY (0x01)  //MCU稳定性
#define ERROR_INFO1_RESTART_ERROR (0x01)  //重启类错误
#define ERROR_INFO2_SOFTWARE_DOG_OVERTIME (0x01)  //软狗超时
#define ERROR_INFO2_INTERRUPT_TOO_MUCH (0x02)  //中断过多
#define ERROR_INFO2_HARD_DOG_OVERTIME (0x03)  //硬狗超时
#define ERROR_INFO2_HARDWARE_POWEROFF_ABNORMAL (0x04)  //硬件异常掉电
#define ERROR_INFO2_ABNORMAL_REBOOT_ASSERT (0x05)  //开机状态ASSERT
#define ERROR_INFO2_ABNORMAL_REBOOT_EXCEPTION (0x06)  //开机状态EXCEPTION
#define ERROR_INFO2_PERIPHERAL_ABNORMAL_REBOOT (0x07)  //外设死机
#define EVENT_INFO3_CHARGE_IC_CRASH_REBOOT (0x01)  //充电IC死机
#define ERROR_INFO1_COMM_ERROR (0x02)  //通信类错误
#define ERROR_INFO2_RECEIVE_PACKET_CRC_ERROR (0x01)  //接收盒子数据错误
#define ERROR_INFO1_RESOURCE (0x03)  //资源类错误
#define ERROR_INFO2_SVR_APPLY_MEMORY_FAILURE (0x04)  //系统内存申情失败
#define ERROR_INFO2_CPU_BUSY (0x05)  //CPU占用率过高
#define ERROR_INFO2_AF_THREAD_WARNING (0x06)  //业务状态AF_THREAD_WARNING
#define ERROR_INFO1_PERIPHERAL (0x04)  //外设接口类错误
#define ERROR_INFO2_I2C_READ_ERROR (0x01)  //I2C读数据错误
#define ERROR_INFO3_I2C_READ_PUSH (0x6A)  //压感I2C读数据错误
#define ERROR_INFO3_I2C_READ_WEAR (0x12)  //佩戴I2C读数据错误
#define ERROR_INFO3_I2C_READ_CHARGE (0x16)  //充电I2C读数据错误
#define ERROR_INFO2_I2C_WRITE_ERROR (0x02)  //I2C写数据错误
#define ERROR_INFO3_I2C_WRITE_PUSH (0x6A)  //压感I2C写数据错误
#define ERROR_INFO3_I2C_WRITE_WEAR (0x12)  //佩戴I2C写数据错误
#define ERROR_INFO3_I2C_WRITE_CHARGE (0x16)  //充电I2C写数据错误
#define ERROR_INFO2_FLASH_WRITE_FAILURE (0x03)  //FLASH写失败
#define ERROR_INFO2_FLASH_ERASE_SECTOR_ERROR (0x04)  //FLASH擦Sector失败
#define ERROR_INFO2_FLASH_READ_FAILURE (0x06)  //FLASH读失败
#define ERROR_INFO2_SPI_READ_ERROR (0x07)  //SPI读数据错误
#define ERROR_INFO2_SPI_WRITE_ERROR (0x08)  //SPI写数据错误
#define ERROR_INFO2_I2C_INIT_ERROR (0x09)  //I2C初始化失败
#define ERROR_INFO2_SPI_INIT_ERROR (0x0A)  //SPI初始化失败
#define ERROR_INFO2_FLASH_INIT_FAILURE (0x0B)  //FLASH初始化失败
#define ERROR_INFO2_I2C_DEADLOCK (0x0C)  //I2C总线死锁
#define ERROR_INFO3_I2C_DEADLOCK_PRESS (0x01)  //压感I2C死锁
#define ERROR_INFO3_I2C_DEADLOCK_TOUCH (0x02)  //佩戴I2C死锁
#define ERROR_INFO3_I2C_DEADLOCK_CHARGE (0x03)  //充电I2C死锁
#define ERROR_ID_BLUETOOTH (0x02)  //蓝牙
#define ERROR_INFO1_BT_SERVICE (0x01)  //蓝牙服务异常
#define ERROR_INFO2_BT_PROFILE_SERVICE_ERR (0x01)  //Profile Service 错误码
#define ERROR_INFO3_BT_PROFILE_A2DP_CONNECT_TIMEOUT (0x01)  //建立A2DP超时
#define ERROR_INFO3_BT_PROFILE_HFP_CONNECT_TIMEOUT (0x02)  //建立HFP超时
#define ERROR_INFO3_BT_PROFILE_SPP_CONNECT_TIMEOUT (0x03)  //建立SPP超时
#define EVENT_INFO1_BT_CONNECT (0x02)  //连接异常
#define EVENT_INFO2DISCONNECTED_REASON_0X08 (0x01)  //0X08断开连接
#define ERROR_INFO3_BT_TWS_08DISCONNECT (0x01)  //0X08断开连接TWS
#define ERROR_INFO3_BT_MOBILE_08DISCONNECT (0x02)  //0X08断开连接手机
#define EVENT_INFO2_DISCONNECTED_REASON_0X14 (0x04)  //0X14断开连接
#define EVENT_INFO2_DISCONNECTED_REASON_0X22 (0x06)  //0X22断开连接
#define ERROR_ID_GESTRUE_RECOGNITION (0x03)  //手势识别
#define ERROR_INFO1_TRANSDUCER_ABNORMAL (0x01)  //传感器异常
#define ERROR_INFO2_OPEN_TRANSDUCER (0x01)  //打开传感器
#define ERROR_INFO3_OPEN_ACC_FAILURE (0x01)  //开启ACC失败
#define ERROR_INFO3_OPEN_PROXIMITY_FAILURE (0x02)  //开启PROXIMITY失败
#define ERROR_INFO3_OPEN_CAP_FAILURE (0x03)  //开启CAP失败
#define ERROR_INFO3_OPEN_PRESS_FAILURE (0x04)  //开启PRESS失败
#define ERROR_INFO2_RECOVERY_TRANSDUCER (0x02)  //恢复传感器
#define ERROR_INFO3_RECOVERY_ACC_ERROR (0x01)  //恢复PRESS错误
#define ERROR_INFO3_RECOVERY_PROXIMITY_ERROR (0x02)  //恢复PROXIMITY错误
#define ERROR_INFO3_RECOVERY_CAP_ERROR (0x03)  //恢复CAP错误
#define ERROR_INFO2_RECOVERY_calibration_ERROR (0x04)  //传感器校准异常
#define ERROR_INFO3_OPEN_calibration_CAP_FAILURE (0x01)  //自校准CAP失败
#define ERROR_INFO3_OPEN_calibration_PRESS_FAILURE (0x02)  //自校准PRESS失败
#define ERROR_INFO3_OPEN_calibration_PROXIMITY_FAILURE (0x03)  //自校准PROXIMITY失败
#define EVENT_ID_LOG_MANAGER (0x04)  //升级管理
#define EVENT_INFO1_LOG_MCU_BT_CONTENT_RECORD_FULL (0x01)  //升级
#define EVENT_INFO2_LOG_OTA_UPGRADE_FAIL (0x01)  //升级失败
#define EVENT_INFO3_LOG_OTA_UPGRADE_FAIL_DATATRANS (0x01)  //数据长度传输异常
#define EVENT_INFO3_LOG_OTA_UPGRADE_FAIL_DATACHECK (0x02)  //数据整体校验失败
#define EVENT_INFO3_LOG_OTA_UPGRADE_FAIL_BOX_MOVE_CHECK_FAIL (0x07)  //盒子区域校验失败
#define EVENT_ID_POWER (0x05)  //Power
#define EVENT_INFO1_POWER_ABNORMAL (0x01)  //电量异常
#define EVENT_INFO2_POWER_ABNORMAL_SOC (0x01)  //电量跳变
#define ERROR_INFO3_INCREASED_DISCHARGE (0x00)  //放电电量上涨
#define ERROR_INFO3_BATTERY_CHANGE_10PERCENT_IN_10S (0x01)  //放电10s电量变化超过10%
#define ERROR_INFO3_REDUCED_CHARGING (0x02)  //充电电量下降
#define EVENT_INFO2_POWER_ABNORMAL_TEMPERATURE (0x03)  //温度跳变（10s温度变化超过5度）
#define EVENT_INFO1_POWER_PROTECT (0x02)  //放电异常
#define EVENT_INFO2_POWER_PROTECT_UT (0x01)  //放电环境低温
#define EVENT_INFO2_POWER_PROTECT_OT (0x02)  //放电环境过温
#define EVENT_INFO2_POWER_PROTECT_OV (0x03)  //放电过压保护
#define EVENT_INFO2_POWER_PROTECT_UV (0x04)  //放电欠压保护
#define EVENT_INFO1_POWER_CHARGE (0x03)  //充电异常
#define EVENT_INFO2_POWER_PROTECT_UT (0x01)  //充电环境低温
#define EVENT_INFO2_POWER_PROTECT_OT (0x02)  //充电环境过温
#define EVENT_INFO2_POWER_PROTECT_OV (0x03)  //充电过压保护
#define EVENT_INFO2_POWER_PROTECT_UV (0x04)  //充电欠压保护
#define EVENT_INFO2_POWER_ABNORMAL_CHARGE_TIMEOUT (0x05)  //预期时间内未能充满
#define EVENT_INFO2_BOX_TEMPTURE_ERROR (0x06)  //充电盒温度过高
#define EVENT_ID_DSP (0x06)  //DSP管理
#define EVENT_INFO1_AUDIO_QUALITY_STATISTICS (0x01)  //音频质量统计
#define EVENT_INFO2_BT_KQI_AUDIO_QUALITY_UNDERFLOW (0x01)  //下溢卡顿
#define EVENT_INFO3_BT_KQI_AUDIO_QUALITY_UNDERFLOW_AAC (0x01)  //AAC下溢卡顿
#define EVENT_INFO3_BT_KQI_AUDIO_QUALITY_UNDERFLOW_SBC (0x02)  //SBC下溢卡顿
#define EVENT_INFO3_BT_KQI_AUDIO_QUALITY_UNDERFLOW_LHDC (0x03)  //LHDC下溢卡顿
#define EVENT_INFO3_BT_KQI_AUDIO_QUALITY_UNDERFLOW_mSBC (0x04)  //mSBC下溢卡顿
#define EVENT_INFO3_BT_KQI_AUDIO_QUALITY_UNDERFLOW_CVSD (0x05)  //CVSD下溢卡顿
#define EVENT_INFO3_BT_KQI_AUDIO_QUALITY_UNDERFLOW_LDAC (0x06)  //LDAC下溢卡顿
#define EVENT_INFO2_BT_BLOCK_SEQ_ERROR (0x03)  //SEQ_ERROR卡顿
#define EVENT_INFO3_BT_BLOCK_SEQ_ERROR_AAC (0x01)  //AAC SEQ_ERROR卡顿
#define EVENT_INFO3_BT_BLOCK_SEQ_ERROR_SBC (0x02)  //SBC SEQ_ERROR卡顿
#define EVENT_INFO3_BT_BLOCK_SEQ_ERROR_LHDC (0x03)  //LHDC SEQ_ERROR卡顿
#define EVENT_INFO3_BT_BLOCK_SEQ_ERROR_mSBC (0x04)  //mSBC SEQ_ERROR卡顿
#define EVENT_INFO3_BT_BLOCK_SEQ_ERROR_CVSD (0x05)  //CVSD SEQ_ERROR卡顿
#define EVENT_INFO3_BT_BLOCK_SEQ_LDAC (0x06)  //LDAC下溢卡顿
#define ERROR_INFO2_BOTH_EAR_EQ_DIFFER (0x06)  //左右耳EQ inde, EQ adapter,volmue不一致
#define ERROR_INFO3_BOTH_EAR_EQ_INDEX_DIFFER (0x01)  //左右耳EQ index不一致
#define ERROR_INFO3_BOTH_EAR_EQ_ADAPTER_DIFFER (0x02)  //左右耳EQ adapter补偿不一致
#define ERROR_INFO3_BOTH_EAR_HFP_VOL_DIFFER (0x03)  //左右耳a2dp 音量不一致
#define ERROR_INFO3_BOTH_EAR_A2DP_VOL_DIFFER (0x04)  //左右耳hfp 音量不一致
#define EVENT_ID_EAR (0xA1)  //耳机交互类
#define EVENT_INFO1_KEY (0x01)  //按键
#define EVENT_INFO2_LEFT_KEY (0x01)  //左耳按键
#define EVENT_INFO3_1_CLICK (0x01)  //左耳单击
#define EVENT_INFO3_2_CLICK_PREVIOUS (0x02)  //左耳双击上一首
#define EVENT_INFO3_2_CLICK_NEXT (0x03)  //左耳双击下一首
#define EVENT_INFO3_2_CLICK_SIRI (0x04)  //左耳双击语音助手
#define EVENT_INFO3_3_CLICK_PREVIOUS (0x05)  //左耳三击上一首
#define EVENT_INFO3_3_CLICK_NEXT (0x06)  //左耳三击下一首
#define EVENT_INFO3_3_CLICK_SIRI (0x07)  //左耳三击语音助手
#define EVENT_INFO3_LONG_ANC (0x08)  //左耳长按噪声控制
#define EVENT_INFO3_LONG_VOL_UP (0x09)  //左耳长按音量加
#define EVENT_INFO3_LONG_VOL_DOWN (0x0A)  //左耳长按音量减
#define EVENT_INFO3_LONG_SIRI (0x0B)  //左耳长按语音助手
#define EVENT_INFO3_REPEAT_SIRI (0x11)  //左耳点控加长按语音助手
#define EVENT_INFO3_2_CLICK_HOLD_ANC (0x0C)  //左耳双击长按噪声控制
#define EVENT_INFO3_2_CLICK_HOLD_VOL_UP (0x0D)  //左耳双击长按音量加
#define EVENT_INFO3_2_CLICK_HOLD_VOL_DOWN (0x0E)  //左耳双击长按音量减
#define EVENT_INFO3_2_CLICK_HOLD_SIRI (0x0F)  //左耳双击长按语音助手
#define EVENT_INFO3_2_CLICK_HOLD_NONE (0x10)  //左耳双击长按无功能
#define EVENT_INFO2_RIGHT_KEY (0x02)  //右耳按键（或立体声耳机多功能键）
#define EVENT_INFO3_1_CLICK (0x01)  //右耳单击
#define EVENT_INFO3_2_CLICK_PREVIOUS (0x02)  //右耳双击上一首
#define EVENT_INFO3_2_CLICK_NEXT (0x03)  //右耳双击下一首
#define EVENT_INFO3_2_CLICK_SIRI (0x04)  //右耳双击语音助手
#define EVENT_INFO3_3_CLICK_PREVIOUS (0x05)  //右耳三击上一首
#define EVENT_INFO3_3_CLICK_NEXT (0x06)  //右耳三击下一首
#define EVENT_INFO3_3_CLICK_SIRI (0x07)  //右耳三击语音助手
#define EVENT_INFO3_LONG_ANC (0x08)  //右耳长按噪声控制
#define EVENT_INFO3_LONG_VOL_UP (0x09)  //右耳长按音量加（或立体声耳机按键旋转）
#define EVENT_INFO3_LONG_VOL_DOWN (0x0A)  //右耳长按音量减（或立体声耳机按键旋转）
#define EVENT_INFO3_LONG_SIRI (0x0B)  //右耳长按语音助手
#define EVENT_INFO3_REPEAT_SIRI (0x11)  //左耳点控加长按语音助手
#define EVENT_INFO3_2_CLICK_HOLD_ANC (0x0C)  //右耳双击长按噪声控制
#define EVENT_INFO3_2_CLICK_HOLD_VOL_UP (0x0D)  //右耳双击长按音量加
#define EVENT_INFO3_2_CLICK_HOLD_VOL_DOWN (0x0E)  //右耳双击长按音量减
#define EVENT_INFO3_2_CLICK_HOLD_SIRI (0x0F)  //右耳双击长按语音助手
#define EVENT_INFO3_2_CLICK_HOLD_NONE (0x10)  //右耳双击长按无功能
#define EVENT_INFO2_WEAR_DECTECT (0x03)  //佩戴行为
#define EVENT_INFO3_L_CHA_STEADY (0x01)  //左耳通道A稳定值
#define EVENT_INFO3_L_CHB_STEADY (0x02)  //左耳通道B稳定值
#define EVENT_INFO3_R_CHA_STEADY (0x03)  //右耳通道A稳定值
#define EVENT_INFO3_R_CHB_STEADY (0x04)  //右耳通道B稳定值
#define EVENT_INFO3_L_THRESHOLD_ULTRALIMIT (0x05)  //左耳自动阈值超限
#define EVENT_INFO3_R_THRESHOLD_ULTRALIMIT (0x06)  //右耳自动阈值超限
#define EVENT_INFO2_CONBINATION_KEY (0x04)  //组合按键
#define EVENT_INFO3_KEY_RESET (0x01)  //组合按键恢复出厂设置
#define EVENT_INFO2_OTHER_KEY1 (0x05)  //其它按键1
#define EVENT_INFO3_KEY1_CLICK (0x01)  //其它按键1单击
#define EVENT_INFO3_KEY1_2_CLICK (0x02)  //其它按键1双击
#define EVENT_INFO3_KEY1_3_CLICK (0x03)  //其它按键1三击
#define EVENT_INFO3_KEY1_LONGPRESS (0x04)  //其它按键1长按
#define EVENT_INFO3_KEY1_ROTATE (0x05)  //其它按键1旋转
#define EVENT_INFO1_AUDIO (0x02)  //音频类
#define EVENT_INFO2_ADAPT_EQ (0x01)  //自适应EQ
#define EVENT_INFO3_ADAPT_EQ0 (0x00)  //当前自适应EQ值0
#define EVENT_INFO3_ADAPT_EQ1 (0x01)  //当前自适应EQ值1
#define EVENT_INFO3_ADAPT_EQ2 (0x02)  //当前自适应EQ值2
#define EVENT_INFO3_ADAPT_EQ3 (0x03)  //当前自适应EQ值3
#define EVENT_INFO3_ADAPT_EQ4 (0x04)  //当前自适应EQ值4
#define EVENT_INFO3_ADAPT_EQ5 (0x05)  //当前自适应EQ值5
#define EVENT_INFO3_ADAPT_EQ6 (0x06)  //当前自适应EQ值6
#define EVENT_INFO3_ADAPT_EQ7 (0x07)  //当前自适应EQ值7
#define EVENT_INFO3_ADAPT_EQ8 (0x08)  //当前自适应EQ值8
#define EVENT_INFO3_ADAPT_EQ9 (0x09)  //当前自适应EQ值9
#define EVENT_ID_APP (0xA2)  //APP交互类
#define EVENT_INFO1_APP (0x01)  //APP操作打点
#define EVENT_INFO2_ONE_BRING_TWO (0x01)  //双连接开关
#define EVENT_INFO3_ONE_BRING_TWO_TURN_ON (0x01)  //双连接打开
#define EVENT_INFO3_ONE_BRING_TWO_TURN_OFF (0x02)  //双连接关闭
#define EVENT_INFO2_MIMI_SWITCH (0x02)  //音效算法mimi开关
#define EVENT_INFO3_MIMI_TURN_ON (0x01)  //音效算法mimi打开
#define EVENT_INFO3_MIMI_TURN_OFF (0x02)  //音效算法mimi关闭
#define EVENT_INFO3_MIMI_HiRES_BOTH_ON (0x03)  //HI res格式下使用mimi
#define EVENT_INFO2_HiRES_SWITCH (0x03)  //HI res开关
#define EVENT_INFO3_LHDC_TURN_ON (0x01)  //LHDC打开
#define EVENT_INFO3_HiRES_TURN_OFF (0x02)  //HI res关闭
#define EVENT_INFO3_LDAC_TURN_ON (0x03)  //LDAC打开
#define EVENT_INFO2_LATENCY_SWITCH (0x04)  //低延时模式开关
#define EVENT_INFO3_LATENCY_TURN_ON (0x01)  //低延时模式打开
#define EVENT_INFO2_FIND_ME (0x05)  //查找耳机功能
#define EVENT_INFO3_FINDME_TURN_ON (0x01)  //查找耳机打开
#define EVENT_INFO2_ANC_SWITCH (0x06)  //ANC关闭功能
#define EVENT_INFO3_ANC_TURN_OFF (0x01)  //设置ANC OFF按键
#define EVENT_INFO2_ANC_MODE_SELECT (0x07)  //降噪模式选择
#define EVENT_INFO3_ANC_MODE1 (0x01)  //降噪模式选择强降噪
#define EVENT_INFO3_ANC_MODE3 (0x02)  //降噪模式选择中度降噪
#define EVENT_INFO3_ANC_MODE4 (0x03)  //降噪模式选择弱降噪
#define EVENT_INFO3_ANC_MODE5 (0x04)  //降噪模式选择自适应降噪
#define EVENT_INFO3_NO_ANC_MODE (0x05)  //降噪模式选择关闭降噪
#define EVENT_INFO3_ANC_MODE2 (0x07)  //降噪模式选择通透
#define EVENT_INFO2_ANC_MODE_SETTING (0x08)  //降噪切换手势设置
#define EVENT_INFO3_ANC_MODE_SETTING_AOC (0x0a)  //降噪切换手势设置为降噪和通透和关闭
#define EVENT_INFO3_ANC_MODE_SETTING_AC (0x14)  //降噪切换手势设置为降噪和关闭
#define EVENT_INFO3_ANC_MODE_SETTING_OC (0x15)  //降噪切换手势设置为通透和关闭
#define EVENT_INFO3_ANC_MODE_SETTING_AO (0x16)  //降噪切换手势设置为降噪和通透
#define EVENT_INFO2_ANC_ADAPT_PARA (0x09)  //自适应降噪曲线选择
#define EVENT_INFO2_BASS_BOOST (0x0A)  //低音增强设置
#define EVENT_INFO3_BASS_BOOST_TURN_ON (0x01)  //低音增强打开
#define EVENT_INFO3_BASS_BOOST_TURN_OFF (0x02)  //低音增强关闭
#define EVENT_INFO3_BASS_BOOST_SET1 (0x03)  //设置低音增强等级1
#define EVENT_INFO3_LDAC_BOOST_SET2 (0x04)  //设置低音增强等级2
#define EVENT_INFO3_LDAC_BOOST_SET3 (0x05)  //设置低音增强等级3
#define EVENT_INFO3_LDAC_BOOST_SET4 (0x06)  //设置低音增强等级4
#define EVENT_INFO3_LDAC_BOOST_SET5 (0x07)  //设置低音增强等级5
#define EVENT_INFO2_SILENT_UPDATE (0x0B)  //静默升级功能
#define EVENT_INFO3_SILENT_UPDATE_START (0x01)  //静默升级开始
#define EVENT_INFO3_SILENT_UPDATE_END (0x02)  //静默升级成功
#define EVENT_INFO2_SPACE_EFFECT (0x0C)  //空间音效功能
#define EVENT_INFO3_SPACE_EFFECT_OPEN (0x01)  //空间音效打开
#define EVENT_INFO3_SPACE_EFFECT_CLOSE (0x02)  //空间音效关闭
#define EVENT_INFO1_CUSTOM_LEAK (0x02)  //耳塞贴合度检测
#define EVENT_INFO2_CUSTOM_LEAK_START (0x01)  //耳塞贴合度检测开始
#define EVENT_INFO2_CUSTOM_LEAK_FAILE (0x02)  //耳塞贴合度检测失败
#define EVENT_INFO3_CUSTOM_LEAK_FAIL_NO_WEAR (0x01)  //耳塞贴合度佩戴取下失败
#define EVENT_INFO3_CUSTOM_LEAK_FAIL_SCO (0x02)  //耳塞贴合度通话打断失败
#define EVENT_INFO3_CUSTOM_LEAK_FAIL_LOOSE (0x03)  //耳塞贴合度阈值不足失败
#define EVENT_INFO1_ONESHOT_ANC (0x03)  //耳道自适应ANC
#define EVENT_INFO2_ONESHOT_ANC_TRUE_ON (0x01)  //耳道自适应ANC打开
#define EVENT_INFO2_ONESHOT_ANC_TRUE_OFF (0x02)  //耳道自适应ANC关闭
#define EVENT_INFO2_ONESHOT_ANC_START (0x03)  //耳道自适应ANC检测开始
#define EVENT_INFO2_ONESHOT_ANC_FAILE (0x04)  //耳道自适应ANC检测失败
#define EVENT_INFO3_ONESHOT_FAIL_NO_WEAR (0x01)  //耳道自适应佩戴取下失败
#define EVENT_INFO3_ONESHOT_FAIL_SCO (0x02)  //耳道自适应通话打断失败
#define EVENT_INFO3_ONESHOT_FAIL_EAR (0x03)  //耳道自适应降噪量不足失败
#define EVENT_INFO1_EQ (0x04)  //EQ调节
#define EVENT_INFO2_EQ_CUSTOM (0x01)  //用户自定义EQ
#define EVENT_INFO2_EQ_SET_STYLE (0x02)  //预设EQ风格
#define EVENT_INFO3_EQ_SYTLE_BANLANCED (0x01)  //设定EQ风格平衡
#define EVENT_INFO3_EQ_SYTLE_VOICE (0x02)  //设定EQ风格人声
#define EVENT_INFO3_EQ_SYTLE_MORE_TREBLE (0x03)  //设定EQ风格高音增强
#define EVENT_INFO3_EQ_SYTLE_MORE_BASS (0x04)  //设定EQ风格低音增强
#define EVENT_INFO1_ANC_ADAPT_REAL_TIME (0x05)  //实时自适应ANC
#define EVENT_INFO2_ANC_ADAPT_REAL_TIME_SUCCEE (0x01)  //实时自适应ANC状态检测成功
#define EVENT_INFO2_ANC_ADAPT_REAL_TIME_FAIL (0x02)  //实时自适应ANC状态检测失败
#define EVENT_INFO1_MIC_GAIN (0x06)  //MIC增益变化
#define EVENT_INFO2_MIC_GAIN_SUPPRESS (0x01)  //触发风噪MIC抑制
#define EVENT_INFO3_MIC_GAIN_SUPPRESS_LOW (0x01)  //触发风噪MIC抑制低
#define EVENT_INFO3_MIC_GAIN_SUPPRESS_MID (0x02)  //触发风噪MIC抑制中
#define EVENT_INFO3_MIC_GAIN_SUPPRESS_HIGH (0x03)  //触发风噪MIC抑制高
#define EVENT_INFO2_HOWL_SUPPRESS (0x02)  //触发啸叫抑制
#define EVENT_ID_CONNECT (0xA3)  //连接类行为
#define EVENT_INFO1_DEVICE_CONNECT (0x01)  //连接设备类型（厂商ID需要写入）
#define EVENT_INFO2_IOS_CONNECT (0x01)  //IOS设备连接
#define EVENT_INFO2_OTHER_CONNECT (0x02)  //非IOS设备连接
#define EVENT_INFO1_CODEC (0x02)  //编码格式使用
#define EVENT_INFO2_CODEC_LHDC (0x01)  //音乐使用LHDC编码
#define EVENT_INFO2_CODEC_LDAC (0x02)  //音乐使用LDAC编码
#define EVENT_INFO1_CONNECT_DUAL (0x03)  //双连接行为
#define EVENT_INFO2_CONNECT_DUAL (0x01)  //连接上第二个设备
#define EVENT_ID_POWER_BOX (0xA4)  //电源类与充电盒
#define EVENT_INFO1_BOX (0x01)  //充电盒
#define EVENT_INFO2_BOX_VERSION (0x01)  //充电盒版本号
#define EVENT_INFO2_EAR_CLOSE_OUT (0x02)  //耳机关盖状态出盒
#define EVENT_INFO2_EAR_OPEN_BOX (0x03)  //充电盒开盖动作
#define EVENT_INFO1_POWER (0x02)  //电源用量
#define EVENT_INFO2_IDLE_TIMEOUT (0x01)  //待机超时
#define EVENT_INFO3_L_STANDBY_TIMEOUT_POWER_OFF (0x01)  //左耳待机超时关机
#define EVENT_INFO3_R_STANDBY_TIMEOUT_POWER_OFF (0x02)  //右耳待机超时关机
#define EVENT_INFO2_BAT_LOW (0x02)  //电量耗尽
#define EVENT_INFO3_L_BATTRY_RUNS_OUT (0x01)  //左耳电池电量耗尽
#define EVENT_INFO3_R_BATTRY_RUNS_OUT (0x02)  //右耳电池电量耗尽
#define EVENT_INFO2_INBOX_BAT (0x03)  //耳机入盒电量（低电关机时需要打点）
#define EVENT_INFO3_L_IN_BOX_BATTRY_INFO (0x01)  //左耳入盒电量
#define EVENT_INFO3_R_IN_BOX_BATTRY_INFO (0x02)  //右耳入盒电量
#define EVENT_ID_UX_BT_PAIRING (0xA5)  //配对类行为
#define EVENT_INFO1_BT_PAIRING_STATUS (0x04)  //配对连接行为
#define EVENT_BT_ENTER_PAIRING (0x01)  //进入配对
#define EVENT_INFO3_BT_ENTER_PAIRING_LEFT (0x00)  //左耳进入配对
#define EVENT_INFO3_BT_ENTER_PAIRING_RIGHT (0x01)  //右耳进入配对
#define EVENT_INFO2_BT_ENTER_PAIRING_CONNECTED (0x02)  //与手机连接成功
#define EVENT_INFO3_BT_ENTER_PAIRING_CONNECTED_LEFT (0x00)  //左耳配对连接成功
#define EVENT_INFO3_BT_ENTER_PAIRING_CONNECTED_RIGHT (0x01)  //右耳配对连接成功
#define EVENT_INFO2_BT_ENTER_PAIRING_NO_CONNECTED (0x03)  //配对状态超时未连接
#define EVENT_INFO3_BT_ENTER_PAIRING_NO_CONNECTED_LEFT (0x00)  //左耳配对状态超时未连接
#define EVENT_INFO3_BT_ENTER_PAIRING_NO_CONNECTED_RIGHT (0x01)  //右耳配对状态超时未连接
#define EVENT_ID_UX_APP (0xA6)  //APP连接事件
#define EVENT_INFO1_APP_CONNECTED_STATUS (0x01)  //APP连接状态
#define EVENT_INFO2_APP_CONNECTED_WITH_IOS (0x02)  //IOS设备APP连接
#define EVENT_INFO2_APP_CONNECTED_WITH_ANDROID (0x03)  //android 设备APP连接
#define EVENT_INFO2_DIRAC_EFFECT (0x0D) //dirac音效功能
#define EVENT_INFO3_DIRAC_EFFECT_OPEN (0x01) //dirac音效打开
#define EVENT_INFO3_DIRAC_EFFECT_CLOSE (0x02) //dirac音效关闭

void mass_data_dot_add_item(MASS_EVENT_ITEM e_item);
void mass_data_dot_add_item_no_time(MASS_EVENT_ITEM e_item, int info);
void mass_data_dot_add_event_info(const uint8_t evtId,const uint8_t info1,const uint8_t info2,const uint8_t info3);
void mass_data_dot_add_event_info_no_time(const uint8_t evtId,const uint8_t info1,const uint8_t info2,const uint8_t info3, int info4);
void mass_data_dot_flush_data(void);
void mass_data_dot_init(void);
int mass_data_dot_get_vaild_dataLen(void);
MASS_DATA_ITEM* mass_data_dot_get_vaild_data(void);
void mass_data_dot_test(void);
void mass_data_audio_quality_dot(void);
void mass_data_seq_err_dot(void);
void mass_data_codec_type_dot(void);
void mass_data_fir_delect_dot(bool status);
#endif

#ifdef __cplusplus
}
#endif




#endif


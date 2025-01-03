#ifndef __ICP1205_H__
#define __ICP1205_H__

#include "stdint.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BIT_MASK(left, right)    (((1 << ((left) - (right) + 1)) - 1) << (right))

///////////////////////////////////////////
//       ICP1205
///////////////////////////////////////////
#define      ICP1205_CHRG_CON1                    0x0000
#define      ICP1205_CHRG_CON2                    0x0001
#define      ICP1205_CHRG_CON3                    0x0002
#define      ICP1205_CHRG_CON4                    0x0003
#define      ICP1205_CHRG_STS1                    0x0004
#define      ICP1205_CHRG_STS2                    0x0005
#define      ICP1205_CHRG_STS3                    0x0006
#define      ICP1205_CHRG_STS4                    0x0007
#define      ICP1205_WDT_CON                      0x0008
#define      ICP1205_SHIP_CON                     0x0009
#define      ICP1205_CRCOM_CON1                   0x000a
#define      ICP1205_CRCOM_CON2                   0x000b
#define      ICP1205_CRCOM_CHR_DAT                0x000c
#define      ICP1205_CRCOM_WORD_DAT               0x000d
#define      ICP1205_CRCOM_TDAT                   0x000f
#define      ICP1205_COMM_CON                     0x0010
#define      ICP1205_GPIO_CON                     0x0011
#define      ICP1205_REV_ANA1                     0x0012
#define      ICP1205_REV_DAT1                     0x0014
#define      ICP1205_REV_DAT2                     0x0015
#define      ICP1205_REV_DAT3                     0x0016
#define      ICP1205_REV_DAT4                     0x0017
#define      ICP1205_INT_EN                       0x0020
#define      ICP1205_INT_STAT1                    0x0021
#define      ICP1205_INT_STAT2                    0x0022
#define      ICP1205_INT_STAT3                    0x0023
#define      ICP1205_INT_MASK1                    0x0024
#define      ICP1205_INT_MASK2                    0x0025
#define      ICP1205_INT_MASK3                    0x0026
#define      ICP1205_CHIP_INFO                    0x0030

//////////////////////////////////////////////////////////////////

// ICP1205_CHRG_CON1
#define CHRG_CON1_CV_MASK          BIT_MASK(6, 4)
#define CHRG_CON1_ITERM_MASK       BIT_MASK(3, 3)
#define CHRG_CON1_NTC_MASK         BIT_MASK(2, 2)
#define CHRG_CON1_RECHARGE_MASK    BIT_MASK(1, 1)
#define CHRG_CON1_CHRG_EN_MASK      BIT_MASK(0, 0)

//ICP1205_CHRG_CON2
#define CHRG_CON2_FAST_CC_MASK    BIT_MASK(7, 4)
#define CHRG_CON2_NOR_CC_MASK     BIT_MASK(3, 0)

// ICP1205_CHRG_STS1
#define CHRG_STS1_CHRG_ERR_MASK    BIT_MASK(3, 3)
#define CHRG_STS1_CHRG_STS_MASK    BIT_MASK(2, 0)

// ICP1205_CHRG_STS2
#define CHRG_STS2_OVP_STS_MASK        BIT_MASK(6, 6)
#define CHRG_STS2_SC_STS_MASK         BIT_MASK(5, 5)
#define CHRG_STS2_BAT_3P3_CMP_MASK    BIT_MASK(4, 4)
#define CHRG_STS2_VIN_4P4_CMP_MASK    BIT_MASK(3, 3)
#define CHRG_STS2_VIN_3P3_CMP_MASK    BIT_MASK(2, 2)
#define CHRG_STS2_VIN_DET_MASK        BIT_MASK(0, 0)

// ICP1205_COMM_CON
#define COMM_CON_DIR_MASK    BIT_MASK(2, 2)


#define CHRGSTS3_VIN2BAT_0P15CMP (0x1u<<1)

#define INT1_PLGIN_FLG          (0x1u<<0)      
#define INT1_PLGOUT_FLG         (0x1u<<1)      
#define INT1_CHRGERR_FLG        (0x1u<<2)       
#define INT1_WDTOVTIME_FLG      (0x1u<<4)      
#define INT1_BATLOW_FLG         (0x1u<<5)      
#define INT1_GP0CH_FLG          (0x1u<<6)      
#define INT1_CHRGFIN_FLG        (0x1u<<7)      

#define INT2_CHRGSTS_CH_FLG     (0x1u<<0)      
#define INT2_CCCV_TIMEOUT_FLG   (0x1u<<1)      
#define INT2_TRCKL_TIMEOUT_FLG  (0x1u<<2)      
#define INT2_NTC_FLG            (0x1u<<3)      
#define INT2_CVCHRG_FLG         (0x1u<<4)      
#define INT2_0P15CMP_FLG        (0x1u<<5)      
#define INT2_0P35CMP_FLG        (0x1u<<6)      
#define INT2_ITERM_FLG          (0x1u<<7)      

#define INT3_KEYDN_FLG          (0x1u<<0)       
#define INT3_KEYUP_FLG          (0x1u<<1)       
#define INT3_CRRXCMD_FLG        (0x1u<<2)       
#define INT3_CRRXERR_FLG        (0x1u<<3)       
#define INT3_TRCOM_FLG          (0x1u<<4)       


#define INT1_PLGIN_MSK          (0x1u<<0)      
#define INT1_PLGOUT_MSK         (0x1u<<1)      
#define INT1_CHRGERR_MSK        (0x1u<<2)      
#define INT1_ANARDY_MSK         (0x1u<<3)      
#define INT1_WDTOVTIME_MSK      (0x1u<<4)      
#define INT1_BATLOW_MSK         (0x1u<<5)      
#define INT1_GP0CH_MSK          (0x1u<<6)      
#define INT1_CHRGFIN_MSK        (0x1u<<7)      

#define INT2_CHRGSTS_CH_MSK     (0x1u<<0)       
#define INT2_CCCV_TIMEOUT_MSK   (0x1u<<1)       
#define INT2_TRCKL_TIMEOUT_MSK  (0x1u<<2)       
#define INT2_NTC_MSK            (0x1u<<3)       
#define INT2_CVCHRG_MSK         (0x1u<<4)       
#define INT2_0P15CMP_MSK        (0x1u<<5)       
#define INT2_0P35CMP_MSK        (0x1u<<6)       
#define INT2_ITERM_MSK          (0x1u<<7)      

typedef enum en_icp1205_normal_cc_sel   
{
    NorCc25mA  = 0u,               ///< 
    NorCc30mA  = 1u,               ///< 
    NorCc35mA  = 2u,               ///< 
    NorCc40mA  = 3u,               ///< 
    NorCc45mA  = 4u,               ///< 
    NorCc50mA  = 5u,               ///< 
    NorCc55mA  = 6u,               ///< 
    NorCc60mA  = 7u,               ///< 
    NorCc75mA  = 8u,               ///< 
    NorCc90mA  = 9u,               ///< 
    NorCc105mA  = 10u,               ///< 
    NorCc130mA  = 11u,               ///< 
    NorCc145mA  = 12u,               ///< 
    NorCc150mA  = 13u,               ///< 
    NorCc155mA  = 14u,               ///< 
    NorCc160mA  = 15u,               ///< 
}en_icp1205_normal_cc_sel_t;

typedef enum en_icp1205_fast_cc_sel   
{
    FastCc25mA  = (0u<<4),               ///< 
    FastCc30mA  = (1u<<4),               ///< 
    FastCc35mA  = (2u<<4),               ///< 
    FastCc40mA  = (3u<<4),               ///< 
    FastCc45mA  = (4u<<4),               ///< 
    FastCc50mA  = (5u<<4),               ///< 
    FastCc55mA  = (6u<<4),               ///< 
    FastCc60mA  = (7u<<4),               ///< 
    FastCc75mA  = (8u<<4),               ///< 
    FastCc90mA  = (9u<<4),               ///< 
    FastCc105mA  =(10u<<4),               ///< 
    FastCc120mA  =(11u<<4),               ///< 
    FastCc135mA  =(12u<<4),               ///< 
    FastCc150mA  =(13u<<4),               ///< 
    FastCc165mA  =(14u<<4),               ///< 
    FastCc180mA  =(15u<<4),               ///< 
}en_icp1205_fast_cc_sel_t;

typedef enum en_icp1205_chrg_cv_sel   
{
    Cv4100mV  = 0u<<4,               ///< 
    Cv4150mV  = 1u<<4,               ///< 
    Cv4200mV  = 2u<<4,               ///< 
    Cv4250mV  = 3u<<4,               ///< 
    Cv4300mV  = 4u<<4,               ///< 
    Cv4350mV  = 5u<<4,               ///< 
    Cv4400mV  = 6u<<4,               ///< 
    //Cv4400mV  = 7u<<4,               ///< 
}en_icp1205_chrg_cv_sel_t;

typedef enum en_icp1205_chrg_sts
{
    CHARGE_IDLE   = 0u,
    CHARGE_PRE    = 2u,
    CHARGE_FAST   = 3u,
    CHARGE_NORMAL = 4u,
    CHARGE_DELAY  = 5u,
    CHARGE_DONE   = 6u,
    CHARGE_ERR    = 7u,
} en_icp1205_chrg_sts_t;

typedef enum {
    PASSTHROUGH_DIR_RECEIVE = 0,
    PASSTHROUGH_DIR_SEND,
} icp1205_PASSTHROUGH_DIR_T;

#define ICP1205_CV_MIN    (4100)
#define ICP1205_CV_MAX    (4400)
#define ICP1205_CV_STEP    (50)

#define ICP1205_NORMAL_CC_MIN    (25)
#define ICP1205_NORMAL_CC_MID    (60)
#define ICP1205_NORMAL_CC_MAX    (180)
#define ICP1205_NORMAL_CC_STEP1    (5)
#define ICP1205_NORMAL_CC_STEP2    (15)
#define ICP1205_NORMAL_CC_MID_SEL    (0x7)

#define ICP1205_FAST_CC_MIN    (25)
#define ICP1205_FAST_CC_MID    (60)
#define ICP1205_FAST_CC_MAX    (180)
#define ICP1205_FAST_CC_STEP1    (5)
#define ICP1205_FAST_CC_STEP2    (15)
#define ICP1205_FAST_CC_MID_SEL    (0x7)

#ifdef __cplusplus
}
#endif

#endif



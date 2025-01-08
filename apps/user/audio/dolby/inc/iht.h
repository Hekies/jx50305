/******************************************************************************
 * This program is protected under international and U.S. copyright laws as
 * an unpublished work. This program is confidential and proprietary to the
 * copyright owners. Reproduction or disclosure, in whole or in part, or the
 * production of derivative works therefrom without the express permission of
 * the copyright owners is prohibited.
 *
 *                Copyright (C) 2020-2024 by Dolby Laboratories.
 *                            All rights reserved.
 ******************************************************************************/

/** @file */

#ifndef IHT_H
#define IHT_H

#include <stddef.h>

#define IHT_DISABLE_EXT_LOGFUNC

/** @defgroup version Version Information
 * This is the API for discovering the version number of
 * the intelligent head tracking (IHT) library.
 * @{ */
/**
 * This macro is a string which states the version of this API. */
#define IHT_VERSION       "1.5.2"

/**
 * Get the version string of the API which the IHT library expects to be
 * used with.
 *
 * @return Version information string. */
const char *iht_get_version(void);


/**
 * Specifies the properties of input sensor data
 */
#define IHT_SENSOR_DATA_BLOCK_SIZE_DEFAULT  (  1u)
#define IHT_SENSOR_DATA_SAMPLERATE_DEFAULT  ( 20u)
#define IHT_SENSOR_DATA_SAMPLERATE_VAL_MIN  ( 20u)
#define IHT_SENSOR_DATA_SAMPLERATE_VAL_MAX  (208u)

#define IHT_MODE_EARBUDS                    (0)
#define IHT_MODE_PHONE                      (1)
#define IHT_MODE_FULL                       (2)

/**
 * IHT initialization information
 *
 * This structure is used to store information required during IHT
 * initialization. The fields of this structure must be configured
 * properly to initialize IHT successfully and correctly. For the
 * usage of each field, please refer to field descriptions.
 */
typedef struct
{
   /**
    * @brief Sample rate of the input sensor signal (in Hertz)
    *
    * Valid values are [IHT_SENSOR_DATA_SAMPLERATE_VAL_MIN, IHT_SENSOR_DATA_SAMPLERATE_VAL_MAX].
    * The behavior of value outside the range is undefined.
    */
    unsigned long    sample_rate;

    /**
    * @brief IHT mode
    *
    * The IHT processing mode will be set to:
    * 0: User mode. In this mode, IHT will take wearble devices quaternion and accelerator as input and
    *    output rotation vector or YPR, as well as raw gyroscope data.
    * 1: Device mode. In this mode, IHT will take raw user gyroscope, device gyroscope, device acceleration
    *    and rotation vector as input, and give YPR as output.
    * 2: Full mode. In this mode, IHT will take user gyroscope and accelration as well as device gyroscope
    *    and acceleration as input and give YPR as output.
    */
    int mode;
} iht_init_info;



/**
 * Opaque type representing an instance of the intelligent head-tracking
 * (IHT) library. Use ith_init() to obtain a valid instance handle.
 */
typedef struct iht_state_s iht_state;



/**
 * @brief Query IHT persistent memory requirements
 * Returns the amount of memory required for an instance of IHT.
 * Returns 0 if the configuration is invalid.
 *
 * @returns                     Size of memory required to store IHT state.
  *
 * @param p_info                IHT initialization information.
 */
size_t
iht_query_memory
    (const iht_init_info *p_info
    );



/**
 * @brief Initialize IHT
 * This function creates a new IHT instance.
 * p_mem must point to the amount of memory as returned by iht_query_memory().
 * The returned value is the IHT state handle which should be passed to
 * iht_process().
 * The returned pointer will not necessarily be the same as p_mem.
 *
 * @returns                     Instance of IHT state structure.
 *
 * @param p_info                [IN] IHT initialization information.
 * @param p_mem                 [IN] Memory pointer with allocated size for IHT state.
 */
iht_state *
iht_init
    (const iht_init_info  *p_info
    ,void                 *p_mem
    );


/**
 * @brief Clean up any resources owned by this IHT instance.
 *
 * @param p_iht Instance of IHT state structure.
 */
void
iht_close
    (iht_state       *p_iht
    );


/**
 * @brief Reset IHT history state
 * This function is used to clear history data of IHT state and
 * reset internal reference-axis and head-rotation calculation
 * parameters to its default values.
 *
 * @param p_iht                 [IN] Instance of IHT state structure.
 */
void
iht_reset
    (iht_state      *p_iht
    );

/**
 * @brief This function is used to manually set reference axis for
 * head-rotation angle calculation, will take effect immediately.
 *
 * @param p_iht                 [IN] Instance of IHT state structure.
 */
void
iht_ref_axis_set
    (iht_state      *p_iht
    );

/** @name IHT re-centering speed set
 * @{ */

/**
 * @brief Sets the angular speed of recentering
 *
 * ### INPUT RANGE
 *  - [0.25, 180] degree/second
 *    - This is represented as a fixed point number with IHT_RECENTER_SPEED_FRAC_BITS
 *      fractional bits. The raw values are in [IHT_RECENTER_SPEED_MIN, IHT_RECENTER_SPEED_MAX]
 *
 * ### DEFAULT VALUE
 *  - 15 degree/second
 *
 * ### NOTE
 *  - Invalid values of input will be clipped to the range.

 *
 * @param p_iht                 Instance of iht state structure.
 * @param nb_bands              Number of bands of data supplied to the intelligent equalizer.
 */

void
iht_recenter_speed_set
    (      iht_state   *p_iht
    ,      int          speed
    );

#define IHT_RECENTER_SPEED_FRAC_BITS (2u)
#define IHT_RECENTER_SPEED_DEFAULT   (60)
#define IHT_RECENTER_SPEED_MIN       (1)
#define IHT_RECENTER_SPEED_MAX       (720)

/** @} */

/**
 * @name IHT Process Enable
 * @{ */

/**
 * @brief Enables or disables for the IHT. If disabled, the input will be directly transform to output.
 *
 * ### INPUT RANGE
 *  - 0 - IHT is disabled.
 *  - !0 - IHT is enabled.
 *
 * ### DEFAULT VALUE
 *  - 1
 *
 * @param p_iht                 Instance of iht state structure.
 * @param value                 IHT enable select.
 */

void
iht_process_enable_set
    (iht_state  *p_iht
    ,int         value
    );

/** @} */

/**
 * @name IHT Device Process Enable
 * @{ */

/**
 * @brief Enables or disables for the IHT device process.
 *
 * ### INPUT RANGE
 *  - 0 - IHT device process is disabled.
 *  - !0 - IHT device process is enabled.
 *
 * ### DEFAULT VALUE
 *  - 1
 *
 * ### NOTE
 *  - Depends on the mode set in init_info.
      mode = 0: This setting won't have influence.
      mode = 1: If device process is disabled, the whole IHT will be disabled.
      mode = 2: If device process is disabled, the device process of IHT will be disabled.
 *
 * @param p_iht                 Instance of iht state structure.
 * @param value                 IHT enable select.
 */

void
iht_device_process_enable_set
    (iht_state  *p_iht
    ,int         value
    );

/** @} */

/** @defgroup stability detection
 * Stability detection automatically re-center after the effective sensor data keep stable for
 * a constant time.
 * @{ */

/**
 * @name IHT Stability Threshold set
 * @{ */

/**
 * @brief Set the threshold of stablitily detection. The effective sensor data difference in degree doesn't
 *  exceed this stability detection threshold will be considered as stable.
 *
 * ### INPUT RANGE
 * - [0.5, 10] degree
 *    - This is represented as a fixed point number with IHT_STABILITY_THRESHOLD_FRAC_BITS
 *      fractional bits. The raw values are in [IHT_STABILITY_THRESHOLD_MIN, IHT_STABILITY_THRESHOLD_MAX]
 *
 * ### DEFAULT VALUE
 *  - IHT_STABILITY_THRESHOLD_DEFAULT
 *
 * ### NOTE
 *  - Invalid values of input will be clipped to the range.
 *
 * @param p_iht                 Instance of iht state structure.
 * @param threshold             Threshold value for stability detection.
 */

void
iht_stability_threshold_set
    (iht_state  *p_iht
    ,int         threshold
    );

#define IHT_STABILITY_THRESHOLD_FRAC_BITS   (  7u)
#define IHT_STABILITY_THRESHOLD_DEFAULT     ( 384)  /*  3.0 Degree  */
#define IHT_STABILITY_THRESHOLD_MIN         (  64)  /*  0.5 Degree  */
#define IHT_STABILITY_THRESHOLD_MAX         (1280)  /* 10.0 Degrees */

/** @} */

/**
 * @name IHT Stability Time set
 * @{ */

/**
 * @brief Specifies the time constant of stabililty detection before the re-centering process is started.
 *  If the effective sensor data is stable for stability time, re-centering will be triggered.
 *
 * ### INPUT RANGE
 * - [IHT_STABILITY_TIME_MIN, IHT_STABILITY_TIME_MAX] second
 *
 * ### DEFAULT VALUE
 * - IHT_STABILITY_TIME_DEFAULT
 *
 * ### NOTE
 *  - Invalid values of input will be clipped to the range.
 *  - Set stablility time to 0 will disable the stability detection and re-centering will be always triggered.
 *
 * @param p_iht                 Instance of iht state structure.
 * @param time                  Time-constant value for keep-still-for-a-while action.
 */

void
iht_stability_time_set
    (iht_state  *p_iht
    ,int         time
    );

#define IHT_STABILITY_TIME_FRAC_BITS   (4u)
#define IHT_STABILITY_TIME_DEFAULT     (80)   /*  5 seconds */
#define IHT_STABILITY_TIME_MIN         (0)   /*  0 second  */
#define IHT_STABILITY_TIME_MAX         (160)   /* 10 seconds */

/** @} */

/** @} */

/** @defgroup walk detection
 *  Walk detection use acceleration to get confidence of walk. The direction of
    walk is generated from user acceleration but not from device acceleration.
 * @{ */

/**
 * @name IHT Walk Detection Enable
 * @{ */

/**
 * @brief Enables or disables for the walk detection.
 *
 * ### INPUT RANGE
 *  - 0 - IHT walking detection process is disabled.
 *  - !0 - IHT walking detection process is enabled.
 *
 * ### DEFAULT VALUE
 *  - 1
 *
 * ### NOTE
 *  - Disable walk detection will make IHT unreachable to walking state.
 *
 * @param p_iht                 Instance of iht state structure.
 * @param value                 IHT enable select.
 */

void
iht_walk_detection_enable_set
    (iht_state  *p_iht
    ,int         value
    );

/** @} */

/** @name Walk Detection Sensitivity
 * The Walk Detection sensitivity decides the threshold the detector use to
 * determine the confidence of walking. The higher amount will give a lower
 * threshold to reach higher sensitivity, which means motion will be easier
 * be detected as walk.
 * @{ */

/**
 * @brief Sets the sensitivity amount of the Walk Detection.
 *
 * ### INPUT RANGE
 *  - [IHT_WALK_DETECTION_SENSITIVITY_AMOUNT_MIN, IHT_WALK_DETECTION_SENSITIVITY_AMOUNT_MAX]
 *
 * ### DEFAULT VALUE
 *  - IHT_WALK_DETECTION_SENSITIVITY_AMOUNT_DEFAULT
 *
 * ### NOTE
 *  - Values given outside of the specified range will be clipped.
 *
 * @param p_iht            Instance of iht state structure.
 * @param value            Walk detection sensitivity amount.
 */
void
iht_walk_detection_sensitivity_amount_set
    (iht_state *p_iht
    ,int        value
    );

#define IHT_WALK_DETECTION_SENSITIVITY_AMOUNT_MIN       (1)
#define IHT_WALK_DETECTION_SENSITIVITY_AMOUNT_MAX       (16)
#define IHT_WALK_DETECTION_SENSITIVITY_AMOUNT_DEFAULT   (7)

/** @} */

/**
 * @name IHT Walk Detection State Get
 * @{ */

/**
 * @brief Get the Walking state from walking detector
 *
 * ### NOTE
 *  - For IHT_MODE_EARBUDS, walking state from earbuds is valid.
 *  - For IHT_MODE_PHONE, walking state from phone is valid.
 *  - For IHT_MODE_FULL, both states are valid.
 *
 * @param p_iht                 Instance of iht state structure.
 * @param p_motion_state_user   IHT walking state from earbuds.
 * @param p_motion_state_user   IHT walking state from phone.
 */

void
iht_walk_detection_state_get
    (iht_state  *p_iht
    ,int        *p_walking_state_user
    ,int        *p_walking_state_device
    );

#define IHT_WALK_DETECTION_STATE_NON_WALK   (0)
#define IHT_WALK_DETECTION_STATE_WALK       (1)

/** @} */

/** @} */

/**
 * @name IHT Head tilt Threshold set.
 * This threshold decides the behavior of angle based re-centering on tilt angles. Absolute
 * tilt angle larger than the threshold will start to recenter, 15 degree larger than the
 * threshold will be re-centered to zero degree.
 * @{ */

/**
 * @brief Set the threshold of head tilt angle.
 *
 * ### INPUT RANGE
 * - [15, 75] degrees
 *    - This is represented as a fixed point number with IHT_HEAD_TILT_THRESHOLD_FRAC_BITS
 *      fractional bits. The raw values are in [IHT_HEAD_TILT_THRESHOLD_MIN, IHT_HEAD_TILT_THRESHOLD_MAX]
 *
 * ### DEFAULT VALUE
 *  - IHT_HEAD_TILT_THRESHOLD_DEFAULT
 *
 * ### NOTE
 *  - Invalid values of input will be clipped to the range.
 *
 * @param p_iht                 Instance of iht state structure.
 * @param threshold             Threshold value for head tilt re-centering.
 */

void
iht_head_tilt_threshold_set
    (iht_state *p_iht
    ,int        threshold
    );

#define IHT_HEAD_TILT_THRESHOLD_FRAC_BITS   (2u)
#define IHT_HEAD_TILT_THRESHOLD_DEFAULT     (120)  /*  30.0 Degree  */
#define IHT_HEAD_TILT_THRESHOLD_MIN         (60)   /*  15.0 Degree  */
#define IHT_HEAD_TILT_THRESHOLD_MAX         (300)  /*  75.0 Degrees */

/** @} */


/** @name Device yaw speed rate threshold set
 *  The device yaw speed larger than some times of user yaw speed won't be considered as
 *  valid data.
 * @{ */

/**
 * @brief Sets the rate threshold that device yaw speed divide by user yaw speed.
 *
 * ### INPUT RANGE
 *  - [IHT_DEV_YAW_SPEED_RATE_THRESHOLD_MIN, IHT_DEV_YAW_SPEED_RATE_THRESHOLD_MAX]
 *
 * ### DEFAULT VALUE
 *  - IHT_DEV_YAW_SPEED_RATE_THRESHOLD_DEFAULT
 *
 * ### NOTE
 *  - Values given outside of the specified range will be clipped.
 *
 * @param p_iht            Instance of iht state structure.
 * @param value            rate threshold of device yaw speed divide by user yaw speed.
 */
void
iht_dev_yaw_speed_rate_threshold_set
    (iht_state *p_iht
    ,int        value
    );

#define IHT_DEV_YAW_SPEED_RATE_THRESHOLD_FRAC_BITS (4)
#define IHT_DEV_YAW_SPEED_RATE_THRESHOLD_MIN       (1)
#define IHT_DEV_YAW_SPEED_RATE_THRESHOLD_MAX       (1024)
#define IHT_DEV_YAW_SPEED_RATE_THRESHOLD_DEFAULT   (64)

/** @} */


#define IHT_GYROSCOPE_DATA_SIZE                     (3)
#define IHT_GYROSCOPE_DATA_FRAC_BITS                (21)
#define IHT_GYROSCOPE_DATA_DEFAULT                  {0, 0, 0}
#define IHT_GYROSCOPE_DATA_VALUE_MIN                (-1370386641)
#define IHT_GYROSCOPE_DATA_VALUE_MAX                ( 1370386641)

#define IHT_ACCELEROMETER_DATA_SIZE                 (3)
#define IHT_ACCELEROMETER_DATA_FRAC_BITS            (25)
#define IHT_ACCELEROMETER_DATA_DEFAULT              {0, 0, 0x139EB851}
#define IHT_ACCELEROMETER_DATA_VALUE_MIN            (-0x4E7AE147)
#define IHT_ACCELEROMETER_DATA_VALUE_MAX            ( 0x4E7AE147)

#define IHT_YPR_DATA_SIZE                           (3)
#define IHT_YPR_FRAC_BITS                           (7)
#define IHT_YPR_DEFAULT                             {0, 0, 0}
#define IHT_YPR_VALUE_MIN                           (-0x5A00)
#define IHT_YPR_VALUE_MAX                           ( 0x5A00)

#define IHT_QUATERNION_DATA_SIZE                    (4)
#define IHT_QUATERNION_FRAC_BITS                    (15)
#define IHT_QUATERNION_VALUE_DEFAULT                {0x7FFF, 0, 0, 0}
#define IHT_QUATERNION_VALUE_MIN                    (-0x8000)
#define IHT_QUATERNION_VALUE_MAX                    ( 0x7FFF)

#define IHT_ROTATION_VECTOR_DATA_SIZE               (3)
#define IHT_ROTATION_VECTOR_FRAC_BITS               (28)
#define IHT_ROTATION_VECTOR_DEFAULT                 {0, 0, 0}
#define IHT_ROTATION_VECTOR_MIN                     (-843314856)
#define IHT_ROTATION_VECTOR_MAX                     (843314856)

/**
 * @brief Perform inteligent head-tracking
 *
 * ### BEHAVIORS WHEN IHT IS DISABLED
 * Mode IHT_MODE_EARBUDS
 * - Input user quaternion will be transformed to output rotation vector, output YPR
 * - and output dummy gyroscope.
 * Mode IHT_MODE_PHONE
 * - Input user rotation vector will be transformed to output YPR
 * Mode IHT_MODE_FULL
 * - Input user quaternion will be transformed to output YPR
 *
 * ### INPUT RANGE
 * Dummy Gyroscope.
 * - The unit of input gyroscope data is rad/s.
 * - The valid range of this field is
 *     [IHT_GYROSCOPE_DATA_VALUE_MIN, IHT_GYROSCOPE_DATA_VALUE_MAX].
 * Accelerometer
 * - The unit of input accelerometer data is m/s^2.
 * - The valid range of this field is
 *    [IHT_ACCELEROMETER_DATA_VALUE_MIN, IHT_ACCELEROMETER_DATA_VALUE_MAX].
 * Rotation vector
 * - The unit of rotation vector data is rad.
 * - The valid range of this field is
 *    [IHT_ROTATION_VECTOR_MIN, IHT_ROTATION_VECTOR_MAX].
 * Values given outside of the specified range will be clipped.
 *
 * ### OUTPUT RANGE
 * Dummy Gyroscope.
 * - The unit of input gyroscope data is rad/s.
 * - The valid range of this field is
 *     [IHT_GYROSCOPE_DATA_VALUE_MIN, IHT_GYROSCOPE_DATA_VALUE_MAX].
 * Rotation vector
 * - The unit of rotation vector data is rad.
 * - The valid range of this field is
 *     [IHT_ROTATION_VECTOR_MIN, IHT_ROTATION_VECTOR_MAX].
 * Euler angle in YPR
 * - The unit of rotation vector data is degree.
 * - The valid range of this field is
 *     [IHT_YPR_VALUE_MIN, IHT_YPR_VALUE_MAX].
 *
 * ### NOTE
 * - The dummy gyroscope data is not real gyroscope data, it only has mean to IHT
 *   and deliever data in gyroscope format from IHT in IHT_MODE_EARBUDS to IHT in
 *   IHT_MODE_PHONE.
 *
 * @param p_iht                             Instance of iht state structure.
 * @param p_in_user_quarternion             Input quaternion from earbuds, valid for mode IHT_MODE_EARBUDS
 *                                          and IHT_MODE_FULL.
 * @param p_in_user_dummy_gyroscope         Input dummy gyroscope data from iht instance in IHT_MODE_EARBUDS.
 *                                          valid for IHT_MODE_PHONE.
 * @param p_in_user_acceleration            Input accelerometer from earbuds, valid for mode IHT_MODE_EARBUDS
 *                                          and IHT_MODE_FULL. The gravity should be extracted in acceleration.
 * @param p_in_user_acceleration_gravity    Input accelerometer from earbuds, valid for mode IHT_MODE_EARBUDS
 *                                          and IHT_MODE_FULL. The gravity should be contained in acceleration.
 *                                          If given with p_in_user_acceleration, p_in_user_acceleration will be
 *                                          valid and p_in_user_acceleration_gravity will be invalid.
 * @param p_in_device_quarternion           Input quaternion from phone, valid for mode IHT_MODE_PHONE
 *                                          and IHT_MODE_FULL.
 * @param p_in_device_acceleration          Input accelerometer from phone, valid for mode IHT_MODE_PHONE
 *                                          and IHT_MODE_FULL. The gravity should be extracted in acceleration.
 * @param p_in_device_acceleration_gravity  Input accelerometer from phone, valid for mode IHT_MODE_PHONE
 *                                          and IHT_MODE_FULL. The gravity should be contained in acceleration.
 *                                          If given with p_in_device_acceleration, p_in_device_acceleration will be
 *                                          valid and p_in_device_acceleration_gravity will be invalid.
 * @param p_in_rotation_vector              Input rotation vector data from iht instance in IHT_MODE_EARBUDS.
 *                                          valid for IHT_MODE_PHONE.
 * @param p_out_rotation_vector             Output rotation vector data for iht instance in IHT_MODE_PHONE.
 *                                          valid for IHT_MODE_EARBUDS.
 * @param p_out_user_dummy_gyroscope        Output dummy gyroscope data from iht instance in IHT_MODE_PHONE.
 *                                          valid for IHT_MODE_EARBUDS.
 * @param p_out_ypr                         Output YPR data. Valid in IHT_MODE_EARBUDS, IHT_MODE_PHONE and
 *                                          IHT_MODE_FULL. Optional in IHT_MODE_EARBUDS.
 */

void
iht_process
    (      iht_state    *p_iht
    ,const short        *p_in_user_quarternion
    ,const int          *p_in_user_dummy_gyroscope
    ,const int          *p_in_user_acceleration
    ,const int          *p_in_user_acceleration_gravity
    ,const short        *p_in_device_quarternion
    ,const int          *p_in_device_acceleration
    ,const int          *p_in_device_acceleration_gravity
    ,const int          *p_in_rotation_vector
    ,int                *p_out_rotation_vector
    ,int                *p_out_raw_dummy_gyroscope
    ,short              *p_out_ypr
    );


/**
 * @brief Manual Recenteing trigger
 * This function is used to manually trigger re-centering with time constant value
 * of 1 second.
 *
 * @param p_iht             [IN] Instance of IHT state structure.
 *
 * ### NOTE
 *   The parameters before the manual re-centering calling will be restored after re-centering is finished.
 *   Multiple calling of manual re-centering during 1 second of re-centering time will be ignored.
 *   All the IMU sensor data input to Intelligent Head Tracking is ignored during 1 second of re-centering time.
 */
void
iht_manual_recentering_trigger
    (iht_state      *p_iht
    );

#endif /* IHT_H */

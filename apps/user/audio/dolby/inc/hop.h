/******************************************************************************
 * This program is protected under international and U.S. copyright laws as
 * an unpublished work. This program is confidential and proprietary to the
 * copyright owners. Reproduction or disclosure, in whole or in part, or the
 * production of derivative works therefrom without the express permission of
 * the copyright owners is prohibited.
 *
 *                Copyright (C) 2021-2022 by Dolby Laboratories.
 *                            All rights reserved.
 ******************************************************************************/

/** @file */

#ifndef HOP_H
#define HOP_H

/** @defgroup version Version Information
 * This is the API for discovering the version number of
 * the head orientation prediction (HOP) library.
 * @{ */

/**
 * This macro is a string which states the version of this API. */
#define HOP_VERSION       "1.2"

/**
 * Get the version string of the API which the hop library expects to be
 * used with.
 *
 * @return Version information string. */
const char *
hop_get_version
    (void);


/**
 * Specifies the valid frequency range of input sensor data
 */
#define HOP_SENSOR_DATA_SAMPLERATE_DEFAULT  (100)
#define HOP_SENSOR_DATA_SAMPLERATE_MIN      (50)
#define HOP_SENSOR_DATA_SAMPLERATE_MAX      (208)

/**
 * Specifies the lookahead time in milliseconds for head orientation prediction.
 */
#define HOP_LOOKAHEAD_MS_DEFAULT            (100)
#define HOP_LOOKAHEAD_MS_MIN                (0)
#define HOP_LOOKAHEAD_MS_MAX                (200)

/**
 * HOP initialization information
 *
 * This structure is used to store information required during HOP
 * initialization. The fields of this structure must be configured
 * properly to initialize HOP successfully and correctly. For the
 * usage of each field, please refer to field descriptions.
 */
typedef struct
{
    /**
     * @brief Sample rate of the input sensor signal being (in Hertz)
     *
     * Valid values are [HOP_SENSOR_DATA_SAMPLERATE_MIN, HOP_SENSOR_DATA_SAMPLERATE_MAX]. */
    unsigned                        sample_rate;

    /**
    * @brief Lookahead time in milliseconds to do head orientation prediction.
    *
    * Valid values are [HOP_LOOKAHEAD_MS_MIN, HOP_LOOKAHEAD_MS_MAX]. */
    unsigned                        lookahead_ms;
} hop_init_info;

/**
 * Opaque type representing an instance of the head orientation prediction(HOP)
 * library. Use hop_init() to obtain a valid instance handle. */
typedef struct hop_state_s hop_state;

/**
 * @brief Query HOP persistent memory requirements
 * Returns the amount of memory required for an instance of HOP for a
 * particular configuration. Returns 0 if the configuration is invalid.
 *
 * @returns                     Size of memory required to store HOP state.
 *
 * @param p_info                HOP initialization information.
 */
size_t
hop_query_memory
    (const hop_init_info *p_info
    );

/**
 * @brief Query HOP scratch memory requirements
 * Returns the amount of scratch memory required for running hop_process(). This
 * memory does not need to persist between calls to hop_process() and you
 * can freely pass different pointers to each call (for example, you can
 * allocate this memory on the stack).
 *
 * @returns                     Size of scratch memory required to process a
 *                              block with hop_process().
 */
size_t
hop_query_scratch
    (void);


/**
 * @brief Initialize HOP
 * This function creates a new HOP instance.
 * p_mem must point to the amount of memory as returned by hop_query_memory()
 * for this particular p_info.  The returned value is the HOP state
 * handle which should be passed to hop_process().
 * The returned pointer will not necessarily be the same as p_mem.
 *
 *
 * @returns                     Instance of HOP state structure.
 *
 * @param p_info                HOP initialization information.
 * @param p_mem                 Memory pointer with allocated size for HOP state.
 */
hop_state *
hop_init
        (const hop_init_info *p_info
        ,void                *p_mem
        );


/**
 * @brief This function is used to enable or disable HOP process
 *
 * ### BEHAVIORS WHEN HOP IS DISABLED
 *   Prediciton process will be disabled and sensor fusion process still effect.
 *   Prediction related state will be cleared.
 *
 * ### INPUT RANGE
 *  - 0  - HOP is disabled.
 *  - !0 - HOP is enabled.
 *
 * ### DEFAULT VALUE
 *  - 1
 *
 * ### THREADING CONSIDERATIONS
 *   You may enable or disable HOP process at any time by calling
 *   this function from a different thread of hop_process.The new
 *   state will take effect from the next call of hop_process().
 *
 * @param p_hop     Instance of hop state structure.
 * @param value    HOP enable select.
 */
void
hop_enable_set
    (hop_state  *p_hop
    ,int         value
    );

/**
 * ### GYROSCOPE AND ACCELEROMETER
 *   In sensor frame, the x, y and z axes point to the front, left and up. Gyroscopes measure
 *   the angular rate around the x, y and z axes. Accelerometers measure the magnitude of acceleration
 *   in x, y and z axes.
 *
 *
 * ### SENSOR RAW DATA
 *   Sensor raw data consist of tri-axis gyroscopes and accelerometers measurements.
 *   HOP takes sensor raw data as two pointers to two arrays of length HOP_SENSOR_RAW_DATA_SIZE,
 *   represented as two 3-element vectors, in which the data is stored as [x, y, z].
 *
 *
 * ### HEAD ORIENTATION
 *   In the coordinate system of the user's head(referred to as the User Frame), the head orientation is defined as below:
 *    - X-axis points in the direction of the user's nose,
 *    - Y-axis points through the left ear,
 *    - Z-axis points up through the top of the user's head,
 *    - Yaw represents turns around the Z-axis, right is positive
 *    - Pitch represents turns around the Y-axis, up is positive
 *    - Roll represents turns around the X-axis, right is positive
 */

/**
 * Specifies the number of elements used to represent the input sensor raw data.
 */
#define HOP_SENSOR_RAW_DATA_SIZE                    (3)

#define HOP_GYROSCOPE_DATA_FRAC_BITS                (26)
#define HOP_GYROSCOPE_DATA_DEFAULT                  {0, 0, 0}
#define HOP_GYROSCOPE_DATA_VALUE_MIN                (-0x45D02BEA)
#define HOP_GYROSCOPE_DATA_VALUE_MAX                ( 0x45D02BEA)

#define HOP_ACCELEROMETER_DATA_FRAC_BITS            (25)
#define HOP_ACCELEROMETER_DATA_DEFAULT              {0, 0, 0x139EB851}
#define HOP_ACCELEROMETER_DATA_VALUE_MIN            (-0x4E7AE147)
#define HOP_ACCELEROMETER_DATA_VALUE_MAX            ( 0x4E7AE147)

/**
 * Specifies the number of elements used to represent the output data.
 */
#define HOP_OUTPUT_DATA_SIZE                        (3)

#define HOP_YPR_DEGREE_FRAC_BITS                    (7)
#define HOP_YPR_DEGREE_DEFAULT                      {0, 0, 0}
#define HOP_YPR_DEGREE_VALUE_MIN                    (-0x5A00)
#define HOP_YPR_DEGREE_VALUE_MAX                    ( 0x5A00)

#define HOP_QUATERNION_ELEMENT_NUM                  (4)
#define HOP_QUATERNION_FRAC_BITS                    (15)
#define HOP_QUATERNION_VALUE_DEFAULT                {0x7FFF, 0, 0, 0}
#define HOP_QUATERNION_VALUE_MIN                    (-0x8000)
#define HOP_QUATERNION_VALUE_MAX                    ( 0x7FFF)

#define HOP_ACCELEROMETER_OUTPUT_FRAC_BITS          (9)
#define HOP_ACCELEROMETER_OUTPUT_DEFAULT            {0, 0, 0x139E}
#define HOP_ACCELEROMETER_OUTPUT_VALUE_MIN          (-0x4E7A)
#define HOP_ACCELEROMETER_OUTPUT_VALUE_MAX          ( 0x4E7A)


/**
 * @brief Perform sensor fusion and head orientation prediction process.
 * p_scratch must point to the amount of memory requested by hop_query_scratch.
 *
 * ### BEHAVIORS WHEN HOP IS DISABLED
 *    Prediciton process will be disabled and sensor fusion process still effect.
 *    Prediction related state will be cleared.
 *
 * ### DEFAULT VALUES
 *   - HOP_GYROSCOPE_DATA_DEFAULT.
 *   - HOP_ACCELEROMETER_DATA_DEFAULT.
 *   - HOP_QUATERNION_VALUE_DEFAULT.
 *   - HOP_ACCELEROMETER_OUTPUT_DEFAULT.
 *
 * ### INPUT RANGE
 *    The unit of input gyroscope data is rad/s.
 *    The valid range of this field is
 *      [HOP_GYROSCOPE_DATA_VALUE_MIN, HOP_GYROSCOPE_DATA_VALUE_MAX].
 *  - The unit of input accelerometer data is m/s^2.
 *    The valid range of this field is
 *      [HOP_ACCELEROMETER_DATA_VALUE_MIN, HOP_ACCELEROMETER_DATA_VALUE_MAX].
 *    Values given outside of the specified range will be clipped.
 *
 * ### OUTPUT RANGE
 *  - The unit of output YPR data is DEGREE.
 *    The valid range of this field is
 *      [HOP_YPR_DEGREE_VALUE_MIN, HOP_YPR_DEGREE_VALUE_MAX]
 *  - The valid range of output quaternion data is
 *      [HOP_QUATERNION_VALUE_MIN, HOP_QUATERNION_VALUE_MAX]
 *  - The unit of output accelerometer data is m/s^2.
 *    The valid range of this field is
 *      [HOP_ACCELEROMETER_OUTPUT_VALUE_MIN, HOP_ACCELEROMETER_OUTPUT_VALUE_MAX]
 *
 * ### NOTE
 * - The YPR output is optional, which means if the p_ypr_output pointer is NULL,
 *   this function will return without YPR data.
 * - The p_quaternion_output and p_accelerometer_output pointers can't be NULL,
 *   which means this function will always return with quaternion and accelerometer data.
 *
 * In the event of an error, the hop_state should be considered to be in
 * an invalid state which can't be recovered from. Note that all of these
 * errors will be completely avoided in a correct program and will never be
 * triggered by parameter setting. Therefore, a correct
 * program using this function can safely ignore the error case.
 *
 * @param p_hop                  Instance of hop state structure.
 * @param p_gyroscope_input      Input gyroscopes data
 * @param p_gyroscope_input      Input accelerometers data
 * @param p_ypr_output           Output YPR data
 * @param p_quaternion_output    Output quaternion data
 * @param p_accelerometer_output Output accelerometers data
 * @param p_scratch              Scratch memory pointer with allocated size for hop scratch.
 */
void
hop_process
    (      hop_state              *p_hop
    ,const int                    *p_gyroscope_input
    ,const int                    *p_accelerometer_input
    ,      short                  *p_ypr_output
    ,      short                  *p_quaternion_output
    ,      short                  *p_accelerometer_output
    ,      void                   *p_scratch
    );


/**
 * @brief Reset HOP history state
 * This function is used to clear history data of HOP state.
 * Scratch memory will not be cleared.
 *
 * @param p_hop        Instance of HOP state structure.
 */
void
hop_reset
    (hop_state *p_hop
    );

/**
 * @brief Clean up any resources owned by this HOP instance.
 *
 * @param p_hop Instance of HOP state structure.
 */
void
hop_close
    (hop_state *p_hop
    );

#endif /* HOP_H */

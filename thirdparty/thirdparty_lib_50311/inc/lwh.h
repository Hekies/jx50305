/******************************************************************************
 * This program is protected under international and U.S. copyright laws as
 * an unpublished work. This program is confidential and proprietary to the
 * copyright owners. Reproduction or disclosure, in whole or in part, or the
 * production of derivative works therefrom without the express permission of
 * the copyright owners is prohibited.
 *
 *            Copyright (C) 2020-2023 by Dolby Laboratories.
 *                            All rights reserved.
 ******************************************************************************/

/** @file */

#ifndef LWH_H
#define LWH_H

#include "dlb_buffer.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @defgroup version Version Information
 * This is the API for discovering the version number of
 * the lightweight headtracking (LWH) library.
 * @{ */

/**
 * This macro is a string which states the version of this API. */
#define LWH_VERSION       "1.1.2"

/**
 * Get the version string of the API which the LWH library expects to be
 * used with.
 *
 * @return Version information string. */
const char *
lwh_get_version
    (void);

/** @} */

/** @ingroup init Initialize LWH
 * @{ */

/**
 * LWH library processing latencies in samples based on whether
 * Dolby volume limiter(dvlim) is turned on or not
 */

 /**
 * This macro determines the headroom for LWH process. It's recommended
 * to reserve this headroom when LWH works as a module in a processing chain.
 * dvlim of LWH should be off.
 */
#define LWH_PROCESS_HEADROOM       (2u)

/**
 * Processing latency of LWH library in samples when dvlim is off
 */
#define LWH_LATENCY_DVLIM_DISABLED (0)

/**
 * Processing latency of LWH library in samples when dvlim is on
 */
#define LWH_LATENCY_DVLIM_ENABLED (64)

/**
 * LWH initialization information
 *
 * This structure is used to store information required during LWH
 * initialization. The fields of this structure must be configured
 * properly to initialize LWH successfully and correctly. For the
 * usage of each field, please refer to field descriptions.
 */
typedef struct
{
    /**
     * @brief Sample rate of the input signal being (in Hertz)
     *
     * Valid values are 32000, 44100, 48000, 64000, 88200 and 96000. */
    unsigned long                   sample_rate;

    /**
    * @brief Disable dvlim processing
    *
    * dvlim processing will be disabled and no memory will be allocated for
    * it if this is a non-zero value. The latency will also be reduced to
    * LWH_LATENCY_DVLIM_DISABLED when this is a non-zero value.
    */
    int                             dvlim_process_disable;

    /**
    * @brief Enable room simulation
    *
    * Room simulation in reverb generator will be enabled and memory will
    * be allocated for it if this is a non-zero value.
    */
    int                             room_simulation_enable;

    /**
    * @brief Low memory mode
    *
    * Set to non-zero value to enable low memory mode, it will downsize reverb
    * buffer memory on fix-point platform. Float-point won't be influenced.
    */
    int                             low_memory_mode;
} lwh_init_info;

/** @} */

/**
 * Opaque type representing an instance of the time domain ubiquitous
 * head tracking(LWH) library. Use lwh_init() to obtain a valid instance handle. */
typedef struct lwh_state_s lwh_state;

/** @defgroup init Initialize LWH
 *   These are the API functions and data structures used in the initialization
 * of LWH signal chain. The fields of lwh_init_info structure must be
 * configured properly prior to calls to the API functions to initialize the
 * signal chain successfully and correctly.
 * @{ */
/** @defgroup memory Query LWH State Memory Requirements
 * @{ */
/**
 * @brief Query LWH persistent memory requirements
 * Returns the amount of memory required for an instance of LWH for a
 * particular configuration. Returns 0 if the configuration is invalid.
 *
 * @returns                     Size of memory required to store LWH state.
 *
 * @param p_info                LWH initialization information.
 */
size_t
lwh_query_memory
    (const lwh_init_info *p_info
    );
/** @} */

/** @defgroup scratch Query lwh Scratch Memory Requirements
 * @{ */
/**
 * @brief Query LWH scratch memory requirements
 * Returns the amount of scratch memory required for running lwh_process(). This
 * memory does not need to persist between calls to lwh_process() and you
 * can freely pass different pointers to each call (for example, you can
 * allocate this memory on the stack).
 *
 * @returns                     Size of scratch memory required to process a
 *                              block with lwh_process().
 */
size_t
lwh_query_scratch
    (void);

/** @} */

/** @defgroup static init-fun LWH
 * @{ */
/**
 * @brief Initialize static elements of LWH
 * This function ensures initializing static elements for the library.
 * In other words, if some initialization must be performed once for any number
 * of LWH instances, this function performs it.
 *
 */
void
lwh_static_init
    (void);

/** @} */

/** @defgroup Integrity check of the decryption
 * @{ */
/**
 * @brief integrity check of the decryption for the encrypted data in the library
 * This function check if the encrypted data in the library is decrypted suceesfully.
 * The funciton is a turst funciton in the secure environment.
 * The return value of this function must be non-zero otherwise the lwh_process() will have random behavior.
 */

extern int 
dlb_setup_succeeded
    (void);

/** @} */

/** @defgroup init-fun Initialize LWH
* @{ */

/**
 * @brief Initialize LWH
 * This function creates a new LWH instance.
 * p_mem must point to the amount of memory as returned by lwh_query_memory()
 * for this particular p_info.  The returned value is the LWH state
 * handle which should be passed to lwh_process().
 * The returned pointer will not necessarily be the same as p_mem.
 *
 * ### ERRORS
 *   The returned lwh_state would be NULL if input sample_rate is not supported.
 *   The behavior of LWH library is undefined if lwh_state is NULL.
 *
 * @returns                     Instance of LWH state structure.
 *
 * @param p_info                LWH initialization information.
 * @param p_mem                 Memory pointer with allocated size for LWH state.
 */
lwh_state *
lwh_init
    (const lwh_init_info   *p_info
    ,void                  *p_mem
    );

/** @} */

/** @} */

/** @defgroup Headtracking
 * The Headtracking generate binaural effect corresponding to given
    angle
 * @{ */

 /** @name Headtracking Enable
 * @{ */

 /**
 * @brief Enable headtracking
 *
 *
 * ### INPUT RANGE
 *  - 0 - headtracking is disabled.
 *  - !0 - headtracking is enabled.
 *
 * ### DEFAULT VALUES
 *  - LWH_HEADTRACKING_ENABLE_DEFAULT.
 *
 * @param p_lwh          Instance of lwh state structure.
 * @param value          LWH headtracking enable select.
 */
void
lwh_headtracking_enable_set
    (lwh_state  *p_lwh
    ,int         value
    );

#define LWH_HEADTRACKING_ENABLE_DEFAULT (0)


/** @} */

/** @name Azimuth angle set */

/**
 * @brief This function is used to set the tracked head azimuth.
 *
 * ### INPUT RANGE
 *   Azimuth is the head looking right degree, when looking right, this
 *   value is positive, otherwise it is negative. The valid range of this
 *   field is [LWH_AZIMUTH_DEGREE_MIN, LWH_AZIMUTH_DEGREE_MAX].
 *
 * ### DEFAULT VALUES
 *   LWH_AZIMUTH_DEGREE_DEFAULT.
 *
 * ### NOTE
 *   Values given outside of the specified range will be clipped.
 *
 * ### THREADING CONSIDERATIONS
 *   You may set head azimuth at any time by calling this function
 *   from a different thread of lwh_process. The new head azimuth
 *   will take effect from the next call of lwh_process().
 *
 * @param p_lwh            Instance of lwh state structure.
 * @param value            Tracked head azimuth.
 */
void
lwh_azimuth_set
    (lwh_state    *p_lwh
    ,int           value
    );

#define LWH_AZIMUTH_DEGREE_MIN     (-180)
#define LWH_AZIMUTH_DEGREE_MAX     (180)
#define LWH_AZIMUTH_DEGREE_DEFAULT (0)

/** @ */

/** @name Ear angle set */

/**
 * @brief This function is used to set the angle between one ear and head central axis.
 *
 * ### INPUT RANGE
 *   The valid range of this
 *   field is [LWH_EAR_ANGLE_MIN, LWH_EAR_ANGLE_MAX].
 *
 * ### DEFAULT VALUES
 *   LWH_AZIMUTH_DEGREE_DEFAULT.
 *
 * ### NOTE
 *   Values given outside of the specified range will be clipped.
 *
 * @param p_lwh            Instance of lwh state structure.
 * @param value            Tracked head azimuth.
 */
void
lwh_ear_angle_set
    (lwh_state    *p_lwh
    ,int           value
    );

#define LWH_EAR_ANGLE_MIN     (0)
#define LWH_EAR_ANGLE_MAX     (90)
#define LWH_EAR_ANGLE_DEFAULT (75)

/** @ */


/** @name Azimuth angle get */

/**
 * @brief This function is used to get tracked head azimuth that takes effect.
 *
 * @param p_lwh            Instance of lwh state structure.
 * @param p_azimuth        Tracked head azimuth.
 */
void
lwh_azimuth_get
    (lwh_state    *p_lwh
    ,int          *p_azimuth
    );

/** @ */

/** @name Elevation angle set */

/**
 * @brief This function is used to set the tracked head azimuth.
 *
 * ### INPUT RANGE
 *   Elevation is looking up degree, when looking up, this
 *   value is positive, otherwise it is negative. The valid range of this
 *   field is [LWH_ELEVATION_DEGREE_MIN, LWH_ELEVATION_DEGREE_MAX].
 *
 * ### DEFAULT VALUES
 *   LWH_ELEVATION_DEGREE_DEFAULT.
 *
 * ### NOTE
 *   Values given outside of the specified range will be clipped.
 *
 * ### THREADING CONSIDERATIONS
 *   You may set head elevation at any time by calling this function
 *   from a different thread of lwh_process. The new head elevation
 *   will take effect from the next call of lwh_process().
 *
 * @param p_lwh            Instance of lwh state structure.
 * @param value            Tracked head elevation.
 */
void
lwh_elevation_set
    (lwh_state    *p_lwh
    ,int           value
    );

#define LWH_ELEVATION_DEGREE_MIN     (-90)
#define LWH_ELEVATION_DEGREE_MAX     (90)
#define LWH_ELEVATION_DEGREE_DEFAULT (0)

/** @ */

/** @name Elevation angle get */

/**
 * @brief This function is used to get tracked head elevation that takes effect.
 *
 * @param p_lwh            Instance of lwh state structure.
 * @param p_azimuth        Tracked head elevation.
 */
void
lwh_elevation_get
    (lwh_state    *p_lwh
    ,int          *p_elevation
    );

/** @ */

/** @} */

/** @defgroup Virtualizer
 * The Virtualizer calculate head related transform function with head
 * model and virtual speaker angle.
 * @{ */

 /** @name Reverbration Generator amount set
 * @{ */

 /**
 * @brief Set the amount of Reverbration Generator
 *
 *
 * ### INPUT RANGE
 *  - [LWH_REVERB_AMOUNT_MIN, LWH_REVERB_AMOUNT_MAX].
 *
 * ### DEFAULT VALUES
 *  - LWH_REVERB_AMOUNT_DEFAULT.
 * ### NOTE
 *  - Reverb will be disabled and reverb amount won't take effect if
 *    lwh_virtualizer_mode_set is set to 0.
 *
 * @param p_lwh          Instance of lwh state structure.
 * @param value          LWH Reverb amount set.
 */
void
lwh_reverb_amount_set
    (lwh_state  *p_lwh
    ,int         value
    );

#define LWH_REVERB_AMOUNT_FRAC_BITS (4)
#define LWH_REVERB_AMOUNT_MIN       (0)
#define LWH_REVERB_AMOUNT_MAX       (16)
#define LWH_REVERB_AMOUNT_DEFAULT   (10)

/** @} */

/** @name Virtualizer mode set
 * Virtualizer mode selection
 * @{ */

/**
 * @brief LWH virtualizer mode
 *   Sets the LWH virtualizer mode
 *
 * ### INPUT RANGE
 *  - 0 - virtualizer is disabled. Reverb generation will be disabled.
 *  - 1 - virtualizer is enabled. Reverb generation is enabled in this mode.
 *  - 2 - BRIR model is disabled but reverb generation is enabled in this mode.
 *
 * ### DEFAULT VALUES
 *  - LWH_VIRTUALIZER_ENABLE_DEFAULT.
 *
 * @param p_lwh          Instance of lwh state structure.
 * @param value          LWH virtualizer mode select.
 */
void
lwh_virtualizer_mode_set
    (lwh_state  *p_lwh
    ,int         value
    );

#define LWH_VIRTUALIZER_DISABLE_MODE     (0)
#define LWH_VIRTUALIZER_ENABLE_MODE      (1)
#define LWH_VIRTUALIZER_REVERB_ONLY_MODE (2)
#define LWH_VIRTUALIZER_MODE_DEFAULT   (1)
/** @} */


/** @name Virtual speaker angle
 * Virtualization parameter for the front virtual speakers.
 * @{ */

/**
 * @brief LWH virtual speaker angle set
 *   Sets the angle between the central listening plane and the listener
 *   for the front virtual speaker pair.
 *
 * ### INPUT RANGE
 *  - [LWH_VIRTUAL_SPEAKER_ANGLE_MIN, LWH_VIRTUAL_SPEAKER_ANGLE_MAX].
 *
 * ### DEFAULT VALUES
 *  - LWH_VIRTUAL_SPEAKER_ANGLE_DEFAULT.
 *
 * ### NOTE
 *   Values given outside of the specified range will be clipped.
 *
 * @param p_lwh          Instance of lwh state structure.
 * @param angle          virtual speaker angle.
 */
void
lwh_virtual_speaker_angle_set
    (lwh_state  *p_lwh
    ,int         angle
    );

#define LWH_VIRTUAL_SPEAKER_ANGLE_MIN     (0)
#define LWH_VIRTUAL_SPEAKER_ANGLE_MAX     (90)
#define LWH_VIRTUAL_SPEAKER_ANGLE_DEFAULT (60)

/** @} */

/** @} */

/** @defgroup Equalizer
 * The Equalizer applies filters with smiley curve amplitude
 * response to signal. It's mask filter could suppress or boost
 * amplitude of a certain frequency band.
 * @{ */

/** @name Equalizer enable
 * @{ */

/**
 * @brief Enable the Equalization process of LWH
 *
 *
 * ### INPUT RANGE
 *  - 0 - EQ is disabled.
 *  - !0 - EQ is enabled.
 *
 * ### DEFAULT VALUES
 * - 0
 *
 * @param p_lwh          Instance of lwh state structure.
 * @param value          Equalizer enable select.
 */
void
lwh_equalizer_enable_set
    (lwh_state  *p_lwh
    ,int         value
    );

#define LWH_EQUALIZER_ENABLE_DEFAULT (0)

/** @} */

/** @} */

/** @defgroup DV Limiter
 * The DV limiter operates on the output stage of LWH to
 * limit the output of LWH.
 * @{ */

/** @name DV Limiter hard clip set.
 * @{ */

/**
 * @brief Set the hard clip mode of DV limiter.
 *
 *
 * ### INPUT RANGE
 *  - 0 - Hard clip mode is disabled.
 *  - !0 - Hard clip mode is enabled.
 *
 * ### DEFAULT VALUES
 * - 0
 *
 * @param p_lwh          Instance of lwh state structure.
 * @param value          DV Limiter hard clip set.
 */
void
lwh_dvlim_hard_clip_set
    (lwh_state  *p_lwh
    ,int         value
    );

#define LWH_DVLIM_HARD_CLIP_DEFAULT (0)

/** @} */

/** @} */

/** @defgroup Reverbration Generator
 * The Reverbration Generator generate reverb effect
 * @{ */

/** @name Room Simulation mode
 * @{ */

/**
 * @brief Set the mode of room simulator of LWH Reverb Generator. Room
 * simulation enalbe can only work if room_simulation_enable in lwh_init_info
 * is set to non-zero value.
 *
 * ### INPUT RANGE
 *  - 0 - Room simulation is disabled. (bypass mode)
 *  - 1 - Room simulation is enabled.
 *
 * ### DEFAULT VALUES
 * - 1
 *
 * ### NOTE
 * - Room simulation mode disalbed will bypass room-simulator, legacy reverb
 *   effect could still be achieved.
 * - Room simulation could only be enabled if room_simulation_enable
 *   in lwh_init_info is a non-zero value.
 *
 * @param p_lwh          Instance of lwh state structure.
 * @param value          Room simulation mode select.
 */
void
lwh_room_simulation_mode_set
    (lwh_state  *p_lwh
    ,int         value
    );

#define LWH_ROOM_SIMULATION_MODE_DEFAULT (1)

/** @} */

/** @name Center reverb amount set
 * @{ */

/**
 * @brief Set the amount of Reverbration Generator to genearate on center
 *
 *
 * ### INPUT RANGE
 *  - [LWH_CENTER_REVERB_AMOUNT_MIN, LWH_REVERB_AMOUNT_MAX].
 *
 * ### DEFAULT VALUES
 *  - LWH_CENTER_REVERB_AMOUNT_DEFAULT.
 *
 * ### NOTE
 *  - The value set to lwh_center_reverb_amount set will be multiplied with
 *    value set to lwh_reverb_amount before been applied to center channel.
 *
 * @param p_lwh          Instance of lwh state structure.
 * @param value          LWH Center Reverb amount set.
 */
void
lwh_center_reverb_amount_set
    (lwh_state  *p_lwh
    ,int         value
    );

#define LWH_CENTER_REVERB_AMOUNT_FRAC_BITS (4)
#define LWH_CENTER_REVERB_AMOUNT_MIN       (0)
#define LWH_CENTER_REVERB_AMOUNT_MAX       (16)
#define LWH_CENTER_REVERB_AMOUNT_DEFAULT   (4)

/** @} */

/** @} */


/** @defgroup Lightweight Headtracking enable
 * @{ */

/** @name Lightweight Headtracking enable
 * @{ */

/**
 * @brief Lightweight Headtracking enable set
 *
 *
 * ### INPUT RANGE
 *  - 0 - Lightweight Headtracking is disabled.
 *  - !0 - Lightweight Headtracking is enabled.
 *
 * ### DEFAULT VALUES
 *  - 1
 *
 * @param p_lwh          Instance of lwh state structure.
 * @param value          LWH enable select.
 */
void
lwh_enable_set
    (lwh_state  *p_lwh
    ,int         value
    );

/** @} */

/** @} */


/**
 * Specifies the block size for input data. */
#define LWH_BLOCK_SIZE    (256)

/**
 * Specifies the maximum number of blocks which can be passed to a single call
 * of lwh_process(). */
#define LWH_MAX_BLOCKS             (8)

/**
 * Output channel format identifier
 */
#define LWH_OUTPUT_FORMAT_LEFT          (0)
#define LWH_OUTPUT_FORMAT_RIGHT         (1)
#define LWH_OUTPUT_FORMAT_BINAURAL      (2)

/**
 * Returned error codes for lwh_process()
 */
#define LWH_PROCESS_ERROR_NO_ERROR                   0
#define LWH_PROCESS_ERROR_INVALID_INPUT_BLOCK_NUM    1
#define LWH_PROCESS_ERROR_INVALID_INPUT_CHANNEL      2
#define LWH_PROCESS_ERROR_INVALID_OUTPUT_FORMAT      3
#define LWH_PROCESS_ERROR_INVALID_OUTPUT_CHANNEL     4

/**
 * @brief Perform virtualization on time domain.
 * The output sample count will always match the input sample count.
 * p_scratch must point to the amount of memory requested by lwh_query_scratch.
 *
 * ### BEHAVIORS WHEN LWH IS DISABLED
 *    The input will be delayed by LWH_LATENCY_* according to initialization configuration
 *    in order to keep the latency consistent with the case when LWH is enabled.
 *
 * ### INPUT FORMAT
 *   Input channel counts must be 2 channels, and the ordering of 2 channels is Left, Right.
 *
 * ### OUTPUT FORMAT
 *   Supported output formats and corresponding channel counts (nchannel)
 *   and orderings in output dlb_buffer p_output are:
 *   LWH_OUTPUT_FORMAT_LEFT: 1 channel (Left)
 *   LWH_OUTPUT_FORMAT_RIGHT: 1 channel (Right)
 *   LWH_OUTPUT_FORMAT_BINAURAL: 2 channels (Left, Right)
 *
 * ### INPLACE PROCESSING
 *   The buffer passed to p_input may be exactly the same buffer passed
 *   to p_output as long as the channel counts are identical. If the
 *   channel counts are different, then you will need two distinct dlb_buffer
 *   structures with different channel counts, but they may point to
 *   overlapping memory regions.
 *
 * ### ERRORS
 * If there is an error detected, then lwh_process() will return non-zero. The
 * errors that can be detected are:
 * LWH_PROCESS_ERROR_INVALID_INPUT_BLOCK_NUM
 * - num_input_blocks is 0 or num_input_blocks is greater than LWH_MAX_BLOCKS
 * LWH_PROCESS_ERROR_INVALID_INPUT_CHANNEL
 * - The p_input->nchannel is not 2
 * LWH_PROCESS_ERROR_INVALID_OUTPUT_FORMAT
 * - output_format is greater than LWH_OUTPUT_FORMAT_BINAURAL
 * LWH_PROCESS_ERROR_INVALID_OUTPUT_CHANNEL
 * - The p_output->nchannel is 0 or greated than 2
 *   or the p_output->nchannel does not match the amount of channels described by
 *   output_format.
 *
 * In the event of an error, the lwh_state should be considered to be in
 * an invalid state which can't be recovered from. Note that all of these
 * errors will be completely avoided in a correct program and will never be
 * triggered by parameter setting. Therefore, a correct
 * program using this function can safely ignore the error case.
 *
 * @returns                      Error codes specified by LWH_PROCESS_ERROR_* macros.
 *
 * @param p_lwh                Instance of lwh state structure.
 * @param num_input_blocks       Number of blocks of PCM input data. The number
 *                               of samples in each block is specified by LWH_BLOCK_SIZE.
 *                               Must be greater than 0 and no greater than
 *                               LWH_MAX_BLOCKS.
 * @param p_input                Input data buffer
 * @param p_output               Output data buffer
 * @param output_format          Output channel format identifier.
 * @param p_scratch              Scratch memory pointer with allocated size for lwh scratch.
 */
int
lwh_process
    (      lwh_state              *p_lwh
    ,      unsigned                num_input_blocks
    ,const dlb_buffer             *p_input
    ,const dlb_buffer             *p_output
    ,      unsigned                output_format
    ,      void                   *p_scratch
    );


/**
 * @brief Reset LWH history state
 * This function is used to clear history data of LWH state and
 * reset azimuth and elevation degrees to (0,0).
 * Scratch memory will not be cleared.
 *
 * @param p_lwh        Instance of LWH state structure.
 */
void
lwh_reset
    (lwh_state *p_lwh
    );

/**
 * @brief Clean up any resources owned by this LWH instance.
 *
 * @param p_lwh Instance of LWH state structure.
 */
void
lwh_close
    (lwh_state *p_lwh
    );

#ifdef __cplusplus
}
#endif
#endif /* LWH_H */

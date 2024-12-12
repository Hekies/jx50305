#ifndef _AAC_ERROR_CODE_H_
#define _AAC_ERROR_CODE_H_

typedef enum {
    AAC_ENC_DISABLED = -2, /*encoder is diabled*/
    AAC_FAILED = -1, /*process failed*/
    AAC_OK = 0, /*process success*/
    AAC_TRANSPORT_SYNC_ERROR = 0x1001, /*!< The transport decoder had
                                            synchronization problems. Do not
                                            exit decoding. Just feed new
                                              bitstream data. */
    AAC_NOT_ENOUGH_BITS = 0x1002, /*!< The input buffer ran out of bits. */
    AAC_CONCEAL_OUT = 0x4000, /*output buffer is valid and concealed*/
} aac_error_code_e;

#endif
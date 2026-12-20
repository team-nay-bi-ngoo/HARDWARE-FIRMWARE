/**
 * @file rc522_misra_test.c
 * @brief UID hex formatter (MISRA C:2012 compliant, single exit point).
 */

#include "rc522_misra_test.h"

#include <stddef.h>

uint8_t rc522_format_uid(
    const uint8_t * const uid,
    uint8_t uid_length,
    char * const output,
    uint8_t output_capacity)
{
    static const char hexadecimal_digits[17U] = "0123456789ABCDEF";
    uint8_t status = 0U;
    uint8_t required_capacity;
    uint8_t output_index;
    uint8_t uid_index;

    if ((uid != NULL) &&
        (output != NULL) &&
        (uid_length > 0U) &&
        (uid_length <= RC522_UID_MAX_LENGTH))
    {
        required_capacity = (uint8_t)(uid_length * 3U);
        if (output_capacity >= required_capacity)
        {
            output_index = 0U;
            for (uid_index = 0U; uid_index < uid_length; uid_index++)
            {
                output[output_index] =
                    hexadecimal_digits[(uint8_t)((uid[uid_index] >> 4U) & 0x0FU)];
                output_index++;

                output[output_index] =
                    hexadecimal_digits[(uint8_t)(uid[uid_index] & 0x0FU)];
                output_index++;

                if (uid_index < (uint8_t)(uid_length - 1U))
                {
                    output[output_index] = ' ';
                    output_index++;
                }
            }

            output[output_index] = '\0';
            status = 1U;
        }
    }

    return status;
}

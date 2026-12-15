#include "rc522_misra_test.h"

#include <stddef.h>

uint8_t rc522_format_uid(
    const uint8_t *uid,
    uint8_t uid_length,
    char *output,
    uint8_t output_capacity)
{
    static const char hexadecimal_digits[] = "0123456789ABCDEF";
    uint8_t required_capacity;
    uint8_t output_index;
    uint8_t uid_index;

    if ((uid == NULL) || (output == NULL))
    {
        return 0U;
    }

    if ((uid_length == 0U) || (uid_length > RC522_UID_MAX_LENGTH))
    {
        return 0U;
    }

    required_capacity = (uint8_t)(uid_length * 3U);
    if (output_capacity < required_capacity)
    {
        return 0U;
    }

    output_index = 0U;
    for (uid_index = 0U; uid_index < uid_length; uid_index++)
    {
        output[output_index] =
            hexadecimal_digits[(uid[uid_index] >> 4U) & 0x0FU];
        output_index++;

        output[output_index] =
            hexadecimal_digits[uid[uid_index] & 0x0FU];
        output_index++;

        if (uid_index < (uid_length - 1U))
        {
            output[output_index] = ' ';
            output_index++;
        }
    }

    output[output_index] = '\0';
    return 1U;
}

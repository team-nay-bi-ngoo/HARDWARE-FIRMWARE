#ifndef RC522_MISRA_TEST_H
#define RC522_MISRA_TEST_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RC522_UID_MAX_LENGTH (10U)
#define RC522_UID_TEXT_CAPACITY (30U)

uint8_t rc522_format_uid(
    const uint8_t *uid,
    uint8_t uid_length,
    char *output,
    uint8_t output_capacity);

#ifdef __cplusplus
}
#endif

#endif

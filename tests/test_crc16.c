#include <string.h>

#include "crc16.h"
#include "test_util.h"

int main(void)
{
    const char *s = "123456789";
    CHECK_EQ_U(0x29B1, crc16_ccitt_false((const uint8_t *)s, strlen(s)));

    /* data kosong = init apa adanya */
    CHECK_EQ_U(0xFFFF, crc16_ccitt_false((const uint8_t *)"", 0));

    return TEST_END();
}

#ifndef __APP_UTILS_H__
#define __APP_UTILS_H__
#include "ble_gap.h"

/* Determines device BLE address length in string format. Address  formatting:
   XX:XX:XX:XX:XX:XX. The hex number in the string format takes twice as much space. 6
   is added in place of ":" or spaces beetwen numbers and for the string terminator. */
#define ADDR_STRING_LEN     (2 * (BLE_GAP_ADDR_LEN) + 6)
#define HEX_BYTE_STRING_LEN (3)

void ut_intaddr_2_hexstr(char* p_result, uint8_t result_len,
                         uint8_t const* const p_addr);

bool ut_is_addr_compare(ble_gap_addr_t const* const p_connected_addr,
                        char const* const           p_addr);

void ut_hexstr2byte(char* strSrc, uint8_t* pBuf);

char const* ut_phy_str(ble_gap_phys_t const* const p_phys);

bool ut_exp_match(char* pattern, char* buf);

bool ut_swap_mac(char* pmac);

char* ut_mac2str(uint8_t* pAddr);

uint8_t chksum8(uint8_t* buff, uint8_t len);

uint32_t ut_get_tick(void);

#endif

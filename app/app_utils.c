#include "main.h"
#include "ble_gap.h"
#include "app_utils.h"

uint32_t ut_get_tick(void) {
  uint64_t tc = (get_now() * 1000) >> 15;

  return tc;
}

void ut_intaddr_2_hexstr(char* p_result, uint8_t result_len,
                         uint8_t const* const p_addr) {

  if (p_result == NULL || p_addr == NULL || result_len > BLE_GAP_ADDR_LEN) {
    return;
  }

  char buffer[BLE_GAP_ADDR_LEN] = { 0 };

  memset(p_result, 0, result_len);

  for (uint8_t i = 0; i < result_len; ++i) {
    sprintf(buffer, "%.2X", p_addr[result_len - (i + 1)]);
    strcat(p_result, buffer);

    if (i < (result_len - 1)) {
      strcat(p_result, ":");
    }
  }
}

bool ut_is_addr_compare(ble_gap_addr_t const* const p_connected_addr,
                        char const* const           p_addr) {
  ASSERT(p_connected_addr);
  ASSERT(p_addr);

  char string_addr_buf[ADDR_STRING_LEN] = { 0 };

  ut_intaddr_2_hexstr(string_addr_buf, BLE_GAP_ADDR_LEN, p_connected_addr->addr);

  return (memcmp(string_addr_buf, p_addr, sizeof(string_addr_buf))) ? false : true;
}

char Ascii2int(char c) {
  if ((c >= '0') && (c <= '9')) {
    return (c - 0x30);
  } else if ((c >= 'A') && (c <= 'F')) {
    return (c - 55);  // c-65-10
  } else if ((c >= 'a') && (c <= 'f')) {
    return (c - 87);  // c-97-10
  }

  return 0;
}

uint8_t ut_wchar2byte(uint8_t* wCh) {
  return ((Ascii2int(wCh[0]) << 4) | Ascii2int(wCh[1]));
}

void ut_hexstr2byte(char* strSrc, uint8_t* pBuf) {
  uint8_t temp[3] = { 0 };
  int     i       = 0;
  int     count   = 0;

  while (*(strSrc + i) != 0) {
    temp[0] = strSrc[i + 0];
    temp[1] = strSrc[i + 0 + 1];

    pBuf[count++] = ut_wchar2byte(temp);
    i += 2;
  }
}

char const* ut_phy_str(ble_gap_phys_t const* const p_phys) {
  ASSERT(p_phys);

  static char const* p_str[] = { "1 Mbps", "2 Mbps", "Coded", "Unknown" };

  switch (p_phys->tx_phys) {
  case BLE_GAP_PHY_1MBPS:
    return p_str[0];

  case BLE_GAP_PHY_2MBPS:
  case (BLE_GAP_PHY_2MBPS | BLE_GAP_PHY_1MBPS):
  case (BLE_GAP_PHY_2MBPS | BLE_GAP_PHY_1MBPS | BLE_GAP_PHY_CODED):
    return p_str[1];

  case BLE_GAP_PHY_CODED:
    return p_str[2];

  default:
    return p_str[3];
  }
}

// bool ut_exp_match(char* pattern, char* buf) {
//   //char  ebuff[256] = { 0 };
//   re_t iRet;
//   // int     flag = REG_EXTENDED | REG_NOSUB;
//   // regex_t reg;
//
//   //// 编译正则模式
//   // iRet = regcomp(&reg, pattern, flag);
//   // if (iRet) {
//   //   regerror(iRet, &reg, ebuff, 256);
//   //   NRF_LOG_INFO("Exp_match error: %s", ebuff);
//   //   return false;
//   // }
//
//   //// 执行正则表达式和缓存的比较
//   // iRet = regexec(&reg, buf, 0, NULL, 0);
//   // regfree(&reg);
//
//   // if (iRet) {
//   //   regerror(iRet, &reg, ebuff, 256);
//   //   NRF_LOG_INFO("Exp_match error: %s", ebuff);
//   //   return false;
//   // }
//
//   /* Standard int to hold length of match */
//   int match_length;
//
//   /* Compile a simple regular expression using character classes, meta-char and
//   greedy +
//    * non-greedy quantifiers: */
//   iRet = re_compile(pattern);
//
//   /* Check if the regex matches the text: */
//   int match_idx = re_matchp(iRet, buf, &match_length);
//   if (match_idx != -1) {
//     NRF_LOG_INFO("match at idx %i, %i chars long.\n", match_idx, match_length);
//     return false;
//   }
//
//   return true;
// }

bool ut_exp_match(char* pattern, char* buf) {
  char  acPattern[MAX_SCAN_EXP_LEN] = { 0 };
  char* temp                        = NULL;

  if (pattern == NULL || buf == NULL) {
    return false;
  }

  // NRF_LOG_INFO("PATTERN:%s  DEV:%s", pattern, buf);

  strcpy(acPattern, pattern);

  temp = strtok(acPattern, "|");
  while (temp) {
    if (memcmp(buf, temp, strlen(temp)) == 0) {
      return true;
    }
    temp = strtok(NULL, "|");
  }

  return false;
}

bool ut_swap_mac(char* pmac) {
  char acMac[6] = { 0 };

  if (pmac != NULL) {
    memcpy(acMac, pmac, 6);

    pmac[0] = acMac[5];
    pmac[1] = acMac[4];
    pmac[2] = acMac[3];
    pmac[3] = acMac[2];
    pmac[4] = acMac[1];
    pmac[5] = acMac[0];

    return true;
  }

  return false;
}

char* ut_mac2str(uint8_t* pAddr) {
  uint8_t     charCnt;
  char        hex[] = "0123456789ABCDEF";
  static char str[(2 * BLE_GAP_ADDR_LEN) + 3];
  char*       pStr = str;

  *pStr++ = '0';
  *pStr++ = 'x';

  // Start from end of addr
  pAddr += BLE_GAP_ADDR_LEN;

  for (charCnt = BLE_GAP_ADDR_LEN; charCnt > 0; charCnt--) {
    *pStr++ = hex[*--pAddr >> 4];
    *pStr++ = hex[*pAddr & 0x0F];
  }
  //*pStr = NULL;

  return str;
}

uint8_t chksum8(uint8_t* buff, uint8_t len) {
  uint8_t  sum   = 0;
  uint32_t uiSum = 0;

  for (int i = 0; i < len; i++) {
    uiSum += *buff;
    buff++;
  }

  sum = (uint8_t)uiSum;

  return sum;
}

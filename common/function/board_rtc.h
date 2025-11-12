#ifndef _BOARD_RTC_H_
#define _BOARD_RTC_H_

/*********************************************************************
 * INCLUDES
 */
#include "main.h"

/*********************************************************************
 * GLOBAL VARIABLES
 */
extern volatile uint32_t g_timestamp;

struct tm {
  int tm_sec;   /* seconds after the minute   - [0,59]  */
  int tm_min;   /* minutes after the hour     - [0,59]  */
  int tm_hour;  /* hours after the midnight   - [0,23]  */
  int tm_mday;  /* day of the month           - [1,31]  */
  int tm_mon;   /* months since January       - [0,11]  */
  int tm_year;  /* years since 1900                     */
  int tm_wday;  /* days since Sunday          - [0,6]   */
  int tm_yday;  /* days since Jan 1st         - [0,365] */
  int tm_isdst; /* Daylight Savings Time flag           */
};

extern struct tm my_time;
/*********************************************************************
 * API FUNCTIONS
 */
void             RTC_Init(void);
void             RTC_SetTime(uint32_t timestampNow);
uint32_t         RTC_GetTime(void);

uint32_t GetHourNow(void);

#endif /* _BOARD_RTC_H_ */

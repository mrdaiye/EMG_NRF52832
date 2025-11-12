#include "log.h"
#include <stdio.h>
#include "nrf.h"
#include "nrf_rtc.h"
#include "SEGGER_RTT.h"
#include "main.h"
#include "app_utils.h"

/**
 * output log port interface
 *
 * @param log output of log
 * @param size log size
 */
void log_port_output(const char* log, size_t size) {
  SEGGER_RTT_Write(0, log, size);
}

void log_port_output_dump(const char* log, size_t size) {
  SEGGER_RTT_Write(0, log, size);
}

/**
 * output lock
 */
void log_port_output_lock(void) {
}

/**
 * output unlock
 */
void log_port_output_unlock(void) {
}

/**
 * get current time interface
 *
 * @return current time
 */
const char* log_port_get_time(void) {
  static char cur_system_time[12] = { 0 };
  sprintf(cur_system_time, "%09d", (int)ut_get_tick());
  return cur_system_time;
}

/**
 * get current process name interface
 *
 * @return current process name
 */
const char* log_port_get_p_info(void) {
  return "";
}

/**
 * get current thread name interface
 *
 * @return current thread name
 */
const char* log_port_get_t_info(void) {
  return "";
}

#ifdef LOG_ASYNC_OUTPUT_ENABLE
void log_async_output_notice(void) {
  xSemaphoreGive(output_notice);
}

static void async_output(void* arg) {
  static char poll_get_buf[LOG_LINE_BUF_SIZE - 4];
  size_t      get_log_size = 0;

  for (;;) {
    /* waiting log */
    if (xSemaphoreTake(output_notice, portMAX_DELAY) == pdTRUE) {
      /* polling gets and outputs the log */
      for (;;) {
#ifdef LOG_ASYNC_LINE_OUTPUT
        get_log_size = log_async_get_line_log(poll_get_buf, sizeof(poll_get_buf));
#else
        get_log_size = log_async_get_log(poll_get_buf, sizeof(poll_get_buf));
#endif

        if (get_log_size) {
          log_port_output(poll_get_buf, get_log_size);
        } else {
          break;
        }
      }
      // vTaskSuspend(NULL);
    }
  }
}

#endif

/**
 * EasyLogger port initialize
 *
 * @return result
 */
LogErrorCode log_port_init(void) {
#ifdef LOG_ASYNC_OUTPUT_ENABLE
  // Create the semaphore to guard a shared resource.
  output_lock = xSemaphoreCreateMutex();

  output_notice = xSemaphoreCreateMutex();
  if (xTaskCreate(async_output, "LOGGER", 256, NULL, 0, &m_logger_thread) != pdPASS) {
    return LOG_ERR_INIT;
  }
#endif

  SEGGER_RTT_Init();

  return LOG_NO_ERR;
}

/**@brief Function for initializing logging.
 */
static void n_log_init(void) {
  ret_code_t err_code = NRF_LOG_INIT(ut_get_tick);
  // ret_code_t err_code = NRF_LOG_INIT(NULL);
  APP_ERROR_CHECK(err_code);

  // NRF_LOG_DEFAULT_BACKENDS_INIT();
}

void log_module_init(void) {
  n_log_init();

  /* initialize Logger */
  log_init();

  /* set Logger log format */
  log_set_fmt(LOG_LVL_ASSERT, LOG_FMT_ALL);
  log_set_fmt(LOG_LVL_ERROR,
              LOG_FMT_ALL
                & ~(LOG_FMT_TAG | LOG_FMT_FUNC | LOG_FMT_T_INFO | LOG_FMT_P_INFO));
  log_set_fmt(LOG_LVL_WARN,
              LOG_FMT_ALL
                & ~(LOG_FMT_TAG | LOG_FMT_FUNC | LOG_FMT_T_INFO | LOG_FMT_P_INFO));
  log_set_fmt(LOG_LVL_INFO,
              LOG_FMT_ALL
                & ~(LOG_FMT_TAG | LOG_FMT_FUNC | LOG_FMT_T_INFO | LOG_FMT_P_INFO));
  log_set_fmt(LOG_LVL_DEBUG,
              LOG_FMT_ALL
                & ~(LOG_FMT_TAG | LOG_FMT_FUNC | LOG_FMT_T_INFO | LOG_FMT_P_INFO));
  log_set_fmt(LOG_LVL_VERBOSE,
              LOG_FMT_ALL
                & ~(LOG_FMT_TAG | LOG_FMT_FUNC | LOG_FMT_T_INFO | LOG_FMT_P_INFO));

  /* start Logger */
  log_start();
}

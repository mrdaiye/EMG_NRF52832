#include "log.h"
#include "SEGGER_RTT.h"
#include "main.h"
#include "cmsis_os.h"
#include "stdio.h"

#ifdef LOG_ASYNC_OUTPUT_ENABLE
osThreadId_t m_logger_thread; /**< Definition of Logger thread. */

osSemaphoreId_t output_lock;
osSemaphoreId_t output_notice;
#endif

/**
 * output log port interface
 *
 * @param log output of log
 * @param size log size
 */
void log_port_output(const char *log, size_t size)
{
  SEGGER_RTT_Write(0, log, size);
  // yx_usart_tx(&g_stUsart1, (uint8_t*)log, size);
}

/**
 * output lock
 */
void log_port_output_lock(void)
{
#ifdef LOG_ASYNC_OUTPUT_ENABLE
  osSemaphoreAcquire(output_lock, osWaitForever);
#endif
}

/**
 * output unlock
 */
void log_port_output_unlock(void)
{
#ifdef LOG_ASYNC_OUTPUT_ENABLE
  osSemaphoreRelease(output_lock);
#endif
}

/**
 * get current time interface
 *
 * @return current time
 */
const char *log_port_get_time(void)
{
  static char cur_system_time[12] = {0};
  sprintf(cur_system_time, "%07d", (int)osKernelSysTick());
  return cur_system_time;
}

/**
 * get current process name interface
 *
 * @return current process name
 */
const char *log_port_get_p_info(void)
{
  return "";
}

/**
 * get current thread name interface
 *
 * @return current thread name
 */
const char *log_port_get_t_info(void)
{
  return "";
}

#ifdef LOG_ASYNC_OUTPUT_ENABLE
void log_async_output_notice(void)
{
  osSemaphoreRelease(output_notice);
}

static void async_output(void *arg)
{
  static char poll_get_buf[LOG_LINE_BUF_SIZE - 4];
  size_t get_log_size = 0;

  while (true)
  {
    /* waiting log */
    if (osSemaphoreAcquire(output_notice, osWaitForever) == osOK)
    {
      /* polling gets and outputs the log */
      while (true)
      {
#ifdef LOG_ASYNC_LINE_OUTPUT
        get_log_size = log_async_get_line_log(poll_get_buf, sizeof(poll_get_buf));
#else
        get_log_size = log_async_get_log(poll_get_buf, sizeof(poll_get_buf));
#endif

        if (get_log_size)
        {
          log_port_output(poll_get_buf, get_log_size);
        }
        else
        {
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
LogErrorCode log_port_init(void)
{
#ifdef LOG_ASYNC_OUTPUT_ENABLE
  // Create the semaphore to guard a shared resource.
  output_lock = osSemaphoreNew(1, 1, NULL);
  output_notice = osSemaphoreNew(1, 1, NULL);

  const osThreadAttr_t log_task_attributes = {
      .name = "LogTask",
      .stack_size = 512 * 4,
      .priority = (osPriority_t)osPriorityLow,
  };

  m_logger_thread = osThreadNew(async_output, NULL, &log_task_attributes);
  if (m_logger_thread == NULL)
  {
    return LOG_ERR_INIT;
  }
#endif

  SEGGER_RTT_Init();

  return LOG_NO_ERR;
}

void log_module_init(void)
{
  /* initialize Logger */
  log_init();

  /* set Logger log format */
  log_set_fmt(LOG_LVL_ASSERT, LOG_FMT_ALL);
  log_set_fmt(LOG_LVL_ERROR,
              LOG_FMT_ALL & ~(LOG_FMT_TAG | LOG_FMT_FUNC | LOG_FMT_T_INFO | LOG_FMT_P_INFO));
  log_set_fmt(LOG_LVL_WARN,
              LOG_FMT_ALL & ~(LOG_FMT_TAG | LOG_FMT_FUNC | LOG_FMT_T_INFO | LOG_FMT_P_INFO));
  log_set_fmt(LOG_LVL_INFO,
              LOG_FMT_ALL & ~(LOG_FMT_TAG | LOG_FMT_FUNC | LOG_FMT_T_INFO | LOG_FMT_P_INFO));
  log_set_fmt(LOG_LVL_DEBUG,
              LOG_FMT_ALL & ~(LOG_FMT_TAG | LOG_FMT_FUNC | LOG_FMT_T_INFO | LOG_FMT_P_INFO));
  log_set_fmt(LOG_LVL_VERBOSE,
              LOG_FMT_ALL & ~(LOG_FMT_FUNC | LOG_FMT_T_INFO | LOG_FMT_P_INFO));
  /* start Logger */
  log_start();
}

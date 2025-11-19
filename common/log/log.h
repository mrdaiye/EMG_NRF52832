#ifndef __LOG_H__
#define __LOG_H__

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "log_cfg.h"

#include <string.h>  //strrchr()函数所需头文件
// #define filename(x) strrchr(x, '\\') ? strrchr(x, '\\') + 1 : x
#define filename(x) strrchr(x, '/') ? strrchr(x, '/') + 1 : x

#ifdef __cplusplus
extern "C" {
#endif

/* output log's level */
#define LOG_LVL_ASSERT  0
#define LOG_LVL_ERROR   1
#define LOG_LVL_WARN    2
#define LOG_LVL_DEBUG   3
#define LOG_LVL_INFO    4
#define LOG_LVL_VERBOSE 5

/* output log's level total number */
#define LOG_LVL_TOTAL_NUM 6

/* Logger software version number */
#define LOG_SW_VERSION "1.0.1"

/* enable log output. */
#define LOG_OUTPUT_ENABLE

/* setting static output log level. range: from LOG_LVL_ASSERT to LOG_LVL_VERBOSE */
#define LOG_OUTPUT_LVL LOG_LVL_VERBOSE

/**
 * @brief Macro to be used in a formatted string to a pass float number to the log.
 *
 * Use this macro in a formatted string instead of the %f specifier together with
 * @ref LOG_FLOAT macro.
 * Example: LOGD("My float number" NRF_LOG_FLOAT_MARKER "\r\n",
 * NRF_LOG_FLOAT(f)))
 */
#define LOG_FLOAT_MARKER "%s%d.%02d"

/**
 * @brief Macro for dissecting a float number into two numbers (integer and residuum).
 */
#define _FLOAT(val)                                                                    \
  (uint32_t)(((val) < 0 && (val) > -1.0) ? "-" : ""), (int32_t)(val),                  \
    (int32_t)((((val) > 0) ? (val) - (int32_t)(val) : (int32_t)(val) - (val)) * 100)

#define _FLOAT_U(val)                                                                  \
  (int32_t)(val),                                                                      \
    (int32_t)((((val) > 0) ? (val) - (int32_t)(val) : (int32_t)(val) - (val)) * 100)

/**
 * @brief Direct float printing support for J-Link
 * 直接支持浮点数打印的宏定义，适配SEGGER RTT
 */
#define LOG_FLOAT(val)     (int32_t)(val), (int32_t)((val - (int32_t)(val)) * 1000)
#define LOG_FLOAT_PREC2(val) (int32_t)(val), (int32_t)((val - (int32_t)(val)) * 100)
#define LOG_FLOAT_PREC3(val) (int32_t)(val), (int32_t)((val - (int32_t)(val)) * 1000)
#define LOG_FLOAT_PREC4(val) (int32_t)(val), (int32_t)((val - (int32_t)(val)) * 10000)
#define LOG_FLOAT_MARKER_FMT "%d.%03d"
#define LOG_FLOAT_PREC2_MARKER_FMT "%d.%02d"
#define LOG_FLOAT_PREC3_MARKER_FMT "%d.%03d"
#define LOG_FLOAT_PREC4_MARKER_FMT "%d.%04d"

#if !defined(LOG_OUTPUT_LVL)
#error "Please configure static output log level (in log_cfg.h)"
#endif

#if !defined(LOG_LINE_NUM_MAX_LEN)
#error "Please configure output line number max length (in log_cfg.h)"
#endif

#if !defined(LOG_LINE_BUF_SIZE)
#error "Please configure buffer size for every line's log (in log_cfg.h)"
#endif

#if !defined(LOG_FILTER_TAG_MAX_LEN)
#error "Please configure output filter's tag max length (in log_cfg.h)"
#endif

#if !defined(LOG_FILTER_KW_MAX_LEN)
#error "Please configure output filter's keyword max length (in log_cfg.h)"
#endif

#if !defined(LOG_NEWLINE_SIGN)
#error "Please configure output newline sign (in log_cfg.h)"
#endif

/* Logger assert for developer. */
#ifdef LOG_ASSERT_ENABLE
#define LOG_ASSERT(EXPR)                                                               \
  if (!(EXPR)) {                                                                       \
    if (log_assert_hook == NULL) {                                                     \
      LOGA(__FILE__, "(%s) has assert failed at %s:%ld.", #EXPR, __FUNCTION__,         \
           __LINE__);                                                                  \
      while (1)                                                                        \
        ;                                                                              \
    } else {                                                                           \
      log_assert_hook(#EXPR, __FUNCTION__, __LINE__);                                  \
    }                                                                                  \
  }
#else
#define LOG_ASSERT(EXPR) ((void)0);
#endif

#ifndef LOG_OUTPUT_ENABLE
#define log_assert(tag, ...)
#define log_error(tag, ...)
#define log_warn(tag, ...)
#define log_info(tag, ...)
#define log_debug(tag, ...)
#define log_verbose(tag, ...)
#else /* LOG_OUTPUT_ENABLE */
#if LOG_OUTPUT_LVL >= LOG_LVL_ASSERT
#define log_assert(tag, ...)                                                           \
  log_output(LOG_LVL_ASSERT, tag, filename(__FILE__), __FUNCTION__, __LINE__,          \
             __VA_ARGS__)
#else
#define log_assert(tag, ...)
#endif /* LOG_OUTPUT_LVL >= LOG_LVL_ASSERT */

#if LOG_OUTPUT_LVL >= LOG_LVL_ERROR
#define log_error(tag, ...)                                                            \
  log_output(LOG_LVL_ERROR, tag, filename(__FILE__), __FUNCTION__, __LINE__,           \
             __VA_ARGS__)
#else
#define log_error(tag, ...)
#endif /* LOG_OUTPUT_LVL >= LOG_LVL_ERROR */

#if LOG_OUTPUT_LVL >= LOG_LVL_WARN
#define log_warn(tag, ...)                                                             \
  log_output(LOG_LVL_WARN, tag, filename(__FILE__), __FUNCTION__, __LINE__, __VA_ARGS__)
#else
#define log_warn(tag, ...)
#endif /* LOG_OUTPUT_LVL >= LOG_LVL_WARN */

#if LOG_OUTPUT_LVL >= LOG_LVL_INFO
#define log_info(tag, ...)                                                             \
  log_output(LOG_LVL_INFO, tag, filename(__FILE__), __FUNCTION__, __LINE__, __VA_ARGS__)
#else
#define log_info(tag, ...)
#endif /* LOG_OUTPUT_LVL >= LOG_LVL_INFO */

#if LOG_OUTPUT_LVL >= LOG_LVL_DEBUG
#define log_debug(tag, ...)                                                            \
  log_output(LOG_LVL_DEBUG, tag, filename(__FILE__), __FUNCTION__, __LINE__,           \
             __VA_ARGS__)
#else
#define log_debug(tag, ...)
#endif /* LOG_OUTPUT_LVL >= LOG_LVL_DEBUG */

#if LOG_OUTPUT_LVL == LOG_LVL_VERBOSE
#define log_verbose(tag, ...)                                                          \
  log_output(LOG_LVL_VERBOSE, tag, filename(__FILE__), __FUNCTION__, __LINE__,         \
             __VA_ARGS__)
#else
#define log_verbose(tag, ...)
#endif /* LOG_OUTPUT_LVL == LOG_LVL_VERBOSE */
#endif /* LOG_OUTPUT_ENABLE */

/* all formats index */
typedef enum {
  LOG_FMT_LVL    = 1 << 0, /**< level */
  LOG_FMT_TAG    = 1 << 1, /**< tag */
  LOG_FMT_TIME   = 1 << 2, /**< current time */
  LOG_FMT_P_INFO = 1 << 3, /**< process info */
  LOG_FMT_T_INFO = 1 << 4, /**< thread info */
  LOG_FMT_DIR    = 1 << 5, /**< file directory and name */
  LOG_FMT_FUNC   = 1 << 6, /**< function name */
  LOG_FMT_LINE   = 1 << 7, /**< line number */
} LogFmtIndex;

/* macro definition for all formats */
#define LOG_FMT_ALL                                                                    \
  (LOG_FMT_LVL | LOG_FMT_TAG | LOG_FMT_TIME | LOG_FMT_P_INFO | LOG_FMT_T_INFO          \
   | LOG_FMT_DIR | LOG_FMT_FUNC | LOG_FMT_LINE)

/* output log's filter */
typedef struct {
  uint8_t level;
  char    tag[LOG_FILTER_TAG_MAX_LEN + 1];
  char    keyword[LOG_FILTER_KW_MAX_LEN + 1];
} LogFilter, *LogFilter_t;

typedef struct {
  LogFilter filter;
  size_t    enabled_fmt_set[LOG_LVL_TOTAL_NUM];
  bool      output_enabled;
  bool      output_lock_enabled;
  bool      output_is_locked_before_enable;
  bool      output_is_locked_before_disable;

#ifdef LOG_COLOR_ENABLE
  bool text_color_enabled;
#endif
} Logger, *Logger_t;

/* Logger error code */
typedef enum { LOG_NO_ERR, LOG_ERR_INIT } LogErrorCode;

/* elog.c */
LogErrorCode log_init(void);
void         log_start(void);
void         log_set_output_enabled(bool enabled);
bool         log_get_output_enabled(void);
void         log_set_text_color_enabled(bool enabled);
bool         log_get_text_color_enabled(void);
void         log_set_fmt(uint8_t level, size_t set);
void         log_set_filter(uint8_t level, const char* tag, const char* keyword);
void         log_set_filter_lvl(uint8_t level);
void         log_set_filter_tag(const char* tag);
void         log_set_filter_kw(const char* keyword);
void         log_raw(const char* format, ...);

void log_output(uint8_t level, const char* tag, const char* file, const char* func,
                const long line, const char* format, ...);
void log_output_lock_enabled(bool enabled);
extern void (*log_assert_hook)(const char* expr, const char* func, size_t line);
void log_assert_set_hook(void (*hook)(const char* expr, const char* func, size_t line));
int8_t      log_find_lvl(const char* log);
const char* log_find_tag(const char* log, uint8_t lvl, size_t* tag_len);
void        log_hexdump(const char* name, uint8_t width, uint8_t* buf, uint16_t size);

#if LOG_OUTPUT_LVL >= LOG_LVL_ASSERT
#if defined(LOG_TAG)
#define LOGA(...) log_assert(LOG_TAG, __VA_ARGS__)
#else
#define LOGA(...) log_assert("ASSERT", __VA_ARGS__)
#endif
#else
#define LOGA(...) ((void)0);
#endif

#if LOG_OUTPUT_LVL >= LOG_LVL_ERROR
#if defined(LOG_TAG)
#define LOGE(...) log_error(LOG_TAG, __VA_ARGS__)
#else
#define LOGE(...) log_error("ERROR", __VA_ARGS__)
#endif
#else
#define LOGE(...) ((void)0);
#endif

#if LOG_OUTPUT_LVL >= LOG_LVL_WARN
#if defined(LOG_TAG)
#define LOGW(...) log_warn(LOG_TAG, __VA_ARGS__)
#else
#define LOGW(...) log_warn("WARN", __VA_ARGS__)
#endif
#else
#define LOGW(...) ((void)0);
#endif

#if LOG_OUTPUT_LVL >= LOG_LVL_INFO
#if defined(LOG_TAG)
#define LOGI(...) log_info(LOG_TAG, __VA_ARGS__)
#else
#define LOGI(...) log_info("INFO", __VA_ARGS__)
#endif
#else
#define LOGI(...) ((void)0);
#endif

#if LOG_OUTPUT_LVL >= LOG_LVL_DEBUG
#if defined(LOG_TAG)
#define LOGD(...) log_debug(LOG_TAG, __VA_ARGS__)
#else
#define LOGD(...) log_debug("DEBUG", __VA_ARGS__)
#endif

#define LOGHEX(TAG, LINE_LEN, PBUF, LEN) log_hexdump(TAG, LINE_LEN, PBUF, LEN)
#else
#define LOGD(...)                        ((void)0);
#define LOGHEX(TAG, LINE_LEN, PBUF, LEN) ((void)0)
#endif

#if LOG_OUTPUT_LVL >= LOG_LVL_VERBOSE
#if defined(LOG_TAG)
#define LOGV(...) log_verbose(LOG_TAG, __VA_ARGS__)
#else
#define LOGV(...) log_verbose("VERBOSE", __VA_ARGS__)
#endif
#else
#define LOGV(...) ((void)0);
#endif

/* assert API short definition */
#if !defined(assert)
#define assert LOG_ASSERT
#endif

extern const char* log_port_get_time(void);
extern const char* log_port_get_p_info(void);
extern const char* log_port_get_t_info(void);

/* log_buf.c */
void log_buf_enabled(bool enabled);
void log_buf_output(const char* log, size_t size);
void log_flush(void);

/* log_async.c */
void   log_async_enabled(bool enabled);
size_t log_async_get_log(char* log, size_t size);
size_t log_async_get_line_log(char* log, size_t size);

size_t log_strcpy(size_t cur_len, char* dst, const char* src);
size_t log_cpyln(char* line, const char* log, size_t len);

void log_module_init(void);
void zgcvt(double value, int decimals, char* array);

#ifdef __cplusplus
}
#endif

#endif /* __LOG_H__ */

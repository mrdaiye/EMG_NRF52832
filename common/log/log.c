#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include "log.h"

#define LOG_TAG "LOG"

static Logger      stLog;
/* every line log's buffer */
static char        log_buf[LOG_LINE_BUF_SIZE] = { 0 };
/* level output info */
static const char* level_output_info[]        = {
  [LOG_LVL_ASSERT] = "A", [LOG_LVL_ERROR] = "E", [LOG_LVL_WARN] = "W",
  [LOG_LVL_INFO] = "I",   [LOG_LVL_DEBUG] = "D", [LOG_LVL_VERBOSE] = "V",
};

#ifdef LOG_COLOR_ENABLE
/* color output info */
static const char* color_output_info[] = {
  LOG_COLOR_ASSERT, LOG_COLOR_ERROR, LOG_COLOR_WARN,
  LOG_COLOR_INFO,   LOG_COLOR_DEBUG, LOG_COLOR_VERBOSE,
};
#endif /* LOG_COLOR_ENABLE */

static bool get_fmt_enabled(uint8_t level, size_t set);

/* Logger assert hook */
void (*log_assert_hook)(const char* expr, const char* func, size_t line);

extern void log_port_output(const char* log, size_t size);
extern void log_port_output_dump(const char* log, size_t size);
extern void log_port_output_lock(void);
extern void log_port_output_unlock(void);

/**
 * Logger initialize.
 *
 * @return result
 */
LogErrorCode log_init(void) {
  extern LogErrorCode log_port_init(void);
  extern LogErrorCode log_async_init(void);

  LogErrorCode result = LOG_NO_ERR;

  /* port initialize */
  result = log_port_init();
  if (result != LOG_NO_ERR) {
    return result;
  }

#ifdef LOG_ASYNC_OUTPUT_ENABLE
  result = log_async_init();
  if (result != LOG_NO_ERR) {
    return result;
  }
#endif

  /* enable the output lock */
  log_output_lock_enabled(true);
  /* output locked status initialize */
  stLog.output_is_locked_before_enable  = false;
  stLog.output_is_locked_before_disable = false;

#ifdef LOG_COLOR_ENABLE
  /* disable text color by default */
  log_set_text_color_enabled(true);
#endif

  /* set level is LOG_LVL_VERBOSE */
  log_set_filter_lvl(LOG_LVL_VERBOSE);

  return result;
}

/**
 * Logger start after initialize.
 */
void log_start(void) {
  /* enable output */
  log_set_output_enabled(true);

#if defined(LOG_ASYNC_OUTPUT_ENABLE)
  log_async_enabled(true);
#endif

#if defined(LOG_BUF_OUTPUT_ENABLE)
  log_buf_enabled(true);
#endif

  /* show version */
  LOGD("Logger V%s is initialize success.\r\n", LOG_SW_VERSION);
}

/**
 * set output enable or disable
 *
 * @param enabled TRUE: enable FALSE: disable
 */
void log_set_output_enabled(bool enabled) {
  LOG_ASSERT((enabled == false) || (enabled == true));

  stLog.output_enabled = enabled;
}

#ifdef LOG_COLOR_ENABLE
/**
 * set log text color enable or disable
 *
 * @param enabled TRUE: enable FALSE:disable
 */
void log_set_text_color_enabled(bool enabled) {
  stLog.text_color_enabled = enabled;
}

/**
 * get log text color enable status
 *
 * @return enable or disable
 */
bool log_get_text_color_enabled(void) {
  return stLog.text_color_enabled;
}
#endif /* LOG_COLOR_ENABLE */

/**
 * get output is enable or disable
 *
 * @return enable or disable
 */
bool log_get_output_enabled(void) {
  return stLog.output_enabled;
}

/**
 * set log output format. only enable or disable
 *
 * @param level level
 * @param set format set
 */
void log_set_fmt(uint8_t level, size_t set) {
  LOG_ASSERT(level <= LOG_LVL_VERBOSE);

  stLog.enabled_fmt_set[level] = set;
}

/**
 * set log filter all parameter
 *
 * @param level level
 * @param tag tag
 * @param keyword keyword
 */
void log_set_filter(uint8_t level, const char* tag, const char* keyword) {
  LOG_ASSERT(level <= LOG_LVL_VERBOSE);

  log_set_filter_lvl(level);
  log_set_filter_tag(tag);
  log_set_filter_kw(keyword);
}

/**
 * set log filter's level
 *
 * @param level level
 */
void log_set_filter_lvl(uint8_t level) {
  LOG_ASSERT(level <= LOG_LVL_VERBOSE);

  stLog.filter.level = level;
}

/**
 * set log filter's tag
 *
 * @param tag tag
 */
void log_set_filter_tag(const char* tag) {
  strncpy(stLog.filter.tag, tag, LOG_FILTER_TAG_MAX_LEN);
}

/**
 * set log filter's keyword
 *
 * @param keyword keyword
 */
void log_set_filter_kw(const char* keyword) {
  strncpy(stLog.filter.keyword, keyword, LOG_FILTER_KW_MAX_LEN);
}

/**
 * lock output
 */
void log_output_lock(void) {
  if (stLog.output_lock_enabled) {
    log_port_output_lock();
    stLog.output_is_locked_before_disable = true;
  } else {
    stLog.output_is_locked_before_enable = true;
  }
}

/**
 * unlock output
 */
void log_output_unlock(void) {
  if (stLog.output_lock_enabled) {
    log_port_output_unlock();
    stLog.output_is_locked_before_disable = false;
  } else {
    stLog.output_is_locked_before_enable = false;
  }
}

/**
 * output RAW format log
 *
 * @param format output format
 * @param ... args
 */
void log_raw(const char* format, ...) {
  va_list args;
  size_t  log_len = 0;
  int     fmt_result;

  /* check output enabled */
  if (!stLog.output_enabled) {
    return;
  }

  /* args point to the first variable parameter */
  va_start(args, format);

  /* lock output */
  log_output_lock();

  /* package log data to buffer */
  fmt_result = vsnprintf(log_buf, LOG_LINE_BUF_SIZE, format, args);

  /* output converted log */
  if ((fmt_result > -1) && (fmt_result <= LOG_LINE_BUF_SIZE)) {
    log_len = fmt_result;
  } else {
    log_len = LOG_LINE_BUF_SIZE;
  }
  /* output log */
#if defined(LOG_ASYNC_OUTPUT_ENABLE)
  extern void log_async_output(uint8_t level, const char* sLog, size_t size);
  /* raw log will using assert level */
  log_async_output(LOG_LVL_ASSERT, log_buf, log_len);
#else
  log_port_output(log_buf, log_len);
#endif
  /* unlock output */
  log_output_unlock();

  va_end(args);
}

/**
 * get format enabled
 *
 * @param level level
 * @param set format set
 *
 * @return enable or disable
 */
static bool get_fmt_enabled(uint8_t level, size_t set) {
  LOG_ASSERT(level <= LOG_LVL_VERBOSE);

  if (stLog.enabled_fmt_set[level] & set) {
    return true;
  } else {
    return false;
  }
}

/**
 * enable or disable logger output lock
 * @note disable this lock is not recommended except you want output system exception
 * log
 *
 * @param enabled true: enable  false: disable
 */
void log_output_lock_enabled(bool enabled) {
  stLog.output_lock_enabled = enabled;
  /* it will re-lock or re-unlock before output lock enable */
  if (stLog.output_lock_enabled) {
    if (!stLog.output_is_locked_before_disable
        && stLog.output_is_locked_before_enable) {
      /* the output lock is unlocked before disable, and the lock will unlocking after
       * enable */
      log_port_output_lock();
    } else if (stLog.output_is_locked_before_disable
               && !stLog.output_is_locked_before_enable) {
      /* the output lock is locked before disable, and the lock will locking after
       * enable */
      log_port_output_unlock();
    }
  }
}

/**
 * Set a hook function to Logger assert. It will run when the expression is false.
 *
 * @param hook the hook function
 */
void log_assert_set_hook(void (*hook)(const char* expr, const char* func,
                                      size_t line)) {
  log_assert_hook = hook;
}

/**
 * find the log level
 * @note make sure the log level is output on each format
 *
 * @param log log buffer
 *
 * @return log level, found failed will return -1
 */
int8_t log_find_lvl(const char* plog) {
  LOG_ASSERT(plog);
  /* make sure the log level is output on each format */
  LOG_ASSERT(stLog.enabled_fmt_set[LOG_LVL_ASSERT] & LOG_FMT_LVL);
  LOG_ASSERT(stLog.enabled_fmt_set[LOG_LVL_ERROR] & LOG_FMT_LVL);
  LOG_ASSERT(stLog.enabled_fmt_set[LOG_LVL_WARN] & LOG_FMT_LVL);
  LOG_ASSERT(stLog.enabled_fmt_set[LOG_LVL_INFO] & LOG_FMT_LVL);
  LOG_ASSERT(stLog.enabled_fmt_set[LOG_LVL_DEBUG] & LOG_FMT_LVL);
  LOG_ASSERT(stLog.enabled_fmt_set[LOG_LVL_VERBOSE] & LOG_FMT_LVL);

#ifdef LOG_COLOR_ENABLE
  uint8_t i;
  size_t  csi_start_len = strlen(CSI_START);
  for (i = 0; i < LOG_LVL_TOTAL_NUM; i++) {
    if (!strncmp(color_output_info[i], plog + csi_start_len,
                 strlen(color_output_info[i]))) {
      return i;
    }
  }
  /* found failed */
  return -1;
#else
  switch (plog[0]) {
  case 'A':
    return LOG_LVL_ASSERT;
  case 'E':
    return LOG_LVL_ERROR;
  case 'W':
    return LOG_LVL_WARN;
  case 'I':
    return LOG_LVL_INFO;
  case 'D':
    return LOG_LVL_DEBUG;
  case 'V':
    return LOG_LVL_VERBOSE;
  default:
    return -1;
  }
#endif
}

/**
 * find the log tag
 * @note make sure the log tag is output on each format
 * @note the tag don't have space in it
 *
 * @param log log buffer
 * @param lvl log level, you can get it by @see log_find_lvl
 * @param tag_len found tag length
 *
 * @return log tag, found failed will return NULL
 */
const char* log_find_tag(const char* plog, uint8_t lvl, size_t* tag_len) {
  const char *tag = NULL, *tag_end = NULL;

  LOG_ASSERT(plog);
  LOG_ASSERT(tag_len);
  LOG_ASSERT(lvl < LOG_LVL_TOTAL_NUM);
  /* make sure the log tag is output on each format */
  LOG_ASSERT(stLog.enabled_fmt_set[lvl] & LOG_FMT_TAG);

#ifdef LOG_COLOR_ENABLE
  tag = plog + strlen(CSI_START) + strlen(color_output_info[lvl])
        + strlen(level_output_info[lvl]);
#else
  tag = plog + strlen(level_output_info[lvl]);
#endif
  /* find the first space after tag */
  if ((tag_end = memchr(tag, ' ', LOG_FILTER_TAG_MAX_LEN)) != NULL) {
    *tag_len = tag_end - tag;
  } else {
    tag = NULL;
  }

  return tag;
}

/**
 * dump the hex format data to log
 *
 * @param name name for hex object, it will show on log header
 * @param width hex number for every line, such as: 16, 32
 * @param buf hex buffer
 * @param size buffer size
 */
void log_hexdump(const char* name, uint8_t width, uint8_t* buf, uint16_t size) {
#define __is_print(ch) ((unsigned int)((ch) - ' ') < 127u - ' ')

  uint16_t i, j;
  uint16_t log_len        = 0;
  char     dump_string[8] = { 0 };
  int      fmt_result;

  // if (!log.output_enabled) {
  //  return;
  //}

  /* level filter */
  if (LOG_LVL_DEBUG > stLog.filter.level) {
    return;
  } else if (!strstr(name, stLog.filter.tag)) { /* tag filter */
    return;
  }

  /* lock output */
  if (stLog.output_enabled) {
    log_output_lock();
  }

  for (i = 0; i < size; i += width) {
    /* package header */
    fmt_result = snprintf(log_buf, LOG_LINE_BUF_SIZE, "%s[%s]:[%04X-%04X] ", name,
                          log_port_get_time(), i, i + width - 1);
    /* calculate log length */
    if ((fmt_result > -1) && (fmt_result <= LOG_LINE_BUF_SIZE)) {
      log_len = fmt_result;
    } else {
      log_len = LOG_LINE_BUF_SIZE;
    }
    /* dump hex */
    for (j = 0; j < width; j++) {
      if (i + j < size) {
        snprintf(dump_string, sizeof(dump_string), "%02X ", buf[i + j]);
      } else {
        strncpy(dump_string, "   ", sizeof(dump_string));
      }
      log_len += log_strcpy(log_len, log_buf + log_len, dump_string);
      if ((j + 1) % 8 == 0) {
        log_len += log_strcpy(log_len, log_buf + log_len, " ");
      }
    }
    log_len += log_strcpy(log_len, log_buf + log_len, "  ");
    /* dump char for hex */
    for (j = 0; j < width; j++) {
      if (i + j < size) {
        snprintf(dump_string, sizeof(dump_string), "%c",
                 __is_print(buf[i + j]) ? buf[i + j] : '.');
        log_len += log_strcpy(log_len, log_buf + log_len, dump_string);
      }
    }
    /* overflow check and reserve some space for newline sign */
    if (log_len + strlen(LOG_NEWLINE_SIGN) > LOG_LINE_BUF_SIZE) {
      log_len = LOG_LINE_BUF_SIZE - strlen(LOG_NEWLINE_SIGN);
    }
    /* package newline sign */
    log_len += log_strcpy(log_len, log_buf + log_len, LOG_NEWLINE_SIGN);
    /* do log output */

    if (!stLog.output_enabled) {
      log_port_output_dump(log_buf, log_len);
    } else {
#if defined(LOG_ASYNC_OUTPUT_ENABLE)
      extern void log_async_output(uint8_t level, const char* plog, size_t size);
      log_async_output(LOG_LVL_DEBUG, log_buf, log_len);
#else
      log_port_output_dump(log_buf, log_len);
#endif
    }
  }
  /* unlock output */
  if (stLog.output_enabled) {
    log_output_unlock();
  }
}

/**
 * another copy string function
 *
 * @param cur_len current copied log length, max size is LOG_LINE_BUF_SIZE
 * @param dst destination
 * @param src source
 *
 * @return copied length
 */
size_t log_strcpy(size_t cur_len, char* dst, const char* src) {
  const char* src_old = src;

  assert(dst);
  assert(src);

  while (*src != 0) {
    /* make sure destination has enough space */
    if (cur_len++ < LOG_LINE_BUF_SIZE) {
      *dst++ = *src++;
    } else {
      break;
    }
  }
  return src - src_old;
}

/**
 * Copy line log split by newline sign. It will copy all log when the newline sign isn't
 * find.
 *
 * @param line line log buffer
 * @param log origin log buffer
 * @param len origin log buffer length
 *
 * @return copy size
 */
size_t log_cpyln(char* line, const char* plog, size_t len) {
  size_t newline_len = strlen(LOG_NEWLINE_SIGN), copy_size = 0;

  assert(line);
  assert(plog);

  while (len--) {
    *line++ = *plog++;
    copy_size++;
    if (copy_size >= newline_len
        && !strncmp(plog - newline_len, LOG_NEWLINE_SIGN, newline_len)) {
      break;
    }
  }
  return copy_size;
}

/**
 * output the log
 *
 * @param level level
 * @param tag tag
 * @param file file name
 * @param func function name
 * @param line line number
 * @param format output format
 * @param ... args
 *
 */
void log_output(uint8_t level, const char* tag, const char* file, const char* func,
                const long line, const char* format, ...) {

  size_t  tag_len = strlen(tag), log_len = 0;
  char    line_num[16]                              = { 0 };
  char    tag_sapce[LOG_FILTER_TAG_MAX_LEN / 2 + 1] = { 0 };
  va_list args;
  int     fmt_result;

  LOG_ASSERT(level <= LOG_LVL_VERBOSE);

  /* check output enabled */
  if (!stLog.output_enabled) {
    va_start(args, format);
    fmt_result = vsnprintf(log_buf, LOG_LINE_BUF_SIZE, format, args);
    va_end(args);

    log_port_output(log_buf, fmt_result);

    return;
  }

  /* level filter */
  if (level > stLog.filter.level) {
    return;
  } else if (!strstr(tag, stLog.filter.tag)) { /* tag filter */
    return;
  }
  /* args point to the first variable parameter */
  va_start(args, format);
  /* lock output */
  log_output_lock();

#ifdef LOG_COLOR_ENABLE
  /* add CSI start sign and color info */
  if (stLog.text_color_enabled) {
    log_len += log_strcpy(log_len, log_buf + log_len, CSI_START);
    log_len += log_strcpy(log_len, log_buf + log_len, color_output_info[level]);
  }
#endif

  /* package level info */
  if (get_fmt_enabled(level, LOG_FMT_LVL)) {
    log_len += log_strcpy(log_len, log_buf + log_len, level_output_info[level]);
  }
  /* package tag info */
  if (get_fmt_enabled(level, LOG_FMT_TAG)) {
    log_len += log_strcpy(log_len, log_buf + log_len, tag);
    /* if the tag length is less than 50% LOG_FILTER_TAG_MAX_LEN, then fill space */
    if (tag_len <= LOG_FILTER_TAG_MAX_LEN / 2) {
      memset(tag_sapce, ' ', LOG_FILTER_TAG_MAX_LEN / 2 - tag_len);
      log_len += log_strcpy(log_len, log_buf + log_len, tag_sapce);
    }
    log_len += log_strcpy(log_len, log_buf + log_len, " ");
  }
  /* package time, process and thread info */
  if (get_fmt_enabled(level, LOG_FMT_TIME | LOG_FMT_P_INFO | LOG_FMT_T_INFO)) {
    log_len += log_strcpy(log_len, log_buf + log_len, "[");
    /* package time info */
    if (get_fmt_enabled(level, LOG_FMT_TIME)) {
      log_len += log_strcpy(log_len, log_buf + log_len, log_port_get_time());
      if (get_fmt_enabled(level, LOG_FMT_P_INFO | LOG_FMT_T_INFO)) {
        log_len += log_strcpy(log_len, log_buf + log_len, " ");
      }
    }
    /* package process info */
    if (get_fmt_enabled(level, LOG_FMT_P_INFO)) {
      log_len += log_strcpy(log_len, log_buf + log_len, log_port_get_p_info());
      if (get_fmt_enabled(level, LOG_FMT_T_INFO)) {
        log_len += log_strcpy(log_len, log_buf + log_len, " ");
      }
    }
    /* package thread info */
    if (get_fmt_enabled(level, LOG_FMT_T_INFO)) {
      log_len += log_strcpy(log_len, log_buf + log_len, log_port_get_t_info());
    }
    log_len += log_strcpy(log_len, log_buf + log_len, "] ");
  }

  if (get_fmt_enabled(level, LOG_FMT_DIR | LOG_FMT_FUNC | LOG_FMT_LINE)) {
    log_len += log_strcpy(log_len, log_buf + log_len, "(");

    if (get_fmt_enabled(level, LOG_FMT_DIR)) {
      log_len += log_strcpy(log_len, log_buf + log_len, file);
      if (get_fmt_enabled(level, LOG_FMT_FUNC)) {
        log_len += log_strcpy(log_len, log_buf + log_len, " ");
      } else if (get_fmt_enabled(level, LOG_FMT_LINE)) {
        log_len += log_strcpy(log_len, log_buf + log_len, ":");
      }
    }

    if (get_fmt_enabled(level, LOG_FMT_FUNC)) {
      log_len += log_strcpy(log_len, log_buf + log_len, func);
      if (get_fmt_enabled(level, LOG_FMT_LINE)) {
        log_len += log_strcpy(log_len, log_buf + log_len, ":");
      }
    }

    if (get_fmt_enabled(level, LOG_FMT_LINE)) {
      snprintf(line_num, 16, "%ld", line);
      log_len += log_strcpy(log_len, log_buf + log_len, line_num);
    }
    log_len += log_strcpy(log_len, log_buf + log_len, ")  ");
  }
  /* package other log data to buffer. '\0' must be added in the end by vsnprintf. */
  fmt_result = vsnprintf(log_buf + log_len, LOG_LINE_BUF_SIZE - log_len, format, args);

  va_end(args);
  /* calculate log length */
  if ((log_len + fmt_result <= LOG_LINE_BUF_SIZE) && (fmt_result > -1)) {
    log_len += fmt_result;
  } else {
    /* using max length */
    log_len = LOG_LINE_BUF_SIZE;
  }
  /* overflow check and reserve some space for CSI end sign and newline sign */
#ifdef LOG_COLOR_ENABLE
  if (log_len + (sizeof(CSI_END) - 1) > LOG_LINE_BUF_SIZE) {
    /* using max length */
    log_len = LOG_LINE_BUF_SIZE;
    /* reserve some space for CSI end sign */
    log_len -= (sizeof(CSI_END) - 1);
#else
  if (log_len > LOG_LINE_BUF_SIZE) {
    /* using max length */
    log_len = LOG_LINE_BUF_SIZE;
#endif /* LOG_COLOR_ENABLE */
  }
  /* keyword filter */
  if (stLog.filter.keyword[0] != '\0') {
    /* add string end sign */
    log_buf[log_len] = '\0';
    /* find the keyword */
    if (!strstr(log_buf, stLog.filter.keyword)) {
      /* unlock output */
      log_output_unlock();
      return;
    }
  }

#ifdef LOG_COLOR_ENABLE
  /* add CSI end sign */
  if (stLog.text_color_enabled) {
    log_len += log_strcpy(log_len, log_buf + log_len, CSI_END);
  }
#endif

  /* package newline sign */
  // log_len += log_strcpy(log_len, log_buf + log_len, LOG_NEWLINE_SIGN);
  /* output log */
#if defined(LOG_ASYNC_OUTPUT_ENABLE)
  extern void log_async_output(uint8_t level, const char* plog, size_t size);
  log_async_output(level, log_buf, log_len);
#else
  log_port_output(log_buf, log_len);
#endif
  /* unlock output */
  log_output_unlock();
}

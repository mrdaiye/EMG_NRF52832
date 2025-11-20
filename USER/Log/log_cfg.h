#ifndef _LOG_CFG_H_
#define _LOG_CFG_H_
/*---------------------------------------------------------------------------*/
/* enable log output. */
#define LOG_OUTPUT_ENABLE
/* setting static output log level. range: from LOG_LVL_ASSERT to LOG_LVL_VERBOSE */
#define LOG_OUTPUT_LVL LOG_LVL_VERBOSE
/* enable assert check */
//#define LOG_ASSERT_ENABLE
/* buffer size for every line's log */
#define LOG_LINE_BUF_SIZE 256
/* output line number max length */
#define LOG_LINE_NUM_MAX_LEN 8 
/* output filter's tag max length */
#define LOG_FILTER_TAG_MAX_LEN 16
/* output filter's keyword max length */
#define LOG_FILTER_KW_MAX_LEN 16
/* output newline sign */
#define LOG_NEWLINE_SIGN "\r\n"

/*---------------------------------------------------------------------------*/
/* enable log color */
#define LOG_COLOR_ENABLE
/* change the some level logs to not default color if you want */
// 1. 通用格式控制 :
//	0 重置所有属性 1 高亮/加粗 2 暗淡 4 下划线 5 闪烁 7 反转 8 隐藏
// 2. 前景色 : 30 黑色 31 红色 32 绿色 33 黄色 34 蓝色 35 品红 36 青色 37 白色
// 3. 背景色 : 40 黑色 41 红色 42 绿色 43 黄色 44 蓝色 45 品红 46 青色 47 白色

#ifdef LOG_COLOR_ENABLE
#define CSI_START "\033["
#define CSI_END   "\033[0m"
/* output log front color */
#define F_BLACK   "30;"
#define F_RED     "31;"
#define F_GREEN   "32;"
#define F_YELLOW  "33;"
#define F_BLUE    "34;"
#define F_MAGENTA "35;"
#define F_CYAN    "36;"
#define F_WHITE   "37;"
/* output log background color */
#define B_NULL
#define B_BLACK   "40;"
#define B_RED     "41;"
#define B_GREEN   "42;"
#define B_YELLOW  "43;"
#define B_BLUE    "44;"
#define B_MAGENTA "45;"
#define B_CYAN    "46;"
#define B_WHITE   "47;"
/* output log fonts style */
#define S_BOLD      "1m"
#define S_UNDERLINE "4m"
#define S_BLINK     "5m"
//#define S_NORMAL "22m"
#define S_NORMAL "1m"
/* output log default color definition: [front color] + [background color] + [show
 * style] */
#ifndef LOG_COLOR_ASSERT
#define LOG_COLOR_ASSERT (F_MAGENTA B_NULL S_NORMAL)
#endif
#ifndef LOG_COLOR_ERROR
#define LOG_COLOR_ERROR (F_RED B_NULL S_NORMAL)
#endif
#ifndef LOG_COLOR_WARN
#define LOG_COLOR_WARN (F_YELLOW B_NULL S_NORMAL)
#endif
#ifndef LOG_COLOR_INFO
#define LOG_COLOR_INFO (F_CYAN B_NULL S_NORMAL)
#endif
#ifndef LOG_COLOR_DEBUG
#define LOG_COLOR_DEBUG (F_GREEN B_NULL S_NORMAL)
#endif
#ifndef LOG_COLOR_VERBOSE
#define LOG_COLOR_VERBOSE (F_BLUE B_NULL S_NORMAL)
#endif
#endif /* LOG_COLOR_ENABLE */

/*---------------------------------------------------------------------------*/
/* enable asynchronous output mode */
//#define LOG_ASYNC_OUTPUT_ENABLE
/* the highest output level for async mode, other level will sync output */
#define LOG_ASYNC_OUTPUT_LVL LOG_LVL_DEBUG
/* buffer size for asynchronous output mode */
#define LOG_ASYNC_OUTPUT_BUF_SIZE (LOG_LINE_BUF_SIZE * LOG_LINE_NUM_MAX_LEN)
/* each asynchronous output's log which must end with newline sign */
//#define LOG_ASYNC_LINE_OUTPUT
/* asynchronous output mode using POSIX pthread implementation */
//#define LOG_ASYNC_OUTPUT_USING_PTHREAD
/*---------------------------------------------------------------------------*/
/* enable buffered output mode */
//#define LOG_BUF_OUTPUT_ENABLE
/* buffer size for buffered output mode */
#define LOG_BUF_OUTPUT_BUF_SIZE (LOG_LINE_BUF_SIZE * LOG_LINE_NUM_MAX_LEN)

#endif /* _LOG_CFG_H_ */

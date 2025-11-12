#ifndef __UTILS__H__
#define __UTILS__H__

int log_d(const char* sFormat, ...);
int log_dump_hex(const char* pbuf, int iLen);

#define Z_DEBUG

#ifdef Z_DEBUG
#include <stdio.h>
#define Z_DBG(...)      log_d(__VA_ARGS__)
#define Z_DUMP_HEX(...) log_dump_hex(__VA_ARGS__)
#else
#define Z_DBG(...)
#define Z_DUMP_HEX(...)
#endif

//===================================================================================
// 返回代码
//===================================================================================
#define Z_ERR_NONE 0x0000U  //函数正常返回，没有错误发生

#define Z_ERR_TIMER_ALLOC 0x0020U  //定时器分配错误

/* prints if error is detected */
#define RET_CHK(x)                                                                     \
  if ((x) != Z_ERR_NONE) {                                                             \
    Z_DBG("File:%s Line:%d Error(0x%04X).\r\n", __FILE__, __LINE__, (x));              \
  }

/*将四字节uint8_t数据转换成uint32_t数据：U8BUF不能是表达式，必须是一个算好的指针值，低位在前
 */
#define LittleU8_To_U32(U8BUF)                                                         \
  (((U8BUF)[0]) | ((U8BUF)[1] << 8UL) | ((U8BUF)[2] << 16UL) | ((U8BUF)[3] << 24UL))

/*将两字节uint8_t数据转换成uint16数据：U8BUF不能是表达式，必须是一个算好的指针值，低位在前
 */
#define LittleU8_To_U16(U8BUF) (((U8BUF)[0]) | ((U8BUF)[1] << 8UL))

/*将四字节uint8_t数据转换成uint32_t数据：U8BUF不能是表达式，必须是一个算好的指针值，高位在前
 */
#define U8_To_U32(U8BUF)                                                               \
  (((U8BUF)[0] << 24UL) | ((U8BUF)[1] << 16UL) | ((U8BUF)[2] << 8UL) | ((U8BUF)[3]))

/*将两字节uint8_t数据转换成uint16数据：U8BUF不能是表达式，必须是一个算好的指针值，高位在前
 */
#define U8_To_U16(U8BUF) (((U8BUF)[0] << 8UL) | ((U8BUF)[1]))

/* 将1字节代表的两个BCD码转换成十进制数据 */
#define BCD_2_DEC(BCDByte) ((((BCDByte) >> 4) * 10) + ((BCDByte)&0x0F))

int comp(const void* a, const void* b);
int comp_uint(const void* a, const void* b);

double my_sqrt_newton(double num);
int    my_abs(int n);
double nPow(double dData, uint8_t iTimes);
double my_pow(double x, double y);
void   zgcvt(double _Value, int decimals, char* _DstBuf);
int    log_d(const char* sFormat, ...);
int    log_dump_hex(const char* pbuf, int iLen);

#ifdef RTT_SCOPE
void jscope_init(void);
void jscope_output(uint8_t* pBuf, uint16_t usLen);
#endif

uint8_t  z_chksum_8(uint8_t* pData, int iPos, int iLen);
uint32_t z_cmp_str(const uint8_t* pSrc, const uint8_t* pDest, uint32_t uiCmpLen);
uint32_t z_is_digit(uint8_t ucData);
uint32_t z_is_bcd_digit(const uint8_t* TData, uint32_t BYTE_LONG);
// uint32_t z_is_bcd_datetime(const uint8_t* DTData);
uint32_t z_get_field_len(const uint8_t* ptrSrc, uint32_t uiFindLen, uint8_t Symbol);
uint32_t z_get_field(const uint8_t* ptrSrc, uint32_t uiGetLen, uint8_t* Field_p,
                     uint8_t Symbol);
uint32_t z_chk_field(const uint8_t* ptrSrc, uint32_t uiCheckLen, uint8_t Symbol);
uint8_t  z_chk_xor(const uint8_t* ptrSrc, uint32_t uiCheckLen);
uint32_t z_sum_chk(const uint8_t* ptrSrc, uint32_t uiCheckLen);
void     z_dec2bcd(uint8_t* ptrBuf, uint32_t uiDecLen);

#endif

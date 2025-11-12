#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "math.h"
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
#include "SEGGER_RTT.h"
#include "utils.h"

int comp(const void* a, const void* b) {
  return *(int*)a - *(int*)b;
}

int comp_uint(const void* a, const void* b) {
  return *(uint32_t*)a - *(uint32_t*)b;
}

/**	@brief	浮点数转字符串
 *	@details  用于代替sprintf 的%f参数，使用%f参数需要打开链接器-u _printf_float开关,
 *但这样生成的BIN文件因为调用了编译器系统的依赖库，会增加10KByte左右
 *
 *	@param		_Value 输入的浮点数
 *	@param		decimals 小数位数
 *	@param		_DstBuf 输出的字符串存放位置，空间由调用者提供
 */
void zgcvt(double value, int decimals, char* array) {
  uint16_t IntegerPart;  //整数部分
  double   DecimalPart;  //小数部分
  uint8_t  i = 0;
  uint8_t  j = 0;
  uint16_t temp;
  uint8_t  bit = 0;

  //判断正负数
  if (value < 0) {
    value    = 0.0 - value;
    array[0] = '-';
    bit      = 1;  //标记负数
    i++;
  }
  //分离整数和小数
  if (value >= 1)  //大于1的浮点数
  {
    IntegerPart = (uint16_t)value;  //传入的值强制转换为整数
  } else {
    IntegerPart = 0;  //小于1的浮点数 
  }
  DecimalPart = value - IntegerPart;  //获取小数部分

  //处理整数部分
  if (IntegerPart == 0)  //小于1的浮点数
  {
    if (bit)  //如果是负数
    {
      array[1] = '0';
      array[2] = '.';
      i        = 2;
    } else {
      array[0] = '0';
      array[1] = '.';
      i        = 1;
    }
  } else  //大于1的浮点数
  {
    while (IntegerPart > 0) {
      array[i++] = IntegerPart % 10 + '0';
      IntegerPart /= 10;
    }
    i--;  //退出来记录前一个位置

    //修正数据位置
    if (bit)  //为负数的时候
    {
      if (i % 2 == 0)  //位数为偶数
      {
        for (j = 1; j <= i / 2; j++)  //最中间的数字位置不变
        {
          temp             = array[j];
          array[j]         = array[i + 1 - j];
          array[i + 1 - j] = temp;
        }
      } else  //位数为奇数
        for (j = 1; j <= (i - 1) / 2; j++) {
          temp             = array[j];
          array[j]         = array[i + 1 - j];
          array[i + 1 - j] = temp;
        }
    } else if (i % 2 == 0)  //位数为奇数
    {
      for (j = 0; j < i / 2; j++)  //最中间的数字位置不变
      {
        temp         = array[j];
        array[j]     = array[i - j];
        array[i - j] = temp;
      }
    } else  //位数为偶数
      for (j = 0; j < (i + 1) / 2; j++) {
        temp         = array[j];
        array[j]     = array[i - j];
        array[i - j] = temp;
      }
    array[++i] = '.';  //添加小数点
  }
  //小数部分处理

  i++;
  int tt = 10;
  for (int k = 0; k < decimals; k++) {
    array[i++] = (int)(DecimalPart * tt) % 10 + '0';
    tt *= 10;
    // array[i++] = (DecimalPart * 10) % 10 + '0';
    // array[i++] = (DecimalPart * 100) % 10 + '0';
  }
  array[i] = '\0';
}

/*  日期范围 */
//年 99  月 1-12  日 1-31  时 0-23  分 0-59  秒 0-59
// static const uint8_t DateTimeBound[6] = { 0x99, 0x12, 0x31, 0x23, 0x59, 0x59 };
#define ACCURACY            100
#define PRECISION_THRESHOLD 0.0000001

#ifdef RTT_SCOPE
#define JS_RTT_CHANNEL 1
bool bJscopeInit = false;
char JS_RTT_UpBuffer[256];  // J-Scope RTT Buffer

void jscope_init(void) {
  SEGGER_RTT_ConfigUpBuffer(JS_RTT_CHANNEL, "JScope_i4i2", (char*)JS_RTT_UpBuffer,
                            sizeof(JS_RTT_UpBuffer), SEGGER_RTT_MODE_NO_BLOCK_SKIP);
  bJscopeInit = true;
}

void jscope_output(uint8_t* pBuf, uint16_t usLen) {
  if (!bJscopeInit) {
    jscope_init();
  }
  SEGGER_RTT_Write(JS_RTT_CHANNEL, (const char*)pBuf, usLen);
}
#endif  // RTT_SCOPE

#if 0

double my_sqrt_newton(double num) {
  double X     = num;
  double pre_X = num / 2.0;
  // while (fabs(X - pre_X) > PRECISION_THRESHOLD) {
  while ((X - pre_X) > PRECISION_THRESHOLD || (X - pre_X) < -0.0000001) {
    pre_X = X;
    X     = (num + pre_X * pre_X) / (2 * pre_X);
  }
  return X;
}

int my_abs(int n) {
  return n < 0 ? -n : n;
}

double nPow(double dData, uint8_t iTimes) {
  double dRet = dData;
  for (int i = 0; i < iTimes - 1; i++) {
    dRet *= dData;
  }

  return dRet;
}

static double func1(double x, int n) {
  int    number = 1;
  int    i, j;
  double x1n = 1, x1 = 1;  // x1n表示x1的number次幂

  for (i = 0; i < n; i++) {  // number即10^n
    number = number * 10;
  }

  while (my_abs(x1n - x) > 0.0001) {  //通过牛顿迭代法计算t^number=x(t为未知数)的根
    x1n = 1;
    for (j = 0; j < number; j++) {
      x1n = x1n * x1;
    }

    x1 = ((number - 1) * x1n + x) / (number * x1n / x1);

    x1n = 1;
    for (j = 0; j < number; j++) {
      x1n = x1n * x1;
    }  //经过多次迭代，x1n的值逼近方程的根t
  }

  return x1;
}



/**	@brief		牛顿迭代法实现pow
 *	@details
 *
 *	@param		x
 *	@param		y
 *	@retval		double
 */
double my_pow(double x, double y) {
  int    positive = 1;  //用来储存y的正负
  double answer   = 1;  //即结果

  if (x > 0 && y > 0) {
    positive = 1;
  } else if (x != 0 && y == 0) {
    return 1;
  } else if (x > 0 && y < 0) {
    y        = -y;
    positive = 0;
  } else if (x == 0 && y > 0) {
    return 0;
  } else if (x == 0 && y <= 0) {
    // return 1 / 0;
    return 0;
  } else if (x < 0 && (y - (int)y < 0.0001 || (y - (int)y > 0.999))) {
    if (y > 0) {
      positive = 1;
    } else {
      y        = -y;
      positive = 0;
    }
  } else {
    // return 1 / 0;
    return 0;
  }

  int integer = (int)y;
  int i, j;

  for (i = 0; i < integer; i++) {
    answer = answer * x;
  }

  if ((y - (int)y < 0.0001 || y - (int)y > 0.999)
      && positive == 1) {  //如果y为整数，跳过小数运算部分
    return answer;
  }
  if ((y - (int)y < 0.0001 || y - (int)y > 0.999) && positive == 0) {
    return 1 / answer;
  }

  double decimal = y - (int)y;

  for (i = 1; i <= ACCURACY; i++) {  // ACCURACY表示计算精度
    decimal = decimal * 10;

    for (j = 0; j < (int)decimal; j++) {
      answer = answer * func1(x, i);
    }
    decimal = decimal - (int)decimal;
  }

  if (positive == 1) {
    return answer;
  } else {
    return 1 / answer;
  }
}


/**	@brief	  	 调试信息输出
 *	@details
 *
 *	@param		sFormat 格式化字符串
 *	@param		... 变参
 *	@retval		int
 *	@see      log_dump_hex
 *	@par 示例：
 *	@code
    log_d();
 *	@endcode
 */
int log_d(const char* sFormat, ...) {
  int     r;
  va_list ParamList;

  va_start(ParamList, sFormat);
  r = SEGGER_RTT_vprintf(0, sFormat, &ParamList);
  va_end(ParamList);

  return r;
}

/**	@brief		调试信息以十六进制方式输出一段BUFFER的数据
 *
 *	@param		pbuf   需要输出的buffer指针
 *	@param		iLen   需要输出的buffer长度
 *	@retval		int
 *	@see		  log_d
 *	@par 示例：
 *	@code
    log_dump_hex(pbuf, 32);
 *	@endcode
 */
int log_dump_hex(const char* pbuf, int iLen) {
  int i;

  SEGGER_RTT_printf(0, "\r\n");
  for (i = 1; i < iLen + 1; i++) {
    SEGGER_RTT_printf(0, "%02x ", *pbuf);
    pbuf++;

    if (i % 32 == 0) {
      SEGGER_RTT_printf(0, "\r\n");
    }
  }
  SEGGER_RTT_printf(0, "\r\n");

  return 0;
}

/**	@brief		 计算8位CheckSum值
 *
 *	@param		pData
 *	@param		iPos
 *	@param		iLen
 *	@retval		uint8_t 0~255
 */
uint8_t z_chksum_8(uint8_t* pData, int iPos, int iLen) {
  uint8_t cSum = 0;
  int     i    = 0;

  if (iLen == 0)
    return 0;

  while (i < iLen) {
    cSum ^= pData[i + iPos];
    i++;
  }

  return cSum;
}

/************************************************************************************
** 函数名称 :  z_cmp_str
** 参数     :  const uint8_t * pSrc :
** 参数     :  const uint8_t * pDest :
** 参数     :  uint32_t uiCmpLen :
** 功能描述 :  比较两个字符串,最多比较FUNTION_MAXOP_LONG字节
** 返回值   :  正确返回1,错误返回0
**-----------------------------------------------------------------------------------
** 创建日期 :  2016/05/10 17:33
** 修改记录 :
************************************************************************************/
uint32_t z_cmp_str(const uint8_t* pSrc, const uint8_t* pDest, uint32_t uiCmpLen) {
  uint32_t i;

  for (i = 0; i < uiCmpLen; i++) {
    if (pSrc[i] != pDest[i]) {
      return 0;
    }
  }

  return 1;
}

/************************************************************************************
** 函数名称 :  z_is_digit
** 参数     :  uint8_t ucData :
** 功能描述 :  判断字符是否是数字
** 返回值   :
**-----------------------------------------------------------------------------------
** 创建日期 :  2016/05/10 17:11
** 修改记录 :
************************************************************************************/
uint32_t z_is_digit(uint8_t ucData) {
  if ((ucData >= '0') && (ucData <= '9')) {
    return 1;
  } else {
    return 0;
  }
}

/************************************************************************************
** 函数名称 :  z_is_bcd_digit
** 参数     :  const uint8_t * TData :
** 参数     :  uint32_t BYTE_LONG :
** 功能描述 :
*判断字符串是否是BCD数字，对传进来的字节的高四位和低四位分别进行判断，看是否是BCD码数字
** 返回值   :  1表示正确
**-----------------------------------------------------------------------------------
** 创建日期 :  2016/05/10 17:13
** 修改记录 :
************************************************************************************/
uint32_t z_is_bcd_digit(const uint8_t* TData, uint32_t BYTE_LONG) {
  uint32_t i;
  uint8_t  BCD4bit;

  for (i = 0; i < BYTE_LONG; i++) {
    BCD4bit = (TData[i] >> 4) & 0x0f;
    if (BCD4bit > 0x09) {
      return 0;
    }

    BCD4bit = TData[i] & 0x0f;
    if (BCD4bit > 0x09) {
      return 0;
    }
  }

  return 1;
}

/************************************************************************************
** 函数名称 :  z_is_bcd_datetime
** 参数     :  const uint8_t * DTData : 年月日 时分秒
** 功能描述 :
*判断字符串是否是BCD格式时间，对传进来的字节的高四位和低四位分别进行判断，看是否是
**            BCD格式时间
** 返回值   :  1表示正确
**-----------------------------------------------------------------------------------
** 创建日期 :  2016/05/10 17:13
** 修改记录 :
************************************************************************************/
// uint32_t z_is_bcd_datetime(const uint8_t* DTData) {
//  uint32_t i;
//
//  // BCD数字检查
//  if (1 != z_is_bcd_digit(DTData, 6)) {
//    return 0;
//  }
//
//  //范围检查
//  for (i = 0; i < 6; i++) {
//    if (DTData[i] > DateTimeBound[i]) {
//      return 0;
//    }
//  }
//
//  return 1;
//}

/************************************************************************************
** 函数名称 :  z_get_field_len
** 参数     :  const uint8_t * ptrSrc :保存域的记录指针
** 参数     :  uint32_t uiFindLen :搜索长度
** 参数     :  uint8_t Symbol :分隔域的符号
** 功能描述 :  获取记录中以Symbol符号隔离的域长度
** 返回值   :
**-----------------------------------------------------------------------------------
** 创建日期 :  2016/05/10 17:16
** 修改记录 :
************************************************************************************/
uint32_t z_get_field_len(const uint8_t* ptrSrc, uint32_t uiFindLen, uint8_t Symbol) {
  uint32_t i;

  for (i = 0; i < uiFindLen; i++) {
    if (Symbol == ptrSrc[i]) {
      break;
    }
  }

  return i;
}

/************************************************************************************
** 函数名称 :  z_get_field
** 参数     :  const uint8_t * ptrSrc :保存记录指针
** 参数     :  uint32_t uiGetLen :域数据采集的长度
** 参数     :  uint8_t * Field_p :域数据存放指针
** 参数     :  uint8_t Symbol :分隔域的符号
** 功能描述 :  获取记录中的各域成员数据,都以Symbol字符为分界符
** 返回值   :  实际采集的域数据长度
**-----------------------------------------------------------------------------------
** 创建日期 :  2016/05/10 17:19
** 修改记录 :
************************************************************************************/
uint32_t z_get_field(const uint8_t* ptrSrc, uint32_t uiGetLen, uint8_t* Field_p,
                     uint8_t Symbol) {
  uint32_t i;

  for (i = 0; i < uiGetLen; i++) {
    if (Symbol == ptrSrc[i]) {
      break;
    }

    Field_p[i] = ptrSrc[i];
  }

  return i;
}

/************************************************************************************
** 函数名称 :  z_chk_field
** 参数     :  const uint8_t * ptrSrc :被检域指针
** 参数     :  uint32_t uiCheckLen :被检域的长度
** 参数     :  uint8_t Symbol :匹配字符
** 功能描述 :
*检查域内的内容是否为数字或Symbol，用于检查数字中间夹杂着另外一个符号的字符串
** 返回值   :
**-----------------------------------------------------------------------------------
** 创建日期 :  2016/05/10 17:20
** 修改记录 :
************************************************************************************/
uint32_t z_chk_field(const uint8_t* ptrSrc, uint32_t uiCheckLen, uint8_t Symbol) {
  uint32_t i;

  for (i = 0; i < uiCheckLen; i++) {
    if ((1 != z_is_digit(ptrSrc[i])) && (ptrSrc[i] != Symbol)) {
      return 0;
    }
  }

  return 1;
}

/************************************************************************************
** 函数名称 :  z_chk_xor
** 参数     :  const uint8_t * ptrSrc :
** 参数     :  uint32_t uiCheckLen :检验数据长度
** 功能描述 :  字符串异或校验
** 返回值   :  校验结果
**-----------------------------------------------------------------------------------
** 创建日期 :  2016/05/10 17:22
** 修改记录 :
************************************************************************************/
uint8_t z_chk_xor(const uint8_t* ptrSrc, uint32_t uiCheckLen) {
  uint32_t i;
  uint8_t  xor8;

  xor8 = 0;
  for (i = 0; i < uiCheckLen; i++) {
    xor8 ^= ptrSrc[i];
  }

  return xor8;
}

/************************************************************************************
** 函数名称 :  z_sum_chk
** 参数     :  const uint8_t * ptrSrc :
** 参数     :  uint32_t uiCheckLen :检验数据长度
** 功能描述 :  字符串加和校验
** 返回值   :  校验结果
**-----------------------------------------------------------------------------------
** 创建日期 :  2016/05/10 17:23
** 修改记录 :
************************************************************************************/
uint32_t z_sum_chk(const uint8_t* ptrSrc, uint32_t uiCheckLen) {
  uint32_t i;
  uint8_t  sum8 = 0;

  for (i = 0; i < uiCheckLen; i++) {
    sum8 += ptrSrc[i];
  }

  return sum8;
}

/************************************************************************************
** 函数名称 :  z_dec2bcd
** 参数     :  uint8_t * ptrBuf : 【in out】输入十进制数组, 输出BCD码数组
** 参数     :  uint32_t uiDecLen :要转换的字节数
** 功能描述 :  将十进制数组转换成BCD码数组
** 返回值   :  无
**-----------------------------------------------------------------------------------
** 创建日期 :  2016/05/10 17:29
** 修改记录 :
************************************************************************************/
void z_dec2bcd(uint8_t* ptrBuf, uint32_t uiDecLen) {
  uint32_t i;
  uint8_t  BcdTmp8;

  for (i = 0; i < uiDecLen; i++) {
    BcdTmp8   = ptrBuf[i];
    ptrBuf[i] = (BcdTmp8 / 10) << 4;
    ptrBuf[i] += (BcdTmp8 % 10);
  }
}
#endif

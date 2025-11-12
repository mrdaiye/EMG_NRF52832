#ifndef __APP_PROTOCOL_H__
#define __APP_PROTOCOL_H__

#include "ble_m.h"

#define BG_RET_SUCCESS           0   /**< 正常返回 */
#define BG_ERR_PARAM             -1  /**< 参数错误 */
#define BG_ERR_CONNECT           -2  /**< 连接设备失败 */
#define BG_ERR_EXCEED_CONNECTION -3  /**< 超过网关最大连接数 */
#define BG_ERR_DISCONNECT        -4  /**< 断开连接设备失败 */
#define BG_ERR_DEV_NOT_CONNECTED -5  /**< 设备未连接 */
#define BG_ERR_UNKNOW_CHAR       -6  /**< 特征通道不存在 */
#define BG_ERR_READ_CHAR         -7  /**< 读取特征通道错误 */
#define BG_ERR_WRITE_CHAR        -8  /**< 写入特征通道错误 */
#define BG_ERR_WHITELIST_FULL    -9  /**< 白名单存储空间不足 */
#define BG_ERR_ITEM_NOT_EXIST    -10 /**< 白名单条目不存在 */
#define BG_ERR_BUSY              -11 /**< 网关忙 */
#define BG_ERR_NOT_SCANED        -12 /**< 没有在扫描列表中发现当前设备MAC */
#define BG_ERR_TIMEOUT           -13 /**< 超时 */

void app_process_cmd(const char* pBuf, uint16_t usLen);
// void     app_lbs_service_init(void);  // 私有服务初始化
// uint32_t ble_lbs_init(ble_lbs_t* p_lbs, const ble_lbs_init_t* p_lbs_init);

#endif

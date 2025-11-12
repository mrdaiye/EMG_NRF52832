#ifndef PM_M_H__
#define PM_M_H__

#define SEC_PARAM_BOND            1 /**< Perform bonding. */
#define SEC_PARAM_MITM            1  // 0 /**< Man In The Middle protection not required. */
#define SEC_PARAM_LESC            0  // 1 /**< 启用LE安全连接。 */
#define SEC_PARAM_KEYPRESS        0  /**< 按键通知未启用。 */
#define SEC_PARAM_IO_CAPABILITIES BLE_GAP_IO_CAPS_DISPLAY_ONLY /**< 只有显示能力（用于设备不具备输入能力的情况）. */
#define SEC_PARAM_OOB             0  /**< Out Of Band data not available. */
#define SEC_PARAM_MIN_KEY_SIZE    7  /**< 最小加密密钥大小（8字节）。 */
#define SEC_PARAM_MAX_KEY_SIZE    16 /**< 以8字节为单位的最大加密密钥大小。 */

/**@brief 初始化Peer Manager的功能。
 */
void peer_manager_init(void);

#endif  // PM_M_H__

#ifndef __APP_PROTOCOL_H__
#define __APP_PROTOCOL_H__

#define BG_RET_SUCCESS           0   /**< �������� */
#define BG_ERR_PARAM             -1  /**< �������� */
#define BG_ERR_CONNECT           -2  /**< �����豸ʧ�� */
#define BG_ERR_EXCEED_CONNECTION -3  /**< ����������������� */
#define BG_ERR_DISCONNECT        -4  /**< �Ͽ������豸ʧ�� */
#define BG_ERR_DEV_NOT_CONNECTED -5  /**< �豸δ���� */
#define BG_ERR_UNKNOW_CHAR       -6  /**< ����ͨ�������� */
#define BG_ERR_READ_CHAR         -7  /**< ��ȡ����ͨ������ */
#define BG_ERR_WRITE_CHAR        -8  /**< д������ͨ������ */
#define BG_ERR_WHITELIST_FULL    -9  /**< �������洢�ռ䲻�� */
#define BG_ERR_ITEM_NOT_EXIST    -10 /**< ��������Ŀ������ */
#define BG_ERR_BUSY              -11 /**< ����æ */
#define BG_ERR_NOT_SCANED        -12 /**< û����ɨ���б��з��ֵ�ǰ�豸MAC */
#define BG_ERR_TIMEOUT           -13 /**< ��ʱ */

void app_process_cmd(const char* pBuf, uint16_t usLen);
// void     app_lbs_service_init(void);  // ˽�з����ʼ��
// uint32_t ble_lbs_init(ble_lbs_t* p_lbs, const ble_lbs_init_t* p_lbs_init);

#endif

#include "pm_m.h"
#include "ble_conn_state.h"
#include "ble_m.h"
#include "fds.h"
#include "sdk_errors.h"
#include "sdk_config.h"
#include "peer_manager.h"
#include "peer_manager_handler.h"
#include "app_serialport.h"
#include "cJSON.h"
#include "log.h"

// 全局安全参数变量，在文件开头声明以确保所有函数都能访问
ble_gap_sec_params_t sec_param;

void do_get_bond_data_once(pm_peer_id_t s_peer_id) {

  int                    iSize = sizeof(pm_peer_data_bonding_t);
  char                   tmpbuff[256];
  pm_peer_data_bonding_t p_bond_data;

  if (pm_peer_data_bonding_load(s_peer_id, &p_bond_data) == NRF_SUCCESS) {
    char* ptr = (char*)&p_bond_data;

    if (ptr == NULL) {
      return;
    }

    memset((char*)tmpbuff, 0x0, sizeof(tmpbuff));
    for (int i = 0; i < iSize; i++) {
      sprintf((char*)tmpbuff + i * 2, "%02X", *(ptr + i));
    }
    LOGD("peer_id:%d size:%d temp_size:%d key:%s \r\n", s_peer_id, iSize,
         strlen(tmpbuff), (char*)tmpbuff);

    // LOGW("%s\r\n", tmpbuff);
    // app_serialport_tx((uint8_t*)&p_data, sizeof(pm_peer_data_bonding_t));

    // cJSON* root;
    // root = cJSON_CreateObject();
    // if (root) {

    // size_t len;
    // memset((char*)tmpbuff, 0x0, sizeof(tmpbuff));
    //   if (mbedtls_base64_encode((uint8_t*)tmpbuff, sizeof(tmpbuff), &len,
    //   (uint8_t*)ptr,
    //                             iSize)
    //       == 0) {
    //     cJSON_AddStringToObject(root, "operate", "key_update");
    //     cJSON_AddNumberToObject(root, "peer_id", (uint16_t)s_peer_id);
    //     // cJSON_AddStringToObject(root, "key", (char*)tmpbuff);
    //     cJSON_AddStringToObject(root, "key", (char*)tmpbuff);
    // NRF_LOG_RAW_INFO("KEY:%s\n", tmpbuff);

    //    char* str_print = cJSON_Print(root);
    //    // NRF_LOG_RAW_INFO("len:%d %s\n", strlen(str_print), str_print);
    //    NRF_LOG_PROCESS();
    //    app_serialport_tx((uint8_t*)str_print, strlen((char*)str_print));
    //    free(str_print);
    //}

    //  cJSON_Delete(root);
    //}
  }
}

/**@brief Function for handling Peer Manager events.
 *
 * @param[in] p_evt  Peer Manager event.
 */
static void pm_evt_handler(pm_evt_t const* p_evt) {
  // ret_code_t err_code;

  pm_handler_on_pm_evt(p_evt);
  pm_handler_disconnect_on_sec_failure(p_evt);
  pm_handler_flash_clean(p_evt);

  switch (p_evt->evt_id) {
#if 0
  case PM_EVT_CONN_SEC_SUCCEEDED: {
    /* Restore default Peer Manager configuration */
    ble_gap_sec_params_t sec_params;
    memset(&sec_params, 0, sizeof(sec_params));

    sec_params.bond           = SEC_PARAM_BOND;
    sec_params.mitm           = SEC_PARAM_MITM;
    sec_params.lesc           = SEC_PARAM_LESC;
    sec_params.keypress       = SEC_PARAM_KEYPRESS;
    sec_params.io_caps        = SEC_PARAM_IO_CAPABILITIES;
    sec_params.oob            = SEC_PARAM_OOB;
    sec_params.min_key_size   = SEC_PARAM_MIN_KEY_SIZE;
    sec_params.max_key_size   = SEC_PARAM_MAX_KEY_SIZE;
    sec_params.kdist_own.enc  = 1;
    sec_params.kdist_own.id   = 1;
    sec_params.kdist_peer.enc = 1;
    sec_params.kdist_peer.id  = 1;

    err_code = pm_sec_params_set(&sec_params);
    APP_ERROR_CHECK(err_code);
  } break;
#endif

  case PM_EVT_CONN_SEC_CONFIG_REQ:
    LOGD("pm_evt_handler ==> PM_EVT_CONN_SEC_CONFIG_REQ\r\n");
    // pm_conn_sec_config_t temp;
    // temp.allow_repairing = true;
    // pm_conn_sec_config_reply(p_evt->conn_handle, &temp);
    break;

  case PM_EVT_CONN_SEC_PARAMS_REQ:
    LOGD("pm_evt_handler ==> PM_EVT_CONN_SEC_PARAMS_REQ\r\n");
    // 使用预设的安全参数响应配对请求
    pm_conn_sec_params_reply(p_evt->conn_handle, &sec_param, NULL);
    LOGI("使用预设安全参数进行配对\r\n");
    break;

  case PM_EVT_PEER_DATA_UPDATE_SUCCEEDED: {
    LOGD("PM_EVT_PEER_DATA_UPDATE_SUCCEEDED\r\n");
    do_get_bond_data_once(p_evt->peer_id);  // ��ӡ����
  } break;

  case PM_EVT_PEERS_DELETE_SUCCEEDED:
    LOGD("PM_EVT_PEERS_DELETE_SUCCEEDED\r\n");
    // adv_scan_start();
    break;

  case PM_EVT_CONN_SEC_FAILED: {
    LOGD("PM_EVT_CONN_SEC_FAILED: peer_id=%d, procedure=%d, error=0x%04x\r\n",
         p_evt->peer_id, p_evt->params.conn_sec_failed.procedure,
         p_evt->params.conn_sec_failed.error);

    // �Զ��豸��ʧ����Ϣʱ���°�
    // if (p_evt->params.conn_sec_failed.procedure == PM_CONN_SEC_PROCEDURE_ENCRYPTION
    //    && p_evt->params.conn_sec_failed.error
    //         == PM_CONN_SEC_ERROR_PIN_OR_KEY_MISSING) {
    //  LOGD("Peer lost bond info. Start re-bonding\r\n");
    //   err_code = pm_conn_secure(p_evt->conn_handle, true);
    //  if (err_code != NRF_SUCCESS) {
    //    LOGW("Cannot fix out-of-sync bonding: 0x%08x\r\n", err_code);
    //  }
    //}
  } break;

  default:
    break;
  }
}

void peer_manager_init(void) {
  ret_code_t err_code;

  err_code = pm_init();
  APP_ERROR_CHECK(err_code);

  memset(&sec_param, 0, sizeof(ble_gap_sec_params_t));

  // ������Χ��ȫ����İ�ȫ������
  sec_param.bond           = SEC_PARAM_BOND;
  sec_param.mitm           = SEC_PARAM_MITM;
  sec_param.lesc           = SEC_PARAM_LESC;
  sec_param.keypress       = SEC_PARAM_KEYPRESS;
  sec_param.io_caps        = SEC_PARAM_IO_CAPABILITIES;
  sec_param.oob            = SEC_PARAM_OOB;
  sec_param.min_key_size   = SEC_PARAM_MIN_KEY_SIZE;
  sec_param.max_key_size   = SEC_PARAM_MAX_KEY_SIZE;
  sec_param.kdist_own.enc  = 1;
  sec_param.kdist_own.id   = 1;
  sec_param.kdist_peer.enc = 1;
  sec_param.kdist_peer.id  = 1;

  err_code = pm_sec_params_set(&sec_param);
  APP_ERROR_CHECK(err_code);

  err_code = pm_register(pm_evt_handler);  // ��ӡ�ص�
  APP_ERROR_CHECK(err_code);
}

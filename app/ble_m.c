#include "main.h"
#include "ble_m.h"
#include "app_protocol.h"
#include "app_serialport.h"
#include "app_utils.h"
#include "cqueue.h"

#define OP_WRITE_CCCD       1
#define OP_WRITE_CHAR       2
#define OP_REPORT_CONNECTED 3

NRF_BLE_SCAN_DEF(m_scan); /**< 扫描模块实例。 */
// NRF_BALLOC_DEF(m_srv_pool, sizeof(device_srv_t), NRF_SDH_BLE_CENTRAL_LINK_COUNT);

scanned_device_t m_scaned_dev[DEVICE_TO_FIND_MAX];
device_srv_t     g_astDev[NRF_SDH_BLE_CENTRAL_LINK_COUNT];

char    g_connecting_dev_name[DEVICE_NAME_MAX_SIZE];
uint8_t g_connecting_dev_addr[BLE_GAP_ADDR_LEN];
APP_TIMER_DEF(m_conn_dev_delay_timer);

static volatile bool m_scanning        = false;
static volatile bool m_connecting      = false;
static volatile bool m_connected       = false;
volatile int         m_connected_count = 0;

static char* mp_roles_str[] = {
  "INVALID",
  "CENTRAL",
  "PERIPHERAL",
};

ble_gap_conn_params_t const m_connParam = { MIN_CONN_INTERVAL, MAX_CONN_INTERVAL,
                                            NRF_BLE_SCAN_SLAVE_LATENCY, SUPER_TIMEOUT };

// 等待连接队列定义
#define MAX_WAIT_CONNECT_NUM 6
typedef struct {
  uint8_t addr[BLE_GAP_ADDR_LEN];
  uint8_t flag;  // 0:无效   1：有效
  uint8_t __pad;
  char    dev_name[DEVICE_NAME_MAX_SIZE];
} wait_conn_t;
wait_conn_t g_astWaitConnQueue[MAX_WAIT_CONNECT_NUM];

// 等待读写操作返回结果队列定义
#define MAX_CMD_WT_QUEUE_NUM 10
#define OP_NOTIFY            0
#define OP_READ              1
#define OP_WRITE             2
typedef struct {
  uint16_t handle;    // 蓝牙连接句柄
  uint8_t  cmd_type;  // 0: 开Notify   1:读   2：写
  uint8_t  flag;      // 0: 无效    1：有效
  uint32_t startTick;
} cmd_wt_t;
cmd_wt_t g_astWtt[MAX_CMD_WT_QUEUE_NUM];

/************************************************************************************
 *	@brief		蓝牙读写命令等待结果异步返回入队
 *	@details	在发送给蓝牙设备读写指令成功后加入等待队列，读写回调成功后返回后台
 *
 *	@param		pstWt
 *	@retval		void
 ***********************************************************************************/
void app_wt_queue_in(cmd_wt_t* pstWt) {
  for (int i = 0; i < MAX_CMD_WT_QUEUE_NUM; i++) {
    if (g_astWtt[i].flag == 0) {
      memcpy((char*)&g_astWtt[i], (char*)pstWt, sizeof(cmd_wt_t));
      g_astWtt[i].startTick = ut_get_tick();

      return;
    }
  }
}

/************************************************************************************
 *	@brief		等待蓝牙命令执行结果操作超时处理
 *	@details	受影响的操作有特征通道打开、读、写, 2秒无读写成功则向后台返回超时
 *
 *	@param
 *	@retval		void
 ***********************************************************************************/
void app_wt_queue_timeout_clean(void) {
  uint32_t currentTick = ut_get_tick();

  for (int i = 0; i < MAX_CMD_WT_QUEUE_NUM; i++) {
    if (g_astWtt[i].flag == 1) {
      if (currentTick - g_astWtt[i].startTick > 2000) {
        CRITICAL_REGION_ENTER();
        g_astWtt[i].flag = 0;
        CRITICAL_REGION_EXIT();

        // app_bg_cmd_result(g_astWtt[i].msgid, BG_ERR_TIMEOUT);
      }
    }
  }
}

/************************************************************************************
 *	@brief		蓝牙读写命令异步返回
 *	@details
 *
 *	@param		hdl    蓝牙连接句柄
 *	@param		pstr   返回数据
 *	@retval		void
 ***********************************************************************************/
void app_wt_return(uint16_t hdl, char* pstr) {
  cmd_wt_t* pstWtt = NULL;
  int       i      = 0;

  for (i = 0; i < MAX_CMD_WT_QUEUE_NUM; i++) {
    if (g_astWtt[i].handle == hdl) {
      pstWtt = &g_astWtt[i];
      break;
    }
  }

  if (i >= MAX_CMD_WT_QUEUE_NUM || pstWtt->flag == 0) {
    return;
  }

  switch (pstWtt->cmd_type) {
  case OP_NOTIFY:
  case OP_WRITE:
    break;

  case OP_READ:
    if (pstr != NULL) {
      // app_bg_read_data_result(pstWtt->msgid, BG_RET_SUCCESS, pstr);
    }
    break;

  default:
    break;
  }

  pstWtt->flag = 0;
}

void scan_device_info_clear(void) {
  // 如果正在连接某一个设备，先不清除扫描列表
  if (m_connecting) {
    return;
  }

  // LOGI("Clear scan device list");
  memset(m_scaned_dev, 0, sizeof(scanned_device_t) * DEVICE_TO_FIND_MAX);
}

void print_chars(char_data_t* pSrvChar, ble_uuid_t usUuid) {
  if (usUuid.uuid == 0) {
    return;
  }

  ble_gatt_char_props_t const* p_char_props = &pSrvChar->char_props;
  LOGD("CHAR: %X T:%d[ B:%d R:%d WOR:%d W:%d N:%d I:%d S:%d ]\r\n", usUuid.uuid,
       usUuid.type, p_char_props->broadcast, p_char_props->read,
       p_char_props->write_wo_resp, p_char_props->write, p_char_props->notify,
       p_char_props->indicate, p_char_props->auth_signed_wr);
}

bool ble_dev_isconnected(uint8_t* pAddr) {
  if (pAddr == NULL) {
    return false;
  }

  for (int i = 0; i < NRF_SDH_BLE_CENTRAL_LINK_COUNT; i++) {
    if (g_astDev[i].connected == false) {
      continue;
    }

    if (memcmp(pAddr, g_astDev[i].addr, BLE_GAP_ADDR_LEN) == 0) {
      return true;
    }
  }

  return false;
}

/************************************************************************************
 *	@brief		设置描述符属性
 *	@details
 *
 *	@param		conn_handle   连接句柄
 *	@param		desc_handle   描述符句柄
 *	@param		cccd          CCCD值
 *	@retval		void
 ***********************************************************************************/
uint32_t ble_cccd_set(uint16_t conn_handle, uint16_t desc_handle, uint16_t cccd) {
  ret_code_t               err_code;
  ble_gattc_write_params_t write_params;
  uint8_t                  data_buf[2] = { LSB_16(cccd), MSB_16(cccd) };
  uint8_t                  data_len    = sizeof(data_buf);

  write_params.write_op = BLE_GATT_OP_WRITE_REQ;
  write_params.handle   = desc_handle;
  write_params.len      = data_len;
  write_params.p_value  = data_buf;
  write_params.offset   = 0;
  write_params.flags    = BLE_GATT_EXEC_WRITE_FLAG_PREPARED_WRITE;

  // Set CCCD descriptor value.
  err_code = sd_ble_gattc_write(conn_handle, &write_params);

  if (err_code != NRF_SUCCESS) {
    LOGE("Open Notify error\r\n");
  } else {
    LOGI("Open Notify success\r\n");
    app_ble_central_conn_state(true);
  }

  return err_code;
}

/************************************************************************************
 *	@brief		向指定连接下的特征值写入数据
 *	@details
 *
 *	@param		conn_handle   连接句柄
 *	@param		desc_handle   描述符句柄
 *	@param		pBuf          写入数据指针
 *	@param		usLen         写入数据长度
 *	@retval		bool
 ***********************************************************************************/
uint32_t ble_char_write(uint16_t conn_handle, uint16_t desc_handle, uint8_t* pBuf,
                        uint16_t usLen) {
  ret_code_t               err_code;
  ble_gattc_write_params_t write_params;

  write_params.write_op = BLE_GATT_OP_WRITE_REQ;
  write_params.handle   = desc_handle;
  write_params.len      = usLen;
  write_params.p_value  = pBuf;
  write_params.offset   = 0;
  write_params.flags    = BLE_GATT_EXEC_WRITE_FLAG_PREPARED_WRITE;

  err_code = sd_ble_gattc_write(conn_handle, &write_params);

  return err_code;
}

/************************************************************************************
 *	@brief		扫描指定特征ID的CCCD属性
 *	@details
 *
 *	@param		char_uuid      特征值 UUID
 *	@param		conn_handle    连接句柄
 *	@retval		void
 ***********************************************************************************/
static void cccd_descriptors_search(uint16_t char_uuid, uint16_t conn_handle) {
  uint8_t                  i;
  ret_code_t               err_code;
  ble_gattc_handle_range_t hRange;
  uint16_t                 hStart   = 0;
  uint16_t                 hEnd     = 0;
  srv_char_t*              pstChars = &g_astDev[conn_handle].chars;

  // 搜索初始特征句柄。
  for (i = 0; i < pstChars->count; i++) {
    if (pstChars->char_data[i].uuid.uuid == char_uuid) {
      hStart = pstChars->char_data[i].value_handle + 1;
      break;
    }
  }

  // Searching for the handle of the final characteristic if the characteristic is not
  // the last one in the service.
  if ((i < (pstChars->count - 1)) && (pstChars->char_data[i + 1].uuid.uuid != 0)) {
    // 如果特征不是最后一个，启动一个句柄，该句柄等于下一个特征的声明句柄。
    hEnd = pstChars->char_data[i + 1].decl_handle - 1;
  }
  // 搜索最终特征的句柄。如果该特征是服务中的最后一个特征，则结束句柄等于服务结束句柄
  else {
    for (uint8_t j = 0; j < g_astDev[conn_handle].service_count; j++) {
      if ((hStart > g_astDev[conn_handle].services[j].handle_range.start_handle)
          && (hStart <= g_astDev[conn_handle].services[j].handle_range.end_handle)) {
        hEnd = g_astDev[conn_handle].services[j].handle_range.end_handle;
        break;
      }
    }
  }

  hRange.start_handle = hStart;
  hRange.end_handle   = hEnd;

  // 发现描述符在找到的句柄范围内。
  err_code = sd_ble_gattc_descriptors_discover(conn_handle, &hRange);
  APP_ERROR_CHECK(err_code);
}

/************************************************************************************
 *	@brief		CCCD描述符发现响应
 *	@details
 *
 *	@param		p_ble_gattc_evt    GATT客户端事件指针
 *	@retval		void
 ***********************************************************************************/
static void cccd_descriptors_discovery(ble_gattc_evt_t const* p_ble_gattc_evt) {
  int         i;
  uint16_t    hConn    = p_ble_gattc_evt->conn_handle;
  srv_char_t* pstChars = &g_astDev[hConn].chars;
  // uint8_t     aucTmp[32] = { 0 };

  for (i = 0; i < pstChars->count; i++) {
    // 如果可以启用通知。
    if ((pstChars->char_data[i].char_props.notify
         || pstChars->char_data[i].char_props.indicate)
        && (pstChars->char_data[i].cccd_desc_handle == 0)) {

      // 搜索CCCD描述符句柄
      cccd_descriptors_search(pstChars->char_data[i].uuid.uuid, hConn);

      return;
    }
  }

  // 自动开启Notify
  for (int j = 0; j < pstChars->count; j++) {
    if (pstChars->char_data[j].char_props.notify) {
      ble_cccd_set(hConn, pstChars->char_data[j].cccd_desc_handle, 0x01);
      break;
    } else if (pstChars->char_data[j].char_props.indicate) {
      ble_cccd_set(hConn, pstChars->char_data[j].cccd_desc_handle, 0x02);
      break;
    }
  }

  m_connecting = false;
}

/************************************************************************************
 *	@brief		主服务发现响应
 *	@details	This function will handle the primary service discovery response.
 *
 *	@param		p_ble_gattc_evt GATT客户端事件指针
 *	@retval		void
 ***********************************************************************************/
static void on_primary_srv_discovery_rsp(ble_gattc_evt_t const* p_ble_gattc_evt) {
  uint16_t                  offset = 0;
  uint16_t                  count;
  uint16_t                  usNum;
  uint16_t                  hConn = p_ble_gattc_evt->conn_handle;
  ret_code_t                err_code;
  ble_gattc_handle_range_t* p_handle_range;
  uint8_t                   i;

  ble_gattc_evt_prim_srvc_disc_rsp_t const* p_prim_serv =
    &(p_ble_gattc_evt->params.prim_srvc_disc_rsp);

  ble_gattc_service_t* const p_service = g_astDev[hConn].services;

  offset = g_astDev[hConn].srv_disc_offset;
  count  = p_prim_serv->count;

  // 如果没有找到更多的服务。
  if ((count != 0) && (p_ble_gattc_evt->gatt_status == BLE_GATT_STATUS_SUCCESS)) {
    if ((count + offset) > MAX_SERVICE_COUNT) {
      usNum = MAX_SERVICE_COUNT - offset;
    } else {
      usNum = count;
    }

    // 保存业务数据。
    memcpy((p_service + offset), p_prim_serv->services,
           usNum * sizeof(ble_gattc_service_t));

    offset += count;
    g_astDev[hConn].srv_disc_offset = offset;

    g_astDev[hConn].service_count = offset;

    bool bBreak = false;

    for (i = offset - count; i < offset; i++) {
      if (p_service[i].handle_range.end_handle == 0xFFFF) {
        p_service[i].handle_range.end_handle =
          p_service[i].handle_range.start_handle + 30;
      }

      if (p_service[i].uuid.uuid != 0) {
        LOGD("0_UUID: %X type: 0x%X   HANDLE_RANGE:%d-%d\r\n", p_service[i].uuid.uuid,
             p_service[i].uuid.type, p_service[i].handle_range.start_handle,
             p_service[i].handle_range.end_handle);
      }

      // POS5813打印机连接FFF0服务    MHT-P26打印机连接18F0服务
      if (p_service[i].uuid.uuid == 0xFFF0 || p_service[i].uuid.uuid == 0x18F0) {
        p_handle_range = &p_service[i].handle_range;
        if (p_handle_range) {
          // 特征的发现。
          err_code = sd_ble_gattc_characteristics_discover(hConn, p_handle_range);
        }

        g_astDev[hConn].srv_disc_offset = 0;

        bBreak = true;
      }
    }
    if (bBreak) {
      return;
    }

    /* 如果没有到达最后一个服务，则必须使用新的start句柄再次调用此函数。 */
    err_code = sd_ble_gattc_primary_services_discover(
      hConn, p_prim_serv->services[count - 1].handle_range.end_handle + 1, NULL);
    APP_ERROR_CHECK(err_code);
  } else {
    g_astDev[hConn].service_count = offset;

    // 寻找起始句柄范围。
    for (int j = 0; j < offset; j++) {
      if (p_service[j].uuid.uuid == 0xFFF0 || p_service[i].uuid.uuid == 0x18F0) {
        p_handle_range = &p_service[j].handle_range;
        if (p_handle_range) {
          // 特征的发现。
          err_code = sd_ble_gattc_characteristics_discover(hConn, p_handle_range);
        }

        g_astDev[hConn].srv_disc_offset = 0;
      }
    }
    // if (p_handle_range) {
    //   // Characteristic discovery.
    //   err_code = sd_ble_gattc_characteristics_discover(hConn, p_handle_range);
    // }

    // m_pDevice[hConn]->srv_disc_offset = 0;
  }
}

/************************************************************************************
 *	@brief		描述符发现响应事件处理
 *	@details
 *
 *	@param		p_ble_gattc_evt    GATT客户端事件指针
 *	@retval		void
 ***********************************************************************************/
static void on_desc_discovery_rsp(const ble_gattc_evt_t* const p_ble_gattc_evt) {
  uint16_t    count;
  uint16_t    hConn = p_ble_gattc_evt->conn_handle;
  ret_code_t  err_code;
  uint8_t     j        = 0;
  srv_char_t* pstChars = &g_astDev[hConn].chars;

  count = p_ble_gattc_evt->params.desc_disc_rsp.count;

  // 如果没有找到更多的描述符。
  if (count == 0) {
    LOGE("No descriptors for characteristic, notifications and indications "
         "not possible\r\n");
    return;
  }

  if (p_ble_gattc_evt->gatt_status != BLE_GATT_STATUS_SUCCESS) {
    return;
  }

  // 如果找到描述符，将其连接到特征。
  for (uint8_t i = 0; i < count; i++) {
    if (p_ble_gattc_evt->params.desc_disc_rsp.descs[i].uuid.uuid
        == BLE_UUID_DESCRIPTOR_CLIENT_CHAR_CONFIG) {
      for (j = 0; j < pstChars->count; j++) {
        if (pstChars->char_data[j].cccd_desc_handle == 0
            && (pstChars->char_data[j].char_props.notify
                || pstChars->char_data[j].char_props.indicate)) {
          pstChars->char_data[j].cccd_desc_handle =
            p_ble_gattc_evt->params.desc_disc_rsp.descs[i].handle;

          LOGD("on_descriptor_discovery_rsp. char:0x%x  notify:%d indicate:%d \r\n",
               pstChars->char_data[j].uuid.uuid,
               pstChars->char_data[j].char_props.notify,
               pstChars->char_data[j].char_props.indicate);

          break;
        }
      }

      cccd_descriptors_discovery(p_ble_gattc_evt);

      return;
    }
  }

  LOGE("----------------------------------------\r\n");
  // 如果没有找到最后一个描述符，则查找要搜索的新句柄范围。
  ble_gattc_handle_range_t handle_range;
  memset(&handle_range, 0, sizeof(handle_range));

  handle_range.start_handle =
    p_ble_gattc_evt->params.desc_disc_rsp.descs[count - 1].handle + 1;

  for (uint8_t i = 0; i < pstChars->count; i++) {
    // 搜索结束句柄，搜索描述符。
    if ((handle_range.start_handle >= pstChars->char_data[i].value_handle)
        && (i < (pstChars->count - 1))) {
      // 如果当前特性不是最后使用的
      handle_range.end_handle = pstChars->char_data[i + 1].decl_handle - 1;
      break;
    }
    // 如果该特征最后一次投入使用，则搜索服务端句柄。
    LOGI("cccd_descriptors_discovery");
    if (i == (pstChars->count - 1)) {
      for (uint8_t j = 0; j < g_astDev[hConn].service_count; j++) {
        if ((handle_range.start_handle
             > g_astDev[hConn].services[j].handle_range.start_handle)
            && (handle_range.start_handle
                < g_astDev[hConn].services[j].handle_range.end_handle)) {
          handle_range.end_handle = g_astDev[hConn].services[j].handle_range.end_handle;
          break;
        }
      }
    }
  }

  // 如果没有到达最后一个描述符，则必须使用新的句柄范围再次调用此函数。
  err_code = sd_ble_gattc_descriptors_discover(hConn, &handle_range);
  APP_ERROR_CHECK(err_code);
}

/************************************************************************************
 *	@brief		特征ID发现响应
 *	@details
 *
 *	@param		p_ble_gattc_evt GATT客户端事件指针
 *	@retval		void
 ***********************************************************************************/
static void on_chars_discovery_rsp(ble_gattc_evt_t const* p_ble_gattc_evt) {
  uint16_t    count;
  uint16_t    offset = 0;
  uint16_t    nCount;
  ret_code_t  err_code;
  uint16_t    hConn    = p_ble_gattc_evt->conn_handle;
  srv_char_t* pstChars = &g_astDev[hConn].chars;
  int         i;

  // For readability.
  offset = g_astDev[hConn].char_disc_offset;
  count  = p_ble_gattc_evt->params.char_disc_rsp.count;
  ble_gattc_evt_char_disc_rsp_t const* p_char_disc_rsp_evt;

  p_char_disc_rsp_evt = &(p_ble_gattc_evt->params.char_disc_rsp);

  if (p_ble_gattc_evt->gatt_status == BLE_GATT_STATUS_SUCCESS) {
    if ((count + offset) > MAX_CHARACTERISTIC_COUNT) {
      nCount = MAX_CHARACTERISTIC_COUNT - offset;
      LOGD("Too many characteristics discovered\r\n");
    } else {
      nCount = count;
    }

    // 保存特征数据。
    for (i = 0; i < nCount; i++) {
      pstChars->char_data[i + offset].decl_handle =
        p_char_disc_rsp_evt->chars[i].handle_decl;
      pstChars->char_data[i + offset].value_handle =
        p_char_disc_rsp_evt->chars[i].handle_value;
      pstChars->char_data[i + offset].uuid = p_char_disc_rsp_evt->chars[i].uuid;
      pstChars->char_data[i + offset].char_props =
        p_char_disc_rsp_evt->chars[i].char_props;
      pstChars->char_data[i + offset].cccd_desc_handle = 0;

      print_chars(&pstChars->char_data[i + offset],
                  pstChars->char_data[i + offset].uuid);
    }

    offset += nCount;
    g_astDev[hConn].char_disc_offset = offset;
  }

  // 如果最后一个特征没有达到，寻找一个新的句柄范围。
  ble_gattc_handle_range_t handle_range;

  handle_range.start_handle = pstChars->char_data[offset - 1].value_handle + 1;

  // Search for end handle.
  for (uint8_t j = 0; j < g_astDev[hConn].service_count; j++) {
    if ((handle_range.start_handle
         > g_astDev[hConn].services[j].handle_range.start_handle)
        && (handle_range.start_handle
            < g_astDev[hConn].services[j].handle_range.end_handle)) {
      handle_range.end_handle = g_astDev[hConn].services[j].handle_range.end_handle;
      break;
    }
  }

  // Handle value of the characteristic being discovered is less than the end handle
  // of the service being discovered. There is no possibility of more characteristics
  // being present.
  if ((pstChars->char_data[offset - 1].value_handle >= handle_range.end_handle)
      || (offset == MAX_CHARACTERISTIC_COUNT)
      || (p_ble_gattc_evt->gatt_status != BLE_GATT_STATUS_SUCCESS)) {
    pstChars->count = offset;

    g_astDev[hConn].char_disc_offset = 0;

    // for (uint8_t i = 0; i < pstChars->count; i++) {
    //   if (pstChars->char_data[i].uuid.uuid == 0x2021) {
    //     LOGI("app_char_write(hConn, 0x2021, &ucData, 1)\r\n");

    //    uint8_t ucData = 0x20;
    //    app_char_write(hConn, pstChars->char_data[i].value_handle, &ucData, 1);
    //  }
    //}

    LOGI("on_characteristics_discovery_rsp complete\n");
    // Search for the CCCD descriptors.
    cccd_descriptors_discovery(p_ble_gattc_evt);

    return;
  }

  // 如果没有达到最后一个特征，则必须使用新的句柄范围再次调用此函数。
  err_code =
    sd_ble_gattc_characteristics_discover(p_ble_gattc_evt->conn_handle, &handle_range);
  APP_ERROR_CHECK(err_code);
}

/************************************************************************************
 *	@brief		处理读响应的函数。
 *	@details
 *
 *	@param		p_ble_gattc_evt    指向GATT客户端事件的指针。
 *	@retval		void
 ***********************************************************************************/
static void on_read_rsp(const ble_gattc_evt_t* const p_ble_gattc_evt) {
  const ble_gattc_evt_read_rsp_t* pReadRsp = &(p_ble_gattc_evt->params.read_rsp);

  // uint8_t aucTmp[256];

  // memset((char*)aucTmp, 0x0, sizeof(aucTmp));
  // size_t len;
  // if (mbedtls_base64_encode(aucTmp, sizeof(aucTmp), &len, pReadRsp->data,
  // pReadRsp->len)
  //     == 0) {
  //   app_wt_return(p_ble_gattc_evt->conn_handle, (char*)aucTmp);
  // }

  LOGHEX("on_read_rsp:", 16, (uint8_t*)pReadRsp->data, pReadRsp->len);
}

/************************************************************************************
 *	@brief		 处理写响应的函数。
 *	@details
 *
 *	@param		p_ble_gattc_evt 指向GATT客户端事件的指针。
 *	@retval		void
 ***********************************************************************************/
static void on_write_rsp(const ble_gattc_evt_t* const p_ble_gattc_evt) {
  const ble_gattc_evt_write_rsp_t* p_write_rsp = &(p_ble_gattc_evt->params.write_rsp);

  app_wt_return(p_ble_gattc_evt->conn_handle, NULL);

  LOGI("on_write_rsp op: 0x%x\r\n", p_write_rsp->write_op);

  btm_tx_dequeue();

  // 显示gattc写状态。
  if (p_write_rsp->len) {
    LOGHEX("on_write_rsp:", 16, (uint8_t*)p_write_rsp->data, p_write_rsp->len);
  }
}

/************************************************************************************
 *	@brief		主机端广播扫描事件处理
 *	@details
 *
 *	@param		p_adv_report   广播事件数据
 *	@retval		void
 ***********************************************************************************/
static void on_adv_report(ble_gap_evt_adv_report_t const* p_adv_report) {
  uint8_t  idx             = 0;
  uint16_t dev_name_offset = 0;
  uint16_t field_len;
  data_t   adv_data;
  uint8_t  aucDevNameTmp[DEVICE_NAME_MAX_SIZE] = { 0 };

  adv_data.p_data   = (uint8_t*)p_adv_report->data.p_data;
  adv_data.data_len = p_adv_report->data.len;

  // 存在相同地址记录，立即返回.
  for (idx = 0; idx < DEVICE_TO_FIND_MAX; idx++) {
    if (memcmp(p_adv_report->peer_addr.addr, m_scaned_dev[idx].addr.addr,
               BLE_GAP_ADDR_LEN)
        == 0) {
      return;
    }

    for (int i = 0; i < NRF_SDH_BLE_CENTRAL_LINK_COUNT; i++) {
      if (g_astDev[i].connected == false) {
        continue;
      }
      if (memcmp(g_astDev[i].addr, p_adv_report->peer_addr.addr, BLE_GAP_ADDR_LEN)
          == 0) {
        return;
      }
    }
  }

  for (idx = 0; idx < DEVICE_TO_FIND_MAX; idx++) {
    if (!m_scaned_dev[idx].is_not_empty) {
      /**
       * 搜索发现蓝牙名,先按完成蓝牙名位置搜索，如没有找到，再按短蓝牙名搜索，如果还是没有找到，
       * 则退出.
       */
      field_len =
        ble_advdata_search(adv_data.p_data, adv_data.data_len, &dev_name_offset,
                           BLE_GAP_AD_TYPE_COMPLETE_LOCAL_NAME);

      if (field_len == 0) {
        field_len =
          ble_advdata_search(adv_data.p_data, adv_data.data_len, &dev_name_offset,
                             BLE_GAP_AD_TYPE_SHORT_LOCAL_NAME);

        if (field_len == 0) {
          return;
        }
      }

      if (field_len > DEVICE_NAME_MAX_SIZE - 1) {
        field_len = DEVICE_NAME_MAX_SIZE - 1;
      }

      memcpy(aucDevNameTmp, &adv_data.p_data[dev_name_offset], field_len);
      aucDevNameTmp[field_len] = 0;

      // 按字头看是否匹配的需要搜索的蓝牙名,不匹配直接退出
      if (ut_exp_match(g_stSysConf.scanNameFilter, (char*)aucDevNameTmp) == false) {
        return;
      }

      /*
       *加入到扫描设备列表
       */
      memset(m_scaned_dev[idx].adv_data, 0x0, sizeof(m_scaned_dev[idx].adv_data));
      memcpy((char*)&m_scaned_dev[idx].addr, (char*)&p_adv_report->peer_addr,
             sizeof(ble_gap_addr_t));

      memcpy(m_scaned_dev[idx].dev_name, &adv_data.p_data[dev_name_offset], field_len);
      memcpy(m_scaned_dev[idx].adv_data, adv_data.p_data, adv_data.data_len);
      m_scaned_dev[idx].adv_data_len        = adv_data.data_len;
      m_scaned_dev[idx].dev_name[field_len] = 0;
      m_scaned_dev[idx].is_not_empty        = true;
      m_scaned_dev[idx].rssi                = p_adv_report->rssi;

      LOGD("DISC:[%02x:%02x:%02x:%02x:%02x:%02x] %s  RSSI:%d CH:%d  addr_type:%d  "
           "addr_id_peer:%d\r\n",
           m_scaned_dev[idx].addr.addr[0], m_scaned_dev[idx].addr.addr[1],
           m_scaned_dev[idx].addr.addr[2], m_scaned_dev[idx].addr.addr[3],
           m_scaned_dev[idx].addr.addr[4], m_scaned_dev[idx].addr.addr[5],
           m_scaned_dev[idx].dev_name, p_adv_report->rssi, p_adv_report->ch_index,
           p_adv_report->peer_addr.addr_type, p_adv_report->peer_addr.addr_id_peer);

      if (g_stSysConf.bonded) {
        if (memcmp(m_scaned_dev[idx].addr.addr, g_stSysConf.bondPrinterMac,
                   BLE_GAP_ADDR_LEN)
            == 0) {
          LOGE("Connect to BONDED dev.\r\n");
          btm_wait_connect_dev(m_scaned_dev[idx].dev_name, m_scaned_dev[idx].addr.addr);
        }
      } else {
        LOGE("Connect to UN_BONDED dev.\r\n");
        btm_wait_connect_dev(m_scaned_dev[idx].dev_name, m_scaned_dev[idx].addr.addr);
      }

      /**
       *判断白名单，如果当前扫描到的设备在白名单内，则立即连接; 非白名单设备，上报后台
       */
      // if (app_whitelist_check(m_scaned_dev[idx].addr.addr)) {
      // if (m_connected_count < NRF_SDH_BLE_CENTRAL_LINK_COUNT) {
      // btm_wait_connect_dev(m_scaned_dev[idx].dev_name, m_scaned_dev[idx].addr.addr);
      //  }
      //} else {
      //  app_bg_dev_list(&m_scaned_dev[idx]);
      //}

      // return;
    }
  }
}

/************************************************************************************
 *	@brief		BLE事件处理
 *	@details
 *
 *	@param		p_ble_evt 蓝牙协议栈事件
 *	@retval		void
 ***********************************************************************************/
void on_ble_central_evt(ble_evt_t const* p_ble_evt) {
  uint16_t                       conn_handle     = p_ble_evt->evt.gap_evt.conn_handle;
  ble_gap_evt_t const*           p_gap_evt       = &p_ble_evt->evt.gap_evt;
  ble_gap_evt_connected_t const* p_connected_evt = &p_gap_evt->params.connected;
  char                           passkey[BLE_GAP_PASSKEY_LEN + 1];
  uint16_t                       role   = ble_conn_state_role(conn_handle);
  uint8_t*                       p_addr = NULL;
  uint8_t                        i;
  uint8_t                        aucTmp[384] = { 0 };
  // uint8_t                        aucMac[16]  = { 0 };
  ret_code_t                     err_code;

  switch (p_ble_evt->header.evt_id) {
  case BLE_GAP_EVT_CONNECTED:
    p_addr = (uint8_t*)p_ble_evt->evt.gap_evt.params.connected.peer_addr.addr;

    // g_astDev[conn_handle] = (device_srv_t*)nrf_balloc_alloc(&m_srv_pool);
    memset((char*)&g_astDev[conn_handle], 0x0, sizeof(device_srv_t));
    memcpy(g_astDev[conn_handle].addr, p_addr, BLE_GAP_ADDR_LEN);
    memcpy(g_astDev[conn_handle].dev_name, g_connecting_dev_name, DEVICE_NAME_MAX_SIZE);
    g_astDev[conn_handle].hConn     = conn_handle;
    g_astDev[conn_handle].connected = true;

    if (g_stSysConf.bonded == false) {
      memcpy(g_stSysConf.bondPrinterMac, p_addr, BLE_GAP_ADDR_LEN);
      g_stSysConf.bonded = true;
      app_sys_conf_save();
    }

    CRITICAL_REGION_ENTER();
    m_connected_count++;
    CRITICAL_REGION_EXIT();

    // app_ble_central_conn_state(true);
    m_connected = true;

    app_cent_cmd_pkg(BTM_BONDED_MAC, p_addr, BLE_GAP_ADDR_LEN);

    LOGI("Connected. conn_DevAddr: %s\nConnected. conn_handle: "
         "0x%04x\nConnected. conn_Param: %d,%d,%d,%d\r\n",
         ut_mac2str((uint8_t*)p_connected_evt->peer_addr.addr), p_gap_evt->conn_handle,
         p_connected_evt->conn_params.min_conn_interval,
         p_connected_evt->conn_params.max_conn_interval,
         p_connected_evt->conn_params.slave_latency,
         p_connected_evt->conn_params.conn_sup_timeout);

    // 开始发现服务.
    // sd_ble_gattc_primary_services_discover(conn_handle, 1, NULL);

    // LOGI("BLE_GAP_EVT_CONNECTED handle:%d ", conn_handle);
    // LOGI("BLE_GAP_EVT_CONNECTED address:%.2X%.2X%.2X%.2X%.2X%.2X",
    // p_addr[5],
    //             p_addr[4], p_addr[3], p_addr[2], p_addr[1], p_addr[0]);

    // 连接开始监测rssi
    /* conn_handle: 当前连接句柄
       threshold_dbm :
       阈值单位是dbm，当rssi与上一次收到的rssi差值大于等于这个阈值时就会
       产生BLE_GAP_EVT_RSSI_CHANGED 事件 当他等于BLE_GAP_RSSI_THRESHOLD_INVALID时
       BLE_GAP_EVT_RSSI_CHANGED事件将被关闭不会产生
       skip_count : 连续skip_count次超过threshold_dbm阈值产生 BLE_GAP_EVT_RSSI_CHANGED
       事件，相当于一个消除抖动作用 */
    // sd_ble_gap_rssi_start(conn_handle, 0, 0);
    break;

  case BLE_GAP_EVT_DISCONNECTED:
    // p_addr = g_astDev[conn_handle].addr;
    // sprintf((char*)aucTmp, "%02X%02X%02X%02X%02X%02X", p_addr[5], p_addr[4],
    // p_addr[3],
    //         p_addr[2], p_addr[1], p_addr[0]);
    // app_bg_dev_disconn((char*)aucTmp,
    //                    p_ble_evt->evt.gap_evt.params.disconnected.reason);

    g_astDev[conn_handle].connected = false;
    m_connected                     = false;
    app_ble_central_conn_state(false);

    for (i = 0; i < g_astDev[conn_handle].chars.count; i++) {
      if (g_astDev[conn_handle].chars.char_data->uuid.type != BLE_UUID_TYPE_BLE) {
        sd_ble_uuid_vs_remove(&g_astDev[conn_handle].chars.char_data->uuid.type);
      }
    }

    if (m_connected_count > 0) {
      CRITICAL_REGION_ENTER();
      m_connected_count--;
      CRITICAL_REGION_EXIT();
    }

    LOGD("CENTRAL: Disconnected, handle: %d, reason: 0x%x\r\n", conn_handle,
         p_gap_evt->params.disconnected.reason);

    if (m_connecting == false) {
      LOGI("scan_start\r\n");
      app_scan_start();
    }

    // memset((char*)aucTmp, 0x0, sizeof(aucTmp));
    // sprintf((char*)aucTmp, "CENTRAL: BLE_GAP_EVT_DISCONNECTED, Reson:0x%02x",
    //         p_ble_evt->evt.gap_evt.params.disconnected.reason);
    // app_bg_mesg_report((char*)aucTmp);

    // 断开实际连接则rssi stop
    // sd_ble_gap_rssi_stop(conn_handle);
    //////////////////////////////////////////////////////////////////////////////////

    // nrf_balloc_free(&m_srv_pool, g_astDev[conn_handle]);
    // g_astDev[conn_handle] = NULL;
    break;

  case BLE_GAP_EVT_ADV_REPORT:
    on_adv_report(&p_gap_evt->params.adv_report);
    break;

  case BLE_GAP_EVT_TIMEOUT:
    app_scan_start();
    m_connecting = false;
    LOGE("CENTRAL: Connection Request timed out.");
    break;

  case BLE_GAP_EVT_CONN_PARAM_UPDATE:
    LOGD("Connection parameters update success\r\n");
    LOGD("BLE_GAP_EVT_CONN_PARAM_UPDATE: conn_sup_timeout=%d "
         "max_conn_interval=%d min_conn_interval=%d slave_latency=%d\r\n",
         p_gap_evt->params.conn_param_update_request.conn_params.conn_sup_timeout,
         p_gap_evt->params.conn_param_update_request.conn_params.max_conn_interval,
         p_gap_evt->params.conn_param_update_request.conn_params.min_conn_interval,
         p_gap_evt->params.conn_param_update_request.conn_params.slave_latency);

    // 开始发现服务.
    sd_ble_gattc_primary_services_discover(p_gap_evt->conn_handle, 1, NULL);
    break;

  case BLE_GAP_EVT_CONN_PARAM_UPDATE_REQUEST:
    // Accept parameters requested by the peer.
    // err_code = sd_ble_gap_conn_param_update(
    // p_gap_evt->conn_handle,
    // &p_gap_evt->params.conn_param_update_request.conn_params);
    APP_ERROR_CHECK(err_code);

    err_code = sd_ble_gap_conn_param_update(p_gap_evt->conn_handle, &m_connParam);
    APP_ERROR_CHECK(err_code);

    LOGD("BLE_GAP_EVT_CONN_PARAM_UPDATE_REQUEST: conn_sup_timeout=%d "
         "max_conn_interval=%d min_conn_interval=%d slave_latency=%d\r\n",
         p_gap_evt->params.conn_param_update_request.conn_params.conn_sup_timeout,
         p_gap_evt->params.conn_param_update_request.conn_params.max_conn_interval,
         p_gap_evt->params.conn_param_update_request.conn_params.min_conn_interval,
         p_gap_evt->params.conn_param_update_request.conn_params.slave_latency);
    break;

  case BLE_GAP_EVT_PASSKEY_DISPLAY:
    memcpy(passkey, p_ble_evt->evt.gap_evt.params.passkey_display.passkey,
           BLE_GAP_PASSKEY_LEN);
    passkey[BLE_GAP_PASSKEY_LEN] = 0x00;
    LOGD("%s: BLE_GAP_EVT_PASSKEY_DISPLAY: passkey=%s match_req=%d\r\n",
         mp_roles_str[role], passkey,
         p_ble_evt->evt.gap_evt.params.passkey_display.match_request);

    if (p_ble_evt->evt.gap_evt.params.passkey_display.match_request) {
      LOGD("Type /numeric accept/ to confirm, /numeric reject/ to reject\r\n");
    }

    break;

    // case BLE_GAP_EVT_AUTH_KEY_REQUEST:
    //   LOGE("%s: BLE_GAP_EVT_AUTH_KEY_REQUEST\r\n", nrf_log_push(mp_roles_str[role]));
    //   break;

  case BLE_GAP_EVT_AUTH_KEY_REQUEST: {
    LOGD("BLE_GAP_EVT_AUTH_KEY_REQUEST\r\n");
    // ble_advdata_tk_value_t* oob_key;

    // memset((char*)oob_key->tk, 0x0, sizeof(oob_key->tk));
    // sprintf((char*)oob_key->tk, "%s", "001234");

    // err_code = sd_ble_gap_auth_key_reply(p_gap_evt->conn_handle,
    // BLE_GAP_AUTH_KEY_TYPE_PASSKEY, oob_key->tk);
    err_code = sd_ble_gap_auth_key_reply(
      p_gap_evt->conn_handle, BLE_GAP_AUTH_KEY_TYPE_PASSKEY, (uint8_t*)STATIC_PASSKEY);
    APP_ERROR_CHECK(err_code);
  } break;

  case BLE_GAP_EVT_LESC_DHKEY_REQUEST:
    LOGD("%s: BLE_GAP_EVT_LESC_DHKEY_REQUEST\r\n", mp_roles_str[role]);
    break;

  case BLE_GAP_EVT_AUTH_STATUS:
    LOGD("%s: BLE_GAP_EVT_AUTH_STATUS: status=0x%x bond=0x%x lv4=%d kdist_own=0x%x  "
         "kdist_peer=0x%x\r\n",
         mp_roles_str[role], p_ble_evt->evt.gap_evt.params.auth_status.auth_status,
         p_ble_evt->evt.gap_evt.params.auth_status.bonded,
         p_ble_evt->evt.gap_evt.params.auth_status.sm1_levels.lv4,
         *((uint8_t*)&p_ble_evt->evt.gap_evt.params.auth_status.kdist_own),
         *((uint8_t*)&p_ble_evt->evt.gap_evt.params.auth_status.kdist_peer));

    // 对于需要绑定配对的设备，在完成绑定配对后重新发现订阅服务.
    // sd_ble_gattc_primary_services_discover(p_ble_evt->evt.gap_evt.conn_handle, 1,
    // NULL);

    // pm_peer_data_bonding_t p_data;
    // err_code = pm_peer_data_bonding_load(0, &p_data);
    break;

  case BLE_GAP_EVT_PHY_UPDATE_REQUEST: {
    ble_gap_evt_t const* p_gap_evt = &p_ble_evt->evt.gap_evt;
    LOGD("PHY update request\r\n");
    ble_gap_phys_t phy_param = {
      .rx_phys = BLE_GAP_PHY_AUTO,
      .tx_phys = BLE_GAP_PHY_AUTO,
    };
    err_code = sd_ble_gap_phy_update(p_gap_evt->conn_handle, &phy_param);
    APP_ERROR_CHECK(err_code);
  } break;

  case BLE_GAP_EVT_PHY_UPDATE: {
    ble_gap_evt_phy_update_t const* p_phy_evt =
      &p_ble_evt->evt.gap_evt.params.phy_update;

    // Ignore LL collisions.
    if (p_phy_evt->status == BLE_HCI_STATUS_CODE_LMP_ERROR_TRANSACTION_COLLISION) {
      LOGD("LL transaction collision during PHY update.\r\n");
      break;
    }

    ble_gap_phys_t phys = { 0 };
    phys.tx_phys        = p_phy_evt->tx_phy;
    phys.rx_phys        = p_phy_evt->rx_phy;

    LOGI("PHY update %s. PHY set to %s.\r\n",
         (p_phy_evt->status == BLE_HCI_STATUS_CODE_SUCCESS) ? "accepted" : "rejected",
         ut_phy_str(&phys));
  } break;

  case BLE_GATTC_EVT_TIMEOUT:
    LOGE("CENTRAL: GATT Client Time-out.\r\n");
    err_code = sd_ble_gap_disconnect(p_ble_evt->evt.gattc_evt.conn_handle,
                                     BLE_HCI_REMOTE_USER_TERMINATED_CONNECTION);
    APP_ERROR_CHECK(err_code);
    break;

  case BLE_GATTS_EVT_TIMEOUT:
    LOGE("PERIPHERAL: GATT Server Time-out.\r\n");
    err_code = sd_ble_gap_disconnect(p_ble_evt->evt.gatts_evt.conn_handle,
                                     BLE_HCI_REMOTE_USER_TERMINATED_CONNECTION);
    APP_ERROR_CHECK(err_code);
    break;

  case BLE_GATTC_EVT_PRIM_SRVC_DISC_RSP:
    on_primary_srv_discovery_rsp(&(p_ble_evt->evt.gattc_evt));
    break;

  case BLE_GATTC_EVT_CHAR_DISC_RSP:
    on_chars_discovery_rsp(&(p_ble_evt->evt.gattc_evt));
    break;

  case BLE_GATTC_EVT_DESC_DISC_RSP:
    on_desc_discovery_rsp(&(p_ble_evt->evt.gattc_evt));
    break;

  case BLE_GATTC_EVT_READ_RSP:
    on_read_rsp(&(p_ble_evt->evt.gattc_evt));
    break;

  case BLE_GATTC_EVT_WRITE_RSP:
    on_write_rsp(&(p_ble_evt->evt.gattc_evt));
    break;

  case BLE_GATTC_EVT_EXCHANGE_MTU_RSP:
    LOGD("Current MTU: %d\r\n",
         p_ble_evt->evt.gattc_evt.params.exchange_mtu_rsp.server_rx_mtu);

    break;

  case BLE_GATTC_EVT_HVX:
    // 收到Indication 类型数据,回复确认.
    if (p_ble_evt->evt.gattc_evt.params.hvx.type == BLE_GATT_HVX_INDICATION) {
      err_code = sd_ble_gattc_hv_confirm(p_ble_evt->evt.gattc_evt.conn_handle,
                                         p_ble_evt->evt.gattc_evt.params.hvx.handle);
      APP_ERROR_CHECK(err_code);
    }

    // int8_t  rssi;     //
    // uint8_t channel;  //

    uint8_t data_len = p_ble_evt->evt.gattc_evt.params.hvx.len;
    uint8_t i;

    if (data_len <= 1) {
      break;
    }

    uint16_t rxUUID = 0;
    for (i = 0; i < MAX_CHARACTERISTIC_COUNT; i++) {
      if (g_astDev[conn_handle].chars.char_data[i].value_handle
          == p_ble_evt->evt.gattc_evt.params.hvx.handle) {
        rxUUID = g_astDev[conn_handle].chars.char_data[i].uuid.uuid;
      }
    }

    p_addr = g_astDev[conn_handle].addr;

    // sprintf((char*)aucMac, "%02X%02X%02X%02X%02X%02X", p_addr[5], p_addr[4],
    // p_addr[3], p_addr[2], p_addr[1], p_addr[0]);
    sprintf((char*)aucTmp, "[%02X%02X%02X%02X%02X%02X] ", p_addr[5], p_addr[4],
            p_addr[3], p_addr[2], p_addr[1], p_addr[0]);
    memcpy((char*)aucTmp + 15, (char*)p_ble_evt->evt.gattc_evt.params.hvx.data,
           data_len);

    // 调试输出notifications 或 indication 数据.
    // sd_ble_gap_rssi_get(conn_handle, &rssi, &channel);
    LOGD("%s:[%d:  %s  CHAR:%X] %s\r\n",
         (p_ble_evt->evt.gattc_evt.params.hvx.type != BLE_GATT_HVX_NOTIFICATION) ? "I"
                                                                                 : "N",
         conn_handle, g_astDev[conn_handle].dev_name, rxUUID, (char*)aucTmp);

    // LOGD(" %s RSSI:%d CH:%2d CHAR:%X] ", g_astDev[conn_handle].dev_name, rssi,
    // channel,
    //      rxUUID);
    // LOGHEX("Notify:", 16, (uint8_t*)p_ble_evt->evt.gattc_evt.params.hvx.data,
    // data_len);

    // 如果连接打印机后，打印机主动发数据出来，可能是打印机还没有启动成功，这里主动断线重连
    LOGE("PRINTER ERROR~~~   Reconnect...\r\n");
    app_ble_disconnect_dev(p_addr);

    break;

  default:
    break;
  }
}

// uint8_t s_ucScanlistClearInterval = 0;  // 清除扫描列表计数，30秒为单位

// static volatile int s_iScanStartRetry = 0;

void scan_management(void* p_context) {
  if (m_connected == false) {
    LOGI("scan_start\r\n");
    app_scan_start();
    return;
  }
}

/************************************************************************************
 *	@brief		中心端扫描功能初始化
 *	@details
 *
 *	@param
 *	@retval		void
 ***********************************************************************************/
void app_scan_init(void) {
  ret_code_t err_code;

  err_code = nrf_ble_scan_init(&m_scan, NULL, NULL);
  APP_ERROR_CHECK(err_code);

  memset((char*)&g_astDev, 0x0, sizeof(device_srv_t) * NRF_SDH_BLE_CENTRAL_LINK_COUNT);
}

/************************************************************************************
 *	@brief		开始扫描
 *	@details
 *
 *	@param
 *	@retval		void
 ***********************************************************************************/
void app_scan_start(void) {
  ret_code_t err_code;

  if (g_stSysConf.scanEnable == false) {
    return;
  }

  if (m_connected_count >= NRF_SDH_BLE_CENTRAL_LINK_COUNT) {
    return;
  }

  m_connecting = false;

  scan_device_info_clear();

  err_code = nrf_ble_scan_start(&m_scan);
  APP_ERROR_CHECK(err_code);

  m_scanning = true;
  LOGI("Scanning\r\n");
}

/************************************************************************************
 *	@brief		停止扫描
 *	@details
 *
 *	@param
 *	@retval		void
 ***********************************************************************************/
void app_scan_stop(void) {
  nrf_ble_scan_stop();
  // bsp_board_led_off(CENTRAL_SCANNING_LED);
  LOGI("SCAN STOP\r\n");

  m_scanning = false;
}

/************************************************************************************
 *	@brief    连接设备
 *	@details
 *
 *	@param		pName
 *	@param		pAddr
 *	@retval
 ***********************************************************************************/
int app_ble_connect_dev(char* pName, uint8_t* pAddr) {
  ble_gap_addr_t        stPeerAddr;
  ble_gap_scan_params_t scan_param = { 0 };

  memcpy((char*)&stPeerAddr.addr, (char*)pAddr, BLE_GAP_ADDR_LEN);
  stPeerAddr.addr_id_peer = 0;
  stPeerAddr.addr_type    = 0;  // BLE_GAP_ADDR_TYPE_RANDOM_STATIC;
  LOGI("CENTRAL: Attemp connect to %s\r\n", pName);

  // 单独设置连接时的扫描参数，加快连接速度
  scan_param.active        = 1;
  scan_param.interval      = 80;    // units of 0.625 millisecond
  scan_param.window        = 64;    // units of 0.625 millisecond
  scan_param.timeout       = 1000;  // 10 ms units.
  scan_param.filter_policy = BLE_GAP_SCAN_FP_ACCEPT_ALL;
  scan_param.scan_phys     = BLE_GAP_PHY_1MBPS;
  ret_code_t err_code =
    sd_ble_gap_connect(&stPeerAddr, &scan_param, &m_connParam, APP_BLE_CONN_CFG_TAG);

  if (err_code != NRF_SUCCESS) {
    LOGE("Connection Request Failed, reason %d\r\n", err_code);
    app_scan_start();

    return err_code;
  }

  m_connecting = true;
  // s_iScanStartRetry = 0;

  return BG_RET_SUCCESS;
}

/************************************************************************************
 *	@brief		断开设备连接
 *	@details
 *
 *	@param		pName
 *	@param		pAddr
 *	@retval		int  -1:参数错误    -2：设备未连接   -3:断开错误
 ***********************************************************************************/
int app_ble_disconnect_dev(uint8_t* pAddr) {
  ret_code_t err_code;

  if (pAddr == NULL) {
    return BG_ERR_PARAM;
  }

  for (int i = 0; i < NRF_SDH_BLE_CENTRAL_LINK_COUNT; i++) {
    if (g_astDev[i].connected == false) {
      continue;
    }

    if (memcmp(pAddr, g_astDev[i].addr, BLE_GAP_ADDR_LEN) == 0) {
      err_code = sd_ble_gap_disconnect(g_astDev[i].hConn,
                                       BLE_HCI_REMOTE_USER_TERMINATED_CONNECTION);

      return err_code;
    }
  }

  return BG_ERR_DEV_NOT_CONNECTED;
}

/************************************************************************************
 *	@brief
 *	@details
 *
 *	@param		pMac
 *	@param		usChar
 *	@retval
 ***********************************************************************************/
int app_char_read(uint8_t* pMac, uint16_t usChar) {
  ret_code_t  err_code;
  srv_char_t* pDevchars = NULL;
  cmd_wt_t    stWtt     = { 0 };

  for (int i = 0; i < NRF_SDH_BLE_CENTRAL_LINK_COUNT; i++) {
    if (g_astDev[i].connected == false) {
      continue;
    }

    if (memcmp(g_astDev[i].addr, pMac, BLE_GAP_ADDR_LEN) == 0) {
      pDevchars = &g_astDev[i].chars;
      for (int j = 0; j < pDevchars->count; j++) {
        if (pDevchars->char_data[j].uuid.uuid == usChar) {
          err_code = sd_ble_gattc_read(g_astDev[i].hConn,
                                       pDevchars->char_data[j].value_handle, 0);

          if (err_code == NRF_SUCCESS) {
            CRITICAL_REGION_ENTER();
            stWtt.handle   = g_astDev[i].hConn;
            stWtt.flag     = 1;
            stWtt.cmd_type = OP_READ;
            app_wt_queue_in(&stWtt);
            CRITICAL_REGION_EXIT();
          } else {
            LOGE("Read data error, ret:%d\r\n", err_code);
          }

          return err_code;  // BG_ERR_READ_CHAR;
        }
      }

      return BG_ERR_UNKNOW_CHAR;
    }
  }

  return BG_ERR_DEV_NOT_CONNECTED;
}

/************************************************************************************
 *	@brief
 *	@details
 *
 *	@param		pMac
 *	@param		usChar
 *	@param		pData
 *	@param		len
 *	@retval		int   0:正确  -1:未连接   -2：未知Char
 ***********************************************************************************/
int app_write_data(uint8_t* pMac, uint16_t usChar, uint8_t* pData, uint16_t len) {
  uint32_t bRet  = 0;
  cmd_wt_t stWtt = { 0 };

  for (int i = 0; i < NRF_SDH_BLE_CENTRAL_LINK_COUNT; i++) {
    if (g_astDev[i].connected == false) {
      continue;
    }

    if (memcmp(g_astDev[i].addr, pMac, BLE_GAP_ADDR_LEN) == 0) {
      for (int j = 0; j < g_astDev[i].chars.count; j++) {
        if (g_astDev[i].chars.char_data[j].uuid.uuid == usChar) {

          bRet = ble_char_write(
            g_astDev[i].hConn, g_astDev[i].chars.char_data[j].value_handle, pData, len);

          if (bRet == NRF_SUCCESS) {
            CRITICAL_REGION_ENTER();
            stWtt.handle   = g_astDev[i].hConn;
            stWtt.flag     = 1;
            stWtt.cmd_type = OP_WRITE;
            app_wt_queue_in(&stWtt);
            CRITICAL_REGION_EXIT();
          } else {
            LOGE("Write data error, ret:%d\r\n", bRet);
          }

          return bRet;  // BG_ERR_WRITE_CHAR;
        }
      }

      return BG_ERR_UNKNOW_CHAR;
    }
  }

  return BG_ERR_DEV_NOT_CONNECTED;
}

/************************************************************************************
 *	@brief
 *	@details
 *
 *	@param		pAddr
 *	@param		usChar
 *	@param		mode
 *	@retval		int
 ***********************************************************************************/
int app_ble_attr_conf(uint8_t* pAddr, uint16_t usChar, int mode) {
  uint32_t ret   = 0;
  cmd_wt_t stWtt = { 0 };

  if (pAddr == NULL || usChar == 0) {
    return BG_ERR_PARAM;
  }

  srv_char_t* pDevchars = NULL;
  for (int i = 0; i < NRF_SDH_BLE_CENTRAL_LINK_COUNT; i++) {
    if (g_astDev[i].connected == false) {
      continue;
    }

    if (memcmp(g_astDev[i].addr, pAddr, BLE_GAP_ADDR_LEN) == 0) {
      pDevchars = &g_astDev[i].chars;
      for (int j = 0; j < pDevchars->count; j++) {
        if (pDevchars->char_data[j].uuid.uuid == usChar) {
          ret = ble_cccd_set(g_astDev[i].hConn,
                             pDevchars->char_data[j].cccd_desc_handle, mode);

          if (ret == NRF_SUCCESS) {
            CRITICAL_REGION_ENTER();
            stWtt.handle   = g_astDev[i].hConn;
            stWtt.flag     = 1;
            stWtt.cmd_type = OP_NOTIFY;
            app_wt_queue_in(&stWtt);
            CRITICAL_REGION_EXIT();
          }

          return ret;
        }
      }

      return BG_ERR_UNKNOW_CHAR;
    }
  }

  return BG_ERR_DEV_NOT_CONNECTED;
}

void app_ble_get_rssi(void) {
  int8_t  rssi;
  uint8_t channel;

  LOGE(
    "----------------------------------RSSI------------------------------------------");
  for (int i = 0; i < NRF_SDH_BLE_CENTRAL_LINK_COUNT; i++) {
    if (g_astDev[i].connected == true) {
      sd_ble_gap_rssi_get(i, &rssi, &channel);

      LOGD("[%02x:%02x:%02x:%02x:%02x:%02x] ", g_astDev[i].addr[0], g_astDev[i].addr[1],
           g_astDev[i].addr[2], g_astDev[i].addr[3], g_astDev[i].addr[4],
           g_astDev[i].addr[5]);
      LOGD("%s\t RSSI:%d        CHANNEL:%d\n", g_astDev[i].dev_name, rssi, channel);
      NRF_LOG_PROCESS();
    }
  }
  LOGE(
    "--------------------------------------------------------------------------------");
}

static btm_tx_elem_t s_btmTxElem[BTM_CENT_TX_QUEUE_SIZE] = { 0 };
static queue_t       s_qBtmTx;

bool btm_tx_enqueue(uint16_t txChar, uint8_t* pData, uint16_t usLen) {
  btm_tx_elem_t stBtmEle = { 0 };

  stBtmEle.uuid     = txChar;
  stBtmEle.data_len = usLen;
  memcpy(stBtmEle.data, pData, usLen);

  return queue_put(&s_qBtmTx, &stBtmEle);
}

void btm_tx_dequeue(void) {
  btm_tx_elem_t* pBtlEle  = NULL;
  btm_tx_elem_t  stBtmEle = { 0 };
  uint32_t       bRet     = 0;

  if (queue_peek(&s_qBtmTx, (void**)&pBtlEle) == false) {
    return;
  }

  bRet = btm_cent_send_data(pBtlEle->uuid, pBtlEle->data, pBtlEle->data_len);

  // 发送成功，出队
  if (bRet == NRF_SUCCESS) {
    queue_get(&s_qBtmTx, &stBtmEle);
  }
}

int btm_cent_send_data(uint16_t usChar, uint8_t* pData, uint16_t len) {
  uint32_t bRet = 0;

  for (int i = 0; i < NRF_SDH_BLE_CENTRAL_LINK_COUNT; i++) {
    if (g_astDev[i].connected == false) {
      continue;
    }

    for (int j = 0; j < g_astDev[i].chars.count; j++) {
      if (g_astDev[i].chars.char_data[j].uuid.uuid == usChar) {

        bRet = ble_char_write(g_astDev[i].hConn,
                              g_astDev[i].chars.char_data[j].value_handle, pData, len);
        // – 连接句柄 – 描述符句柄– 写入数据指针-写入数据长度
        LOGE("Write data, ret:%d\r\n", bRet);

        return bRet;
      }
    }

    return BG_ERR_UNKNOW_CHAR;
  }

  return BG_ERR_DEV_NOT_CONNECTED;
}

void btm_cent_unbond(void) {
  if (g_stSysConf.bonded) {
    app_stop_scan_timer();

    if (m_connected) {
      m_connecting = true;
      app_ble_disconnect_dev(g_stSysConf.bondPrinterMac);
    }

    g_stSysConf.bonded = false;
    app_sys_conf_save();
  }
}

void btm_cent_restart_scan(void) {
  LOGI("scan_start\r\n");
  app_scan_start();
  app_start_scan_timer();
}

void btm_conn_dev(void* context) {
  app_ble_connect_dev((char*)g_connecting_dev_name, g_connecting_dev_addr);
}

int btm_wait_connect_dev(char* pName, uint8_t* pAddr) {
  if (pName == NULL || pAddr == NULL) {
    return BG_ERR_PARAM;
  }

  if (ble_dev_isconnected(pAddr) == true) {
    return BG_RET_SUCCESS;
  }

  int iLen = strlen(pName);
  if (iLen >= DEVICE_NAME_MAX_SIZE - 1) {
    iLen = DEVICE_NAME_MAX_SIZE - 1;
  }

  if (m_connecting == true) {
    return BG_ERR_BUSY;
  }

  app_delete_bonds();

  app_scan_stop();

  LOGI("CENTRAL: Wait connect to %s\r\n", pName);

  memset(g_connecting_dev_name, 0x0, sizeof(g_connecting_dev_name));
  memcpy((char*)g_connecting_dev_name, pName, iLen);

  memcpy((char*)g_connecting_dev_addr, (char*)pAddr, BLE_GAP_ADDR_LEN);

  app_timer_stop(m_conn_dev_delay_timer);
  app_timer_start(m_conn_dev_delay_timer, APP_TIMER_TICKS(1500), NULL);

  return BG_RET_SUCCESS;
}

void btm_cent_init(void) {
  // app_scan_init();       //客户端扫描
  queue_create(&s_qBtmTx, &s_btmTxElem[0], BTM_CENT_TX_QUEUE_SIZE,
               sizeof(btm_tx_elem_t));

  uint32_t err_code =
    app_timer_create(&m_conn_dev_delay_timer, APP_TIMER_MODE_SINGLE_SHOT, btm_conn_dev);
  APP_ERROR_CHECK(err_code);
}

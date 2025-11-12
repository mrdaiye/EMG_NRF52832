/*
 * @Description:
 * @version:
 * @Author: DaiYe
 * @Date: 2024-11-26 18:10:42
 * @LastEditors: DaiYe
 * @LastEditTime: 2024-11-29 16:01:41
 */
#include "main.h"
#include "app_protocol.h"
#include "app_serialport.h"
#include "app_utils.h"
#include "ble_m.h"

void app_process_cmd(const char* pBuf, uint16_t usLen) {
}
// void app_lbs_service_init(void) {
// }
// 服务初始化
// uint32_t ble_lbs_init(ble_lbs_t* p_lbs, const ble_lbs_init_t* p_lbs_init) {
//   uint32_t              err_code;
//   ble_uuid_t            ble_uuid;
//   ble_add_char_params_t add_char_params;

//   // 初始化主服务----主服务的建立
//   p_lbs->led_write_handler = p_lbs_init->led_write_handler;  //
//   本次操作的句柄进行赋值

//   // Add service.添加基础UUID
//   ble_uuid128_t base_uuid = { LBS_UUID_BASE };
//   err_code = sd_ble_uuid_vs_add(&base_uuid, &p_lbs->uuid_type);  // 专门针对私有服务
//   VERIFY_SUCCESS(err_code);

//   ble_uuid.type = BLE_UUID_TYPE_VENDOR_BEGIN;  // 使用服务UUID
//   ble_uuid.uuid = LBS_UUID_SERVICE;
//   // 添加主服务
//   err_code      = sd_ble_gatts_service_add(BLE_GATTS_SRVC_TYPE_PRIMARY, &ble_uuid,
//                                            &p_lbs->service_handle);  //
//                                            加入主服务的16bitUUID
//   VERIFY_SUCCESS(err_code);

//   // Add LED characteristic.
//   memset(&add_char_params, 0, sizeof(add_char_params));
//   add_char_params.uuid             = LBS_UUID_LED_CHAR;  // 特性的UUID
//   add_char_params.uuid_type        = p_lbs->uuid_type;   // UUID类型
//   add_char_params.init_len         = sizeof(uint8_t);    // 数据长度
//   add_char_params.max_len          = sizeof(uint8_t);    // 最大的数据长度
//   add_char_params.char_props.read  = 1;                  // 空中属性配置
//   add_char_params.char_props.write = 1;                  // 空中属性被读和写

//   add_char_params.read_access  = SEC_OPEN;
//   add_char_params.write_access = SEC_OPEN;  // 安全性

//   return characteristic_add(p_lbs->service_handle, &add_char_params,
//                             &p_lbs->led_char_handles);
// }
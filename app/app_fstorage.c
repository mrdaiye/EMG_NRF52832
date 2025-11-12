#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "nrf.h"
#include "nrf_soc.h"
#include "nordic_common.h"
#include "boards.h"
#include "app_serialport.h"
#include "app_timer.h"
#include "app_util.h"
#include "nrf_fstorage.h"
#include "nrf_sdh.h"
#include "nrf_sdh_ble.h"
#include "nrf_fstorage_sd.h"
#include "nrf_delay.h"
#include "nrf_log.h"
#include "nrf_log_ctrl.h"
#include "nrf_log_default_backends.h"
#include "nrf_dfu_types.h"

static void fstorage_evt_handler(nrf_fstorage_evt_t* p_evt);

typedef void (*nrf_dfu_flash_callback_t)(void* p_buf);

NRF_FSTORAGE_DEF(nrf_fstorage_t fstorageApp) = {
  .evt_handler = fstorage_evt_handler,
  .start_addr  = 0x3e000,
  .end_addr    = 0x3ffff,
};

static void fstorage_evt_handler(nrf_fstorage_evt_t* p_evt) {

  if (p_evt->result != NRF_SUCCESS) {
    NRF_LOG_DEBUG("--> Event received: ERROR while executing an fstorage operation.");
    return;
  }

  switch (p_evt->id) {
  case NRF_FSTORAGE_EVT_WRITE_RESULT: {
    NRF_LOG_DEBUG("--> Event received: wrote %d bytes at address 0x%x.", p_evt->len,
                  p_evt->addr);
  } break;

  case NRF_FSTORAGE_EVT_ERASE_RESULT: {
    NRF_LOG_DEBUG("--> Event received: erased %d page from address 0x%x.", p_evt->len,
                  p_evt->addr);
  } break;

  default:
    break;
  }
}

void wait_for_flash_ready(nrf_fstorage_t const* p_fstorage) {
  /* While fstorage is busy, sleep and wait for an event. */
  // while (nrf_fstorage_is_busy(p_fstorage)) {
  // }

  int i = 0;

  while (1) {
    if (nrf_fstorage_is_busy(p_fstorage) == false) {
      break;
    }

    nrf_delay_ms(10);
    if (i++ > 7) {
      break;
    }
  }
}

int app_fs_init(void) {
  ret_code_t rc;

  nrf_fstorage_api_t* p_fs_api;

  NRF_LOG_DEBUG("SoftDevice is present.");
  NRF_LOG_DEBUG("Initializing nrf_fstorage_sd implementation...");
  /* Initialize an fstorage instance using the nrf_fstorage_sd backend.
   * nrf_fstorage_sd uses the SoftDevice to write to flash. This implementation can
   * safely be used whenever there is a SoftDevice, regardless of its status
   * (enabled/disabled). */
  p_fs_api = &nrf_fstorage_sd;

  rc = nrf_fstorage_init(&fstorageApp, p_fs_api, NULL);
  APP_ERROR_CHECK(rc);
  if (rc != NRF_SUCCESS) {
    NRF_LOG_ERROR("app_fs_init() failed with error 0x%x.", rc);
  }

  return rc;
}

void app_fs_change_addr(uint32_t startaddr, uint32_t endaddr) {
  fstorageApp.start_addr = startaddr;
  fstorageApp.end_addr   = endaddr;
}

bool app_fs_write(uint32_t addr, uint8_t* pData, uint32_t len) {
  ret_code_t rc;

  rc = nrf_fstorage_write(&fstorageApp, addr, pData, len, NULL);
  if (rc != NRF_SUCCESS) {
    NRF_LOG_ERROR("app_fs_write() failed with error 0x%x.", rc);
    return false;
  }

  // wait_for_flash_ready(&fstorageOTA);

  return true;
}

bool app_fs_erase(uint32_t page_addr, uint32_t num_pages) {
  ret_code_t rc;

  rc = nrf_fstorage_erase(&fstorageApp, page_addr, num_pages, NULL);

  if (rc != NRF_SUCCESS) {
    NRF_LOG_ERROR("app_fs_erase() failed with error 0x%x.", rc);
    return false;
  }

  return true;
}

bool app_fs_read(uint32_t addr, uint8_t* pData, uint32_t len) {
  ret_code_t rc;

  /* Read data. */
  rc = nrf_fstorage_read(&fstorageApp, addr, pData, len);

  if (rc != NRF_SUCCESS) {
    NRF_LOG_ERROR("app_fs_read() failed with error 0x%x.", rc);
    return false;
  }

  return true;
}

void app_dfu_setting_change_addr(void) {
  fstorageApp.start_addr = MBR_SIZE;
  fstorageApp.end_addr   = BOOTLOADER_SETTINGS_ADDRESS + BOOTLOADER_SETTINGS_PAGE_SIZE;
}

ret_code_t nrf_dfu_flash_store(uint32_t dest, void const* p_src, uint32_t len,
                               nrf_dfu_flash_callback_t callback) {
  ret_code_t rc;

  NRF_LOG_WARNING("nrf_fstorage_write() write %d bytes at address 0x%08x.", len, dest);

  // lint -save -e611 (Suspicious cast)
  rc = nrf_fstorage_write(&fstorageApp, dest, p_src, len, NULL);
  // lint -restore

  if (rc != NRF_SUCCESS) {
    NRF_LOG_WARNING("nrf_fstorage_write() failed with error 0x%x.", rc);
  }

  wait_for_flash_ready(&fstorageApp);

  return rc;
}

ret_code_t nrf_dfu_flash_erase(uint32_t page_addr, uint32_t num_pages,
                               nrf_dfu_flash_callback_t callback) {
  ret_code_t rc;

  NRF_LOG_WARNING("nrf_fstorage_erase()  at address 0x%08x.  num:%d", page_addr,
                  num_pages);

  // lint -save -e611 (Suspicious cast)
  rc = nrf_fstorage_erase(&fstorageApp, page_addr, num_pages, NULL);
  // lint -restore

  if (rc != NRF_SUCCESS) {
    NRF_LOG_WARNING("nrf_fstorage_erase() failed with error 0x%x.", rc);
  }

  wait_for_flash_ready(&fstorageApp);

  return rc;
}

ret_code_t nrf_dfu_flash_read(uint32_t addr, uint8_t* pData, uint32_t len) {
  ret_code_t rc;

  /* Read data. */
  rc = nrf_fstorage_read(&fstorageApp, addr, pData, len);

  if (rc != NRF_SUCCESS) {
    NRF_LOG_ERROR("nrf_dfu_flash_read() failed with error 0x%x.", rc);
  }

  return rc;
}

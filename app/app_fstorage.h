#ifndef __APP_FSTORAGE_H__
#define __APP_FSTORAGE_H__

int  app_fs_init(void);
void app_fs_change_addr(uint32_t startaddr, uint32_t endaddr);
bool app_fs_erase(uint32_t page_addr, uint32_t num_pages);
bool app_fs_write(uint32_t addr, uint8_t* pData, uint32_t len);
bool app_fs_read(uint32_t addr, uint8_t* pData, uint32_t len);

void app_dfu_setting_change_addr(void);

#endif

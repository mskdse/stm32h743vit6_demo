#include "usbd_msc_storage.h"
#include "spi_flash.h"

#define W25Q128_BYTES       (16UL * 1024UL * 1024UL)
#define LOGICAL_BLOCK_BYTES 4096UL
#define ERASE_BYTES         4096UL
#define BLOCK_COUNT         (W25Q128_BYTES / LOGICAL_BLOCK_BYTES)

static int8_t storage_init(uint8_t lun)
{
  return lun == 0U ? 0 : -1;
}

static int8_t storage_capacity(uint8_t lun, uint32_t *blocks, uint16_t *size)
{
  if (lun != 0U || blocks == NULL || size == NULL) return -1;
  *blocks = BLOCK_COUNT;
  *size = LOGICAL_BLOCK_BYTES;
  return 0;
}

static int8_t storage_ready(uint8_t lun)
{
  return (lun == 0U && (spi_flash_w25q128_read_id() & 0xFFFFU) == 0x4018U) ? 0 : -1;
}

static int8_t storage_write_protected(uint8_t lun)
{
  return lun == 0U ? 0 : -1;
}

static int8_t valid_range(uint8_t lun, const uint8_t *buffer, uint32_t block, uint16_t count)
{
  return (lun == 0U && buffer != NULL && count != 0U &&
          block < BLOCK_COUNT && count <= BLOCK_COUNT - block) ? 1 : 0;
}

static int8_t storage_read(uint8_t lun, uint8_t *buffer, uint32_t block, uint16_t count)
{
  if (!valid_range(lun, buffer, block, count)) return -1;
  spi_flash_read(block * LOGICAL_BLOCK_BYTES, buffer, (uint32_t)count * LOGICAL_BLOCK_BYTES);
  return 0;
}

static int8_t storage_write(uint8_t lun, uint8_t *buffer, uint32_t block, uint16_t count)
{
  if (!valid_range(lun, buffer, block, count)) return -1;
  while (count-- != 0U)
  {
    uint32_t address = block++ * LOGICAL_BLOCK_BYTES;
    spi_flash_erase_sector_4k(address);
    spi_flash_write(address, buffer, ERASE_BYTES);
    /* The write routine returns before the last flash page is ready. */
    (void)spi_flash_w25q128_read_id();
    buffer += LOGICAL_BLOCK_BYTES;
  }
  return 0;
}

static int8_t storage_max_lun(void) { return 0; }

static int8_t inquiry[STANDARD_INQUIRY_DATA_LEN] = {
  0x00, 0x80, 0x02, 0x02, STANDARD_INQUIRY_DATA_LEN - 5, 0, 0, 0,
  'W','i','n','b','o','n','d',' ',
  'W','2','5','Q','1','2','8',' ','U','S','B',' ','D','i','s','k',
  '1','.','0','0'
};

USBD_StorageTypeDef USBD_W25Q128_fops = {
  storage_init, storage_capacity, storage_ready, storage_write_protected,
  storage_read, storage_write, storage_max_lun, inquiry
};

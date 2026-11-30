#include "USBH_OPTS.h"
#if USBH_APP_USE_COMPOSITE
#include "usbh_composite.h"
#include <string.h>

uint8_t USBH_Composite_ParseFunctions(const USBH_HandleTypeDef *phost,
                                      USBH_CompositeFunction *functions, uint8_t capacity)
{
  const uint8_t *raw;
  uint16_t total, pos;
  uint8_t count = 0U, if_index = 0U, i;
  if (phost == NULL || functions == NULL || capacity == 0U) return 0U;
  raw = phost->device.CfgDesc_Raw;
  total = (uint16_t)raw[2] | ((uint16_t)raw[3] << 8U);
  if (raw[0] != 9U || raw[1] != 2U || total < 9U || total > sizeof(phost->device.CfgDesc_Raw)) return 0U;
  memset(functions, 0, (size_t)capacity * sizeof(functions[0]));
  for (pos = 9U; pos + 2U <= total; pos = (uint16_t)(pos + raw[pos]))
  {
    uint8_t length = raw[pos];
    if (length < 2U || pos + length > total) return 0U;
    if (raw[pos + 1U] == 0x0BU && length >= 8U) /* Interface Association Descriptor */
    {
      if (count >= capacity || raw[pos + 3U] == 0U) return 0U;
      functions[count].first_interface = raw[pos + 2U];
      functions[count].interface_count = raw[pos + 3U];
      functions[count].class_code = raw[pos + 4U];
      functions[count].subclass = raw[pos + 5U];
      functions[count].protocol = raw[pos + 6U];
      functions[count].first_index = 0xFFU;
      ++count;
    }
    else if (raw[pos + 1U] == 4U && length >= 9U && raw[pos + 3U] == 0U)
    {
      uint8_t number = raw[pos + 2U], associated = 0U;
      for (i = 0U; i < count; ++i)
        if (number >= functions[i].first_interface &&
            number < (uint8_t)(functions[i].first_interface + functions[i].interface_count))
        {
          associated = 1U;
          if (functions[i].first_index == 0xFFU) functions[i].first_index = if_index;
          break;
        }
      if (!associated)
      {
        if (count >= capacity) return 0U;
        functions[count].first_interface = number;
        functions[count].interface_count = 1U;
        functions[count].class_code = raw[pos + 5U];
        functions[count].subclass = raw[pos + 6U];
        functions[count].protocol = raw[pos + 7U];
        functions[count].first_index = if_index;
        ++count;
      }
      ++if_index;
    }
  }
  for (i = 0U; i < count; ++i)
    if (functions[i].first_index == 0xFFU) return 0U;
  return count;
}
#endif

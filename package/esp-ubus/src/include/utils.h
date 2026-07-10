#ifndef UTILS_H
#define UTILS_H

#include <stdbool.h>
#include <stdint.h>

#define TARGET_VENDOR_ID (4292)
#define TARGET_PRODUCT_ID (60000)

int int32_t_len(int32_t n);
bool is_esp_device(int vendor_id, int product_id);

#endif

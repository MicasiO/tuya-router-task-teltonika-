#include "utils.h"
#include <stdbool.h>

int int32_t_len(int32_t n)
{
	int r = 1;
	if (n < 0)
		n = (n == INT32_MIN) ? INT32_MAX : -n;
	while (n > 9) {
		n /= 10;
		r++;
	}
	return r;
}


bool is_esp_device(int vendor_id, int product_id)
{
	return (vendor_id == TARGET_VENDOR_ID
		&& product_id == TARGET_PRODUCT_ID);
}

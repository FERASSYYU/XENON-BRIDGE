/* libFuzzer target: untrusted USB configuration descriptors. */
#include <stddef.h>
#include <stdint.h>
#include "../src/core/xb_usbdesc.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    xb_rndis_function f;
    xb_usb_find_rndis(data, size, &f);
    return 0;
}

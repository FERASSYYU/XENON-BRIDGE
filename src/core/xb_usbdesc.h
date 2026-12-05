/*
 * XENON-BRIDGE: USB configuration-descriptor parser for RNDIS function discovery.
 * Input is raw wire-format (little-endian) descriptor bytes and is treated as untrusted.
 * Interface numbers and endpoint addresses are always discovered, never hardcoded.
 */
#ifndef XB_USBDESC_H
#define XB_USBDESC_H
#include <stddef.h>
#include <stdint.h>
#include "xb_status.h"
#ifdef __cplusplus
extern "C" {
#endif

#define XB_USB_DT_CONFIG    0x02
#define XB_USB_DT_INTERFACE 0x04
#define XB_USB_DT_ENDPOINT  0x05
#define XB_USB_DT_CS_INTERFACE 0x24
#define XB_CDC_SUBTYPE_UNION 0x06

#define XB_USB_CLASS_COMM     0x02
#define XB_USB_CLASS_CDC_DATA 0x0A
#define XB_USB_CLASS_WIRELESS 0xE0

typedef struct {
    uint8_t  control_iface;     /* RNDIS communications interface */
    uint8_t  control_alt;
    uint8_t  data_iface;
    uint8_t  data_alt;          /* alternate setting that carries the bulk endpoints */
    uint8_t  config_value;      /* bConfigurationValue */
    uint8_t  intr_in_addr;      /* 0 if the control interface has no interrupt IN endpoint */
    uint16_t intr_in_max_packet;
    uint8_t  intr_in_interval;
    uint8_t  bulk_in_addr;
    uint16_t bulk_in_max_packet;
    uint8_t  bulk_out_addr;
    uint16_t bulk_out_max_packet;
} xb_rndis_function;

/*
 * Finds the first RNDIS function in a configuration descriptor blob.
 * RNDIS control interface: class E0/01/03, or class 02/02/FF.
 * Data interface: class 0A, chosen via a CDC Union descriptor when present,
 * otherwise the interface numbered control+1.
 * Returns XB_OK, XB_ERR_NOT_FOUND, or a parse error (XB_ERR_TRUNCATED / BAD_LENGTH).
 */
xb_status xb_usb_find_rndis(const uint8_t *cfg, size_t len, xb_rndis_function *out);

#ifdef __cplusplus
}
#endif
#endif

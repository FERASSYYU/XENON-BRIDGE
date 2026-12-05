/*
 * XENON-BRIDGE: diagnostics data model (counters and last error).
 * Independent of any UI. Whether a Guide UI can display it is an open research item
 * (docs/ui is not started; see PROJECT_STATUS.md).
 */
#ifndef XB_DIAG_H
#define XB_DIAG_H
#include <stdint.h>
#include "xb_sm.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    xb_state state;
    int      device_present;
    int      link_up;
    uint8_t  mac[6];
    int      mac_valid;
    uint64_t rx_packets, rx_bytes, tx_packets, tx_bytes;
    uint32_t rx_dropped_malformed, tx_dropped;
    xb_status last_error;       /* last xb_status error code, XB_OK if none */
    uint32_t  last_device_status; /* last non-success RNDIS status from the device */
    uint32_t  error_count;
    uint32_t  reconnect_count;
} xb_diag;

void xb_diag_init(xb_diag *d);
void xb_diag_rx(xb_diag *d, uint32_t frame_len);
void xb_diag_tx(xb_diag *d, uint32_t frame_len);
void xb_diag_rx_malformed(xb_diag *d, xb_status why);
void xb_diag_error(xb_diag *d, xb_status why, uint32_t device_status);

#ifdef __cplusplus
}
#endif
#endif

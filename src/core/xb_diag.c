#include <string.h>
#include "xb_diag.h"

void xb_diag_init(xb_diag *d) { memset(d, 0, sizeof(*d)); d->state = XB_ST_DETACHED; }
void xb_diag_rx(xb_diag *d, uint32_t frame_len) { d->rx_packets++; d->rx_bytes += frame_len; }
void xb_diag_tx(xb_diag *d, uint32_t frame_len) { d->tx_packets++; d->tx_bytes += frame_len; }
void xb_diag_rx_malformed(xb_diag *d, xb_status why)
{
    d->rx_dropped_malformed++;
    d->last_error = why;
    d->error_count++;
}
void xb_diag_error(xb_diag *d, xb_status why, uint32_t device_status)
{
    d->last_error = why;
    if (device_status != 0)
        d->last_device_status = device_status;
    d->error_count++;
}

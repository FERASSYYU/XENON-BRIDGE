/* XENON-BRIDGE: RNDIS link state machine (pure logic, no I/O). */
#ifndef XB_SM_H
#define XB_SM_H
#include <stdint.h>
#include "xb_status.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    XB_ST_DETACHED = 0, XB_ST_DISCOVERED, XB_ST_IFACE_IDENTIFIED, XB_ST_CONTROL_READY,
    XB_ST_RNDIS_INITIALIZED, XB_ST_NET_PARAMS_DISCOVERED, XB_ST_FILTER_CONFIGURED,
    XB_ST_DATA_ACTIVE, XB_ST_LINK_UP, XB_ST_LINK_DOWN,
    XB_ST_RECOVERING, XB_ST_RESETTING, XB_ST_FAILED, XB_ST_SHUTTING_DOWN,
    XB_ST_COUNT
} xb_state;

typedef enum {
    XB_EV_DEV_ARRIVED = 0, XB_EV_IFACE_MATCHED, XB_EV_IFACE_REJECTED, XB_EV_CTRL_OK, XB_EV_INIT_OK,
    XB_EV_PARAMS_OK, XB_EV_FILTER_OK, XB_EV_DATA_STARTED, XB_EV_LINK_UP, XB_EV_LINK_DOWN,
    XB_EV_ERROR_RECOVERABLE, XB_EV_ERROR_FATAL, XB_EV_RESET_REQUESTED, XB_EV_RESET_DONE,
    XB_EV_DEV_REMOVED, XB_EV_SHUTDOWN, XB_EV_SHUTDOWN_DONE,
    XB_EV_COUNT
} xb_event;

#define XB_SM_MAX_RECOVERIES 3u

typedef struct {
    xb_state state;
    uint32_t recoveries;      /* consecutive recoveries since last LINK_UP/DEV_ARRIVED */
    uint32_t rejected_events; /* illegal events seen (diagnostics) */
} xb_sm;

void        xb_sm_init(xb_sm *sm);
/* Returns XB_OK and updates state, or XB_ERR_ILLEGAL_TRANSITION leaving state unchanged. */
xb_status   xb_sm_handle(xb_sm *sm, xb_event ev);
const char *xb_state_str(xb_state s);
const char *xb_event_str(xb_event e);

#ifdef __cplusplus
}
#endif
#endif

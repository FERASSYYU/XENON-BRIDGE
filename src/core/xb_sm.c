#include "xb_sm.h"

void xb_sm_init(xb_sm *sm)
{
    sm->state = XB_ST_DETACHED;
    sm->recoveries = 0;
    sm->rejected_events = 0;
}

static int in_active_range(xb_state s)
{
    return s >= XB_ST_CONTROL_READY && s <= XB_ST_LINK_DOWN;
}

xb_status xb_sm_handle(xb_sm *sm, xb_event ev)
{
    xb_state s = sm->state, n = s;
    int ok = 1;

    /* Events valid in (almost) every state. */
    if (ev == XB_EV_SHUTDOWN) {
        if (s == XB_ST_SHUTTING_DOWN) ok = 0; else n = XB_ST_SHUTTING_DOWN;
    } else if (s == XB_ST_SHUTTING_DOWN) {
        if (ev == XB_EV_SHUTDOWN_DONE) n = XB_ST_DETACHED; else ok = 0;
    } else if (ev == XB_EV_SHUTDOWN_DONE) {
        ok = 0;
    } else if (ev == XB_EV_DEV_REMOVED) {
        if (s == XB_ST_DETACHED) ok = 0; else n = XB_ST_DETACHED;
    } else {
        switch (s) {
        case XB_ST_DETACHED:
            if (ev == XB_EV_DEV_ARRIVED) n = XB_ST_DISCOVERED; else ok = 0;
            break;
        case XB_ST_DISCOVERED:
            if (ev == XB_EV_IFACE_MATCHED) n = XB_ST_IFACE_IDENTIFIED;
            else if (ev == XB_EV_IFACE_REJECTED) n = XB_ST_DETACHED;
            else ok = 0;
            break;
        case XB_ST_IFACE_IDENTIFIED:
            if (ev == XB_EV_CTRL_OK) n = XB_ST_CONTROL_READY; else ok = 0;
            break;
        case XB_ST_CONTROL_READY:
            if (ev == XB_EV_INIT_OK) n = XB_ST_RNDIS_INITIALIZED; else ok = 0;
            break;
        case XB_ST_RNDIS_INITIALIZED:
            if (ev == XB_EV_PARAMS_OK) n = XB_ST_NET_PARAMS_DISCOVERED; else ok = 0;
            break;
        case XB_ST_NET_PARAMS_DISCOVERED:
            if (ev == XB_EV_FILTER_OK) n = XB_ST_FILTER_CONFIGURED; else ok = 0;
            break;
        case XB_ST_FILTER_CONFIGURED:
            if (ev == XB_EV_DATA_STARTED) n = XB_ST_DATA_ACTIVE; else ok = 0;
            break;
        case XB_ST_DATA_ACTIVE:
        case XB_ST_LINK_UP:
        case XB_ST_LINK_DOWN:
            if (ev == XB_EV_LINK_UP) { n = XB_ST_LINK_UP; sm->recoveries = 0; }
            else if (ev == XB_EV_LINK_DOWN) n = XB_ST_LINK_DOWN;
            else if (ev == XB_EV_RESET_REQUESTED) n = XB_ST_RESETTING;
            else ok = 0;
            break;
        case XB_ST_RECOVERING:
            if (ev == XB_EV_RESET_REQUESTED) n = XB_ST_RESETTING; else ok = 0;
            break;
        case XB_ST_RESETTING:
            if (ev == XB_EV_RESET_DONE) n = XB_ST_CONTROL_READY; else ok = 0;
            break;
        case XB_ST_FAILED:
            if (ev == XB_EV_DEV_ARRIVED) { n = XB_ST_DISCOVERED; sm->recoveries = 0; } else ok = 0;
            break;
        default:
            ok = 0;
            break;
        }
        /* Error events: only meaningful once past device discovery. */
        if (!ok && (ev == XB_EV_ERROR_RECOVERABLE || ev == XB_EV_ERROR_FATAL) &&
            (in_active_range(s) || s == XB_ST_RECOVERING || s == XB_ST_RESETTING ||
             s == XB_ST_IFACE_IDENTIFIED)) {
            ok = 1;
            if (ev == XB_EV_ERROR_FATAL) {
                n = XB_ST_FAILED;
            } else if (sm->recoveries >= XB_SM_MAX_RECOVERIES) {
                n = XB_ST_FAILED;
            } else {
                sm->recoveries++;
                n = XB_ST_RECOVERING;
            }
        }
        if (ok && ev == XB_EV_DEV_ARRIVED && s == XB_ST_DETACHED)
            sm->recoveries = 0;
    }

    if (!ok) {
        sm->rejected_events++;
        return XB_ERR_ILLEGAL_TRANSITION;
    }
    sm->state = n;
    return XB_OK;
}

static const char *const state_names[XB_ST_COUNT] = {
    "DETACHED", "DISCOVERED", "IFACE_IDENTIFIED", "CONTROL_READY", "RNDIS_INITIALIZED",
    "NET_PARAMS_DISCOVERED", "FILTER_CONFIGURED", "DATA_ACTIVE", "LINK_UP", "LINK_DOWN",
    "RECOVERING", "RESETTING", "FAILED", "SHUTTING_DOWN"
};
static const char *const event_names[XB_EV_COUNT] = {
    "DEV_ARRIVED", "IFACE_MATCHED", "IFACE_REJECTED", "CTRL_OK", "INIT_OK", "PARAMS_OK", "FILTER_OK",
    "DATA_STARTED", "LINK_UP", "LINK_DOWN", "ERROR_RECOVERABLE", "ERROR_FATAL", "RESET_REQUESTED",
    "RESET_DONE", "DEV_REMOVED", "SHUTDOWN", "SHUTDOWN_DONE"
};

const char *xb_state_str(xb_state s) { return (unsigned)s < XB_ST_COUNT ? state_names[s] : "INVALID"; }
const char *xb_event_str(xb_event e) { return (unsigned)e < XB_EV_COUNT ? event_names[e] : "INVALID"; }

# RNDIS link state machine

Implemented in `src/core/xb_sm.c`, tested in `tests/host/test_main.c` (`sm_*`). It is pure logic: it does not perform I/O and does not prove any USB behaviour.

States: DETACHED, DISCOVERED, IFACE_IDENTIFIED, CONTROL_READY, RNDIS_INITIALIZED, NET_PARAMS_DISCOVERED, FILTER_CONFIGURED, DATA_ACTIVE, LINK_UP, LINK_DOWN, RECOVERING, RESETTING, FAILED, SHUTTING_DOWN.

| From | Event | To |
|---|---|---|
| DETACHED | DEV_ARRIVED | DISCOVERED |
| DISCOVERED | IFACE_MATCHED / IFACE_REJECTED | IFACE_IDENTIFIED / DETACHED |
| IFACE_IDENTIFIED | CTRL_OK | CONTROL_READY |
| CONTROL_READY | INIT_OK | RNDIS_INITIALIZED |
| RNDIS_INITIALIZED | PARAMS_OK | NET_PARAMS_DISCOVERED |
| NET_PARAMS_DISCOVERED | FILTER_OK | FILTER_CONFIGURED |
| FILTER_CONFIGURED | DATA_STARTED | DATA_ACTIVE |
| DATA_ACTIVE / LINK_UP / LINK_DOWN | LINK_UP / LINK_DOWN | LINK_UP / LINK_DOWN (LINK_UP resets the recovery counter) |
| DATA_ACTIVE / LINK_UP / LINK_DOWN | RESET_REQUESTED | RESETTING |
| RECOVERING | RESET_REQUESTED | RESETTING |
| RESETTING | RESET_DONE | CONTROL_READY (RNDIS must be re-initialized) |
| IFACE_IDENTIFIED .. LINK_DOWN, RECOVERING, RESETTING | ERROR_RECOVERABLE | RECOVERING, or FAILED after 3 recoveries without reaching LINK_UP |
| same | ERROR_FATAL | FAILED |
| FAILED | DEV_ARRIVED | DISCOVERED (re-plug retry) |
| any except DETACHED and SHUTTING_DOWN | DEV_REMOVED | DETACHED |
| any except SHUTTING_DOWN | SHUTDOWN | SHUTTING_DOWN |
| SHUTTING_DOWN | SHUTDOWN_DONE | DETACHED; every other event is rejected |

Every other (state, event) pair returns `XB_ERR_ILLEGAL_TRANSITION`, leaves the state unchanged and increments `rejected_events`. The recovery budget (3) is a design choice, not derived from hardware behaviour. Which real USB failures map to RECOVERABLE vs FATAL is unverified (needs hardware; see `docs/testing/TRINITY_HARDWARE_TEST_PLAN.md`).

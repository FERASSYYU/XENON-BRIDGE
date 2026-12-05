# NetUsb360 source audit (partial)

Commit `d87647dcb5be5ab6fb9dd9c6854d7b496381364d`, paths under `CUsbEnet/`. Evidence level: 2 (source read) for the items below; the rest of the Phase 1 checklist is **not yet audited**. The CUsbEnet comparison (Task 1.3) is also pending; its tree has the same file names.

## Verified from source

| Topic | Evidence |
|---|---|
| Plugin entry | `Main.cpp:246` `DllMain`; on `DLL_PROCESS_ATTACH` it queues `Main::InitThread` through `Utilities::CreateThread` unless `XamLoaderGetDvdTrayState() == DVD_TRAY_STATE_OPEN`. `DLL_PROCESS_DETACH` calls `Main::Shutdown()`. |
| Init sequence | `Main.cpp` `Main::Init`: detect devkit vs retail via `*(PDWORD)0x8E038610 & 0x8000`; refuse a build for the wrong kind and `XexUnloadImage`; `CNicBase::ResolveFunctions()`; `g_UsbEnet.DriverEntry()`; `Hooks::Install()`; `UsbdRegisterDriverObject(&g_EthernetUsbdDriverObject)`; `ReenumerateUnrecognizedUsbDevices`; retry thread if no device attached. |
| Shutdown | `Main::Shutdown`: `Hooks::Remove()`, flush xmit completions, `UsbdUnregisterDriverObject` only after checking the list links with `MmIsAddressValid`, mark the device node unrecognized, `BeginRemoveDeviceExtension`. |
| USB host registration | `UsbEnet.cpp` `g_EthernetUsbdDriverObject` (`USBD_DRIVER_OBJECT` from `Usbd.h`): callbacks `AddDevice`, `RemoveDevice`, `MatchDriver`. |
| Device matching | `UsbEnet.cpp` `UsbEnetMatchDriver`: requires vendor-specific class (`kVendorSpecificClass`/`SubClass`) **and** a chipset found by VID/PID/bcdDevice (`UsbEnetFindChipset`). It does **not** match RNDIS (class E0/01/03 or 02/02/FF), so RNDIS needs a new match path. |
| Endpoint discovery | `UsbEnetAddDevice` calls `UsbdGetEndpointDescriptor(DeviceNode, 0, type, dirIn)` with type 3 (interrupt IN), 2/in (bulk IN), 2/out (bulk OUT). It takes the first endpoint of each kind, which is not enough for a composite device with several interfaces. |
| USB API surface | `Usbd.h` `extern "C"` block, kernel ordinals: 740 `UsbdAddDeviceComplete`, 741 `UsbdCancelAsyncTransfer`, 744 `UsbdGetEndpointDescriptor`, 746 `UsbdOpenDefaultEndpoint`, 747 `UsbdOpenEndpoint`, 748 `UsbdQueueAsyncTransfer`, 749/750 `UsbdQueueCloseDefaultEndpoint`/`UsbdQueueCloseEndpoint`, 751 `UsbdRemoveDeviceComplete`, 755/756 `UsbdRegisterDriverObject`/`UsbdUnregisterDriverObject`. Transfers use `USBD_TRANSFER_REQUEST` (0x20 bytes) and `USBD_CONTROL_REQUEST` (0x28 bytes) with a `__fastcall` completion routine. |
| Network integration | **No documented "register adapter" call.** `Hooks.cpp` detours kernel exports 513 `NicSetUnicastAddress`, 514 `NicAttach`, 515 `NicDetach`, 516 `NicXmit`, 517 `NicUpdateMcastMembership`, 518 `NicFlushXmitQueue`, 520 `NicGetLinkState`, 521 `NicGetStats`, 522 `NicGetOpt`, 523 `NicSetOpt`, plus `UsbdEhciShutdown` at fixed address `0x800E06D0` (retail) / `0x80116388` (devkit). `CNicBase` resolves internal kernel functions by address. |
| Kernel dependence | Fixed 17559 addresses, e.g. `KernelNicEmac17559 = 0x801864B8` (`Main.cpp`). The plugin is valid only on kernel 17559 (README "Safety"). |
| Build | README: Visual Studio + XDK integration, `CUsbEnet.sln`, Release\|Xbox 360, `DEVKIT_ONLY=0` for retail (`Main.h` default is 1 and the plugin unloads itself on the wrong kernel type). Output `NetUsb360.xex`. |
| Provenance | README: "ports the USB Ethernet driver Microsoft shipped in early Xbox 360 development recoveries". See `DEPENDENCY_AUDIT.md`. |

## Consequences for XENON-BRIDGE (source-backed or inference)

- Source-backed: no RNDIS code exists in NetUsb360 (`grep -i rndis` finds nothing). The RNDIS layer is new work.
- Source-backed: the Xbox network stack is joined by detouring `Nic*` kernel exports with 17559-specific addresses. An "XNetRegisterAdapter" API was **not** found, and nothing here may be invented.
- Inference, unverified: the `Nic*` detour surface can be reused conceptually for an RNDIS device, because the chipset layer (`CUsbEnetChipset` in `UsbEnetChipset.h`) is a virtual interface for init, RX parsing (`InitializeReceiveParser`/`GetNextReceiveFrame`) and TX framing (`AppendTransmitFrame`). An RNDIS backend would implement that interface.
- Not audited yet: threading details, memory management, reconnection logic, DPC constraints, `CNicBase` function resolution.

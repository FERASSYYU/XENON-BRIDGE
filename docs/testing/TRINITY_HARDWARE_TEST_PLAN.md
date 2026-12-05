# Trinity hardware test plan (all tests: NOT RUN)

Target: Xbox 360 S Trinity, kernel 17559, DashLaunch, Android phone with USB tethering (RNDIS). Fill results in a copy of [HARDWARE_TEST_LOG_TEMPLATE.md](HARDWARE_TEST_LOG_TEMPLATE.md). A test passes only with the listed evidence attached. Nothing below has been executed.

| # | Test | Preconditions | Procedure | Expected | Evidence | Result |
|---|---|---|---|---|---|---|
| 1 | Plugin loading | Plugin in `launch.ini` as first plugin | Boot | Module loaded, no freeze | Debug log with load message | NOT RUN |
| 2 | Initialization | 1 | Watch init log | Init completes, no crash | Debug log | NOT RUN |
| 3 | USB enumeration | Phone connected, tethering off then on | Connect | Device node reported | Debug log with VID/PID | NOT RUN |
| 4 | RNDIS interface detection | Tethering on | Parse config descriptor | Control/data ifaces and endpoints found | Descriptor dump | NOT RUN |
| 5 | RNDIS init | 4 | Send INITIALIZE | INITIALIZE_C success | Hex log | NOT RUN |
| 6 | MAC discovery | 5 | Query permanent address | Valid 6-byte MAC | Hex log | NOT RUN |
| 7 | Packet transfer | 6 | Send ARP, receive reply | Frame exchanged both ways | RX/TX counters, phone-side capture | NOT RUN |
| 8 | DHCP | 7 | Dashboard network test | Address assigned | Network settings screen | NOT RUN |
| 9 | Gateway reachability | 8 | Ping/test | Reachable | Log | NOT RUN |
| 10 | DNS | 8 | Resolve a name | Resolved | Log | NOT RUN |
| 11 | Internet | 8 | Dashboard connection test | Pass | Screenshot | NOT RUN |
| 12 | Xbox network diagnostics | 11 | Run test | Pass/NAT type recorded | Screenshot | NOT RUN |
| 13 | Xbox Live | 11 | Sign in | Connects (no guarantee) | Screenshot | NOT RUN |
| 14 | USB disconnect | Active link | Unplug | Clean teardown, no freeze | Log | NOT RUN |
| 15 | USB reconnect | 14 | Replug | Link restored | Log | NOT RUN |
| 16 | Tethering off/on | Active link | Toggle on phone | Recovery without reboot | Log | NOT RUN |
| 17 | Phone sleep/wake | Active link | Sleep phone, wake | Recovery or documented failure | Log | NOT RUN |
| 18 | Repeated reconnect | Active link | 50 cycles | No leak, no freeze | Log, memory counters | NOT RUN |
| 19 | Unload and cleanup | Active link | Remove from `launch.ini`, reboot | Normal boot | Log | NOT RUN |
| 20 | Guide/diagnostics UI | UI exists | Open | Shows status | Screenshot | NOT RUN (UI feasibility not researched) |

Pass/fail rule: pass only when the expected result is observed and the evidence exists; any freeze is a fail.

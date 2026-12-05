#include <stdint.h>
#include "xsdk/plugin.h"

/*
 * Packaging/loader smoke-test only. It does not initialize USB, RNDIS, or XNet.
 * plugin_main returns after writing one line, so the SDK runtime unloads it.
 */
void plugin_main(HANDLE module)
{
    (void)module;
    xsdk_plugin_log_open("\\Device\\Harddisk0\\Partition1\\xenon_bridge_probe.log");
    xsdk_plugin_log("XENON-BRIDGE XEX probe: plugin_main entered");
    xsdk_plugin_log("This is a build/loader probe, not the USB/RNDIS network driver");
}

#include <string.h>
#include "xb_usbdesc.h"

#define MAX_IFACES 16
#define MAX_EPS    4

typedef struct { uint8_t addr, attr, interval; uint16_t mps; } ep_t;
typedef struct {
    uint8_t num, alt, cls, sub, proto, n_ep;
    ep_t ep[MAX_EPS];
    int union_data;   /* data interface named by a CDC Union descriptor, or -1 */
} if_t;

static int is_rndis_control(const if_t *i)
{
    return (i->cls == XB_USB_CLASS_WIRELESS && i->sub == 0x01 && i->proto == 0x03) ||
           (i->cls == XB_USB_CLASS_COMM && i->sub == 0x02 && i->proto == 0xFF);
}

xb_status xb_usb_find_rndis(const uint8_t *cfg, size_t len, xb_rndis_function *out)
{
    if_t ifs[MAX_IFACES];
    size_t n = 0, off, total;
    int have_cur = 0;
    size_t k, d;
    uint8_t cfg_value;

    if (cfg == NULL || out == NULL)
        return XB_ERR_BAD_ARG;
    if (len < 9)
        return XB_ERR_TRUNCATED;
    if (cfg[0] < 9 || cfg[1] != XB_USB_DT_CONFIG)
        return XB_ERR_BAD_TYPE;
    total = (size_t)cfg[2] | ((size_t)cfg[3] << 8);
    if (total < cfg[0])
        return XB_ERR_BAD_LENGTH;
    if (total > len)
        total = len; /* tolerate a short buffer, parse what is present */
    cfg_value = cfg[5];

    for (off = cfg[0]; off < total;) {
        uint8_t dl, dt;
        if (total - off < 2)
            return XB_ERR_TRUNCATED;
        dl = cfg[off];
        dt = cfg[off + 1];
        if (dl < 2 || dl > total - off)
            return XB_ERR_BAD_LENGTH;

        if (dt == XB_USB_DT_INTERFACE) {
            if (dl < 9)
                return XB_ERR_BAD_LENGTH;
            if (n < MAX_IFACES) {
                if_t *i = &ifs[n++];
                memset(i, 0, sizeof(*i));
                i->num = cfg[off + 2];
                i->alt = cfg[off + 3];
                i->cls = cfg[off + 5];
                i->sub = cfg[off + 6];
                i->proto = cfg[off + 7];
                i->union_data = -1;
                have_cur = 1;
            } else {
                have_cur = 0; /* ignore endpoints of interfaces beyond our table */
            }
        } else if (dt == XB_USB_DT_ENDPOINT) {
            if (dl < 7)
                return XB_ERR_BAD_LENGTH;
            if (have_cur && n > 0 && ifs[n - 1].n_ep < MAX_EPS) {
                ep_t *e = &ifs[n - 1].ep[ifs[n - 1].n_ep++];
                e->addr = cfg[off + 2];
                e->attr = cfg[off + 3];
                e->mps = (uint16_t)(cfg[off + 4] | (cfg[off + 5] << 8));
                e->interval = cfg[off + 6];
            }
        } else if (dt == XB_USB_DT_CS_INTERFACE && have_cur && n > 0) {
            /* Union: len, 0x24, 0x06, bControlInterface, bSubordinateInterface0... */
            if (dl >= 5 && cfg[off + 2] == XB_CDC_SUBTYPE_UNION)
                ifs[n - 1].union_data = cfg[off + 4];
        }
        off += dl;
    }

    for (k = 0; k < n; k++) {
        const if_t *c = &ifs[k];
        int want;
        size_t j;
        const ep_t *intr = NULL;
        if (!is_rndis_control(c))
            continue;
        want = (c->union_data >= 0) ? c->union_data : (int)c->num + 1;
        for (d = 0; d < n; d++) {
            const ep_t *bin = NULL, *bout = NULL;
            const if_t *di = &ifs[d];
            if (di->num != want || di->cls != XB_USB_CLASS_CDC_DATA)
                continue;
            for (j = 0; j < di->n_ep; j++) {
                if ((di->ep[j].attr & 3) != 2)
                    continue;
                if (di->ep[j].addr & 0x80) { if (!bin) bin = &di->ep[j]; }
                else { if (!bout) bout = &di->ep[j]; }
            }
            if (!bin || !bout)
                continue; /* e.g. alt 0 with zero endpoints; try the next alt setting */
            for (j = 0; j < c->n_ep; j++) {
                if ((c->ep[j].attr & 3) == 3 && (c->ep[j].addr & 0x80)) { intr = &c->ep[j]; break; }
            }
            memset(out, 0, sizeof(*out));
            out->control_iface = c->num;
            out->control_alt = c->alt;
            out->data_iface = di->num;
            out->data_alt = di->alt;
            out->config_value = cfg_value;
            if (intr) {
                out->intr_in_addr = intr->addr;
                out->intr_in_max_packet = intr->mps;
                out->intr_in_interval = intr->interval;
            }
            out->bulk_in_addr = bin->addr;
            out->bulk_in_max_packet = bin->mps;
            out->bulk_out_addr = bout->addr;
            out->bulk_out_max_packet = bout->mps;
            return XB_OK;
        }
    }
    return XB_ERR_NOT_FOUND;
}

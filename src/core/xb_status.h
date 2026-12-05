/* XENON-BRIDGE: shared status codes. Host-testable core, no Xbox/kernel dependencies. */
#ifndef XB_STATUS_H
#define XB_STATUS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef int xb_status;

#define XB_END                 1   /* not an error: iteration finished */
#define XB_OK                  0
#define XB_ERR_BAD_ARG        (-1)
#define XB_ERR_TRUNCATED      (-2) /* fewer bytes than the structure needs */
#define XB_ERR_BAD_TYPE       (-3) /* unexpected message / descriptor type */
#define XB_ERR_BAD_LENGTH     (-4) /* length field inconsistent with buffer or message */
#define XB_ERR_BAD_OFFSET     (-5) /* offset field points outside the message */
#define XB_ERR_BUFFER_TOO_SMALL (-6)
#define XB_ERR_BUSY           (-7) /* a control request is already outstanding */
#define XB_ERR_UNEXPECTED     (-8) /* completion does not match the pending request */
#define XB_ERR_ILLEGAL_TRANSITION (-9)
#define XB_ERR_NOT_FOUND      (-10) /* no RNDIS function in descriptors */
#define XB_ERR_DEVICE_STATUS  (-11) /* device returned a non-success RNDIS status */

const char *xb_status_str(xb_status s);

#ifdef __cplusplus
}
#endif
#endif

#ifndef __USB_HCI_H__
#define __USB_HCI_H__

#include "typedef.h"
#include "usb/device/usb_stack.h"

enum hci_status {
    HCI_STATUS_RESUME,
    HCI_STATUS_SUSPEND,
};

u32 hci_desc_config(const usb_dev usb_id, u8 *ptr, u32 *cur_itf_num);
u32 hci_register(const usb_dev usb_id);
void hci_release(const usb_dev usb_id);
u32 hci_control(struct usb_device_t *usb_device, struct usb_ctrlrequest *req);

enum hci_data_type {
    HCI_TYPE_CMD = 0, //usb_ctrl_trans
    HCI_TYPE_EVENT, //usb_intr_trans
    HCI_TYPE_ACL, //usb_bulk_trans
    HCI_TYPE_SCO, //usb_iso_trans
    HCI_TYPE_OPEN_ISO,
    HCI_TYPE_CLOSE_ISO,
};

u32 hci_rx_data(enum hci_data_type type, u8 *data, u32 len);
u32 hci_tx_data(enum hci_data_type type, u8 *data, u32 len);

#endif


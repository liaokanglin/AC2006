#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".usb.data.bss")
#pragma data_seg(".usb.data")
#pragma code_seg(".usb.text")
#pragma const_seg(".usb.text.const")
#pragma str_literal_override(".usb.text.const")
#endif

#include "os/os_api.h"
#include "usb/device/usb_stack.h"
#include "usb/device/hci.h"
#include "usb/device/descriptor.h"
#include "usb_config.h"

#include "app_config.h"
#include "system/spinlock.h"

#define LOG_TAG_CONST       USB
#define LOG_TAG             "[USB]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
/* #define LOG_DUMP_ENABLE */
#define LOG_CLI_ENABLE
#include "debug.h"

#if TCFG_USB_SLAVE_HCI_ENABLE
// #include "hci_usb_adapter.h"

#ifndef HCI_INTR_EP_IN
#define HCI_INTR_EP_IN          1
#endif
#ifndef HCI_BULK_EP_OUT
#define HCI_BULK_EP_OUT         2
#endif
#ifndef HCI_BULK_EP_IN
#define HCI_BULK_EP_IN          2
#endif
#ifndef HCI_ISO_EP_OUT
#define HCI_ISO_EP_OUT          3
#endif
#ifndef HCI_ISO_EP_IN
#define HCI_ISO_EP_IN           3
#endif

#define MAXP_SIZE_HCI_INTR_IN   16
#define MAXP_SIZE_HCI_BULK_OUT  64
#define MAXP_SIZE_HCI_BULK_IN   64
#define MAXP_SIZE_HCI_ISO_OUT   49
#define MAXP_SIZE_HCI_ISO_IN    49

const static u8 hci_iso_maxp_table[6] = {0, 9, 17, 25, 33, 49};

struct hci_info {
    u8 *buffer;
    u8 *intr_ep_in_buffer;
    u8 *bulk_ep_in_buffer;
    u8 *bulk_ep_out_buffer;
    u8 *iso_ep_in_buffer;
    u8 *iso_ep_out_buffer;
    u8 status;
    u8 iso_alt;
    u16 offset;
};
struct hci_info *hci_hdl;



static const u8 sHIDDescriptor[] = {
    0x09,        // bLength
    0x04,        // bDescriptorType (Interface)
    0x00,        // bInterfaceNumber 0
    0x00,        // bAlternateSetting
    0x03,        // bNumEndpoints 3
    0xE0,        // bInterfaceClass
    0x01,        // bInterfaceSubClass
    0x01,        // bInterfaceProtocol
    0x00,        // iInterface (String Index)

    0x07,        // bLength
    0x05,        // bDescriptorType (Endpoint)
    USB_DIR_IN | HCI_INTR_EP_IN, // bEndpointAddress (IN/D2H)
    USB_ENDPOINT_XFER_INT,// bmAttributes (Interrupt)
    MAXP_SIZE_HCI_INTR_IN, 0x00,  // wMaxPacketSize 16
    0x01,        // bInterval 1 (unit depends on device speed)

    0x07,        // bLength
    0x05,        // bDescriptorType (Endpoint)
    USB_DIR_OUT | HCI_BULK_EP_OUT,// bEndpointAddress (OUT/H2D)
    USB_ENDPOINT_XFER_BULK,// bmAttributes (Bulk)
    MAXP_SIZE_HCI_BULK_OUT, 0x00,  // wMaxPacketSize 64
    0x01,        // bInterval 1 (unit depends on device speed)

    0x07,        // bLength
    0x05,        // bDescriptorType (Endpoint)
    USB_DIR_IN | HCI_BULK_EP_IN,// bEndpointAddress (IN/H2D)
    USB_ENDPOINT_XFER_BULK,// bmAttributes (Bulk)
    MAXP_SIZE_HCI_BULK_IN, 0x00,  // wMaxPacketSize 64
    0x01,        // bInterval 1 (unit depends on device speed)

    0x09,        // bLength
    0x04,        // bDescriptorType (Interface)
    0x01,        // bInterfaceNumber 1
    0x00,        // bAlternateSetting
    0x02,        // bNumEndpoints 2
    0xE0,        // bInterfaceClass
    0x01,        // bInterfaceSubClass
    0x01,        // bInterfaceProtocol
    0x00,        // iInterface (String Index)

    0x07,        // bLength
    0x05,        // bDescriptorType (Endpoint)
    USB_DIR_OUT | HCI_ISO_EP_OUT,// bEndpointAddress (OUT/H2D)
    USB_ENDPOINT_XFER_ISOC,// bmAttributes (Isochronous, No Sync, Data EP)
    0x00, 0x00,  // wMaxPacketSize 0
    0x01,        // bInterval 1 (unit depends on device speed)

    0x07,        // bLength
    0x05,        // bDescriptorType (Endpoint)
    USB_DIR_IN | HCI_ISO_EP_IN,// bEndpointAddress (IN/D2H)
    USB_ENDPOINT_XFER_ISOC,// bmAttributes (Isochronous, No Sync, Data EP)
    0x00, 0x00,  // wMaxPacketSize 0
    0x01,        // bInterval 1 (unit depends on device speed)

    0x09,        // bLength
    0x04,        // bDescriptorType (Interface)
    0x01,        // bInterfaceNumber 1
    0x01,        // bAlternateSetting
    0x02,        // bNumEndpoints 2
    0xE0,        // bInterfaceClass
    0x01,        // bInterfaceSubClass
    0x01,        // bInterfaceProtocol
    0x00,        // iInterface (String Index)

    0x07,        // bLength
    0x05,        // bDescriptorType (Endpoint)
    USB_DIR_OUT | HCI_ISO_EP_OUT,// bEndpointAddress (OUT/H2D)
    USB_ENDPOINT_XFER_ISOC,// bmAttributes (Isochronous, No Sync, Data EP)
    0x09, 0x00,  // wMaxPacketSize 9
    0x01,        // bInterval 1 (unit depends on device speed)

    0x07,        // bLength
    0x05,        // bDescriptorType (Endpoint)
    USB_DIR_IN | HCI_ISO_EP_IN,// bEndpointAddress (IN/D2H)
    USB_ENDPOINT_XFER_ISOC,// bmAttributes (Isochronous, No Sync, Data EP)
    0x09, 0x00,  // wMaxPacketSize 9
    0x01,        // bInterval 1 (unit depends on device speed)

    0x09,        // bLength
    0x04,        // bDescriptorType (Interface)
    0x01,        // bInterfaceNumber 1
    0x02,        // bAlternateSetting
    0x02,        // bNumEndpoints 2
    0xE0,        // bInterfaceClass
    0x01,        // bInterfaceSubClass
    0x01,        // bInterfaceProtocol
    0x00,        // iInterface (String Index)

    0x07,        // bLength
    0x05,        // bDescriptorType (Endpoint)
    USB_DIR_OUT | HCI_ISO_EP_OUT,// bEndpointAddress (OUT/H2D)
    USB_ENDPOINT_XFER_ISOC,// bmAttributes (Isochronous, No Sync, Data EP)
    0x11, 0x00,  // wMaxPacketSize 17
    0x01,        // bInterval 1 (unit depends on device speed)

    0x07,        // bLength
    0x05,        // bDescriptorType (Endpoint)
    USB_DIR_IN | HCI_ISO_EP_IN,// bEndpointAddress (IN/D2H)
    USB_ENDPOINT_XFER_ISOC,// bmAttributes (Isochronous, No Sync, Data EP)
    0x11, 0x00,  // wMaxPacketSize 17
    0x01,        // bInterval 1 (unit depends on device speed)

    0x09,        // bLength
    0x04,        // bDescriptorType (Interface)
    0x01,        // bInterfaceNumber 1
    0x03,        // bAlternateSetting
    0x02,        // bNumEndpoints 2
    0xE0,        // bInterfaceClass
    0x01,        // bInterfaceSubClass
    0x01,        // bInterfaceProtocol
    0x00,        // iInterface (String Index)

    0x07,        // bLength
    0x05,        // bDescriptorType (Endpoint)
    USB_DIR_OUT | HCI_ISO_EP_OUT,// bEndpointAddress (OUT/H2D)
    USB_ENDPOINT_XFER_ISOC,// bmAttributes (Isochronous, No Sync, Data EP)
    0x19, 0x00,  // wMaxPacketSize 25
    0x01,        // bInterval 1 (unit depends on device speed)

    0x07,        // bLength
    0x05,        // bDescriptorType (Endpoint)
    USB_DIR_IN | HCI_ISO_EP_IN,// bEndpointAddress (IN/D2H)
    USB_ENDPOINT_XFER_ISOC,// bmAttributes (Isochronous, No Sync, Data EP)
    0x19, 0x00,  // wMaxPacketSize 25
    0x01,        // bInterval 1 (unit depends on device speed)

    0x09,        // bLength
    0x04,        // bDescriptorType (Interface)
    0x01,        // bInterfaceNumber 1
    0x04,        // bAlternateSetting
    0x02,        // bNumEndpoints 2
    0xE0,        // bInterfaceClass
    0x01,        // bInterfaceSubClass
    0x01,        // bInterfaceProtocol
    0x00,        // iInterface (String Index)

    0x07,        // bLength
    0x05,        // bDescriptorType (Endpoint)
    USB_DIR_OUT | HCI_ISO_EP_OUT,// bEndpointAddress (OUT/H2D)
    USB_ENDPOINT_XFER_ISOC,// bmAttributes (Isochronous, No Sync, Data EP)
    0x21, 0x00,  // wMaxPacketSize 33
    0x01,        // bInterval 1 (unit depends on device speed)

    0x07,        // bLength
    0x05,        // bDescriptorType (Endpoint)
    USB_DIR_IN | HCI_ISO_EP_IN,// bEndpointAddress (IN/D2H)
    USB_ENDPOINT_XFER_ISOC,// bmAttributes (Isochronous, No Sync, Data EP)
    0x21, 0x00,  // wMaxPacketSize 33
    0x01,        // bInterval 1 (unit depends on device speed)

    0x09,        // bLength
    0x04,        // bDescriptorType (Interface)
    0x01,        // bInterfaceNumber 1
    0x05,        // bAlternateSetting
    0x02,        // bNumEndpoints 2
    0xE0,        // bInterfaceClass
    0x01,        // bInterfaceSubClass
    0x01,        // bInterfaceProtocol
    0x00,        // iInterface (String Index)

    0x07,        // bLength
    0x05,        // bDescriptorType (Endpoint)
    USB_DIR_OUT | HCI_ISO_EP_OUT,// bEndpointAddress (OUT/H2D)
    USB_ENDPOINT_XFER_ISOC,// bmAttributes (Isochronous, No Sync, Data EP)
    0x31, 0x00,  // wMaxPacketSize 49
    0x01,        // bInterval 1 (unit depends on device speed)

    0x07,        // bLength
    0x05,        // bDescriptorType (Endpoint)
    USB_DIR_IN | HCI_ISO_EP_IN,// bEndpointAddress (IN/D2H)
    USB_ENDPOINT_XFER_ISOC,// bmAttributes (Isochronous, No Sync, Data EP)
    0x31, 0x00,  // wMaxPacketSize 49
    0x01,        // bInterval 1 (unit depends on device speed)

    // 177 bytes
};

u32 hci_register(const usb_dev usb_id)
{
    if (hci_hdl) {
        log_error("hci_hdl != NULL\n");
        return 0; ;//已经初始化过
    }
    hci_hdl = zalloc(sizeof(struct hci_info));
    assert_d(hci_hdl, "hci_hdl zalloc fail.\n");
    hci_hdl->buffer = malloc(256); //默认给最大64
    assert_d(hci_hdl->buffer, "hci_hdl->buffer malloc fail.\n");

    hci_hdl->intr_ep_in_buffer = usb_alloc_ep_dmabuffer(usb_id, USB_DIR_IN | HCI_INTR_EP_IN, MAXP_SIZE_HCI_INTR_IN);
    hci_hdl->bulk_ep_out_buffer = usb_alloc_ep_dmabuffer(usb_id, USB_DIR_OUT | HCI_BULK_EP_OUT, MAXP_SIZE_HCI_BULK_OUT);
    hci_hdl->bulk_ep_in_buffer = usb_alloc_ep_dmabuffer(usb_id, USB_DIR_IN | HCI_BULK_EP_IN, MAXP_SIZE_HCI_BULK_IN);
    hci_hdl->iso_ep_out_buffer = usb_alloc_ep_dmabuffer(usb_id, USB_DIR_OUT | HCI_ISO_EP_OUT, MAXP_SIZE_HCI_ISO_OUT);
    hci_hdl->iso_ep_in_buffer = usb_alloc_ep_dmabuffer(usb_id, USB_DIR_IN | HCI_ISO_EP_IN, MAXP_SIZE_HCI_ISO_IN);

    hci_hdl->status = HCI_STATUS_SUSPEND;
    return 0;
}

void hci_release(const usb_dev usb_id)
{
    if (hci_hdl == NULL) {
        log_error("hci_hdl == NULL\n");
        return;
    }
    if (hci_hdl->intr_ep_in_buffer) {
        usb_free_ep_dmabuffer(usb_id, hci_hdl->intr_ep_in_buffer);
        hci_hdl->intr_ep_in_buffer = NULL;
    }
    if (hci_hdl->bulk_ep_out_buffer) {
        usb_free_ep_dmabuffer(usb_id, hci_hdl->bulk_ep_out_buffer);
        hci_hdl->bulk_ep_out_buffer = NULL;
    }
    if (hci_hdl->bulk_ep_in_buffer) {
        usb_free_ep_dmabuffer(usb_id, hci_hdl->bulk_ep_in_buffer);
        hci_hdl->bulk_ep_in_buffer = NULL;
    }
    if (hci_hdl->iso_ep_out_buffer) {
        usb_free_ep_dmabuffer(usb_id, hci_hdl->iso_ep_out_buffer);
        hci_hdl->iso_ep_out_buffer = NULL;
    }
    if (hci_hdl->iso_ep_in_buffer) {
        usb_free_ep_dmabuffer(usb_id, hci_hdl->iso_ep_in_buffer);
        hci_hdl->iso_ep_in_buffer = NULL;
    }
    free(hci_hdl->buffer);
    free(hci_hdl);
    hci_hdl = NULL;

    return;
}

static int _hci_bulk_rx_cb(struct usb_device_t *usb_device, u32 ep)
{
    const usb_dev usb_id = usb_device2id(usb_device);
    u8 buf[MAXP_SIZE_HCI_BULK_OUT];
    u32 rx_len = usb_g_bulk_read(usb_id, ep, buf, MAXP_SIZE_HCI_BULK_OUT, 0);
    hci_rx_data(HCI_TYPE_ACL, buf, rx_len);
    return 0;
}
static void hci_bulk_rx_cb(struct usb_device_t *usb_device, u32 ep)
{
    int argv[4];
    argv[0] = (int)_hci_bulk_rx_cb;
    argv[1] = 2;
    argv[2] = (int)usb_device;
    argv[3] = ep;
    int ret = os_taskq_post_type("usb_hci_stack", Q_CALLBACK, 4, argv);
    if (ret) {
        log_error("hci_bulk_rx_cb taskq post err\n");
    }
    return;
}

static void hci_endpoint_init(struct usb_device_t *usb_device)
{
    ASSERT(hci_hdl, "hci not register");

    const usb_dev usb_id = usb_device2id(usb_device);

    //intr_ep_in
    usb_g_ep_config(usb_id, USB_DIR_IN | HCI_INTR_EP_IN, USB_ENDPOINT_XFER_INT, 0, hci_hdl->intr_ep_in_buffer, MAXP_SIZE_HCI_INTR_IN);
    //bulk_ep_out
    usb_g_ep_config(usb_id, USB_DIR_OUT | HCI_BULK_EP_OUT, USB_ENDPOINT_XFER_BULK, 1, hci_hdl->bulk_ep_out_buffer, MAXP_SIZE_HCI_BULK_OUT);
    //bulk_ep_in
    usb_g_ep_config(usb_id, USB_DIR_IN | HCI_BULK_EP_IN, USB_ENDPOINT_XFER_BULK, 0, hci_hdl->bulk_ep_in_buffer, MAXP_SIZE_HCI_BULK_IN);
    /* //iso_ep_out */
    /* usb_g_ep_config(usb_id, USB_DIR_OUT|HCI_ISO_EP_OUT, USB_ENDPOINT_XFER_ISOC, 1, hci_hdl->iso_ep_out_buffer, MAXP_SIZE_HCI_ISO_OUT); */
    /* //iso_ep_in */
    /* usb_g_ep_config(usb_id, USB_DIR_IN|HCI_ISO_EP_IN, USB_ENDPOINT_XFER_ISOC, 0, hci_hdl->iso_ep_in_buffer, MAXP_SIZE_HCI_ISO_IN); */


    usb_g_set_intr_hander(usb_id, USB_DIR_OUT | HCI_BULK_EP_OUT, hci_bulk_rx_cb);
    /* usb_g_set_intr_hander(usb_id, USB_DIR_OUT|HCI_ISO_EP_OUT, hci_iso_rx_cb); */
    /* usb_g_set_intr_hander(usb_id, USB_DIR_OUT|HCI_ISO_EP_OUT, hci_iso_tx_cb); */

    usb_enable_ep(usb_id, HCI_INTR_EP_IN);
    usb_enable_ep(usb_id, HCI_BULK_EP_OUT);
    usb_enable_ep(usb_id, HCI_BULK_EP_IN);
    /* usb_enable_ep(usb_id, HCI_ISO_EP_OUT); */
    /* usb_enable_ep(usb_id, HCI_ISO_EP_IN); */

    hci_hdl->status = HCI_STATUS_RESUME;
}

static void hci_reset(struct usb_device_t *usb_device, u32 itf)
{
    log_info("%s", __func__);
    const usb_dev usb_id = usb_device2id(usb_device);
    usb_disable_ep(usb_id, HCI_INTR_EP_IN);
    usb_disable_ep(usb_id, HCI_BULK_EP_OUT);
    usb_disable_ep(usb_id, HCI_BULK_EP_IN);
    usb_disable_ep(usb_id, HCI_ISO_EP_OUT);
    usb_disable_ep(usb_id, HCI_ISO_EP_IN);
    hci_endpoint_init(usb_device);
}

static u32 hci_control_itf_hander(struct usb_device_t *usb_device, struct usb_ctrlrequest *req)
{
    const usb_dev usb_id = usb_device2id(usb_device);
    u32 tx_len;
    u8 *tx_payload = usb_get_setup_buffer(usb_device);
    u32 bRequestType = req->bRequestType & USB_TYPE_MASK;
    switch (bRequestType) {
    case USB_TYPE_STANDARD:
        switch (req->bRequest) {
        /* case USB_REQ_GET_DESCRIPTOR: */
        /* case USB_REQ_SET_DESCRIPTOR: */
        /*     usb_set_setup_phase(usb_device, USB_EP0_STAGE_SETUP); */
        /*     break; */
        case USB_REQ_SET_INTERFACE:
            if (usb_device->bDeviceStates == USB_DEFAULT) {
                usb_set_setup_phase(usb_device, USB_EP0_SET_STALL);
            } else if (usb_device->bDeviceStates == USB_ADDRESS) {
                usb_set_setup_phase(usb_device, USB_EP0_SET_STALL);
            } else if (usb_device->bDeviceStates == USB_CONFIGURED) {
                usb_set_setup_phase(usb_device, USB_EP0_STAGE_SETUP);
            }
            break;
        case USB_REQ_GET_INTERFACE:
            if (req->wValue || (req->wLength != 1)) {
                usb_set_setup_phase(usb_device, USB_EP0_SET_STALL);
            } else if (usb_device->bDeviceStates == USB_DEFAULT) {
                usb_set_setup_phase(usb_device, USB_EP0_SET_STALL);
            } else if (usb_device->bDeviceStates == USB_ADDRESS) {
                usb_set_setup_phase(usb_device, USB_EP0_SET_STALL);
            } else if (usb_device->bDeviceStates == USB_CONFIGURED) {
                tx_len = 1;
                tx_payload[0] = 0x00;
                usb_set_data_payload(usb_device, req, tx_payload, tx_len);
            }
            break;
        case USB_REQ_GET_STATUS:
            if (usb_device->bDeviceStates == USB_DEFAULT) {
                usb_set_setup_phase(usb_device, USB_EP0_SET_STALL);
            } else if (usb_device->bDeviceStates == USB_ADDRESS) {
                usb_set_setup_phase(usb_device, USB_EP0_SET_STALL);
            } else {
                usb_set_setup_phase(usb_device, USB_EP0_SET_STALL);
            }
            break;
        }//bRequest @ USB_TYPE_STANDARD
        break;

    case USB_TYPE_CLASS:
        switch (req->bRequest) {
        }//bRequest @ USB_TYPE_CLASS
        break;
    }
    return 0;
}
static void hci_iso_rx_cb(struct usb_device_t *usb_device, u32 ep)
{
    const usb_dev usb_id = usb_device2id(usb_device);
    u8 alt = hci_hdl->iso_alt;
    if (alt == 0) {
        return;
    }
    u8 buf[MAXP_SIZE_HCI_ISO_OUT];
    u32 frame_len = hci_iso_maxp_table[alt];
    u32 rx_len = usb_g_iso_read(usb_id, HCI_ISO_EP_OUT, buf, frame_len, 0);
    if (rx_len != frame_len) {
        putchar('r');
        memset(buf, 0, frame_len);
        rx_len = frame_len;
    }
    hci_rx_data(HCI_TYPE_SCO, buf, rx_len);
}
static void hci_iso_tx_cb(struct usb_device_t *usb_device, u32 ep)
{
    const usb_dev usb_id = usb_device2id(usb_device);
    u8 alt = hci_hdl->iso_alt;
    if (alt == 0) {
        return;
    }
    u32 frame_len = hci_iso_maxp_table[alt];
    hci_tx_data(HCI_TYPE_SCO, NULL, frame_len);
    /* if (tx_len != frame_len) { */
    /*     putchar('t'); */
    /*     memset(buf, 0, frame_len); */
    /*     tx_len = frame_len; */
    /* } */
    /* usb_g_iso_write(usb_id, HCI_ISO_EP_IN, buf, tx_len); */
}
static void hci_open_iso_trans(struct usb_device_t *usb_device)
{
    const usb_dev usb_id = usb_device2id(usb_device);
    u8 alt = hci_hdl->iso_alt;
    u32 maxpsize = hci_iso_maxp_table[alt];

    usb_g_set_intr_hander(usb_id, USB_DIR_OUT | HCI_ISO_EP_OUT, hci_iso_rx_cb);
    usb_g_set_intr_hander(usb_id, USB_DIR_IN | HCI_ISO_EP_IN, hci_iso_tx_cb);
    usb_g_ep_config(usb_id, USB_DIR_OUT | HCI_ISO_EP_OUT, USB_ENDPOINT_XFER_ISOC, 1, hci_hdl->iso_ep_out_buffer, maxpsize);
    usb_g_ep_config(usb_id, USB_DIR_IN | HCI_ISO_EP_IN, USB_ENDPOINT_XFER_ISOC, 1, hci_hdl->iso_ep_in_buffer, maxpsize);
    usb_enable_ep(usb_id, HCI_ISO_EP_OUT);
    usb_enable_ep(usb_id, HCI_ISO_EP_IN);

    hci_rx_data(HCI_TYPE_OPEN_ISO, NULL, maxpsize);
    hci_iso_tx_cb(usb_device, HCI_ISO_EP_IN);
}
static void hci_close_iso_trans(struct usb_device_t *usb_device)
{
    const usb_dev usb_id = usb_device2id(usb_device);
    usb_clr_intr_rxe(usb_id, HCI_ISO_EP_OUT);
    usb_clr_intr_txe(usb_id, HCI_ISO_EP_IN);
    usb_g_set_intr_hander(usb_id, USB_DIR_OUT | HCI_ISO_EP_OUT, NULL);
    usb_g_set_intr_hander(usb_id, USB_DIR_IN | HCI_ISO_EP_IN, NULL);
    usb_disable_ep(usb_id, HCI_ISO_EP_OUT);
    usb_disable_ep(usb_id, HCI_ISO_EP_IN);

    hci_rx_data(HCI_TYPE_CLOSE_ISO, NULL, 0);
}
static u32 hci_stream_itf_hander(struct usb_device_t *usb_device, struct usb_ctrlrequest *req)
{
    const usb_dev usb_id = usb_device2id(usb_device);
    u32 tx_len;
    u8 *tx_payload = usb_get_setup_buffer(usb_device);
    u32 bRequestType = req->bRequestType & USB_TYPE_MASK;
    switch (bRequestType) {
    case USB_TYPE_STANDARD:
        switch (req->bRequest) {
        /* case USB_REQ_GET_DESCRIPTOR: */
        /* case USB_REQ_SET_DESCRIPTOR: */
        /*     usb_set_setup_phase(usb_device, USB_EP0_STAGE_SETUP); */
        /*     break; */
        case USB_REQ_SET_INTERFACE:
            if (usb_device->bDeviceStates == USB_DEFAULT) {
                usb_set_setup_phase(usb_device, USB_EP0_SET_STALL);
            } else if (usb_device->bDeviceStates == USB_ADDRESS) {
                usb_set_setup_phase(usb_device, USB_EP0_SET_STALL);
            } else if (usb_device->bDeviceStates == USB_CONFIGURED) {
                usb_set_setup_phase(usb_device, USB_EP0_STAGE_SETUP);
                if (req->wValue == 0) { //close iso_trans
                    hci_close_iso_trans(usb_device);
                } else {
                    hci_hdl->iso_alt = req->wValue;
                    hci_open_iso_trans(usb_device);
                }
            }
            break;
        case USB_REQ_GET_INTERFACE:
            if (req->wValue || (req->wLength != 1)) {
                usb_set_setup_phase(usb_device, USB_EP0_SET_STALL);
            } else if (usb_device->bDeviceStates == USB_DEFAULT) {
                usb_set_setup_phase(usb_device, USB_EP0_SET_STALL);
            } else if (usb_device->bDeviceStates == USB_ADDRESS) {
                usb_set_setup_phase(usb_device, USB_EP0_SET_STALL);
            } else if (usb_device->bDeviceStates == USB_CONFIGURED) {
                tx_len = 1;
                tx_payload[0] = 0x00;
                usb_set_data_payload(usb_device, req, tx_payload, tx_len);
            }
            break;
        case USB_REQ_GET_STATUS:
            if (usb_device->bDeviceStates == USB_DEFAULT) {
                usb_set_setup_phase(usb_device, USB_EP0_SET_STALL);
            } else if (usb_device->bDeviceStates == USB_ADDRESS) {
                usb_set_setup_phase(usb_device, USB_EP0_SET_STALL);
            } else {
                usb_set_setup_phase(usb_device, USB_EP0_SET_STALL);
            }
            break;
        }//bRequest @ USB_TYPE_STANDARD
        break;

    case USB_TYPE_CLASS:
        switch (req->bRequest) {
        }//bRequest @ USB_TYPE_CLASS
        break;
    }
    return 0;
}
static int _hci_control_output(u8 *buffer, u16 len)
{
    hci_rx_data(HCI_TYPE_CMD, buffer, len);
    return 0;
}
static u32 hci_control_output(struct usb_device_t *usb_device, struct usb_ctrlrequest *req)
{
    const usb_dev usb_id = usb_device2id(usb_device);
    u32 len = MIN(EP0_SETUP_LEN, usb_device->wDataLength);
    u8 *buffer = hci_hdl->buffer;
    u16 offset = hci_hdl->offset;
    usb_read_ep0(usb_id, &buffer[offset], len);

    hci_hdl->offset += len;
    usb_device->wDataLength -= len;

    if (usb_device->wDataLength) {
        return USB_EP0_STAGE_OUT;
    } else {
        int argv[4];
        argv[0] = (int)_hci_control_output;
        argv[1] = 2;
        argv[2] = (int)buffer;
        argv[3] = req->wLength;
        int ret = os_taskq_post_type("usb_hci_stack", Q_CALLBACK, 4, argv);
        if (ret) {
            log_error("hci_control_output taskq post err\n");
        }
        return USB_EP0_STAGE_SETUP;
    }
}
u32 hci_control(struct usb_device_t *usb_device, struct usb_ctrlrequest *req)
{
    u32 ret = 0;
    if (req->bRequestType & 0x80) {
    } else {
        hci_hdl->offset = 0;
        usb_device->wDataLength = req->wLength;
        usb_set_setup_recv(usb_device, hci_control_output);
        ret = 1;
    }
    return ret;
}
u32 hci_setup_device_hook(struct usb_device_t *usb_device, struct usb_ctrlrequest *req)
{
    u32 bmRequestType = req->bRequestType;

    /* Handle Host-to-Device Class requests — these carry HCI Commands
     * per Bluetooth HCI USB Transport Layer spec (bmRequestType=0x20) */
    if ((bmRequestType & USB_DIR_IN) == 0 &&
        (bmRequestType & USB_TYPE_MASK) == USB_TYPE_CLASS) {
        return hci_control(usb_device, req);
    }

    /* Handle GET_DESCRIPTOR(DEVICE): provide Bluetooth device descriptor,
     * preventing the framework from forcing composite device class (0xEF)
     * which confuses some Bluetooth hosts */
    if (req->bRequest == USB_REQ_GET_DESCRIPTOR &&
        HIBYTE(req->wValue) == USB_DT_DEVICE) {
        u8 *tx_payload = usb_get_setup_buffer(usb_device);
        get_device_descriptor(tx_payload);
        tx_payload[4] = 0xE0; // bDeviceClass: Wireless Controller
        tx_payload[5] = 0x01; // bDeviceSubClass: RF Controller
        tx_payload[6] = 0x01; // bDeviceProtocol: Bluetooth
        usb_set_data_payload(usb_device, req, tx_payload, tx_payload[0]);
        return 1;
    }

    return 0;
}

u32 hci_desc_config(const usb_dev usb_id, u8 *ptr, u32 *cur_itf_num)
{
    log_info("hci interface num:%d\n", *cur_itf_num);
    memcpy(ptr, sHIDDescriptor, sizeof(sHIDDescriptor));
    if (usb_set_interface_hander(usb_id, *cur_itf_num, hci_control_itf_hander) != *cur_itf_num) {
        ASSERT(0, "hci set interface_hander fail");
    }
    if (usb_set_reset_hander(usb_id, *cur_itf_num, hci_reset) != *cur_itf_num) {
        ASSERT(0, "hci set interface_reset_hander fail");
    }
    (*cur_itf_num) ++;
    if (usb_set_interface_hander(usb_id, *cur_itf_num, hci_stream_itf_hander) != *cur_itf_num) {
        ASSERT(0, "hci set interface_hander fail");
    }
    (*cur_itf_num) ++;

    return sizeof(sHIDDescriptor) ;
}

#include "init.h"
static void usb_hci_task(void *p)
{
    int ret;
    int msg[16];
    while (1) {
        ret = os_taskq_pend("taskq", msg, ARRAY_SIZE(msg));
        if (ret != OS_TASKQ) {
            continue;
        }
        if (msg[0] != Q_MSG) {
            continue;
        }
        switch (msg[1]) {
        default:
            break;
        }
    }
}
static int usb_hci_stack_init(void)
{
    r_printf("%s()", __func__);
    int err = task_create(usb_hci_task, NULL, "usb_hci_stack");
    if (err != OS_NO_ERR) {
        r_printf("usb_hci task creat fail %x\n", err);
    }
    return 0;
}
late_initcall(usb_hci_stack_init);

struct hci_acl_data_packet {
    u16 handle : 12;
    u16 pb_flag: 2;
    u16 bc_flag: 2;
    u16 total_len;
    u8  data[0];
} _GNU_PACKED_;


static  __attribute__((always_inline)) u8 *split_acl_from_usb_hci(const u8 *buf, int rx_len)
{
    static DEFINE_SPINLOCK(split_acl_from_usb_hci_lock);
    static int acl_offset, acl_size;
    static u8 *temp_buf;

    spin_lock(&split_acl_from_usb_hci_lock);

    if (acl_size == 0) {

        struct hci_acl_data_packet *acl_head = (struct hci_acl_data_packet *)buf;
        acl_size = acl_head->total_len + 4;
        acl_offset = 0;
        if (temp_buf) {
            ASSERT(0, "buf exist!!");
        }
        temp_buf = malloc(acl_size);
        if (!temp_buf) {
            printf("no acl buf");
            ASSERT(0);
        }
    }
    /* printf("acl::%d,%d",acl_size,acl_offset); */

    memcpy(&temp_buf[acl_offset], buf, rx_len);
    acl_size -= rx_len;
    acl_offset += rx_len;
    if (acl_size == 0) {
        hci_usb_packet_handler(HCI_ACL_DATA_PACKET, temp_buf, acl_offset);
        free(temp_buf);
        temp_buf = NULL;
    } else if (acl_size < 0) {
        printf("maybe usb lost packet");
        ASSERT(0);
    }

    spin_unlock(&split_acl_from_usb_hci_lock);
    return NULL;
}

static u32 hci_iso_usb_handle(u32 usb_id, const u8 *data, int len)
{
    static u8 frame_times = 0;
    u32 data_len = hci_usb_ring_buffer_get_count(hci_usb_ring_get_out_buffer());
    u32 read_len = (frame_times == 0) ? (len - (sizeof(HCI_USB_ISOC_HEADER) - 1)) : len;
    u8 packet[MAXP_SIZE_HCI_ISO_IN];
    int ret = 0;

    if (data_len >= read_len) {
        if (frame_times == 0) {
            HCI_USB_ISOC_HEADER *header_packet = (HCI_USB_ISOC_HEADER *)packet;
            header_packet->handle = hci_usb_get_iso_handle();
            header_packet->len = len * 3 - (sizeof(HCI_USB_ISOC_HEADER) - 1);
            hci_usb_ring_buffer_read(hci_usb_ring_get_out_buffer(), header_packet->data, read_len);
        } else {
            hci_usb_ring_buffer_read(hci_usb_ring_get_out_buffer(), packet, read_len);
        }

        frame_times++;
        if (frame_times >= 3) {
            frame_times = 0;
        }

    } else {
        /* putchar('G'); */
        memset(packet, 0, len);
        /* log_error("Not enough data in SCO buffer"); */
    }
    ret = usb_g_iso_write(usb_id, HCI_ISO_EP_IN, packet, len);
    return ret;
}

u32 hci_rx_data(enum hci_data_type type, u8 *data, u32 len)
{
    switch (type) {
    case HCI_TYPE_SCO:
        uint32_t written = hci_usb_ring_buffer_write(hci_usb_ring_get_in_buffer(), data, len);
        if (written != len) {
            log_error("SCO in buffer overflow! Written: %d, Expected: %d", written, len);
            return -1;
        }

        hci_usb_iso_thread_resume();
        break;

    case HCI_TYPE_OPEN_ISO:
        hci_usb_packet_handler(HCI_OPEN_SCO_DATA_PACKET, data, len);
        break;

    case HCI_TYPE_CLOSE_ISO:
        hci_usb_packet_handler(HCI_CLOSE_SCO_DATA_PACKET, data, len);
        break;

    case HCI_TYPE_CMD:
        hci_usb_packet_handler(HCI_COMMAND_DATA_PACKET, data, len);
        break;

    case HCI_TYPE_ACL:
        split_acl_from_usb_hci(data, len);
        break;

    default:
        break;
    }

    return 0;
}

u32 hci_tx_data(enum hci_data_type type, u8 *data, u32 len)
{
    if ((hci_hdl == NULL) || (hci_hdl->status == HCI_STATUS_SUSPEND)) {
        return 0;
    }
    u32 ret = 0;
    u32 usb_id = 0;

    switch (type) {
    case HCI_TYPE_EVENT: // usb_intr_trans
        ret = usb_g_intr_write(usb_id, HCI_INTR_EP_IN, data, len);
        break;

    case HCI_TYPE_ACL: // usb_bulk_trans
        ret = usb_g_bulk_write(usb_id, HCI_BULK_EP_IN, data, len);
        break;

    case HCI_TYPE_SCO: // usb_iso_trans 从蓝牙的iso缓存读取数据x{
        ret = hci_iso_usb_handle(usb_id, data, len);
        break;

    default:
        ret = -1;
        log_error("hci_data_type error type:%d, func:%s, line:%d\n", type, __func__, __LINE__);
        break;
    }

    return ret;
}

static void hci_class_register(usb_dev usb_id)
{
    hci_register(usb_id);
}
USB_CLASS_REGISTER(hci_desc_config, hci_class_register, hci_release, TCFG_USB_HCI_INDEX, HCI_CLASS, 0);

#endif


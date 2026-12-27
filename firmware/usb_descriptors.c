// USB descriptors: a single boot-protocol keyboard.
#include "pico/unique_id.h"
#include "tusb.h"
#include "unit.h"  // generated per unit by CMakeLists.txt
#include "utf8.h"

#ifndef USB_PRODUCT_NAME
#define USB_PRODUCT_NAME "0b-board"
#endif
#define USB_MANUFACTURER "0b-board"

// TinyUSB's test vendor ID
#define USB_VID 0xCafe
#define USB_PID 0x0b0b

static const tusb_desc_device_t desc_device = {
    .bLength            = sizeof(tusb_desc_device_t),
    .bDescriptorType    = TUSB_DESC_DEVICE,
    .bcdUSB             = 0x0200,
    .bDeviceClass       = 0x00,
    .bDeviceSubClass    = 0x00,
    .bDeviceProtocol    = 0x00,
    .bMaxPacketSize0    = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor           = USB_VID,
    .idProduct          = USB_PID,
    .bcdDevice          = 0x0100,
    .iManufacturer      = 1,
    .iProduct           = 2,
    .iSerialNumber      = 3,
    .bNumConfigurations = 1,
};

const uint8_t *tud_descriptor_device_cb(void) {
    return (const uint8_t *)&desc_device;
}

static const uint8_t desc_hid_report[] = { TUD_HID_REPORT_DESC_KEYBOARD() };

const uint8_t *tud_hid_descriptor_report_cb(uint8_t instance) {
    (void)instance;
    return desc_hid_report;
}

#define EPNUM_KEYBOARD   0x81
#define CONFIG_TOTAL_LEN (TUD_CONFIG_DESC_LEN + TUD_HID_DESC_LEN)

static const uint8_t desc_configuration[] = {
    TUD_CONFIG_DESCRIPTOR(1, 1, 0, CONFIG_TOTAL_LEN, TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP, 100),
    TUD_HID_DESCRIPTOR(0, 0, HID_ITF_PROTOCOL_KEYBOARD, sizeof(desc_hid_report),
                       EPNUM_KEYBOARD, CFG_TUD_HID_EP_BUFSIZE, 10),
};

const uint8_t *tud_descriptor_configuration_cb(uint8_t index) {
    (void)index;
    return desc_configuration;
}

// String descriptors: 0 language, 1 manufacturer, 2 product, 3 serial
const uint16_t *tud_descriptor_string_cb(uint8_t index, uint16_t langid) {
    (void)langid;
    static uint16_t desc_str[33];
    char serial[2 * PICO_UNIQUE_BOARD_ID_SIZE_BYTES + 1];
    const char *str;

    switch (index) {
        case 0:
            desc_str[1] = 0x0409;  // English (US)
            desc_str[0] = (TUSB_DESC_STRING << 8) | 4;
            return desc_str;
        case 1: str = USB_MANUFACTURER; break;
        case 2: str = USB_PRODUCT_NAME; break;
        case 3:
            pico_get_unique_board_id_string(serial, sizeof serial);
            str = serial;
            break;
        default: return NULL;
    }

    size_t n = 0;
    while (*str && n < 32) {
        uint32_t c = utf8_next(&str);
        desc_str[1 + n++] = c <= 0xFFFF ? (uint16_t)c : '?';
    }
    desc_str[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2 * n + 2));
    return desc_str;
}

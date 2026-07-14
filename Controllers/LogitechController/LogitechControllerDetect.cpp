/*---------------------------------------------------------*\
| LogitechControllerDetect.cpp                              |
|                                                           |
|   Detector for Logitech devices                           |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <set>
#include <thread>
#include <hidapi.h>
#include "DetectionManager.h"
#include "LogManager.h"
#include "LogitechProtocolCommon.h"
#include "LogitechG203LController.h"
#include "LogitechG213Controller.h"
#include "LogitechG560Controller.h"
#include "LogitechG600Controller.h"
#include "LogitechG933Controller.h"
#include "LogitechG810Controller.h"
#include "LogitechGProKeyboardController.h"
#include "LogitechG910Controller.h"
#include "LogitechG815Controller.h"
#include "LogitechG915Controller.h"
#include "LogitechGLightsyncController.h"
#include "LogitechLightspeedController.h"
#include "LogitechX56Controller.h"
#include "RGBController_LogitechG203L.h"
#include "RGBController_LogitechG213.h"
#include "RGBController_LogitechG560.h"
#include "RGBController_LogitechG600.h"
#include "RGBController_LogitechG933.h"
#include "RGBController_LogitechG810.h"
#include "RGBController_LogitechGProKeyboard.h"
#include "RGBController_LogitechG910.h"
#include "RGBController_LogitechG815.h"
#include "RGBController_LogitechG915.h"
#include "RGBController_LogitechGLightsync.h"
#include "RGBController_LogitechGLightsync1zone.h"
#include "RGBController_LogitechLightspeed.h"
#include "RGBController_LogitechGPowerPlay.h" // Linux-only
#include "RGBController_LogitechX56.h"
#include "LogitechHIDPP20Controller.h"
#include "RGBController_LogitechHIDPP20.h"
#include "StringUtils.h"

using namespace std::chrono_literals;

/*---------------------------------------------------------*\
| Logitech vendor ID                                        |
\*---------------------------------------------------------*/
#define LOGITECH_VID                                0x046D
#define LOGITECH_LIGHTSPEED_DETECT_MAX_RETRY        10

/*---------------------------------------------------------*\
| Keyboard product IDs                                      |
\*---------------------------------------------------------*/
#define LOGITECH_G213_PID                           0xC336
#define LOGITECH_G512_PID                           0xC342
#define LOGITECH_G512_RGB_PID                       0xC33C
#define LOGITECH_G610_1_PID                         0xC333
#define LOGITECH_G610_2_PID                         0xC338
#define LOGITECH_G810_1_PID                         0xC331
#define LOGITECH_G810_2_PID                         0xC337
#define LOGITECH_G813_PID                           0xC232
#define LOGITECH_G815_PID                           0xC33F
#define LOGITECH_G915_WIRED_PID                     0xC33E
#define LOGITECH_G915_RECEIVER_PID                  0xC541
#define LOGITECH_G915_RECEIVER_2_PID                0xC547
#define LOGITECH_G915TKL_WIRED_PID                  0xC343
#define LOGITECH_G915TKL_RECEIVER_PID               0xC545
#define LOGITECH_G910_ORION_SPARK_PID               0xC32B
#define LOGITECH_G910_PID                           0xC335
#define LOGITECH_GPRO_KEYBOARD_1_PID                0xC339

/*---------------------------------------------------------*\
| Mouse product IDs                                         |
\*---------------------------------------------------------*/
#define LOGITECH_G203_PID                           0xC084
#define LOGITECH_G203_LIGHTSYNC_PID                 0xC092
#define LOGITECH_G203_LIGHTSYNC_PID_2               0xC09D
#define LOGITECH_G303_PID                           0xC080
#define LOGITECH_G403_PID                           0xC083
#define LOGITECH_G403_HERO_PID                      0xC08F
#define LOGITECH_G403_LIGHTSPEED_PID                0xC082
#define LOGITECH_G502_PROTEUS_SPECTRUM_PID          0xC332
#define LOGITECH_G502_HERO_PID                      0xC08B
#define LOGITECH_G502_LIGHTSPEED_PID                0xC08D
#define LOGITECH_G502_X_PLUS_PID                    0xC095
#define LOGITECH_G515_LS_TKL_PID                    0xC355
#define LOGITECH_G522_LIGHTSPEED_USB_PID            0x0B19
#define LOGITECH_G522_LIGHTSPEED_DONGLE_PID         0x0B18
#define LOGITECH_G600_PID                           0xC24A
#define LOGITECH_G703_LIGHTSPEED_PID                0xC087
#define LOGITECH_G703_HERO_LIGHTSPEED_PID           0xC090
#define LOGITECH_G900_LIGHTSPEED_PID                0xC081
#define LOGITECH_G903_LIGHTSPEED_PID                0xC086
#define LOGITECH_G903_LIGHTSPEED_HERO_PID           0xC091
#define LOGITECH_G_PRO_PID                          0xC085
#define LOGITECH_G_PRO_HERO_PID                     0xC08C
#define LOGITECH_G_PRO_WIRELESS_PID                 0xC088

/*---------------------------------------------------------*\
| Mousemat product IDs                                      |
\*---------------------------------------------------------*/
#define LOGITECH_G_LIGHTSPEED_POWERPLAY_PID         0xC53A

/*---------------------------------------------------------*\
| Speaker product IDs                                       |
\*---------------------------------------------------------*/
#define LOGITECH_G560_PID                           0x0A78

/*---------------------------------------------------------*\
| Headset product IDs                                       |
\*---------------------------------------------------------*/
#define LOGITECH_G633_PID                           0x0A5C
#define LOGITECH_G635_PID                           0x0A89
#define LOGITECH_G733_PID                           0x0AB5
#define LOGITECH_G733_2_PID                         0x0AFE
#define LOGITECH_G733_3_PID                         0x0B1F
#define LOGITECH_G933_PID                           0x0A5B
#define LOGITECH_G935_PID                           0x0A87

/*---------------------------------------------------------*\
| Unifying Device IDs (Including Lightspeed receivers)      |
|   NB: Not used but preserved for debugging                |
\*---------------------------------------------------------*/
#define LOGITECH_G_UNIFYING_RECEIVER_1_PID          0xC52B
#define LOGITECH_G_NANO_RECEIVER_PID                0xC52F
#define LOGITECH_G_G700_RECEIVER_PID                0xC531
#define LOGITECH_G_UNIFYING_RECEIVER_2_PID          0xC532
#define LOGITECH_G_G602_RECEIVER_PID                0xC537

#define LOGITECH_G_LIGHTSPEED_RECEIVER_PID          0xC539
#define LOGITECH_G403_LIGHTSPEED_VIRTUAL_PID        0x405D
#define LOGITECH_G502_LIGHTSPEED_VIRTUAL_PID        0x407F
#define LOGITECH_G703_LIGHTSPEED_VIRTUAL_PID        0x4070
#define LOGITECH_G703_HERO_LIGHTSPEED_VIRTUAL_PID   0x4086
#define LOGITECH_G900_LIGHTSPEED_VIRTUAL_PID        0x4053
#define LOGITECH_G903_LIGHTSPEED_VIRTUAL_PID        0x4067
#define LOGITECH_G903_LIGHTSPEED_VIRTUAL_HERO_PID   0x4087
#define LOGITECH_G_PRO_WIRELESS_VIRTUAL_PID         0x4079
#define LOGITECH_POWERPLAY_MAT_VIRTUAL_PID          0x405F
#define LOGITECH_G502_X_PLUS_LIGHTSPEED_VIRTUAL_PID 0x4099
#define LOGITECH_G515_LS_TKL_LIGHTSPEED_VIRTUAL_PID 0x40B4

/*---------------------------------------------------------*\
| Joystick product IDs                                      |
\*---------------------------------------------------------*/
#define LOGITECH_X56_VID                            0x0738
#define LOGITECH_X56_JOYSTICK_PID                   0x2221
#define LOGITECH_X56_THROTTLE_PID                   0xA221

/*---------------------------------------------------------*\
| Logitech Keyboards                                        |
\*---------------------------------------------------------*/
DetectedControllers DetectLogitechKeyboardG213(hid_device_info* info, const std::string& name)
{
    DetectedControllers detected_controllers;
    hid_device*         dev;

    dev = hid_open_path(info->path);

    if(dev)
    {
        LogitechG213Controller*     controller     = new LogitechG213Controller(dev, info->path, name);
        RGBController_LogitechG213* rgb_controller = new RGBController_LogitechG213(controller);

        detected_controllers.push_back(rgb_controller);
    }

    return(detected_controllers);
}

DetectedControllers DetectLogitechKeyboardG810(hid_device_info* info, const std::string& name)
{
    /*-----------------------------------------------------*\
    | Logitech keyboards use two different usages, one for  |
    | 20-byte packets and one for 64-byte packets.  Usage   |
    | 0x0602 for 20 byte, usage 0x0604 for 64 byte, both    |
    | are on usage page 0xFF43                              |
    \*-----------------------------------------------------*/
    DetectedControllers detected_controllers;

    hid_device* dev_usage_0x0602 = nullptr;
    hid_device* dev_usage_0x0604 = nullptr;
    hid_device_info* info_temp = info;

    while(info_temp)
    {
        if(info_temp->vendor_id        == info->vendor_id           // constant LOGITECH_VID
        && info_temp->product_id       == info->product_id          // NON-constant
        && info_temp->interface_number == info->interface_number    // constant 1
        && info_temp->usage_page       == info->usage_page)         // constant 0xFF43
        {
            if(info_temp->usage == 0x0602)
            {
                dev_usage_0x0602 = hid_open_path(info_temp->path);
            }
            else if(info_temp->usage == 0x0604)
            {
                dev_usage_0x0604 = hid_open_path(info_temp->path);
            }
        }
        if(dev_usage_0x0602 && dev_usage_0x0604)
        {
            break;
        }
        info_temp = info_temp->next;
    }
    if(dev_usage_0x0602 && dev_usage_0x0604)
    {
        LogitechG810Controller*     controller     = new LogitechG810Controller(dev_usage_0x0602, dev_usage_0x0604, info->path, name);
        RGBController_LogitechG810* rgb_controller = new RGBController_LogitechG810(controller);

        detected_controllers.push_back(rgb_controller);
    }
    else
    {
        // Not all of them could be opened, do some cleanup
        hid_close(dev_usage_0x0602);
        hid_close(dev_usage_0x0604);
    }

    return(detected_controllers);
}

DetectedControllers DetectLogitechKeyboardG910(hid_device_info* info, const std::string& name)
{
    /*-----------------------------------------------------*\
    | Logitech keyboards use two different usages, one for  |
    | 20-byte packets and one for 64-byte packets.  Usage   |
    | 0x0602 for 20 byte, usage 0x0604 for 64 byte, both    |
    | are on usage page 0xFF43                              |
    \*-----------------------------------------------------*/
    DetectedControllers detected_controllers;

    hid_device* dev_usage_0x0602 = nullptr;
    hid_device* dev_usage_0x0604 = nullptr;
    hid_device_info* info_temp = info;

    while(info_temp)
    {
        if(info_temp->vendor_id        == info->vendor_id           // constant LOGITECH_VID
        && info_temp->product_id       == info->product_id          // NON-constant
        && info_temp->interface_number == info->interface_number    // constant 1
        && info_temp->usage_page       == info->usage_page)         // constant 0xFF43
        {
            if(info_temp->usage == 0x0602)
            {
                dev_usage_0x0602 = hid_open_path(info_temp->path);
            }
            else if(info_temp->usage == 0x0604)
            {
                dev_usage_0x0604 = hid_open_path(info_temp->path);
            }
        }
        if(dev_usage_0x0602 && dev_usage_0x0604)
        {
            break;
        }
        info_temp = info_temp->next;
    }
    if(dev_usage_0x0602 && dev_usage_0x0604)
    {
        LogitechG910Controller*     controller     = new LogitechG910Controller(dev_usage_0x0602, dev_usage_0x0604, info->path, name);
        RGBController_LogitechG910* rgb_controller = new RGBController_LogitechG910(controller);

        detected_controllers.push_back(rgb_controller);
    }
    else
    {
        // Not all of them could be opened, do some cleanup
        hid_close(dev_usage_0x0602);
        hid_close(dev_usage_0x0604);
    }

    return(detected_controllers);
}

DetectedControllers DetectLogitechKeyboardG815(hid_device_info* info, const std::string& name)
{
    /*-----------------------------------------------------*\
    | Logitech keyboards use two different usages, one for  |
    | 20-byte packets and one for 64-byte packets.  Usage   |
    | 0x0602 for 20 byte, usage 0x0604 for 64 byte, both    |
    | are on usage page 0xFF43                              |
    \*-----------------------------------------------------*/
    DetectedControllers detected_controllers;

    hid_device* dev_usage_0x0602 = nullptr;
    hid_device* dev_usage_0x0604 = nullptr;
    hid_device_info* info_temp = info;

    while(info_temp)
    {
        if(info_temp->vendor_id        == info->vendor_id           // constant LOGITECH_VID
        && info_temp->product_id       == info->product_id          // NON-constant
        && info_temp->interface_number == info->interface_number    // constant 1
        && info_temp->usage_page       == info->usage_page)         // constant 0xFF43
        {
            if(info_temp->usage == 0x0602)
            {
               dev_usage_0x0602 = hid_open_path(info_temp->path);
            }
            else if(info_temp->usage == 0x0604)
            {
                dev_usage_0x0604 = hid_open_path(info_temp->path);
            }
        }
        if(dev_usage_0x0602 && dev_usage_0x0604)
        {
            break;
        }
        info_temp = info_temp->next;
    }
    if(dev_usage_0x0602 && dev_usage_0x0604)
    {
        LogitechG815Controller*     controller     = new LogitechG815Controller(dev_usage_0x0602, dev_usage_0x0604, name);
        RGBController_LogitechG815* rgb_controller = new RGBController_LogitechG815(controller);

        detected_controllers.push_back(rgb_controller);
    }
    else
    {
        /*-------------------------------------------------*\
        | Not all of them could be opened, do some cleanup  |
        \*-------------------------------------------------*/
        if(dev_usage_0x0602)
        {
            hid_close(dev_usage_0x0602);
        }
        if(dev_usage_0x0604)
        {
            hid_close(dev_usage_0x0604);
        }
    }

    return(detected_controllers);
}

DetectedControllers DetectLogitechKeyboardG915(hid_device_info* info, const std::string& name)
{
    DetectedControllers detected_controllers;
    hid_device*         dev;
    bool                is_tkl = info->product_id == LOGITECH_G915TKL_RECEIVER_PID;

    dev = hid_open_path(info->path);

    if(dev)
    {
        LogitechG915Controller*     controller     = new LogitechG915Controller(dev, false, name);
        RGBController_LogitechG915* rgb_controller = new RGBController_LogitechG915(controller, is_tkl);

        detected_controllers.push_back(rgb_controller);
    }

    return(detected_controllers);
}

static bool ProbeG915ReceiverName(hid_device* dev, std::string& out_name)
{
    /*---------------------------------------------------------*\n    | HID++ short message name probe.                           |
    | Request:  10 01 03 0E 00 00 00  (get name length)         |
    | Request:  10 01 03 1E 00 00 00  (get name string)         |
    | Response: 11 01 03 1E <name bytes...>                     |
    | Verified against G915 TKL (PID 0xC547) which returns      |
    | "G915 TKL LIGHTSP" (truncated, full: G915 TKL LIGHTSPEED) |
    \*---------------------------------------------------------*/
    const unsigned char req_len[7]  = { 0x10, 0x01, 0x03, 0x0E, 0x00, 0x00, 0x00 };
    const unsigned char req_name[7] = { 0x10, 0x01, 0x03, 0x1E, 0x00, 0x00, 0x00 };
    unsigned char resp[64] = { 0 };

    hid_write(dev, req_len, sizeof(req_len));
    hid_read_timeout(dev, resp, sizeof(resp), 100);

    hid_write(dev, req_name, sizeof(req_name));
    for(int attempt = 0; attempt < 3; attempt++)
    {
        int rd = hid_read_timeout(dev, resp, sizeof(resp), 200);
        if(rd < 8)
        {
            continue;
        }
        if(resp[0] == 0x11 && resp[1] == 0x01 && resp[2] == 0x03 && resp[3] == 0x1E)
        {
            std::string name_str;
            for(int i = 4; i < rd; i++)
            {
                if(resp[i] == 0x00)
                {
                    break;
                }
                name_str.push_back(static_cast<char>(resp[i]));
            }
            out_name = name_str;
            return true;
        }
    }
    return false;
}

DetectedControllers DetectLogitechKeyboardG915Receiver2(hid_device_info* info, const std::string& name)
{
    /*---------------------------------------------------------*\
    | PID 0xC547 is shared by multiple Logitech keyboards.      |
    | Use a HID++ name probe to identify the exact device and   |
    | route to the correct controller.                          |
    |                                                           |
    | Known devices behind this PID:                            |
    |   "G915 TKL LIGHTSP..." -> G915 TKL (is_tkl = true)       |
    |   "G915 LIGHTSP..."     -> G915 full-size (is_tkl = false)|
    |   "G515..."             -> G515 (not handled here)        |
    \*---------------------------------------------------------*/
    DetectedControllers detected_controllers;
    hid_device*         dev;

    dev = hid_open_path(info->path);
    if(dev)
    {
        std::string probed_name;
        bool ok = ProbeG915ReceiverName(dev, probed_name);

        if(ok)
        {
            /*-------------------------------------------------*\
            | Route based on probed name. Check for TKL before  |
            | full G915 since both contain "G915".              |
            \*-------------------------------------------------*/
            if(probed_name.find("G915 TKL") != std::string::npos)
            {
                LogitechG915Controller*     controller     = new LogitechG915Controller(dev, false, name);
                RGBController_LogitechG915* rgb_controller = new RGBController_LogitechG915(controller, true);

                detected_controllers.push_back(rgb_controller);
            }
            else if(probed_name.find("G915") != std::string::npos)
            {
                LogitechG915Controller*     controller     = new LogitechG915Controller(dev, false, name);
                RGBController_LogitechG915* rgb_controller = new RGBController_LogitechG915(controller, false);

                detected_controllers.push_back(rgb_controller);
            }
            else
            {
                /*---------------------------------------------*\
                | Unknown device (e.g. G515 or future hardware).|
                | Close and leave it for another detector to    |
                | claim.                                        |
                \*---------------------------------------------*/
                LOG_DEBUG("[LogitechControllerDetect] 0xC547 unrecognised device name \"%s\", skipping", probed_name.c_str());
                hid_close(dev);
            }
        }
        else
        {
            LOG_DEBUG("[LogitechControllerDetect] 0xC547 name probe failed, skipping device");
            hid_close(dev);
        }

    LOG_DEBUG("[LogitechControllerDetect] 0xC547 probe returned name=\"%s\"", probed_name.c_str());
    }

    return(detected_controllers);
}

DetectedControllers DetectLogitechKeyboardG915Wired(hid_device_info* info, const std::string& name)
{
    DetectedControllers detected_controllers;
    hid_device*         dev;
    bool                is_tkl = info->product_id == LOGITECH_G915TKL_WIRED_PID;

    dev = hid_open_path(info->path);

    if(dev)
    {
        LogitechG915Controller*     controller     = new LogitechG915Controller(dev, true, name);
        RGBController_LogitechG915* rgb_controller = new RGBController_LogitechG915(controller, is_tkl);

        detected_controllers.push_back(rgb_controller);
    }

    return(detected_controllers);
}

DetectedControllers DetectLogitechKeyboardGPro(hid_device_info* info, const std::string& name)
{
    /*-----------------------------------------------------*\
    | Logitech keyboards use two different usages, one for  |
    | 20-byte packets and one for 64-byte packets.  Usage   |
    | 0x0602 for 20 byte, usage 0x0604 for 64 byte, both    |
    | are on usage page 0xFF43                              |
    \*-----------------------------------------------------*/
    DetectedControllers detected_controllers;

    hid_device* dev_usage_0x0602 = nullptr;
    hid_device* dev_usage_0x0604 = nullptr;
    hid_device_info* info_temp = info;

    while(info_temp)
    {
        if(info_temp->vendor_id        == info->vendor_id           // constant LOGITECH_VID
        && info_temp->product_id       == info->product_id          // NON-constant
        && info_temp->interface_number == info->interface_number    // constant 1
        && info_temp->usage_page       == info->usage_page)         // constant 0xFF43
        {
            if(info_temp->usage == 0x0602)
            {
                dev_usage_0x0602 = hid_open_path(info_temp->path);
            }
            else if(info_temp->usage == 0x0604)
            {
                dev_usage_0x0604 = hid_open_path(info_temp->path);
            }
        }
        if(dev_usage_0x0602 && dev_usage_0x0604)
        {
            break;
        }
        info_temp = info_temp->next;
    }
    if(dev_usage_0x0602 && dev_usage_0x0604)
    {
        LogitechGProKeyboardController*     controller     = new LogitechGProKeyboardController(dev_usage_0x0602, dev_usage_0x0604, name);
        RGBController_LogitechGProKeyboard* rgb_controller = new RGBController_LogitechGProKeyboard(controller);

        detected_controllers.push_back(rgb_controller);
    }
    else
    {
        // Not all of them could be opened, do some cleanup
        hid_close(dev_usage_0x0602);
        hid_close(dev_usage_0x0604);
    }

    return(detected_controllers);
}

/*---------------------------------------------------------*\
| Logitech Mice                                             |
\*---------------------------------------------------------*/
DetectedControllers addLogitechLightsyncMouse1zone(hid_device_info* info, const std::string& name, unsigned char hid_dev_index, unsigned char hid_feature_index, unsigned char hid_fctn_ase_id)
{
    DetectedControllers detected_controllers;

    hid_device* dev_usage_1 = nullptr;
    hid_device* dev_usage_2 = nullptr;
    hid_device_info* info_temp = info;

    while(info_temp)
    {
        if(info_temp->vendor_id        == info->vendor_id           // constant LOGITECH_VID
        && info_temp->product_id       == info->product_id          // NON-constant
        && info_temp->interface_number == info->interface_number    // constant 1
        && info_temp->usage_page       == info->usage_page)         // constant 0x00FF
        {
            if (info_temp->usage == 1)
            {
                dev_usage_1 = hid_open_path(info_temp->path);
            }
            else if (info_temp->usage == 2)
            {
                dev_usage_2 = hid_open_path(info_temp->path);
            }
        }
        if (dev_usage_1 && dev_usage_2)
        {
            break;
        }
        info_temp = info_temp->next;
    }
    if(dev_usage_1 && dev_usage_2)
    {
        LogitechGLightsyncController*          controller     = new LogitechGLightsyncController(dev_usage_1, dev_usage_2, info->path, hid_dev_index, hid_feature_index, hid_fctn_ase_id, name);
        RGBController_LogitechGLightsync1zone* rgb_controller = new RGBController_LogitechGLightsync1zone (controller);

        detected_controllers.push_back(rgb_controller);
    }
    else
    {
        LOG_INFO("Unable to open all device report endpoints, unable to add device");
        hid_close(dev_usage_1);
        hid_close(dev_usage_2);
    }

    return(detected_controllers);
}

DetectedControllers addLogitechLightsyncMouse2zone(hid_device_info* info, const std::string& name, unsigned char hid_dev_index, unsigned char hid_feature_index, unsigned char hid_fctn_ase_id)
{
    DetectedControllers detected_controllers;

    hid_device* dev_usage_1 = nullptr;
    hid_device* dev_usage_2 = nullptr;
    hid_device_info* info_temp = info;

    while(info_temp)
    {
        if(info_temp->vendor_id        == info->vendor_id           // constant LOGITECH_VID
        && info_temp->product_id       == info->product_id          // NON-constant
        && info_temp->interface_number == info->interface_number    // constant 1
        && info_temp->usage_page       == info->usage_page)         // constant 0x00FF
        {
            if(info_temp->usage == 1)
            {
                dev_usage_1 = hid_open_path(info_temp->path);
            }
            else if(info_temp->usage == 2)
            {
                dev_usage_2 = hid_open_path(info_temp->path);
            }
        }
        if(dev_usage_1 && dev_usage_2)
        {
            break;
        }
        info_temp = info_temp->next;
    }
    if(dev_usage_1 && dev_usage_2)
    {
        LogitechGLightsyncController*     controller     = new LogitechGLightsyncController(dev_usage_1, dev_usage_2, info->path, hid_dev_index, hid_feature_index, hid_fctn_ase_id, name);
        RGBController_LogitechGLightsync* rgb_controller = new RGBController_LogitechGLightsync (controller);

        detected_controllers.push_back(rgb_controller);
    }
    else
    {
        LOG_INFO("Unable to open all device report endpoints, unable to add device");
        hid_close(dev_usage_1);
        hid_close(dev_usage_2);
    }

    return(detected_controllers);
}

DetectedControllers DetectLogitechMouseG203(hid_device_info* info, const std::string& name)
{
    return(addLogitechLightsyncMouse1zone(info, name, 0xFF, 0x0E, 0x3A));
}

DetectedControllers DetectLogitechMouseG203L(hid_device_info* info, const std::string& name)
{
    DetectedControllers detected_controllers;
    hid_device*         dev;

    dev = hid_open_path(info->path);

    if(dev)
    {
        LogitechG203LController*     controller     = new LogitechG203LController(dev, info->path, name);
        RGBController_LogitechG203L* rgb_controller = new RGBController_LogitechG203L(controller);

        detected_controllers.push_back(rgb_controller);
    }

    return(detected_controllers);
}

DetectedControllers DetectLogitechMouseG303(hid_device_info* info, const std::string& name)
{
    return(addLogitechLightsyncMouse2zone(info, name, 0xFF, 0x0E, 0x3A));
}

DetectedControllers DetectLogitechMouseG403(hid_device_info* info, const std::string& name)
{
    return(addLogitechLightsyncMouse2zone(info, name, 0xFF, 0x0E, 0x3A));
}

DetectedControllers DetectLogitechMouseG600(hid_device_info* info, const std::string& name)
{
    DetectedControllers detected_controllers;
    hid_device*         dev;

    dev = hid_open_path(info->path);

    if(dev)
    {
        LogitechG600Controller*     controller     = new LogitechG600Controller(dev, info->path, name);
        RGBController_LogitechG600* rgb_controller = new RGBController_LogitechG600(controller);

        detected_controllers.push_back(rgb_controller);
    }

    return(detected_controllers);
}

DetectedControllers DetectLogitechMouseGPRO(hid_device_info* info, const std::string& name)
{
    return(addLogitechLightsyncMouse1zone(info, name, 0xFF, 0x0E, 0x3C));
}

/*---------------------------------------------------------*\
| Other Logitech Devices                                    |
\*---------------------------------------------------------*/
DetectedControllers DetectLogitechG560(hid_device_info* info, const std::string& name)
{
    DetectedControllers detected_controllers;
    hid_device*         dev;

    dev = hid_open_path(info->path);

    if(dev)
    {
        /*-------------------------------------------------*\
        | Add G560 Speaker                                  |
        \*-------------------------------------------------*/
        LogitechG560Controller*     controller     = new LogitechG560Controller(dev, info->path, name);
        RGBController_LogitechG560* rgb_controller = new RGBController_LogitechG560(controller);

        detected_controllers.push_back(rgb_controller);
    }

    return(detected_controllers);
}

DetectedControllers DetectLogitechG933(hid_device_info* info, const std::string& name)
{
    DetectedControllers detected_controllers;
    hid_device*         dev;

    dev = hid_open_path(info->path);

    if(dev)
    {
        /*-------------------------------------------------*\
        | Add G933 Headset                                  |
        \*-------------------------------------------------*/
        LogitechG933Controller*     controller     = new LogitechG933Controller(dev, info->path, name);
        RGBController_LogitechG933* rgb_controller = new RGBController_LogitechG933(controller);

        detected_controllers.push_back(rgb_controller);
    }

    return(detected_controllers);
}

DetectedControllers DetectLogitechX56(hid_device_info* info, const std::string& name)
{
    DetectedControllers detected_controllers;
    hid_device*         dev;

    dev = hid_open_path(info->path);

    if(dev)
    {
        /*-------------------------------------------------*\
        | Add X56 Devices                                   |
        \*-------------------------------------------------*/
        LogitechX56Controller*     controller     = new LogitechX56Controller(dev, info->path, name);
        RGBController_LogitechX56* rgb_controller = new RGBController_LogitechX56(controller);

        detected_controllers.push_back(rgb_controller);
    }

    return(detected_controllers);
}

usages BundleLogitechUsages(hid_device_info* info)
{
    /*-----------------------------------------------------------------*\
    | Need a unique ID to group usages for 1 device if multiple exist   |
    |   Grab all usages that you can open. For normal Logitech FAP      |
    |   devices this will be usage 1, 2 and 4                           |
    \*-----------------------------------------------------------------*/
    usages temp_usages;

    hid_device_info* temp_info  = hid_enumerate(info->vendor_id, info->product_id);
    while(temp_info)
    {
        /*-----------------------------------------------------------------*\
        | Only bundle the device that triggered this callback               |
        \*-----------------------------------------------------------------*/
        if(temp_info->interface_number == 2)
        {
            LOG_DEBUG("Attempting to open dev path: %s", info->path);
            hid_device* dev = hid_open_path(temp_info->path);

            if(dev)
            {
                LOG_DEBUG("Success! Adding Usage %i for device @ path %s", temp_info->usage, temp_info->path);
                temp_usages.emplace((uint8_t)temp_info->usage, dev);
            }
            else
            {
                LOG_INFO("FAILED! Can not add Usage %i for device @ path %s", temp_info->usage, temp_info->path);
            }
        }
        temp_info = temp_info->next;
    }

    return temp_usages;
}

/*-------------------------------------------------------------------------------------------------*\
| Per-pass unit_id dedup: a device linked over two transports (wired + receiver slot) reports the   |
| same FirmwareInfo unit_id on both. First registration wins; the duplicate is skipped. Cleared by  |
| the pre-detection hook each pass.                                                                 |
\*-------------------------------------------------------------------------------------------------*/
static std::set<std::string>    hidpp20_registered_unit_ids;
static std::mutex               hidpp20_unit_id_mutex;
static bool                     hidpp20_hook_registered = false;

/*-------------------------------------------------------------------------------------------------*\
| Pending watchers: controllers created for paired-but-asleep receiver slots (and dongles waiting   |
| for a sub-device). They run a probe watcher until the device answers, then register their RGB     |
| controller through DetectionManager — hotplug-style, no rescan needed.                            |
\*-------------------------------------------------------------------------------------------------*/
static std::vector<LogitechHIDPP20Controller*>  hidpp20_pending_watchers;
static std::mutex                               hidpp20_pending_mutex;

static void HIDPP20PreDetectionReset()
{
    {
        std::lock_guard<std::mutex> lock(hidpp20_unit_id_mutex);
        hidpp20_registered_unit_ids.clear();
    }

    /*--------------------------------------------------------------*\
    | Tear down leftover watchers so rescans don't accumulate        |
    | threads. Delete outside the lock: the destructor joins the     |
    | watcher's power thread, which may be inside the register       |
    | callback waiting on the same lock.                             |
    \*--------------------------------------------------------------*/
    std::vector<LogitechHIDPP20Controller*> doomed;

    {
        std::lock_guard<std::mutex> lock(hidpp20_pending_mutex);
        doomed.swap(hidpp20_pending_watchers);
    }

    for(LogitechHIDPP20Controller* c : doomed)
    {
        delete c;
    }
}

static void HIDPP20RegisterHook()
{
    if(!hidpp20_hook_registered)
    {
        DetectionManager::get()->RegisterPreDetectionHook(HIDPP20PreDetectionReset);
        hidpp20_hook_registered = true;
    }
}

/*-------------------------------------------------------------------------------------------------*\
| Returns true when this unit_id was already registered this pass (duplicate transport)             |
\*-------------------------------------------------------------------------------------------------*/
static bool HIDPP20UnitAlreadyRegistered(const std::string& unit_id)
{
    if(unit_id.empty())
    {
        return false;
    }

    std::lock_guard<std::mutex> lock(hidpp20_unit_id_mutex);

    if(hidpp20_registered_unit_ids.count(unit_id))
    {
        return true;
    }

    hidpp20_registered_unit_ids.insert(unit_id);
    return false;
}

/*-------------------------------------------------------------------------------------------------*\
| Wireless PIDs owned by legacy controllers: a paired slot reporting one of these is skipped by the |
| unified receiver path (legacy detects it via its own registrations). Migrating a device to the    |
| unified controller = remove its PID here together with its legacy detect hook.                    |
\*-------------------------------------------------------------------------------------------------*/
static const std::set<uint16_t> hidpp20_legacy_wireless_pids =
{
    LOGITECH_G403_LIGHTSPEED_VIRTUAL_PID,
    LOGITECH_G502_LIGHTSPEED_VIRTUAL_PID,
    LOGITECH_G703_LIGHTSPEED_VIRTUAL_PID,
    LOGITECH_G703_HERO_LIGHTSPEED_VIRTUAL_PID,
    LOGITECH_G900_LIGHTSPEED_VIRTUAL_PID,
    LOGITECH_G903_LIGHTSPEED_VIRTUAL_PID,
    LOGITECH_G903_LIGHTSPEED_VIRTUAL_HERO_PID,
    LOGITECH_G_PRO_WIRELESS_VIRTUAL_PID,
    LOGITECH_POWERPLAY_MAT_VIRTUAL_PID,
};

/*-------------------------------------------------------------------------------------------------*\
| Attach the pending-watcher lifecycle to a controller: it probes until the device answers, then    |
| registers its RGB controller through DetectionManager and hands over ownership. If the pre-       |
| detection cleanup already claimed the controller, registration is skipped.                        |
\*-------------------------------------------------------------------------------------------------*/
static void AttachHIDPP20WatcherLifecycle(LogitechHIDPP20Controller* controller,
                                          const std::string& pairing_name,
                                          const std::string& node_path)
{
    controller->SetPairingName(pairing_name);

    controller->SetRegisterCallback([controller, node_path](RGBController* rgb)
    {
        /*--------------------------------------------------------------*\
        | Hold the lock across the ownership check AND the registration: |
        | the pre-detection hook fires before ProcessCleanup, so a       |
        | registration that wins this lock lands wholly before the       |
        | teardown (deleted with the pass like any controller) or finds  |
        | itself already claimed and drops out.                          |
        \*--------------------------------------------------------------*/
        std::lock_guard<std::mutex> lock(hidpp20_pending_mutex);

        std::vector<LogitechHIDPP20Controller*>::iterator it =
            std::find(hidpp20_pending_watchers.begin(), hidpp20_pending_watchers.end(), controller);

        if(it == hidpp20_pending_watchers.end())
        {
            /* Cleanup hook owns the controller; dropping the wrapper     |
            |  without deleting it (that would double-free the controller)*/
            return;
        }

        hidpp20_pending_watchers.erase(it);

        if(HIDPP20UnitAlreadyRegistered(controller->GetCapabilities().unit_id))
        {
            LOG_INFO("[%s] woke as a duplicate transport of a registered unit, dropping",
                     controller->GetCapabilities().device_name.c_str());
            delete rgb;     /* owns and deletes the controller */
            return;
        }

        DetectionManager::get()->RegisterRGBController(rgb, true, node_path);
    });

    {
        std::lock_guard<std::mutex> lock(hidpp20_pending_mutex);
        hidpp20_pending_watchers.push_back(controller);
    }
    /* Caller starts the appropriate watcher: StartProbeWatcher (asleep
       slot / unreachable device) or StartEventWatcher (bridge dongle). */
}

/*-------------------------------------------------------------------------------------------------*\
| Probe one receiver slot; on success append the RGB controller to `detected`                       |
\*-------------------------------------------------------------------------------------------------*/
static void RegisterLightspeedReceiverSlot(hid_device_info* info, uint8_t idx,
                                           std::shared_ptr<std::mutex> receiver_mutex,
                                           const std::string& pairing_name,
                                           DetectedControllers& detected)
{
    hid_device* dev = hid_open_path(info->path);

    if(!dev)
    {
        return;
    }

    LogitechHIDPP20Controller* controller = new LogitechHIDPP20Controller(
        dev, info->path, idx, true, receiver_mutex, info->usage_page);

    controller->SetPairingName(pairing_name);

    if(!controller->Probe())
    {
        /*--------------------------------------------------*\
        | Slot didn't answer. The pairing table said a       |
        | device lives here, so it likely fell asleep        |
        | between the table read and this probe — watch for  |
        | it instead of dropping it.                         |
        \*--------------------------------------------------*/
        LOG_INFO("[Logitech receiver slot=%u] '%s' probe failed - watching for wake",
                 idx, pairing_name.c_str());

        AttachHIDPP20WatcherLifecycle(controller, pairing_name, info->path);
        controller->StartProbeWatcher();
        return;
    }

    controller->Initialize();

    const HIDPP20DeviceCapabilities& caps = controller->GetCapabilities();

    if(HIDPP20UnitAlreadyRegistered(caps.unit_id))
    {
        LOG_INFO("[%s slot=%u] unit %s already registered this pass (other transport), skipping",
                 caps.device_name.c_str(), idx, caps.unit_id.c_str());
        delete controller;
        return;
    }

    if(caps.has_zone_effects || caps.has_perkey)
    {
        RGBController_LogitechHIDPP20* rgb_controller = new RGBController_LogitechHIDPP20(controller);

        LOG_INFO("[%s slot=%u] Registering RGB controller", caps.device_name.c_str(), idx);

        detected.push_back(rgb_controller);

        if(caps.has_power_mgmt || caps.idx_wireless_status != 0)
        {
            controller->StartPowerManager();

            if(!caps.has_power_mgmt && caps.idx_wireless_status != 0)
            {
                controller->StartEventWatcher();
            }
        }
    }
    else
    {
        LOG_INFO("[%s slot=%u] No RGB features, skipping", caps.device_name.c_str(), idx);
        delete controller;
    }
}

/*-------------------------------------------------------------------------------------------------*\
| Lightspeed/Unifying receiver enumeration: read the pairing table over the RAP handle, then probe  |
| each online slot. Called when a node on the standard HID++ transport fails the device probe —     |
| receivers speak HID++ 1.0 at index 0xFF, so the probe failing fast is the receiver signature. A   |
| node that answers neither is simply not ours.                                                     |
\*-------------------------------------------------------------------------------------------------*/
static void TryLightspeedReceiverEnumeration(hid_device_info* info, DetectedControllers& detected)
{
    usages bundle = BundleLogitechUsages(info);

    /*-------------------------------------------------------------------------------------------------*\
    | Linux/macOS expose interface 2 as a single hidraw node that accepts every report ID (no Windows   |
    | per-TLC split), so BundleLogitechUsages may not key a usage-1 handle. Open the interface-2 path   |
    | directly for the RAP read in that case — that one handle serves both RAP and FAP.                 |
    \*-------------------------------------------------------------------------------------------------*/
    if(bundle.find(1) == bundle.end())
    {
        hid_device* rap = hid_open_path(info->path);
        if(rap)
        {
            bundle.emplace((uint8_t)1, rap);
        }
    }

    wireless_map                    wireless_devices;
    std::map<uint8_t, bool>         online;
    std::map<uint8_t, std::string>  pairing_names;
    int                             count = 0;

    if(bundle.find(1) != bundle.end())
    {
        count = getWirelessDevice(bundle, info->product_id, &wireless_devices, &online);

        /*---------------------------------------------------------------------------------------------*\
        | Receiver-stored codenames (extended pairing info): available even for asleep devices, and a   |
        | fallback when the FAP name read flakes on awake ones.                                         |
        \*---------------------------------------------------------------------------------------------*/
        for(wireless_map::iterator wd = wireless_devices.begin(); wd != wireless_devices.end(); wd++)
        {
            pairing_names[wd->second] = getWirelessDeviceName(bundle, wd->second);
        }
    }

    for(usages::iterator u = bundle.begin(); u != bundle.end(); u++)
    {
        if(u->second)
        {
            hid_close(u->second);
        }
    }
    bundle.clear();

    if(count == 0)
    {
        LOG_DEBUG("[Logitech HID++ 2.0] %04X @ %s answered neither FAP probe nor RAP pairing read, ignoring",
                  info->product_id, info->path);
        return;
    }

    LOG_INFO("[Logitech receiver %04X] %d paired device(s)", info->product_id, count);

    std::shared_ptr<std::mutex> receiver_mutex = std::make_shared<std::mutex>();

    for(wireless_map::iterator wd = wireless_devices.begin(); wd != wireless_devices.end(); wd++)
    {
        uint16_t    dev_pid = wd->first;
        uint8_t     idx     = wd->second;
        bool        is_online = (online.find(idx) != online.end()) ? online[idx] : false;
        std::string name    = pairing_names.count(idx) ? pairing_names[idx] : "";

        if(hidpp20_legacy_wireless_pids.count(dev_pid))
        {
            LOG_INFO("[Logitech receiver %04X] slot=%u PID=%04X '%s' owned by a legacy controller, skipping",
                     info->product_id, idx, dev_pid, name.c_str());
            continue;
        }

        /*--------------------------------------------------------------*\
        | Always probe, whatever the pairing table's link flag says.     |
        | That flag is sampled from the connection notifications the     |
        | enumeration's own "fake reconnect" provokes, so a device that  |
        | is awake but mid-relink reads as offline — trusting it skipped |
        | live devices at random. The probe is the authority: an awake   |
        | device answers, an asleep one fails fast and gets a watcher    |
        | (below), which is what the flag would have bought us anyway.   |
        \*--------------------------------------------------------------*/
        LOG_DEBUG("[Logitech receiver %04X] slot=%u PID=%04X '%s' link flag says %s",
                  info->product_id, idx, dev_pid, name.c_str(),
                  is_online ? "online" : "offline");

        RegisterLightspeedReceiverSlot(info, idx, receiver_mutex, name, detected);
    }
}

/*------------------------------------------------------------------------------*\
| Unified HID++ 2.0 Detection                                                    |
|   Probes IRoot (feature 0x0000) to determine if the device speaks HID++ 2.0.   |
|   If it does and has RGB features, the unified controller handles it.          |
|   If it fails the device probe on the standard transport, it may be a          |
|   Lightspeed/Unifying receiver — enumerate its pairing table instead.          |
|   Registered VID/PID-generic: legacy per-PID detectors suppress this per       |
|   device, so only unclaimed Logitech hardware falls through to the probe.      |
\*------------------------------------------------------------------------------*/
DetectedControllers DetectLogitechHIDPP20(hid_device_info* info, const std::string& /*name*/)
{
    DetectedControllers detected_controllers;
    hid_device*         dev;

    /*-----------------------------------------------------*\
    | Generic (VID/PID_ANY) registration: filter by vendor  |
    \*-----------------------------------------------------*/
    if(info->vendor_id != LOGITECH_VID)
    {
        return(detected_controllers);
    }

#ifdef __linux__
    /*-----------------------------------------------------*\
    | hid-logitech-dj virtual child nodes (0x40XX) duplicate|
    | devices the parent receiver's slot enumeration owns — |
    | probing both would drive one device over two          |
    | unsynchronized handles                                |
    \*-----------------------------------------------------*/
    if((info->product_id & 0xFF00) == 0x4000)
    {
        LOG_DEBUG("[Logitech HID++ 2.0] skipping DJ virtual node %04X @ %s (receiver slot path owns it)",
                  info->product_id, info->path);
        return(detected_controllers);
    }
#endif

    HIDPP20RegisterHook();

    dev = hid_open_path(info->path);

    if(dev)
    {
        LogitechHIDPP20Controller* controller = new LogitechHIDPP20Controller(dev, info->path, LOGITECH_DEFAULT_DEVICE_INDEX, false, nullptr, info->usage_page);

        if(controller->Probe())
        {
            controller->Initialize();

            const HIDPP20DeviceCapabilities& caps = controller->GetCapabilities();

            if(HIDPP20UnitAlreadyRegistered(caps.unit_id))
            {
                LOG_INFO("[%s] unit %s already registered this pass (other transport), skipping",
                         caps.device_name.c_str(), caps.unit_id.c_str());
                delete controller;
            }
            else if(caps.has_zone_effects || caps.has_perkey)
            {
                /*-------------------------------------------------*\
                | Device has RGB features — create and register     |
                | RGBController for the UI.                         |
                \*-------------------------------------------------*/
                RGBController_LogitechHIDPP20* rgb_controller = new RGBController_LogitechHIDPP20(controller);

                detected_controllers.push_back(rgb_controller);

                /*--------------------------------------------------*\
                | Start reader + power threads immediately so we     |
                | detect connection events and handle power mgmt     |
                | from the start — not deferred to DeviceUpdateMode. |
                \*--------------------------------------------------*/
                if(caps.has_power_mgmt || caps.idx_wireless_status != 0)
                {
                    controller->StartPowerManager();

                    if(!caps.has_power_mgmt && caps.idx_wireless_status != 0)
                    {
                        controller->StartEventWatcher();
                    }
                }
            }
            else if(controller->HasBridge())
            {
                /*--------------------------------------------------*\
                | Centurion dongle with no sub-device — keep the     |
                | controller alive and watch for sub-device          |
                | connection events. Registers hotplug-style on      |
                | arrival; the pre-detection hook reclaims it on     |
                | rescan.                                            |
                \*--------------------------------------------------*/
                LOG_INFO("[%s] Dongle registered, watching for sub-device",
                         caps.device_name.c_str());

                AttachHIDPP20WatcherLifecycle(controller, "", info->path);
                controller->StartEventWatcher();
            }
            else
            {
                /*--------------------------------------------------*\
                | Device probed successfully but has no RGB and no   |
                | bridge — nothing to do (e.g., headset without RGB) |
                \*--------------------------------------------------*/
                LOG_INFO("[%s] No RGB features, skipping", caps.device_name.c_str());
                delete controller;
            }
        }
        else
        {
            /*--------------------------------------------------*\
            | Probe failed: not a HID++ 2.0 device at index      |
            | 0xFF. On the standard transport this is the        |
            | receiver signature — try the pairing table. A node |
            | that answers neither is not ours.                  |
            \*--------------------------------------------------*/
            delete controller;

            if(info->usage_page == 0xFF00)
            {
                TryLightspeedReceiverEnumeration(info, detected_controllers);
            }
        }
    }

    return(detected_controllers);
}

/*-------------------------------------------------------------------------------------------------------------------------------------------------*\
| Unified HID++ 2.0 — generic detection                                                                                                             |
|   VID/PID-generic registrations: the DetectionManager only runs these for devices with no enabled VID/PID-specific (legacy) detector, so every    |
|   unclaimed Logitech device falls through to the IRoot probe. The three registrations cover the known HID++ transports: standard (0xFF00 usage 2),|
|   the 0xFF43 keyboard transport, and Centurion (0xFFA0). Receivers are recognized at runtime: the device probe fails fast and the pairing table   |
|   is enumerated instead.                                                                                                                          |
|                                                                                                                                                   |
|   Slots on one receiver share a hidraw node, so every controller sees its siblings' frames and the receiver's own notifications. The transport    |
|   reader drops frames whose device_index isn't its own, so each slot only ever consumes its own replies.                                          |
|                                                                                                                                                   |
|   udev metadata for the rules generator (generic registrations carry no VID/PID; a blanket 046d rule covers the vendor):                          |
|   DUMMY_DEVICE_DETECTOR("Logitech HID++ 2.0", DetectLogitechHIDPP20, 0x046D, 0xC547 )                                                             |
\*-------------------------------------------------------------------------------------------------------------------------------------------------*/
REGISTER_HID_DETECTOR_IPU_ONLY("Logitech HID++ 2.0", DetectLogitechHIDPP20, 2, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU_ONLY("Logitech HID++ 2.0", DetectLogitechHIDPP20, 2, 0xFF43, 514);
REGISTER_HID_DETECTOR_PU_ONLY ("Logitech HID++ 2.0", DetectLogitechHIDPP20, 0xFFA0, 1);

/*-------------------------------------------------------------------------------------------------------------------------------------------------*\
| Keyboards                                                                                                                                         |
\*-------------------------------------------------------------------------------------------------------------------------------------------------*/
REGISTER_HID_DETECTOR_IPU("Logitech G213",                                  DetectLogitechKeyboardG213, LOGITECH_VID, LOGITECH_G213_PID,                    1, 0xFF43, 0x0602);
REGISTER_HID_DETECTOR_IP ("Logitech G512",                                  DetectLogitechKeyboardG810, LOGITECH_VID, LOGITECH_G512_PID,                    1, 0xFF43);
REGISTER_HID_DETECTOR_IP ("Logitech G512 RGB",                              DetectLogitechKeyboardG810, LOGITECH_VID, LOGITECH_G512_RGB_PID,                1, 0xFF43);
REGISTER_HID_DETECTOR_IP ("Logitech G610 Orion",                            DetectLogitechKeyboardG810, LOGITECH_VID, LOGITECH_G610_1_PID,                  1, 0xFF43);
REGISTER_HID_DETECTOR_IP ("Logitech G610 Orion",                            DetectLogitechKeyboardG810, LOGITECH_VID, LOGITECH_G610_2_PID,                  1, 0xFF43);
REGISTER_HID_DETECTOR_IP ("Logitech G810 Orion Spectrum",                   DetectLogitechKeyboardG810, LOGITECH_VID, LOGITECH_G810_1_PID,                  1, 0xFF43);
REGISTER_HID_DETECTOR_IP ("Logitech G810 Orion Spectrum",                   DetectLogitechKeyboardG810, LOGITECH_VID, LOGITECH_G810_2_PID,                  1, 0xFF43);
REGISTER_HID_DETECTOR_IP ("Logitech G813 RGB Mechanical Gaming Keyboard",   DetectLogitechKeyboardG815, LOGITECH_VID, LOGITECH_G813_PID,                    1, 0xFF43);
REGISTER_HID_DETECTOR_IP ("Logitech G815 RGB Mechanical Gaming Keyboard",   DetectLogitechKeyboardG815, LOGITECH_VID, LOGITECH_G815_PID,                    1, 0xFF43);
REGISTER_HID_DETECTOR_IP ("Logitech G910 Orion Spark",                      DetectLogitechKeyboardG910, LOGITECH_VID, LOGITECH_G910_ORION_SPARK_PID,        1, 0xFF43);
REGISTER_HID_DETECTOR_IP ("Logitech G910 Orion Spectrum",                   DetectLogitechKeyboardG910, LOGITECH_VID, LOGITECH_G910_PID,                    1, 0xFF43);
REGISTER_HID_DETECTOR_IP ("Logitech G Pro RGB Mechanical Gaming Keyboard",  DetectLogitechKeyboardGPro, LOGITECH_VID, LOGITECH_GPRO_KEYBOARD_1_PID,         1, 0xFF43);

REGISTER_HID_DETECTOR_IPU("Logitech G915 Wireless RGB Mechanical Gaming Keyboard",              DetectLogitechKeyboardG915,      LOGITECH_VID, LOGITECH_G915_RECEIVER_PID,      2, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G915 Wireless RGB Mechanical Gaming Keyboard (Receiver 2)", DetectLogitechKeyboardG915Receiver2, LOGITECH_VID, LOGITECH_G915_RECEIVER_2_PID, 2, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G915 Wireless RGB Mechanical Gaming Keyboard (Wired)",      DetectLogitechKeyboardG915Wired, LOGITECH_VID, LOGITECH_G915_WIRED_PID,         2, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G915TKL Wireless RGB Mechanical Gaming Keyboard",           DetectLogitechKeyboardG915,      LOGITECH_VID, LOGITECH_G915TKL_RECEIVER_PID,   2, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G915TKL Wireless RGB Mechanical Gaming Keyboard (Wired)",   DetectLogitechKeyboardG915Wired, LOGITECH_VID, LOGITECH_G915TKL_WIRED_PID,      2, 0xFF00, 2);
/*-------------------------------------------------------------------------------------------------------------------------------------------------*\
| C547 carve-out: the legacy G915 Receiver 2 registration above makes C547 a VID/PID-specific match, which suppresses the generic HID++ 2.0         |
| detector for every C547 node — including receivers with non-G915 devices paired. This specific entry runs after the G915 detector (registration   |
| order); when that returns nothing, the unified pairing-table enumeration takes the receiver. Literal PID: the macro token-pastes the object name  |
| and LOGITECH_G915_RECEIVER_2_PID is already used above.                                                                                           |
\*-------------------------------------------------------------------------------------------------------------------------------------------------*/
REGISTER_HID_DETECTOR_IPU("Logitech HID++ 2.0 (C547 receiver)",                                 DetectLogitechHIDPP20,           LOGITECH_VID, 0xC547,                          2, 0xFF00, 2);
/*-------------------------------------------------------------------------------------------------------------------------------------------------*\
| Mice                                                                                                                                              |
\*-------------------------------------------------------------------------------------------------------------------------------------------------*/
REGISTER_HID_DETECTOR_IP ("Logitech G203 Prodigy",                          DetectLogitechMouseG203,    LOGITECH_VID, LOGITECH_G203_PID,                    1, 0xFF00);
REGISTER_HID_DETECTOR_IPU("Logitech G203 Lightsync",                        DetectLogitechMouseG203L,   LOGITECH_VID, LOGITECH_G203_LIGHTSYNC_PID,          1, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G203 Lightsync",                        DetectLogitechMouseG203L,   LOGITECH_VID, LOGITECH_G203_LIGHTSYNC_PID_2,        1, 0xFF00, 2);
REGISTER_HID_DETECTOR_IP ("Logitech G303 Daedalus Apex",                    DetectLogitechMouseG303,    LOGITECH_VID, LOGITECH_G303_PID,                    1, 0xFF00);
REGISTER_HID_DETECTOR_IP ("Logitech G403 HERO",                             DetectLogitechMouseG403,    LOGITECH_VID, LOGITECH_G403_HERO_PID,               1, 0xFF00);
REGISTER_HID_DETECTOR_IP ("Logitech G600 Gaming Mouse",                     DetectLogitechMouseG600,    LOGITECH_VID, LOGITECH_G600_PID,                    1, 0xFF80);
REGISTER_HID_DETECTOR_IP ("Logitech G Pro Gaming Mouse",                    DetectLogitechMouseGPRO,    LOGITECH_VID, LOGITECH_G_PRO_PID,                   1, 0xFF00);
REGISTER_HID_DETECTOR_IP ("Logitech G Pro HERO Gaming Mouse",               DetectLogitechMouseGPRO,    LOGITECH_VID, LOGITECH_G_PRO_HERO_PID,              1, 0xFF00);
/*-------------------------------------------------------------------------------------------------------------------------------------------------*\
| Speakers                                                                                                                                          |
\*-------------------------------------------------------------------------------------------------------------------------------------------------*/
REGISTER_HID_DETECTOR_IPU("Logitech G560 Lightsync Speaker",                DetectLogitechG560,         LOGITECH_VID, LOGITECH_G560_PID,                    2, 0xFF43, 514);
/*-------------------------------------------------------------------------------------------------------------------------------------------------*\
| Headsets                                                                                                                                          |
\*-------------------------------------------------------------------------------------------------------------------------------------------------*/
REGISTER_HID_DETECTOR_IPU("Logitech G933 Lightsync Headset",                DetectLogitechG933,         LOGITECH_VID, LOGITECH_G933_PID,                    3, 0xFF43, 514);
/*-------------------------------------------------------------------------------------------------------------------------------------------------*\
| Joysticks                                                                                                                                         |
|   Older versions of the HOTAS have the controller on usage 1 however registering a IP detector resulted in duplicate detections on Linux          |
\*-------------------------------------------------------------------------------------------------------------------------------------------------*/
REGISTER_HID_DETECTOR_IPU("Logitech X56 Rhino Hotas Joystick",              DetectLogitechX56,          LOGITECH_X56_VID, LOGITECH_X56_JOYSTICK_PID,        2, 0xFF00, 1);
REGISTER_HID_DETECTOR_IPU("Logitech X56 Rhino Hotas Throttle",              DetectLogitechX56,          LOGITECH_X56_VID, LOGITECH_X56_THROTTLE_PID,        2, 0xFF00, 1);
REGISTER_HID_DETECTOR_IPU("Logitech X56 Rhino Hotas Joystick",              DetectLogitechX56,          LOGITECH_X56_VID, LOGITECH_X56_JOYSTICK_PID,        2, 0xFF00, 3);
REGISTER_HID_DETECTOR_IPU("Logitech X56 Rhino Hotas Throttle",              DetectLogitechX56,          LOGITECH_X56_VID, LOGITECH_X56_THROTTLE_PID,        2, 0xFF00, 3);





/*---------------------------------------------------------------------------------------------------------*\
| Common Lightspeed Detection                                                                               |
|                                                                                                           |
\*---------------------------------------------------------------------------------------------------------*/

DetectedControllers CreateLogitechLightspeedDevice(char *path, usages device_usages, uint8_t device_index, uint16_t pid, bool wireless, std::shared_ptr<std::mutex> mutex_ptr)
{
    DetectedControllers             detected_controllers;
    LogitechLightspeedController*   controller              = new LogitechLightspeedController(device_usages.find(2)->second, path);
    bool                            lightspeedDeviceIsValid = false;
    int                             retryCount              = 0;

    while(!lightspeedDeviceIsValid && retryCount < LOGITECH_LIGHTSPEED_DETECT_MAX_RETRY)
    {
        std::this_thread::sleep_for(50ms);
        controller->lightspeed                              = new logitech_device(path, device_usages, device_index, wireless, mutex_ptr);
        lightspeedDeviceIsValid                             = controller->lightspeed->is_valid();
        retryCount++;
    }

    if (retryCount < LOGITECH_LIGHTSPEED_DETECT_MAX_RETRY)
    {
        RGBController_LogitechLightspeed* rgb_controller    = new RGBController_LogitechLightspeed(controller);
        rgb_controller->pid                                 = pid;

        detected_controllers.push_back(rgb_controller);

        LOG_DEBUG("Added controller in %i retries", retryCount);
    }
    else
    {
        delete controller;
        LOG_DEBUG("Failed to set up device - exceeded retries");
    }

    return(detected_controllers);
}

DetectedControllers DetectLogitechWired(hid_device_info* info, const std::string& /*name*/)
{
    /*-----------------------------------------------------------------*\
    | Wired lightspeed devices don't use the FAP short message          |
    |   Be sure to specify a Page AND Usage when using this detector    |
    |   i.e. REGISTER_HID_DETECTOR_IPU                                  |
    \*-----------------------------------------------------------------*/
    DetectedControllers detected_controllers;
    usages              device_usages;
    hid_device*         dev             = hid_open_path(info->path);

    if(dev)
    {
        LOG_DEBUG("Adding Usage %i for device @ path %s", info->usage, info->path);
        device_usages.emplace((uint8_t)info->usage, dev);
    }
    else
    {
        LOG_DEBUG("Error opening Usage %i for device @ path %s", info->usage, info->path);
    }

    if(device_usages.size() > 0)
    {
        detected_controllers = CreateLogitechLightspeedDevice(info->path, device_usages, LOGITECH_DEFAULT_DEVICE_INDEX, info->product_id, false, nullptr);
    }

    return(detected_controllers);
}

/*---------------------------------------------------------------------------------------------------------*\
| Windows and MacOS Lightspeed Detection                                                                    |
|                                                                                                           |
| The Lightspeed receiver is a unifying receiver that will only accept 1 connection                         |
| We must probe the receiver to check what is currently connected                                           |
|                                                                                                           |
| Hat tip - kernel driver  https://github.com/torvalds/linux/blob/master/drivers/hid/hid-logitech-dj.c      |
|         - ltunify        https://github.com/Lekensteyn/ltunify/                                           |
\*---------------------------------------------------------------------------------------------------------*/
#if defined(_WIN32) || defined(__APPLE__)

DetectedControllers DetectLogitechLightspeedReceiver(hid_device_info* info, const std::string& /*name*/)
{
    /*-----------------------------------------------------------------*\
    | Need to save the PID and the device path before iterating         |
    |    over "info" in BundleLogitechUsages()                          |
    \*-----------------------------------------------------------------*/
    DetectedControllers detected_controllers;
    char                *path           = info->path;
    uint16_t            dev_pid         = info->product_id;
    usages              device_usages   = BundleLogitechUsages(info);

    wireless_map        wireless_devices;
    unsigned int        device_count    = getWirelessDevice(device_usages, dev_pid, &wireless_devices);

    /*-----------------------------------------------------------------*\
    | Lightspeed Receivers will only have one paired /connected device  |
    | Unifying Receivers can have up to 6 devices paired / connected    |
    \*-----------------------------------------------------------------*/
    if(device_count > 0)
    {
        /*-------------------------------------------------*\
        | Create mutex to prevent the controllers sharing a |
        |   receiver from interfering with each other       |
        \*-------------------------------------------------*/
        std::shared_ptr<std::mutex>       logitech_mutex = std::make_shared<std::mutex>();

        for(wireless_map::iterator wd = wireless_devices.begin(); wd != wireless_devices.end(); wd++)
        {
            detected_controllers = CreateLogitechLightspeedDevice(path, device_usages, wd->second, dev_pid, true, logitech_mutex);
        }
    }

    return(detected_controllers);
}

/*-------------------------------------------------------------------------------------------------------------------------------------------------*\
| Lightspeed Receivers (Windows Wireless)                                                                                                           |
\*-------------------------------------------------------------------------------------------------------------------------------------------------*/
REGISTER_HID_DETECTOR_IPU("Logitech Lightspeed Receiver",                        DetectLogitechLightspeedReceiver,   LOGITECH_VID, LOGITECH_G_LIGHTSPEED_RECEIVER_PID,   2, 0xFF00, 1);
REGISTER_HID_DETECTOR_IPU("Logitech G Powerplay Mousepad",                       DetectLogitechLightspeedReceiver,   LOGITECH_VID, LOGITECH_G_LIGHTSPEED_POWERPLAY_PID,  2, 0xFF00, 1);

#endif

/*---------------------------------------------------------------------------------------------------------*\
| Linux Lightspeed Detection                                                                                |
|                                                                                                           |
| The Linux kernel handles detecting wireless devices connected to a Unifying Receiver.                     |
\*---------------------------------------------------------------------------------------------------------*/
#ifdef __linux__

DetectedControllers DetectLogitechWireless(hid_device_info* info, const std::string& /*name*/)
{
    /*-----------------------------------------------------------------*\
    | Wireless lightspeed devices on Linux are handled by the Kernel    |
    |   and as such can largely be treated as Wired with the caveat     |
    |   that they may not be connected                                  |
    \*-----------------------------------------------------------------*/
    DetectedControllers detected_controllers;
    usages              device_usages;
    hid_device*         dev             = hid_open_path(info->path);

    if(dev)
    {
        LOG_DEBUG("Adding Usage %i for device @ path %s", info->usage, info->path);
        device_usages.emplace((uint8_t)info->usage, dev);
    }
    else
    {
        LOG_DEBUG("Error opening Usage %i for device @ path %s", info->usage, info->path);
    }

    if(device_usages.size() > 0)
    {
        /*-------------------------------------------------*\
        | Create mutex to prevent the controllers sharing a |
        |   receiver from interfering with each other       |
        \*-------------------------------------------------*/
        std::shared_ptr<std::mutex>       logitech_mutex = std::make_shared<std::mutex>();

        detected_controllers = CreateLogitechLightspeedDevice(info->path, device_usages, LOGITECH_DEFAULT_DEVICE_INDEX, info->product_id, true, logitech_mutex);
    }

    return(detected_controllers);
}

/*--------------------------------------------------------------------------------------------------------------------------------------------------*\
| Lightspeed Devices (Linux Wireless)                                                                                                                |
|                                                                                                                                                    |
|    DUMMY_DEVICE_DETECTOR("Logitech G Lightspeed Receiver", DetectLogitechWireless, 0x046D, 0xC539 )                                                |
|    DUMMY_DEVICE_DETECTOR("Logitech Powerplay Mat Receiver", DetectLogitechWireless, 0x046D, 0xC53A )                                               |
\*--------------------------------------------------------------------------------------------------------------------------------------------------*/
REGISTER_HID_DETECTOR_IPU("Logitech G403 Wireless Gaming Mouse",                DetectLogitechWireless,     LOGITECH_VID, LOGITECH_G403_LIGHTSPEED_VIRTUAL_PID,         2, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G502 Wireless Gaming Mouse",                DetectLogitechWireless,     LOGITECH_VID, LOGITECH_G502_LIGHTSPEED_VIRTUAL_PID,         2, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G703 Wireless Gaming Mouse",                DetectLogitechWireless,     LOGITECH_VID, LOGITECH_G703_LIGHTSPEED_VIRTUAL_PID,         2, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G703 HERO Wireless Gaming Mouse",           DetectLogitechWireless,     LOGITECH_VID, LOGITECH_G703_HERO_LIGHTSPEED_VIRTUAL_PID,    2, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G900 Wireless Gaming Mouse",                DetectLogitechWireless,     LOGITECH_VID, LOGITECH_G900_LIGHTSPEED_VIRTUAL_PID,         2, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G903 Wireless Gaming Mouse",                DetectLogitechWireless,     LOGITECH_VID, LOGITECH_G903_LIGHTSPEED_VIRTUAL_PID,         2, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G903 HERO Wireless Gaming Mouse",           DetectLogitechWireless,     LOGITECH_VID, LOGITECH_G903_LIGHTSPEED_VIRTUAL_HERO_PID,    2, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G Pro Wireless Gaming Mouse",               DetectLogitechWireless,     LOGITECH_VID, LOGITECH_G_PRO_WIRELESS_VIRTUAL_PID,          2, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech Powerplay Mat",                             DetectLogitechWireless,     LOGITECH_VID, LOGITECH_POWERPLAY_MAT_VIRTUAL_PID,           2, 0xFF00, 2);

#endif

/*-------------------------------------------------------------------------------------------------------------------------------------------------*\
| Lightspeed Wireless Devices (Common Wired)                                                                                                        |
|   G502 changed to PU to accomodate old and new firmware. Other devices may require similar update #4627                                           |
\*-------------------------------------------------------------------------------------------------------------------------------------------------*/
REGISTER_HID_DETECTOR_PU("Logitech G502 Wireless Gaming Mouse (wired)",         DetectLogitechWired,        LOGITECH_VID, LOGITECH_G502_LIGHTSPEED_PID,                    0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G502 Proteus Spectrum Gaming Mouse",        DetectLogitechWired,        LOGITECH_VID, LOGITECH_G502_PROTEUS_SPECTRUM_PID,           1, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G502 HERO Gaming Mouse",                    DetectLogitechWired,        LOGITECH_VID, LOGITECH_G502_HERO_PID,                       1, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G403 Prodigy Gaming Mouse",                 DetectLogitechWired,        LOGITECH_VID, LOGITECH_G403_PID,                            1, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G403 Wireless Gaming Mouse (wired)",        DetectLogitechWired,        LOGITECH_VID, LOGITECH_G403_LIGHTSPEED_PID,                 1, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G703 Wireless Gaming Mouse (wired)",        DetectLogitechWired,        LOGITECH_VID, LOGITECH_G703_LIGHTSPEED_PID,                 1, 0xFF00, 2);
REGISTER_HID_DETECTOR_PU("Logitech G703 HERO Wireless Gaming Mouse (wired)",    DetectLogitechWired,        LOGITECH_VID, LOGITECH_G703_HERO_LIGHTSPEED_PID,               0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G900 Wireless Gaming Mouse (wired)",        DetectLogitechWired,        LOGITECH_VID, LOGITECH_G900_LIGHTSPEED_PID,                 1, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G903 Wireless Gaming Mouse (wired)",        DetectLogitechWired,        LOGITECH_VID, LOGITECH_G903_LIGHTSPEED_PID,                 1, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G903 HERO Wireless Gaming Mouse (wired)",   DetectLogitechWired,        LOGITECH_VID, LOGITECH_G903_LIGHTSPEED_HERO_PID,            2, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G Pro Wireless Gaming Mouse (wired)",       DetectLogitechWired,        LOGITECH_VID, LOGITECH_G_PRO_WIRELESS_PID,                  2, 0xFF00, 2);
REGISTER_HID_DETECTOR_IPU("Logitech G633 Gaming Headset",                       DetectLogitechWired,        LOGITECH_VID, LOGITECH_G633_PID,                            3, 0xFF43, 514);
REGISTER_HID_DETECTOR_IPU("Logitech G635 Gaming Headset",                       DetectLogitechWired,        LOGITECH_VID, LOGITECH_G635_PID,                            3, 0xFF43, 514);
REGISTER_HID_DETECTOR_IPU("Logitech G733 Gaming Headset",                       DetectLogitechWired,        LOGITECH_VID, LOGITECH_G733_PID,                            3, 0xFF43, 514);
REGISTER_HID_DETECTOR_IPU("Logitech G733 Gaming Headset",                       DetectLogitechWired,        LOGITECH_VID, LOGITECH_G733_2_PID,                          3, 0xFF43, 514);
REGISTER_HID_DETECTOR_IPU("Logitech G733 Gaming Headset",                       DetectLogitechWired,        LOGITECH_VID, LOGITECH_G733_3_PID,                          3, 0xFF43, 514);
REGISTER_HID_DETECTOR_IPU("Logitech G935 Gaming Headset",                       DetectLogitechWired,        LOGITECH_VID, LOGITECH_G935_PID,                            3, 0xFF43, 514);

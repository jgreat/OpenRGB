/*---------------------------------------------------------*\
| TurtleBeachKP7Controller.h                                |
|                                                           |
|   Driver for Turtle Beach Command Series KP7 keypad       |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <string>
#include <thread>
#include <mutex>
#include <atomic>
#include <hidapi.h>

/*-----------------------------------------------------*\
| Turtle Beach vendor ID (Voyetra Turtle Beach, Inc.)    |
\*-----------------------------------------------------*/
#define TURTLE_BEACH_VID                        0x10F5

/*-----------------------------------------------------*\
| KP7 product ID and RGB/config interface number        |
|                                                        |
| The KP7 also enumerates PID 0x503E for the internal    |
| USB hub used when docked to the KB7 keyboard - that is  |
| not this device and is not handled here.               |
\*-----------------------------------------------------*/
#define TURTLE_BEACH_KP7_PID                    0x503A
#define TURTLE_BEACH_KP7_INTERFACE              4

/*-----------------------------------------------------*\
| RGB report layout (Interface 4, EP 0x06 OUT,           |
| Interrupt, 64-byte reports), reverse-engineered from    |
| USB capture:                                            |
|   byte0 = report ID (0xEF)                              |
|   byte1 = page index (0x00 or 0x01)                     |
|   byte2..= raw LED data, [R,G,B] per LED                |
| One LED frame doesn't fit a single 64-byte report, so   |
| it is split across two pages.                           |
\*-----------------------------------------------------*/
#define TURTLE_BEACH_KP7_LED_COUNT               33
#define TURTLE_BEACH_KP7_REPORT_SIZE             64
#define TURTLE_BEACH_KP7_REPORT_ID              0xEF
#define TURTLE_BEACH_KP7_PAGE0_LED_BYTES         62
#define TURTLE_BEACH_KP7_PAGE1_LED_BYTES         37

/*-----------------------------------------------------*\
| Separate small Feature-report channel (same Interface  |
| 4, sent via the control endpoint, not EP 0x06) that     |
| Swarm II uses on startup. The device otherwise stays    |
| locked to its onboard preset effects and ignores the    |
| raw EP 0x06 pixel stream entirely - this Report ID 14   |
| write (5 bytes: id, 00, 01, 00, 00) is what was observed |
| to flip it into listening-to-host mode, captured via     |
| USB trace right before Swarm II's own colors started     |
| reaching the device.                                     |
\*-----------------------------------------------------*/
#define TURTLE_BEACH_KP7_ENTER_DIRECT_REPORT_ID  14

class TurtleBeachKP7Controller
{
public:
    TurtleBeachKP7Controller(hid_device* dev_handle, const char* path);
    ~TurtleBeachKP7Controller();

    std::string     GetLocation();
    std::string     GetSerialString();

    void            SendDirect(unsigned char* led_data, unsigned int led_data_size);
    void            EnterDirectMode();

private:
    hid_device*     dev;
    std::string     location;

    /*-----------------------------------------------------*\
    | The device has an onboard default effect (hue-shift    |
    | wave) it falls back to whenever it stops hearing from  |
    | the host - Swarm II keeps it in host-controlled mode by |
    | re-sending the current frame continuously (~50ms) even  |
    | when nothing has changed. Without that, a single        |
    | SendDirect() call gets briefly displayed then reverts.  |
    | This thread replicates that keep-alive behavior.        |
    \*-----------------------------------------------------*/
    void                        SendFrame(unsigned char* led_data, unsigned int led_data_size);
    void                        KeepAliveThreadFunction();

    std::thread                 keepalive_thread;
    std::atomic<bool>           keepalive_running;
    std::mutex                  led_data_mutex;
    unsigned char                last_led_data[TURTLE_BEACH_KP7_LED_COUNT * 3];
    unsigned int                 last_led_data_size;
};

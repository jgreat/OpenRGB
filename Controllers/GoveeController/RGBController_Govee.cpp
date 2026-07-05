/*---------------------------------------------------------*\
| RGBController_Govee.cpp                                   |
|                                                           |
|   RGBController for Govee wireless lighting devices       |
|                                                           |
|   Adam Honse (calcprogrammer1@gmail.com)      27 Dec 2023 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <algorithm>
#include <map>
#include <string>
#include "RGBController_Govee.h"

using namespace std::chrono_literals;

static constexpr std::chrono::milliseconds govee_static_frame_interval = 100ms;

struct GoveeHardwareInfo
{
    unsigned int led_count;
    unsigned int matrix_row_len;    // 0 = linear
};

const unsigned int GOVEE_FALLBACK_LED_COUNT = 20;

static std::map<std::string, GoveeHardwareInfo> govee_hardware_info
{
    { "H6022",   { 132, 12 } },    // Govee Smart Table Lamp 2
    { "H612F",   { 12,  0 } },     // Govee Strip Light S (3m)
    { "H619A",   { 20,  0 } },     // Govee RGBIC Led Strip Lights
    { "H70B1",   { 20,  0 } },     // Govee LED Curtain Lights
    { "H607C",   { 174, 0 } },     // Govee Floor Lamp 2
};

enum
{
    GOVEE_MODE_STATIC         = 0,
    GOVEE_MODE_DIRECT         = 1,
};

RGBController_Govee::RGBController_Govee(GoveeController* controller_ptr)
{
    controller              = controller_ptr;
    last_static_color       = 0;
    last_static_brightness  = 0;
    last_static_frame_time  = std::chrono::steady_clock::now() - govee_static_frame_interval;
    static_initialized      = false;

    name        = "Govee " + controller->GetSku();
    vendor      = "Govee";
    type        = DEVICE_TYPE_LIGHT;
    description = "Govee Device";
    location    = controller->GetLocation();
    version     = controller->GetVersion();

    mode Static;
    Static.name           = "Static";
    Static.value          = GOVEE_MODE_STATIC;
    Static.flags          = MODE_FLAG_HAS_MODE_SPECIFIC_COLOR | MODE_FLAG_HAS_BRIGHTNESS;
    Static.brightness_min = 0;
    Static.brightness_max = 100;
    Static.brightness     = 100;
    Static.color_mode     = MODE_COLORS_MODE_SPECIFIC;
    Static.colors_min     = 1;
    Static.colors_max     = 1;
    Static.colors.resize(1);
    modes.push_back(Static);

    SetupZones();

    mode Direct;
    Direct.name           = "Direct";
    Direct.value          = GOVEE_MODE_DIRECT;
    Direct.flags          = MODE_FLAG_HAS_PER_LED_COLOR | MODE_FLAG_HAS_BRIGHTNESS;
    Direct.brightness_min = 0;
    Direct.brightness_max = 100;
    Direct.brightness     = 100;
    Direct.color_mode     = MODE_COLORS_PER_LED;
    Direct.colors_min     = zones[0].leds_count;
    Direct.colors_max     = zones[0].leds_count;
    Direct.colors.resize(zones[0].leds_count);
    modes.push_back(Direct);

    keepalive_thread_run    = 1;
    last_update_time        = std::chrono::steady_clock::now();
    keepalive_thread        = new std::thread(&RGBController_Govee::KeepaliveThread, this);
}

RGBController_Govee::~RGBController_Govee()
{
    Shutdown();

    keepalive_thread_run = 0;
    keepalive_thread->join();
    delete keepalive_thread;

    delete controller;
}

void RGBController_Govee::SetupZones()
{
    GoveeHardwareInfo hw = { GOVEE_FALLBACK_LED_COUNT, 0 };
    bool resizable = true;

    std::map<std::string, GoveeHardwareInfo>::iterator it = govee_hardware_info.find(controller->GetSku());
    if(it != govee_hardware_info.end())
    {
        hw = it->second;
        resizable = false;
    }

    zone strip;
    strip.leds_count            = hw.led_count;
    strip.leds_min              = resizable ? 0   : hw.led_count;
    strip.leds_max              = resizable ? 255 : hw.led_count;

    if(hw.matrix_row_len == 0)
    {
        strip.name              = "Govee Strip";
        strip.type              = ZONE_TYPE_LINEAR;
    }
    else
    {
        strip.name              = "Govee Matrix";
        strip.type              = ZONE_TYPE_MATRIX;

        unsigned int width      = hw.matrix_row_len;
        unsigned int height     = hw.led_count / width;

        strip.matrix_map.height = height;
        strip.matrix_map.width  = width;
        strip.matrix_map.map.resize(hw.led_count);

        /*-------------------------------------------------*\
        | On H6022, LEDs indexed bottom to top, alternating |
        | clockwise and counterclockwise for each row.      |
        \*-------------------------------------------------*/
        for(unsigned int y = 0; y < height; y++)
        {
            /*---------------------------------------------*\
            | LEDs numbered bottom to top, opposite of      |
            | matrix clockwise and counterclockwise for     |
            | each row.                                     |
            \*---------------------------------------------*/
            unsigned int led_y = (height - 1) - y;

            for(unsigned int x = 0; x < width; x++)
            {
                /*-----------------------------------------*\
                | LED is right-to-left for even rows,       |
                | including first one                       |
                \*-----------------------------------------*/
                unsigned int led_x = led_y & 1 ? x : (width - 1) - x;
                strip.matrix_map.map[y * width + x] = led_y * width + led_x;
            }
        }
    }
    zones.push_back(strip);

    for(std::size_t led_idx = 0; led_idx < strip.leds_count; led_idx++)
    {
        led strip_led;
        strip_led.name      = "Govee LED " + std::to_string(led_idx);
        leds.push_back(strip_led);
    }

    SetupColors();
}

void RGBController_Govee::DeviceConfigureZone(int zone_idx)
{
    if(zones[zone_idx].type == ZONE_TYPE_MATRIX)
    {
        return;
    }

    if((size_t)zone_idx < zones.size())
    {
        leds.clear();
        leds.resize(zones[zone_idx].leds_count);
        for(unsigned int i = 0; i < zones[zone_idx].leds_count; i++)
        {
            leds[i].name = "Govee LED " + std::to_string(i);
        }

        SetupColors();      /* re-sync color buffers with LED count */
        DeviceUpdateLEDs(); /* push an updated frame */
    }

    new_size = std::max(1, std::min(255, new_size));
    zones[zone].leds_count = new_size;
    zones[zone].leds_min = 1;
    zones[zone].leds_max = 255;

    leds.clear();
    leds.resize(new_size);
    for(int i = 0; i < new_size; ++i)
    {
        leds[i].name = "Govee LED " + std::to_string(i);
    }

    SetupColors();      /* re-sync color buffers with LED count */
    DeviceUpdateMode(); /* push an updated static state */
}

void RGBController_Govee::DeviceUpdateLEDs()
{
    if(colors.empty())
    {
        return;
    }

    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    last_update_time = now;

    RGBColor color;
    if(modes[active_mode].value == GOVEE_MODE_DIRECT)
    {
        color = colors[0];
    }
    else
    {
        color = modes[active_mode].colors[0];
    }

    const unsigned int brightness = modes[active_mode].brightness;

    if(static_initialized
    && (color == last_static_color)
    && (brightness == last_static_brightness))
    {
        return;
    }

    if(static_initialized
    && (color != last_static_color)
    && ((now - last_static_frame_time) < govee_static_frame_interval))
    {
        return;
    }

    if(!static_initialized)
    {
        controller->SetPower(true);
    }

    if(!static_initialized || (color != last_static_color))
    {
        controller->SetColor(RGBGetRValue(color), RGBGetGValue(color), RGBGetBValue(color));
        last_static_color       = color;
        last_static_frame_time  = now;
    }

    if(!static_initialized || (brightness != last_static_brightness))
    {
        controller->SetBrightness(brightness);
        last_static_brightness = brightness;
    }

    static_initialized      = true;
    last_update_time        = now;
}

void RGBController_Govee::DeviceUpdateZoneLEDs(int /*zone*/)
{
    DeviceUpdateLEDs();
}

void RGBController_Govee::DeviceUpdateSingleLED(int /*led*/)
{
    DeviceUpdateLEDs();
}

void RGBController_Govee::DeviceUpdateMode()
{
    if(modes[active_mode].value == GOVEE_MODE_STATIC)
    {
        UpdateStatic(true);
    }
    else if(modes[active_mode].value == GOVEE_MODE_DIRECT)
    {
        static_initialized = false;
        last_update_time = std::chrono::steady_clock::now();
        DeviceUpdateLEDs();
    }
}

void RGBController_Govee::UpdateStatic(bool force)
{
    last_update_time = std::chrono::steady_clock::now();

    const RGBColor color          = modes[active_mode].colors[0];
    const unsigned int brightness = modes[active_mode].brightness;

    if(force || !static_initialized || (color != last_static_color))
    {
        controller->SetPower(true);
        controller->SetColor(RGBGetRValue(color), RGBGetGValue(color), RGBGetBValue(color));
        last_static_color       = color;
        last_static_frame_time  = std::chrono::steady_clock::now();
    }

    if(force || !static_initialized || (brightness != last_static_brightness))
    {
        controller->SetBrightness(brightness);
        last_static_brightness = brightness;
    }

    static_initialized = true;
}

void RGBController_Govee::KeepaliveThread()
{
    while(keepalive_thread_run.load())
    {
        const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

        if((now - last_update_time) > std::chrono::seconds(30))
        {
            if(modes[active_mode].value == GOVEE_MODE_STATIC)
            {
                UpdateStatic(true);
            }
        }

        std::this_thread::sleep_for(50ms);
    }
}

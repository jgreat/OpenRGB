/*---------------------------------------------------------*\
| LianLiUniHubSLInfinityController.cpp                      |
|                                                           |
|   Driver for Lian Li SL Infinity Uni Hub                  |
|                                                           |
|   Pau Verdeguer                               13 May 2026 |
|   Simon McKenna                               21 Oct 2023 |
|   Will Kennedy                                17 Jan 2023 |
|   Oliver P                                    26 Apr 2022 |
|   Credit to Luca Lovisa for original work.                |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <string.h>
#include "LianLiUniHubSLInfinityController.h"
#include "StringUtils.h"

using namespace std::chrono_literals;

/*---------------------------------------------------------*\
| Lookup tables: brightness and speed index to device code  |
\*---------------------------------------------------------*/
static const unsigned int BRIGHTNESS_CODE[5] =
{
    UNIHUB_SLINF_LED_BRIGHTNESS_000,
    UNIHUB_SLINF_LED_BRIGHTNESS_025,
    UNIHUB_SLINF_LED_BRIGHTNESS_050,
    UNIHUB_SLINF_LED_BRIGHTNESS_075,
    UNIHUB_SLINF_LED_BRIGHTNESS_100,
};

static const unsigned int SPEED_CODE[5] =
{
    UNIHUB_SLINF_LED_SPEED_000,
    UNIHUB_SLINF_LED_SPEED_025,
    UNIHUB_SLINF_LED_SPEED_050,
    UNIHUB_SLINF_LED_SPEED_075,
    UNIHUB_SLINF_LED_SPEED_100,
};

/*---------------------------------------------------------*\
| Maps a mode's brightness value to a 0-4 index into        |
| BRIGHTNESS_CODE. If brightness_max is zero, we default    |
| to the maximum brightness level.                          |
\*---------------------------------------------------------*/
static unsigned int BrightnessIdx(const mode& m)
{
    unsigned int idx;

    if(m.brightness_max == 0)
    {
        return 4u;
    }

    idx = (unsigned int)m.brightness * 4u / (unsigned int)m.brightness_max;
    return (idx > 4u) ? 4u : idx;
}

/*---------------------------------------------------------*\
| Lian Li recommends keeping the combined R+G+B value for   |
| a single LED below 460 out of 765 to avoid overdriving    |
| it. If a color exceeds that limit, we scale it down       |
| proportionally so the hue stays the same.                 |
\*---------------------------------------------------------*/
static float CalcBrightnessScale(RGBColor color)
{
    unsigned int sum = RGBGetRValue(color) + RGBGetGValue(color) + RGBGetBValue(color);
    return (sum > 460) ? 460.f / (float)sum : 1.0f;
}

/*---------------------------------------------------------*\
| Hardware effects use a specific interleaved color layout. |
| We support up to 4 colors and 4 fans. Within each 16-slot |
| fan block, color j sits at byte offsets j*3, 12+j*3,      |
| 24+j*3, and so on, one per 12-byte row. The caller needs  |
| to zero-initialise the output buffer first.               |
\*---------------------------------------------------------*/
static void BuildModeLEDData(unsigned char* out, const std::vector<RGBColor>& src_colors)
{
    unsigned int i;
    unsigned int j;

    for(j = 0; j < 4; j++)
    {
        RGBColor c  = ((size_t)j < src_colors.size()) ? src_colors[j] : (RGBColor)0x00;
        float    bs = CalcBrightnessScale(c);

        for(i = 0; i < 6; i++)
        {
            int idx      = (int)((i * 12) + (j * 3));
            out[idx + 0] = (unsigned char)(RGBGetRValue(c) * bs);
            out[idx + 1] = (unsigned char)(RGBGetBValue(c) * bs);
            out[idx + 2] = (unsigned char)(RGBGetGValue(c) * bs);
        }
    }
}

/*---------------------------------------------------------*\
| Constructor / Destructor                                  |
\*---------------------------------------------------------*/
LianLiUniHubSLInfinityController::LianLiUniHubSLInfinityController(hid_device* dev_handle, const char* path, std::string dev_name)
{
    dev      = dev_handle;
    location = path;
    name     = dev_name;

    /*---------------------------------------------------------*\
    | Start every zone in a static, off state. That way the     |
    | first time we update a zone, we can safely replay its     |
    | partner zone without sending garbage data.                |
    \*---------------------------------------------------------*/
    memset(zone_color_cache, 0x00, sizeof(zone_color_cache));

    for(int i = 0; i < UNIHUB_SLINF_CHANNEL_COUNT; i++)
    {
        zone_effect_cache[i][0] = (unsigned char)UNIHUB_SLINF_LED_MODE_STATIC_COLOR;
        zone_effect_cache[i][1] = (unsigned char)UNIHUB_SLINF_LED_SPEED_000;
        zone_effect_cache[i][2] = (unsigned char)UNIHUB_SLINF_LED_DIRECTION_LTR;
        zone_effect_cache[i][3] = (unsigned char)UNIHUB_SLINF_LED_BRIGHTNESS_000;
    }

    is_merged = false;
}

LianLiUniHubSLInfinityController::~LianLiUniHubSLInfinityController()
{
    hid_close(dev);
}

/*---------------------------------------------------------*\
| Device info                                               |
\*---------------------------------------------------------*/
std::string LianLiUniHubSLInfinityController::GetDeviceLocation()
{
    return("HID: " + location);
}

std::string LianLiUniHubSLInfinityController::GetFirmwareVersionString()
{
    wchar_t product_string[40];

    if(hid_get_product_string(dev, product_string, 40) != 0)
    {
        return "";
    }

    std::string s = StringUtils::wstring_to_string(product_string);
    return s.substr(s.find_last_of("-") + 1, 4);
}

std::string LianLiUniHubSLInfinityController::GetName()
{
    return name;
}

std::string LianLiUniHubSLInfinityController::GetSerialString()
{
    wchar_t serial_string[128];

    if(hid_get_serial_number_string(dev, serial_string, 128) != 0)
    {
        return "";
    }

    return StringUtils::wstring_to_string(serial_string);
}

/*---------------------------------------------------------*\
| Protocol primitives                                       |
\*---------------------------------------------------------*/

void LianLiUniHubSLInfinityController::SendColorData(unsigned char channel, unsigned int num_leds, unsigned char* led_data)
{
    /*---------------------------------------------------------*\
    | Color packets use 0x30 as the base address. That gives    |
    | us: Port 1 Inner = 0x30, Port 1 Outer = 0x31, etc.       |
    \*---------------------------------------------------------*/
    unsigned char usb_buf[353];
    memset(usb_buf, 0x00, sizeof(usb_buf));

    usb_buf[0x00] = UNIHUB_SLINF_TRANSACTION_ID;
    usb_buf[0x01] = 0x30 + channel;
    memcpy(&usb_buf[0x02], led_data, num_leds * 3);

    hid_write(dev, usb_buf, sizeof(usb_buf));
    std::this_thread::sleep_for(5ms);
}

void LianLiUniHubSLInfinityController::SendEffectStage(unsigned char channel, unsigned char effect, unsigned char speed, unsigned int direction, unsigned int brightness)
{
    /*---------------------------------------------------------*\
    | Effect packets use 0x10 instead of 0x30 as the base       |
    | address, but the channel layout is the same.              |
    \*---------------------------------------------------------*/
    unsigned char usb_buf[65];
    memset(usb_buf, 0x00, sizeof(usb_buf));

    usb_buf[0x00] = UNIHUB_SLINF_TRANSACTION_ID;
    usb_buf[0x01] = 0x10 + channel;
    usb_buf[0x02] = effect;
    usb_buf[0x03] = speed;
    usb_buf[0x04] = direction;
    usb_buf[0x05] = brightness;

    hid_write(dev, usb_buf, sizeof(usb_buf));
    std::this_thread::sleep_for(5ms);
}

void LianLiUniHubSLInfinityController::SendGlobalTrigger()
{
    /*---------------------------------------------------------*\
    | Once all the zones are staged, this tells the controller  |
    | to push everything to the LEDs at once.                   |
    \*---------------------------------------------------------*/
    unsigned char usb_buf[65];
    memset(usb_buf, 0x00, sizeof(usb_buf));

    usb_buf[0x00] = UNIHUB_SLINF_TRANSACTION_ID;
    usb_buf[0x01] = 0x60;
    usb_buf[0x03] = 0x01;

    hid_write(dev, usb_buf, sizeof(usb_buf));
    std::this_thread::sleep_for(5ms);
}

void LianLiUniHubSLInfinityController::SendCachedZoneData(unsigned char channel)
{
    SendColorData(channel, UNIHUB_SLINF_CHAN_LED_COUNT, zone_color_cache[channel]);
    SendEffectStage(channel,
                    zone_effect_cache[channel][0],
                    zone_effect_cache[channel][1],
                    (unsigned int)zone_effect_cache[channel][2],
                    (unsigned int)zone_effect_cache[channel][3]);
}

void LianLiUniHubSLInfinityController::StagePortPair(unsigned char channel, unsigned int num_leds,
                                                      unsigned char* led_data, unsigned char effect,
                                                      unsigned char speed, unsigned int direction,
                                                      unsigned int brightness)
{
    /*---------------------------------------------------------*\
    | The controller expects both zones of a port staged before |
    | you fire a trigger, always even (inner) first then odd    |
    | (outer). We send new data to the changed zone and replay  |
    | the partner from its cache so we don't lose its state.    |
    \*---------------------------------------------------------*/
    unsigned char even_ch = channel & ~1u;
    unsigned char odd_ch  = even_ch + 1;

    if(channel == even_ch)
    {
        SendColorData(even_ch, num_leds, led_data);
        SendEffectStage(even_ch, effect, speed, direction, brightness);
        SendCachedZoneData(odd_ch);
    }
    else
    {
        SendCachedZoneData(even_ch);
        SendColorData(odd_ch, num_leds, led_data);
        SendEffectStage(odd_ch, effect, speed, direction, brightness);
    }
}

/*---------------------------------------------------------*\
| Zone setters                                              |
\*---------------------------------------------------------*/

void LianLiUniHubSLInfinityController::SetChannelLEDs(unsigned char channel, RGBColor* colors,
                                                       unsigned int num_colors,
                                                       unsigned char effect, unsigned char speed,
                                                       unsigned int brightness_hw)
{
    unsigned char led_data[UNIHUB_SLINF_CHAN_LED_COUNT * 3] = {};
    unsigned int  fan_idx = 0;
    unsigned int  led_idx;

    if(num_colors == 0)
    {
        return;
    }

    for(led_idx = 0; led_idx < num_colors; led_idx++)
    {
        if(led_idx > 0 && (led_idx % 16) == 0)
        {
            fan_idx++;
        }

        float bs  = CalcBrightnessScale(colors[led_idx]);
        int   pos = (int)((led_idx % 16 + fan_idx * 16) * 3);

        led_data[pos + 0] = (unsigned char)(RGBGetRValue(colors[led_idx]) * bs);
        led_data[pos + 1] = (unsigned char)(RGBGetBValue(colors[led_idx]) * bs);
        led_data[pos + 2] = (unsigned char)(RGBGetGValue(colors[led_idx]) * bs);
    }

    memcpy(zone_color_cache[channel], led_data, sizeof(led_data));
    zone_effect_cache[channel][0] = effect;
    zone_effect_cache[channel][1] = speed;
    zone_effect_cache[channel][2] = (unsigned char)UNIHUB_SLINF_LED_DIRECTION_LTR;
    zone_effect_cache[channel][3] = (unsigned char)brightness_hw;

    StagePortPair(channel, (fan_idx + 1) * 16, led_data, effect, speed, UNIHUB_SLINF_LED_DIRECTION_LTR, brightness_hw);
}

void LianLiUniHubSLInfinityController::SetChannelMode(unsigned char channel, const mode& m, unsigned int num_fans)
{
    unsigned char led_data[UNIHUB_SLINF_CHAN_LED_COUNT * 3] = {};
    unsigned char spd;
    unsigned int  brt;

    if(!m.colors.empty())
    {
        BuildModeLEDData(led_data, m.colors);
    }

    spd = (unsigned char)SPEED_CODE[m.speed];
    brt = BRIGHTNESS_CODE[BrightnessIdx(m)];

    memcpy(zone_color_cache[channel], led_data, sizeof(led_data));
    zone_effect_cache[channel][0] = (unsigned char)m.value;
    zone_effect_cache[channel][1] = spd;
    zone_effect_cache[channel][2] = (unsigned char)m.direction;
    zone_effect_cache[channel][3] = (unsigned char)brt;

    StagePortPair(channel, (num_fans + 1) * 16, led_data, (unsigned char)m.value, spd, m.direction, brt);
}

void LianLiUniHubSLInfinityController::SetChannelModeInnerOnly(unsigned char inner_channel, const mode& m, unsigned int num_fans)
{
    /*---------------------------------------------------------*\
    | For Simultaneous effects we only stage the inner ring.    |
    | If we send anything to the outer ring too, the firmware   |
    | stops treating it as a slave and the rings fall out of    |
    | sync.                                                     |
    \*---------------------------------------------------------*/
    unsigned char led_data[UNIHUB_SLINF_CHAN_LED_COUNT * 3] = {};
    unsigned char spd;
    unsigned int  brt;

    if(!m.colors.empty())
    {
        BuildModeLEDData(led_data, m.colors);
    }

    spd = (unsigned char)SPEED_CODE[m.speed];
    brt = BRIGHTNESS_CODE[BrightnessIdx(m)];

    /*---------------------------------------------------------*\
    | We only update the inner ring cache. The outer ring is    |
    | auto-slaved by the hardware, so its cache entry can stay  |
    | as it was.                                                |
    \*---------------------------------------------------------*/
    memcpy(zone_color_cache[inner_channel], led_data, sizeof(led_data));
    zone_effect_cache[inner_channel][0] = (unsigned char)m.value;
    zone_effect_cache[inner_channel][1] = spd;
    zone_effect_cache[inner_channel][2] = (unsigned char)m.direction;
    zone_effect_cache[inner_channel][3] = (unsigned char)brt;

    SendColorData(inner_channel, (num_fans + 1) * 16, led_data);
    SendEffectStage(inner_channel, (unsigned char)m.value, spd, m.direction, brt);
}

void LianLiUniHubSLInfinityController::SetMergedMode(const mode& m)
{
    /*---------------------------------------------------------*\
    | Merged effects (Tier 3) work by putting channels 1-7 into |
    | "Slave" mode. We do that by sending value (0x32)          |
    | with brightness off to each of them, which is the signal  |
    | the firmware uses to detect Slave mode. After that, we    |
    | stage the actual effect on channel 0 as the master. One   |
    | trigger and the whole controller animates as one.         |
    \*---------------------------------------------------------*/
    unsigned char zero_data[UNIHUB_SLINF_CHAN_LED_COUNT * 3] = {};
    unsigned char master_data[UNIHUB_SLINF_CHAN_LED_COUNT * 3] = {};
    unsigned char ch;
    unsigned char spd;
    unsigned int  brt;

    for(ch = 1; ch < UNIHUB_SLINF_CHANNEL_COUNT; ch++)
    {
        SendColorData(ch, UNIHUB_SLINF_CHAN_LED_COUNT, zero_data);
        SendEffectStage(ch,
                        UNIHUB_SLINF_LED_MODE_RAINBOW_SIM,
                        UNIHUB_SLINF_LED_SPEED_050,
                        UNIHUB_SLINF_LED_DIRECTION_LTR,
                        UNIHUB_SLINF_LED_BRIGHTNESS_000);
    }

    if(!m.colors.empty())
    {
        BuildModeLEDData(master_data, m.colors);
    }

    spd = (unsigned char)SPEED_CODE[m.speed];
    brt = BRIGHTNESS_CODE[BrightnessIdx(m)];

    /*----------------------------------------------------------*\
    | We deliberately skip updating the channel 0 cache here.    |
    | The cache holds each zone's last non-merged state so that  |
    | SendGlobalReset() can replay it cleanly. If we stored the  |
    | merged effect code in the cache, the reset double-tap      |
    | would recommit the merged animation on channel 0 and the   |
    | hardware would never actually exit Merged mode.            |
    \*---------------------------------------------------------*/
    SendColorData(0, UNIHUB_SLINF_CHAN_LED_COUNT, master_data);
    SendEffectStage(0, (unsigned char)m.value, spd, m.direction, brt);

    SendGlobalTrigger();
    is_merged = true;
}

void LianLiUniHubSLInfinityController::SendGlobalReset()
{
    /*----------------------------------------------------------*\
    | Exiting Merged mode also requires a protocol. We           |
    | re-stage all 8 channels from their cache, going from the   |
    | highest address down to zero, so each channel individually |
    | exits Slave mode. After that, we fire the trigger twice.   |
    | The hardware needs that double-tap to accept the full      |
    | state change.                                              |
    \*----------------------------------------------------------*/
    for(int ch = (int)UNIHUB_SLINF_CHANNEL_COUNT - 1; ch >= 0; ch--)
    {
        SendCachedZoneData((unsigned char)ch);
    }

    SendGlobalTrigger();
    SendGlobalTrigger();    // Double-tap required by the hardware
    is_merged = false;
}


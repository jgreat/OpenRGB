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
#include <cmath>
#include <map>
#include <string>
#include "RGBController_Govee.h"

using namespace std::chrono_literals;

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
    GOVEE_MODE_DIRECT         = 0,
    GOVEE_MODE_STATIC         = 1,
    GOVEE_MODE_FADING         = 2,
    GOVEE_MODE_SPECTRUM_CYCLE = 3,
    GOVEE_MODE_MARQUEE        = 4,
    GOVEE_MODE_COVER_MARQUEE  = 5,
    GOVEE_MODE_ALTERNATING    = 6,
    GOVEE_MODE_PULSING        = 7,
    GOVEE_MODE_BREATHING      = 8,
    GOVEE_MODE_CANDLE         = 9,
    GOVEE_MODE_STARRY_NIGHT   = 10,
    GOVEE_MODE_SUPER_RAINBOW  = 11,
    GOVEE_MODE_RAINBOW_PULSE  = 12,
    GOVEE_MODE_RAINBOW_FLOW   = 13,
};

static RGBColor GoveeColorWheel(unsigned int hue)
{
    hue %= 360;

    unsigned char region    = hue / 60;
    unsigned int remainder  = (hue - (region * 60)) * 255 / 60;
    unsigned char q         = 255 - remainder;
    unsigned char t         = remainder;

    switch(region)
    {
        case 0:  return(ToRGBColor(255, t,   0));
        case 1:  return(ToRGBColor(q,   255, 0));
        case 2:  return(ToRGBColor(0,   255, t));
        case 3:  return(ToRGBColor(0,   q,   255));
        case 4:  return(ToRGBColor(t,   0,   255));
        default: return(ToRGBColor(255, 0,   q));
    }
}

static RGBColor GoveeScaleColor(RGBColor color, unsigned int scale)
{
    scale = std::min(scale, 100u);

    return(ToRGBColor((RGBGetRValue(color) * scale) / 100,
                      (RGBGetGValue(color) * scale) / 100,
                      (RGBGetBValue(color) * scale) / 100));
}

static RGBColor GoveeBlendColor(RGBColor color_1, RGBColor color_2, unsigned int amount)
{
    amount = std::min(amount, 100u);

    return(ToRGBColor(((RGBGetRValue(color_1) * (100 - amount)) + (RGBGetRValue(color_2) * amount)) / 100,
                      ((RGBGetGValue(color_1) * (100 - amount)) + (RGBGetGValue(color_2) * amount)) / 100,
                      ((RGBGetBValue(color_1) * (100 - amount)) + (RGBGetBValue(color_2) * amount)) / 100));
}

static unsigned int GoveeTriangleWave(unsigned int step, unsigned int period)
{
    step %= period;

    if(step < (period / 2))
    {
        return((step * 200) / period);
    }

    return(((period - step) * 200) / period);
}

RGBController_Govee::RGBController_Govee(GoveeController* controller_ptr)
{
    controller  = controller_ptr;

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

    mode Direct;
    Direct.name           = "Direct";
    Direct.value          = GOVEE_MODE_DIRECT;
    Direct.flags          = MODE_FLAG_HAS_PER_LED_COLOR | MODE_FLAG_HAS_BRIGHTNESS;
    Direct.brightness_min = 0;
    Direct.brightness_max = 100;
    Direct.brightness     = 100;
    Direct.color_mode     = MODE_COLORS_PER_LED;
    modes.push_back(Direct);

    mode Fading;
    Fading.name           = "Fading";
    Fading.value          = GOVEE_MODE_FADING;
    Fading.flags          = MODE_FLAG_HAS_MODE_SPECIFIC_COLOR | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_SPEED;
    Fading.speed_min      = 1;
    Fading.speed_max      = 100;
    Fading.speed          = 50;
    Fading.brightness_min = 0;
    Fading.brightness_max = 100;
    Fading.brightness     = 100;
    Fading.color_mode     = MODE_COLORS_MODE_SPECIFIC;
    Fading.colors_min     = 2;
    Fading.colors_max     = 2;
    Fading.colors.resize(2);
    modes.push_back(Fading);

    mode SpectrumCycle;
    SpectrumCycle.name           = "Spectrum Cycle";
    SpectrumCycle.value          = GOVEE_MODE_SPECTRUM_CYCLE;
    SpectrumCycle.flags          = MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_SPEED;
    SpectrumCycle.speed_min      = 1;
    SpectrumCycle.speed_max      = 100;
    SpectrumCycle.speed          = 50;
    SpectrumCycle.brightness_min = 0;
    SpectrumCycle.brightness_max = 100;
    SpectrumCycle.brightness     = 100;
    SpectrumCycle.color_mode     = MODE_COLORS_NONE;
    modes.push_back(SpectrumCycle);

    mode Marquee;
    Marquee.name           = "Marquee";
    Marquee.value          = GOVEE_MODE_MARQUEE;
    Marquee.flags          = MODE_FLAG_HAS_MODE_SPECIFIC_COLOR | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_SPEED;
    Marquee.speed_min      = 1;
    Marquee.speed_max      = 100;
    Marquee.speed          = 50;
    Marquee.brightness_min = 0;
    Marquee.brightness_max = 100;
    Marquee.brightness     = 100;
    Marquee.color_mode     = MODE_COLORS_MODE_SPECIFIC;
    Marquee.colors_min     = 1;
    Marquee.colors_max     = 1;
    Marquee.colors.resize(1);
    modes.push_back(Marquee);

    mode CoverMarquee;
    CoverMarquee.name           = "Cover Marquee";
    CoverMarquee.value          = GOVEE_MODE_COVER_MARQUEE;
    CoverMarquee.flags          = MODE_FLAG_HAS_MODE_SPECIFIC_COLOR | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_SPEED;
    CoverMarquee.speed_min      = 1;
    CoverMarquee.speed_max      = 100;
    CoverMarquee.speed          = 50;
    CoverMarquee.brightness_min = 0;
    CoverMarquee.brightness_max = 100;
    CoverMarquee.brightness     = 100;
    CoverMarquee.color_mode     = MODE_COLORS_MODE_SPECIFIC;
    CoverMarquee.colors_min     = 1;
    CoverMarquee.colors_max     = 1;
    CoverMarquee.colors.resize(1);
    modes.push_back(CoverMarquee);

    mode Alternating;
    Alternating.name           = "Alternating";
    Alternating.value          = GOVEE_MODE_ALTERNATING;
    Alternating.flags          = MODE_FLAG_HAS_MODE_SPECIFIC_COLOR | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_SPEED;
    Alternating.speed_min      = 1;
    Alternating.speed_max      = 100;
    Alternating.speed          = 50;
    Alternating.brightness_min = 0;
    Alternating.brightness_max = 100;
    Alternating.brightness     = 100;
    Alternating.color_mode     = MODE_COLORS_MODE_SPECIFIC;
    Alternating.colors_min     = 2;
    Alternating.colors_max     = 2;
    Alternating.colors.resize(2);
    modes.push_back(Alternating);

    mode Pulsing;
    Pulsing.name           = "Pulsing";
    Pulsing.value          = GOVEE_MODE_PULSING;
    Pulsing.flags          = MODE_FLAG_HAS_MODE_SPECIFIC_COLOR | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_SPEED;
    Pulsing.speed_min      = 1;
    Pulsing.speed_max      = 100;
    Pulsing.speed          = 50;
    Pulsing.brightness_min = 0;
    Pulsing.brightness_max = 100;
    Pulsing.brightness     = 100;
    Pulsing.color_mode     = MODE_COLORS_MODE_SPECIFIC;
    Pulsing.colors_min     = 1;
    Pulsing.colors_max     = 1;
    Pulsing.colors.resize(1);
    modes.push_back(Pulsing);

    mode Breathing;
    Breathing.name           = "Breathing";
    Breathing.value          = GOVEE_MODE_BREATHING;
    Breathing.flags          = MODE_FLAG_HAS_MODE_SPECIFIC_COLOR | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_SPEED;
    Breathing.speed_min      = 1;
    Breathing.speed_max      = 100;
    Breathing.speed          = 50;
    Breathing.brightness_min = 0;
    Breathing.brightness_max = 100;
    Breathing.brightness     = 100;
    Breathing.color_mode     = MODE_COLORS_MODE_SPECIFIC;
    Breathing.colors_min     = 1;
    Breathing.colors_max     = 1;
    Breathing.colors.resize(1);
    modes.push_back(Breathing);

    mode Candle;
    Candle.name           = "Candle";
    Candle.value          = GOVEE_MODE_CANDLE;
    Candle.flags          = MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_SPEED;
    Candle.speed_min      = 1;
    Candle.speed_max      = 100;
    Candle.speed          = 50;
    Candle.brightness_min = 0;
    Candle.brightness_max = 100;
    Candle.brightness     = 100;
    Candle.color_mode     = MODE_COLORS_NONE;
    modes.push_back(Candle);

    mode StarryNight;
    StarryNight.name           = "Starry Night";
    StarryNight.value          = GOVEE_MODE_STARRY_NIGHT;
    StarryNight.flags          = MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_SPEED;
    StarryNight.speed_min      = 1;
    StarryNight.speed_max      = 100;
    StarryNight.speed          = 50;
    StarryNight.brightness_min = 0;
    StarryNight.brightness_max = 100;
    StarryNight.brightness     = 100;
    StarryNight.color_mode     = MODE_COLORS_NONE;
    modes.push_back(StarryNight);

    mode SuperRainbow;
    SuperRainbow.name           = "Super Rainbow";
    SuperRainbow.value          = GOVEE_MODE_SUPER_RAINBOW;
    SuperRainbow.flags          = MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_SPEED;
    SuperRainbow.speed_min      = 1;
    SuperRainbow.speed_max      = 100;
    SuperRainbow.speed          = 50;
    SuperRainbow.brightness_min = 0;
    SuperRainbow.brightness_max = 100;
    SuperRainbow.brightness     = 100;
    SuperRainbow.color_mode     = MODE_COLORS_NONE;
    modes.push_back(SuperRainbow);

    mode RainbowPulse;
    RainbowPulse.name           = "Rainbow Pulse";
    RainbowPulse.value          = GOVEE_MODE_RAINBOW_PULSE;
    RainbowPulse.flags          = MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_SPEED;
    RainbowPulse.speed_min      = 1;
    RainbowPulse.speed_max      = 100;
    RainbowPulse.speed          = 50;
    RainbowPulse.brightness_min = 0;
    RainbowPulse.brightness_max = 100;
    RainbowPulse.brightness     = 100;
    RainbowPulse.color_mode     = MODE_COLORS_NONE;
    modes.push_back(RainbowPulse);

    mode RainbowFlow;
    RainbowFlow.name           = "Rainbow Flow";
    RainbowFlow.value          = GOVEE_MODE_RAINBOW_FLOW;
    RainbowFlow.flags          = MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_SPEED;
    RainbowFlow.speed_min      = 1;
    RainbowFlow.speed_max      = 100;
    RainbowFlow.speed          = 50;
    RainbowFlow.brightness_min = 0;
    RainbowFlow.brightness_max = 100;
    RainbowFlow.brightness     = 100;
    RainbowFlow.color_mode     = MODE_COLORS_NONE;
    modes.push_back(RainbowFlow);

    SetupZones();

    keepalive_thread_run    = 1;
    effect_step             = 0;
    last_update_time        = std::chrono::steady_clock::now();
    last_effect_time        = last_update_time;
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
}

void RGBController_Govee::DeviceUpdateLEDs()
{
    last_update_time = std::chrono::steady_clock::now();

    if(modes[active_mode].color_mode == MODE_COLORS_PER_LED)
    {
        if(!colors.empty())
        {
            unsigned int red = 0;
            unsigned int grn = 0;
            unsigned int blu = 0;

            for(unsigned int led_idx = 0; led_idx < colors.size(); led_idx++)
            {
                red += RGBGetRValue(colors[led_idx]);
                grn += RGBGetGValue(colors[led_idx]);
                blu += RGBGetBValue(colors[led_idx]);
            }

            controller->SetBrightness(modes[active_mode].brightness);
            controller->SetColor((unsigned char)(red / colors.size()),
                                 (unsigned char)(grn / colors.size()),
                                 (unsigned char)(blu / colors.size()));
        }
    }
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
    effect_step = 0;
    last_effect_time = std::chrono::steady_clock::now();

    if(modes[active_mode].value == GOVEE_MODE_STATIC)
    {
        unsigned char red = RGBGetRValue(modes[active_mode].colors[0]);
        unsigned char grn = RGBGetGValue(modes[active_mode].colors[0]);
        unsigned char blu = RGBGetBValue(modes[active_mode].colors[0]);
        controller->SetColor(red, grn, blu);
        controller->SetBrightness(modes[active_mode].brightness);
    }
    else if(modes[active_mode].value == GOVEE_MODE_DIRECT)
    {
        DeviceUpdateLEDs();
    }
    else
    {
        controller->SetBrightness(modes[active_mode].brightness);
        ApplyEffectFrame();
    }
}

void RGBController_Govee::SendWholeDeviceColor(RGBColor color)
{
    controller->SetColor(RGBGetRValue(color), RGBGetGValue(color), RGBGetBValue(color));
    last_update_time = std::chrono::steady_clock::now();
}

void RGBController_Govee::ApplyEffectFrame()
{
    RGBColor color = 0;

    if(modes[active_mode].value == GOVEE_MODE_BREATHING)
    {
        const double phase = (double)(effect_step % 100) / 100.0;
        const double wave  = (1.0 - std::cos(phase * 6.28318530717958647692)) / 2.0;
        color = GoveeScaleColor(modes[active_mode].colors[0], (unsigned int)(wave * 100.0));
    }
    else if(modes[active_mode].value == GOVEE_MODE_FADING)
    {
        color = GoveeBlendColor(modes[active_mode].colors[0], modes[active_mode].colors[1], GoveeTriangleWave(effect_step, 100));
    }
    else if(modes[active_mode].value == GOVEE_MODE_SPECTRUM_CYCLE)
    {
        color = GoveeColorWheel((effect_step * 3) % 360);
    }
    else if(modes[active_mode].value == GOVEE_MODE_MARQUEE)
    {
        color = ((effect_step / 4) % 2) ? modes[active_mode].colors[0] : 0;
    }
    else if(modes[active_mode].value == GOVEE_MODE_COVER_MARQUEE)
    {
        color = GoveeScaleColor(modes[active_mode].colors[0], (effect_step % 20) * 5);
    }
    else if(modes[active_mode].value == GOVEE_MODE_ALTERNATING)
    {
        color = ((effect_step / 8) % 2) ? modes[active_mode].colors[0] : modes[active_mode].colors[1];
    }
    else if(modes[active_mode].value == GOVEE_MODE_PULSING)
    {
        color = ((effect_step / 6) % 2) ? modes[active_mode].colors[0] : 0;
    }
    else if(modes[active_mode].value == GOVEE_MODE_CANDLE)
    {
        const unsigned int flicker = 55 + (((effect_step * 37) + ((effect_step / 3) * 17)) % 45);
        color = GoveeScaleColor(ToRGBColor(255, 96, 12), flicker);
    }
    else if(modes[active_mode].value == GOVEE_MODE_STARRY_NIGHT)
    {
        color = ((effect_step % 23) == 0) ? ToRGBColor(180, 220, 255) : ToRGBColor(5, 12, 48);
    }
    else if(modes[active_mode].value == GOVEE_MODE_SUPER_RAINBOW)
    {
        color = GoveeColorWheel((effect_step * 12) % 360);
    }
    else if(modes[active_mode].value == GOVEE_MODE_RAINBOW_PULSE)
    {
        color = GoveeScaleColor(GoveeColorWheel((effect_step * 5) % 360), 20 + GoveeTriangleWave(effect_step, 80));
    }
    else if(modes[active_mode].value == GOVEE_MODE_RAINBOW_FLOW)
    {
        color = GoveeColorWheel((effect_step * 7) % 360);
    }
    else
    {
        return;
    }

    SendWholeDeviceColor(color);
    effect_step++;
}

void RGBController_Govee::KeepaliveThread()
{
    while(keepalive_thread_run.load())
    {
        const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

        if(modes[active_mode].value != GOVEE_MODE_STATIC && modes[active_mode].value != GOVEE_MODE_DIRECT)
        {
            const unsigned int speed = std::max(1u, modes[active_mode].speed);
            const std::chrono::milliseconds interval(510 - (speed * 5));

            if((now - last_effect_time) > interval)
            {
                ApplyEffectFrame();
                last_effect_time = now;
            }
        }
        else if((now - last_update_time) > std::chrono::seconds(30))
        {
            DeviceUpdateLEDs();
        }

        std::this_thread::sleep_for(50ms);
    }
}

/*---------------------------------------------------------*\
| RGBController_LianLiUniHubSLInfinity.cpp                  |
|                                                           |
|   RGBController for Lian Li SL Infinity Uni Hub           |
|                                                           |
|   Pau Verdeguer                               13 May 2025 |
|   Simon McKenna                               21 Oct 2023 |
|   Will Kennedy                                17 Jan 2023 |
|   Oliver P                                    26 Apr 2022 |
|   Credit to Luca Lovisa for original work.                |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include <string>
#include "RGBController_LianLiUniHubSLInfinity.h"

/**------------------------------------------------------------------*\
    @name Lian Li Uni Hub SL Infinity
    @type USB
    @save :x:
    @direct :rotating_light:
    @effects :white_check_mark:
    @detectors DetectLianLiUniHubSLInfinity
    @comment
\*-------------------------------------------------------------------*/

/*---------------------------------------------------------*\
| Speed and brightness lookup tables                        |
\*---------------------------------------------------------*/
static const unsigned char SLINF_SPEED_CODES[5] =
{
    UNIHUB_SLINF_LED_SPEED_000,
    UNIHUB_SLINF_LED_SPEED_025,
    UNIHUB_SLINF_LED_SPEED_050,
    UNIHUB_SLINF_LED_SPEED_075,
    UNIHUB_SLINF_LED_SPEED_100,
};

static const unsigned int SLINF_BRIGHTNESS_CODES[5] =
{
    UNIHUB_SLINF_LED_BRIGHTNESS_000,
    UNIHUB_SLINF_LED_BRIGHTNESS_025,
    UNIHUB_SLINF_LED_BRIGHTNESS_050,
    UNIHUB_SLINF_LED_BRIGHTNESS_075,
    UNIHUB_SLINF_LED_BRIGHTNESS_100,
};

/*---------------------------------------------------------*\
| Maps a mode's brightness value to a 0-4 index into        |
| SLINF_BRIGHTNESS_CODES. If brightness_max isn't set, we   |
| default to full brightness.                               |
\*---------------------------------------------------------*/
static unsigned int slinf_brightness_idx(const mode& m)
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
| Per-LED mode parameters.                                  |
|                                                           |
| For Breathing, the hardware drives the fade animation, so |
| we pass brightness as a hardware code and send the color  |
| values at full scale.                                     |
|                                                           |
| For Custom, there's no hardware dimming, so we bake the   |
| brightness directly into the color values instead.        |
\*---------------------------------------------------------*/
struct PerLEDParams
{
    unsigned char effect;
    unsigned char speed;
    unsigned int  brightness_hw;
};

static PerLEDParams slinf_per_led_params(const mode& m)
{
    PerLEDParams p;
    unsigned int brt_idx;
    unsigned int spd_idx;

    if(m.value == UNIHUB_SLINF_LED_MODE_BREATHING)
    {
        brt_idx    = slinf_brightness_idx(m);
        spd_idx    = (m.speed < 5) ? m.speed : 2u;
        p.effect       = (unsigned char)UNIHUB_SLINF_LED_MODE_BREATHING;
        p.speed        = SLINF_SPEED_CODES[spd_idx];
        p.brightness_hw = SLINF_BRIGHTNESS_CODES[brt_idx];
        return p;
    }

    /*---------------------------------------------------------*\
    | Custom and STATIC_COLOR: bake brightness directly into    |
    | the color values since there's no hardware dimming here.  |
    \*---------------------------------------------------------*/
    p.effect        = (unsigned char)UNIHUB_SLINF_LED_MODE_STATIC_COLOR;
    p.speed         = (unsigned char)UNIHUB_SLINF_LED_SPEED_000;
    p.brightness_hw = (unsigned int)UNIHUB_SLINF_LED_BRIGHTNESS_100;
    return p;
}

/*---------------------------------------------------------*\
| Ring routing helpers.                                     |
| Even zone indices are Inner Rings (0x30, 0x32, ...).      |
| Odd  zone indices are Outer Rings (0x31, 0x33, ...).      |
\*---------------------------------------------------------*/
static bool IsInnerChannel(int zone_idx)
{
    return (zone_idx % 2 == 0);
}

static int InnerChannelOf(int zone_idx)
{
    return IsInnerChannel(zone_idx) ? zone_idx : zone_idx - 1;
}

/*---------------------------------------------------------*\
| Double Arc only works correctly on the inner ring.        |
| Sending it to the outer ring won't produce anything       |
| visible, so we skip it there.                             |
\*---------------------------------------------------------*/
static bool IsInnerOnlyEffect(unsigned char v)
{
    switch(v)
    {
        case UNIHUB_SLINF_LED_MODE_DOUBLE_ARC:
            return true;
        default:
            return false;
    }
}

/*---------------------------------------------------------*\
| Reflect only works correctly on the outer ring.           |
| Sending it to the inner ring won't produce anything       |
| visible, so we skip it there.                             |
\*---------------------------------------------------------*/
static bool IsOuterOnlyEffect(unsigned char v)
{
    switch(v)
    {
        case UNIHUB_SLINF_LED_MODE_REFLECT:
            return true;
        default:
            return false;
    }
}

/*---------------------------------------------------------*\
| Simultaneous effects must go to the inner ring only. The  |
| hardware then automatically mirrors the animation to the  |
| outer ring. Sending anything to the outer ring too will   |
| not work.                                                 |
\*---------------------------------------------------------*/
static bool IsSimultaneousEffect(unsigned char v)
{
    switch(v)
    {
        case UNIHUB_SLINF_LED_MODE_RAINBOW_SIM:
        case UNIHUB_SLINF_LED_MODE_RAINBOW_MORPH_SIM:
        case UNIHUB_SLINF_LED_MODE_WARNING_SIM:
        case UNIHUB_SLINF_LED_MODE_VOICE_SIM:
        case UNIHUB_SLINF_LED_MODE_MIXING_SIM:
        case UNIHUB_SLINF_LED_MODE_STACK_SIM:
        case UNIHUB_SLINF_LED_MODE_TIDE_SIM:
        case UNIHUB_SLINF_LED_MODE_SCAN_SIM:
        case UNIHUB_SLINF_LED_MODE_DOOR_SIM:
        case UNIHUB_SLINF_LED_MODE_ELECTRIC_CURRENT_SIM:
        case UNIHUB_SLINF_LED_MODE_HEART_BEAT_SIM:
        case UNIHUB_SLINF_LED_MODE_HEART_BEAT_RUNWAY_SIM:
        case UNIHUB_SLINF_LED_MODE_MOP_UP_SIM:
            return true;
        default:
            return false;
    }
}

/*---------------------------------------------------------*\
| Merged effects animate across every fan as a single       |
| continuous strip. They need special handling to set up    |
| the master/slave chain across all channels.               |
\*---------------------------------------------------------*/
static bool IsMergedEffect(unsigned char v)
{
    switch(v)
    {
        case UNIHUB_SLINF_LED_MODE_RUNWAY_MERGED:
        case UNIHUB_SLINF_LED_MODE_MOP_UP_MERGED:
        case UNIHUB_SLINF_LED_MODE_MIXING_MERGED:
        case UNIHUB_SLINF_LED_MODE_STACK_MERGED:
        case UNIHUB_SLINF_LED_MODE_TIDE_MERGED:
        case UNIHUB_SLINF_LED_MODE_SCAN_MERGED:
        case UNIHUB_SLINF_LED_MODE_DOOR_MERGED:
        case UNIHUB_SLINF_LED_MODE_HEART_BEAT_RUNWAY_MERGED:
        case UNIHUB_SLINF_LED_MODE_ELECTRIC_CURRENT_MERGED:
            return true;
        default:
            return false;
    }
}

/*---------------------------------------------------------*\
| Constructor / Destructor                                  |
\*---------------------------------------------------------*/
RGBController_LianLiUniHubSLInfinity::RGBController_LianLiUniHubSLInfinity(LianLiUniHubSLInfinityController* controller_ptr)
{
    controller           = controller_ptr;
    initial_update_done  = false;

    name        = controller->GetName();
    vendor      = "Lian Li";
    type        = DEVICE_TYPE_COOLER;
    description = "Lian Li Uni Hub - SL Infinity";
    version     = controller->GetFirmwareVersionString();
    location    = controller->GetDeviceLocation();
    serial      = controller->GetSerialString();

    mode Custom;
    Custom.name                 = "Custom";
    Custom.value                = UNIHUB_SLINF_LED_MODE_STATIC_COLOR;
    Custom.flags                = MODE_FLAG_HAS_PER_LED_COLOR;
    Custom.color_mode           = MODE_COLORS_PER_LED;
    modes.push_back(Custom);

    mode Breathing;
    Breathing.name              = "Breathing";
    Breathing.value             = UNIHUB_SLINF_LED_MODE_BREATHING;
    Breathing.flags             = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_PER_LED_COLOR;
    Breathing.speed_min         = 0;
    Breathing.speed_max         = 4;
    Breathing.speed             = 2;
    Breathing.color_mode        = MODE_COLORS_PER_LED;
    modes.push_back(Breathing);

    mode NewMode;
    NewMode.brightness_min      = 0;
    NewMode.brightness_max      = 4;
    NewMode.brightness          = 4;
    NewMode.speed_min           = 0;
    NewMode.speed_max           = 4;
    NewMode.speed               = 2;
    NewMode.direction           = UNIHUB_SLINF_LED_DIRECTION_LTR;

    /*---------------------------------------------------------*\
    | Group 1: 0 colors, Speed, Direction                       |
    \*---------------------------------------------------------*/
    NewMode.flags               = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_DIRECTION_LR;
    NewMode.color_mode          = MODE_COLORS_NONE;
    NewMode.colors_min          = 0;
    NewMode.colors_max          = 0;
    NewMode.name = "Rainbow";                      NewMode.value = UNIHUB_SLINF_LED_MODE_RAINBOW;         modes.push_back(NewMode);
    //NewMode.name = "Simultaneous Rainbow"; NewMode.value = UNIHUB_SLINF_LED_MODE_RAINBOW_SIM; modes.push_back(NewMode); (NOT REALLY NEEDED, WORKS SAME AS INDIVIDUAL)
    NewMode.name = "Meteor Rainbow";               NewMode.value = UNIHUB_SLINF_LED_MODE_METEOR_RAINBOW;   modes.push_back(NewMode);

    /*---------------------------------------------------------*\
    | Group 2: 0 colors, Speed, No Direction                    |
    \*---------------------------------------------------------*/
    NewMode.flags               = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS;
    NewMode.name = "Rainbow Morph";                NewMode.value = UNIHUB_SLINF_LED_MODE_RAINBOW_MORPH;    modes.push_back(NewMode);
    //NewMode.name = "Simultaneous Rainbow Morph"; NewMode.value = UNIHUB_SLINF_LED_MODE_RAINBOW_MORPH_SIM; modes.push_back(NewMode); (NOT REALLY NEEDED, WORKS SAME AS INDIVIDUAL)
    NewMode.name = "Breathing Rainbow";            NewMode.value = UNIHUB_SLINF_LED_MODE_BREATHING_RAINBOW; modes.push_back(NewMode);

    /*---------------------------------------------------------*\
    | Group 4: 4 colors, Speed, No Direction                    |
    \*---------------------------------------------------------*/
    NewMode.colors_min          = 4;
    NewMode.colors_max          = 4;
    NewMode.colors.resize(4);
    NewMode.color_mode          = MODE_COLORS_MODE_SPECIFIC;
    NewMode.flags               = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    NewMode.name = "Mop Up";                         NewMode.value = UNIHUB_SLINF_LED_MODE_MOP_UP;                  modes.push_back(NewMode);
    NewMode.name = "Simultaneous Mop Up";            NewMode.value = UNIHUB_SLINF_LED_MODE_MOP_UP_SIM;              modes.push_back(NewMode);
    NewMode.name = "Warning";                        NewMode.value = UNIHUB_SLINF_LED_MODE_WARNING;                 modes.push_back(NewMode);
    NewMode.name = "Simultaneous Warning";           NewMode.value = UNIHUB_SLINF_LED_MODE_WARNING_SIM;             modes.push_back(NewMode);
    NewMode.name = "Tide";                           NewMode.value = UNIHUB_SLINF_LED_MODE_TIDE;                    modes.push_back(NewMode);
    //NewMode.name = "Simultaneous Tide"; NewMode.value = UNIHUB_SLINF_LED_MODE_TIDE_SIM; modes.push_back(NewMode); (NOT REALLY NEEDED, WORKS SAME AS INDIVIDUAL)
    NewMode.name = "Double Meteor";                  NewMode.value = UNIHUB_SLINF_LED_MODE_DOUBLE_METEOR;           modes.push_back(NewMode);
    NewMode.name = "Door";                           NewMode.value = UNIHUB_SLINF_LED_MODE_DOOR;                    modes.push_back(NewMode);
    //NewMode.name = "Simultaneous Door"; NewMode.value = UNIHUB_SLINF_LED_MODE_DOOR_SIM; modes.push_back(NewMode); (NOT REALLY NEEDED, WORKS SAME AS INDIVIDUAL)
    NewMode.name = "Simultaneous Electric Current";  NewMode.value = UNIHUB_SLINF_LED_MODE_ELECTRIC_CURRENT_SIM;   modes.push_back(NewMode);

    /*---------------------------------------------------------*\
    | Group 5: 4 colors, Speed, Direction                       |
    \*---------------------------------------------------------*/
    NewMode.flags               = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_DIRECTION_LR | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    NewMode.name = "Color Cycle";                    NewMode.value = UNIHUB_SLINF_LED_MODE_COLOR_CYCLE;             modes.push_back(NewMode);
    NewMode.name = "Meteor";                         NewMode.value = UNIHUB_SLINF_LED_MODE_METEOR;                  modes.push_back(NewMode);
    NewMode.name = "Voice";                          NewMode.value = UNIHUB_SLINF_LED_MODE_VOICE;                   modes.push_back(NewMode);
    NewMode.name = "Disco";                          NewMode.value = UNIHUB_SLINF_LED_MODE_DISCO;                   modes.push_back(NewMode);
    NewMode.name = "Return Arc";                     NewMode.value = UNIHUB_SLINF_LED_MODE_RETURN_ARC;              modes.push_back(NewMode);
    NewMode.name = "Double Arc (Inner Only)";        NewMode.value = UNIHUB_SLINF_LED_MODE_DOUBLE_ARC;              modes.push_back(NewMode);

    /*---------------------------------------------------------*\
    | Group 6: 2 colors, Speed, Direction                       |
    \*---------------------------------------------------------*/
    NewMode.colors_min          = 2;
    NewMode.colors_max          = 2;
    NewMode.colors.resize(2);
    //NewMode.name = "Simultaneous Voice"; NewMode.value = UNIHUB_SLINF_LED_MODE_VOICE_SIM; modes.push_back(NewMode); (NOT REALLY NEEDED, WORKS SAME AS INDIVIDUAL)
    NewMode.name = "Taichi";                         NewMode.value = UNIHUB_SLINF_LED_MODE_TAICHI;                  modes.push_back(NewMode);
    NewMode.name = "Lottery";                        NewMode.value = UNIHUB_SLINF_LED_MODE_LOTTERY;                 modes.push_back(NewMode);
    NewMode.name = "Stack";                          NewMode.value = UNIHUB_SLINF_LED_MODE_STACK;                   modes.push_back(NewMode);
    //NewMode.name = "Simultaneous Stack"; NewMode.value = UNIHUB_SLINF_LED_MODE_STACK_SIM; modes.push_back(NewMode); (NOT REALLY NEEDED, WORKS SAME AS INDIVIDUAL)
    NewMode.name = "Meteor Contest";                 NewMode.value = UNIHUB_SLINF_LED_MODE_METEOR_CONTEST;          modes.push_back(NewMode);

    /*---------------------------------------------------------*\
    | Group 7: 2 colors, Speed, No Direction                    |
    \*---------------------------------------------------------*/
    NewMode.flags               = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    NewMode.name = "Runway";                         NewMode.value = UNIHUB_SLINF_LED_MODE_RUNWAY;                  modes.push_back(NewMode);
    NewMode.name = "Mixing";                         NewMode.value = UNIHUB_SLINF_LED_MODE_MIXING;                  modes.push_back(NewMode);
    //NewMode.name = "Simultaneous Mixing"; NewMode.value = UNIHUB_SLINF_LED_MODE_MIXING_SIM; modes.push_back(NewMode); (NOT REALLY NEEDED, WORKS SAME AS INDIVIDUAL)
    NewMode.name = "Meteor Mix";                     NewMode.value = UNIHUB_SLINF_LED_MODE_METEOR_MIX;              modes.push_back(NewMode);

    /*---------------------------------------------------------*\
    | Group 8: 1 color, Speed, No Direction                     |
    \*---------------------------------------------------------*/
    NewMode.flags               = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    NewMode.colors_min          = 1;
    NewMode.colors_max          = 1;
    NewMode.colors.resize(1);
    NewMode.name = "Heart Beat";                     NewMode.value = UNIHUB_SLINF_LED_MODE_HEART_BEAT;              modes.push_back(NewMode);
    NewMode.name = "Simultaneous Heart Beat";        NewMode.value = UNIHUB_SLINF_LED_MODE_HEART_BEAT_SIM;          modes.push_back(NewMode);
    NewMode.name = "Scan";                           NewMode.value = UNIHUB_SLINF_LED_MODE_SCAN;                    modes.push_back(NewMode);
    //NewMode.name = "Simultaneous Scan"; NewMode.value = UNIHUB_SLINF_LED_MODE_SCAN_SIM; modes.push_back(NewMode); (NOT REALLY NEEDED, WORKS SAME AS INDIVIDUAL)
    NewMode.name = "Reflect (Outer Only)";           NewMode.value = UNIHUB_SLINF_LED_MODE_REFLECT;                 modes.push_back(NewMode);

    /*---------------------------------------------------------*\
    | Group 9: 1 color, Speed, Direction                        |
    \*---------------------------------------------------------*/
    NewMode.flags               = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_DIRECTION_LR | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    NewMode.name = "Heart Beat Runway";              NewMode.value = UNIHUB_SLINF_LED_MODE_HEART_BEAT_RUNWAY;       modes.push_back(NewMode);
    NewMode.name = "Simultaneous Heart Beat Runway"; NewMode.value = UNIHUB_SLINF_LED_MODE_HEART_BEAT_RUNWAY_SIM;   modes.push_back(NewMode);

    /*---------------------------------------------------------*\
    | Group M: Merged / Global effects (Tier 3).                |
    | A single animation spans all fans across the entire       |
    | controller, Port 1 through 4. Selecting any Merged effect |
    | applies it to everything. The hardware un-merges          |
    | automatically when you switch to any other mode.          |
    \*---------------------------------------------------------*/

    /*---------------------------------------------------------*\
    | Merged: 2 colors, Speed, No Direction                     |
    \*---------------------------------------------------------*/
    NewMode.flags               = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    NewMode.colors_min          = 2;
    NewMode.colors_max          = 2;
    NewMode.colors.resize(2);
    NewMode.name = "Merged Runway";                  NewMode.value = UNIHUB_SLINF_LED_MODE_RUNWAY_MERGED;           modes.push_back(NewMode);
    NewMode.name = "Merged Mixing";                  NewMode.value = UNIHUB_SLINF_LED_MODE_MIXING_MERGED;           modes.push_back(NewMode);
    NewMode.name = "Merged Scan";                    NewMode.value = UNIHUB_SLINF_LED_MODE_SCAN_MERGED;             modes.push_back(NewMode);

    /*---------------------------------------------------------*\
    | Merged: 2 colors, Speed, Direction                        |
    \*---------------------------------------------------------*/
    NewMode.flags               = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_DIRECTION_LR | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    NewMode.name = "Merged Stack";                   NewMode.value = UNIHUB_SLINF_LED_MODE_STACK_MERGED;            modes.push_back(NewMode);

    /*---------------------------------------------------------*\
    | Merged: 4 colors, Speed, No Direction                     |
    \*---------------------------------------------------------*/
    NewMode.flags               = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    NewMode.colors_min          = 4;
    NewMode.colors_max          = 4;
    NewMode.colors.resize(4);
    NewMode.name = "Merged Mop Up";                  NewMode.value = UNIHUB_SLINF_LED_MODE_MOP_UP_MERGED;           modes.push_back(NewMode);
    NewMode.name = "Merged Tide";                    NewMode.value = UNIHUB_SLINF_LED_MODE_TIDE_MERGED;             modes.push_back(NewMode);
    NewMode.name = "Merged Door";                    NewMode.value = UNIHUB_SLINF_LED_MODE_DOOR_MERGED;             modes.push_back(NewMode);
    NewMode.name = "Merged Electric Current";        NewMode.value = UNIHUB_SLINF_LED_MODE_ELECTRIC_CURRENT_MERGED; modes.push_back(NewMode);

    /*---------------------------------------------------------*\
    | Merged: 1 color, Speed, Direction                         |
    \*---------------------------------------------------------*/
    NewMode.colors_min          = 1;
    NewMode.colors_max          = 1;
    NewMode.colors.resize(1);
    NewMode.flags               = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_DIRECTION_LR | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    NewMode.name = "Merged Heart Beat Runway";       NewMode.value = UNIHUB_SLINF_LED_MODE_HEART_BEAT_RUNWAY_MERGED; modes.push_back(NewMode);

    SetupZones();
}

RGBController_LianLiUniHubSLInfinity::~RGBController_LianLiUniHubSLInfinity()
{
    Shutdown();
    delete controller;
}

/*---------------------------------------------------------*\
| Zone management                                           |
\*---------------------------------------------------------*/

void RGBController_LianLiUniHubSLInfinity::SetupZones()
{
    bool         first_run = zones.empty();
    unsigned int channel_idx;

    leds.clear();
    colors.clear();
    zones.resize(UNIHUB_SLINF_CHANNEL_COUNT);
    zone_initialized.assign(UNIHUB_SLINF_CHANNEL_COUNT, false);

    static const char* default_zone_names[UNIHUB_SLINF_CHANNEL_COUNT] =
    {
        "Port 1 Inner Ring",
        "Port 1 Outer Ring",
        "Port 2 Inner Ring",
        "Port 2 Outer Ring",
        "Port 3 Inner Ring",
        "Port 3 Outer Ring",
        "Port 4 Inner Ring",
        "Port 4 Outer Ring",
    };

    for(channel_idx = 0; channel_idx < zones.size(); channel_idx++)
    {
        zones[channel_idx].leds_min = 0;
        zones[channel_idx].leds_max = UNIHUB_SLINF_CHAN_LED_COUNT;

        if(first_run)
        {
            zones[channel_idx].flags = ZONE_FLAG_MANUALLY_CONFIGURABLE_SIZE
                                     | ZONE_FLAG_MANUALLY_CONFIGURABLE_NAME
                                     | ZONE_FLAG_MANUALLY_CONFIGURABLE_TYPE
                                     | ZONE_FLAG_MANUALLY_CONFIGURABLE_MATRIX_MAP
                                     | ZONE_FLAG_MANUALLY_CONFIGURABLE_SEGMENTS;

            /*---------------------------------------------------------*\
            | Each zone gets its own independent copy of the device     |
            | modes so you can set per-zone parameters like speed and   |
            | colors separately. If using active_mode -1 it'll follow   |
            | whatever the device mode is".                             |
            \*---------------------------------------------------------*/
            zones[channel_idx].modes       = modes;
            zones[channel_idx].active_mode = -1;
        }

        if(!(zones[channel_idx].flags & ZONE_FLAG_MANUALLY_CONFIGURED_NAME))
        {
            zones[channel_idx].name = default_zone_names[channel_idx];
        }

        if(!(zones[channel_idx].flags & ZONE_FLAG_MANUALLY_CONFIGURED_SIZE))
        {
            zones[channel_idx].leds_count = 0;
        }

        if(!(zones[channel_idx].flags & ZONE_FLAG_MANUALLY_CONFIGURED_TYPE))
        {
            zones[channel_idx].type = ZONE_TYPE_LINEAR;
        }

        if(!(zones[channel_idx].flags & ZONE_FLAG_MANUALLY_CONFIGURED_MATRIX_MAP))
        {
            zones[channel_idx].matrix_map.width  = 0;
            zones[channel_idx].matrix_map.height = 0;
            zones[channel_idx].matrix_map.map.resize(0);
        }

        for(unsigned int led_ch_idx = 0; led_ch_idx < zones[channel_idx].leds_count; led_ch_idx++)
        {
            led new_led;
            new_led.name  = zones[channel_idx].name + ", LED " + std::to_string(led_ch_idx + 1);
            new_led.value = channel_idx;
            leds.push_back(new_led);
        }
    }

    SetupColors();
}

void RGBController_LianLiUniHubSLInfinity::DeviceConfigureZone(int zone_idx)
{
    if((size_t)zone_idx < zones.size())
    {
        SetupZones();
    }
}

/*---------------------------------------------------------*\
| Each zone can have its own mode, or follow the device     |
| level mode. If zone_active is a valid index, we use the   |
| zone's mode. Otherwise we fall back to the device mode.   |
\*---------------------------------------------------------*/
const mode& RGBController_LianLiUniHubSLInfinity::GetEffectiveModeForZone(int zone_idx) const
{
    int zone_active = zones[zone_idx].active_mode;

    if(zone_active >= 0 && (size_t)zone_active < zones[zone_idx].modes.size())
    {
        return zones[zone_idx].modes[zone_active];
    }

    return modes[active_mode];
}

/*---------------------------------------------------------*\
| LED update routines                                       |
\*---------------------------------------------------------*/

void RGBController_LianLiUniHubSLInfinity::DeviceUpdateLEDs()
{
    /*---------------------------------------------------------*\
    | Push per-LED color data to any zones in per-LED mode.     |
    | Zones running a hardware effect are left alone; they run  |
    | on their own.                                             |
    \*---------------------------------------------------------*/
    bool         any_staged = false;
    unsigned int zone_idx;

    for(zone_idx = 0; zone_idx < zones.size(); zone_idx++)
    {
        if(zones[zone_idx].leds_count == 0)
        {
            continue;
        }

        const mode& effective = GetEffectiveModeForZone(zone_idx);

        if(effective.color_mode != MODE_COLORS_PER_LED)
        {
            continue;
        }

        const PerLEDParams p = slinf_per_led_params(effective);

        controller->SetChannelLEDs((unsigned char)zone_idx,
                                   zones[zone_idx].colors,
                                   zones[zone_idx].leds_count,
                                   p.effect,
                                   p.speed,
                                   p.brightness_hw);
        any_staged = true;
    }

    if(any_staged)
    {
        controller->SendGlobalTrigger();
    }
}

/*---------------------------------------------------------*\
| If a zone is already in per-LED mode, any change to mode  |
| parameters like speed or brightness means we also have to |
| resend the color buffer with the new parameters applied.  |
| This handles that for a single zone.                      |
\*---------------------------------------------------------*/
void RGBController_LianLiUniHubSLInfinity::DeviceUpdateZoneLEDs(int zone)
{
    if(zones[zone].leds_count == 0)
    {
        return;
    }

    const mode& effective = GetEffectiveModeForZone(zone);

    if(effective.color_mode != MODE_COLORS_PER_LED)
    {
        return;
    }

    const PerLEDParams p = slinf_per_led_params(effective);

    controller->SetChannelLEDs((unsigned char)zone,
                               zones[zone].colors,
                               zones[zone].leds_count,
                               p.effect,
                               p.speed,
                               p.brightness_hw);
    controller->SendGlobalTrigger();
}

void RGBController_LianLiUniHubSLInfinity::DeviceUpdateSingleLED(int /* led */)
{
    /*---------------------------------------------------------*\
    | A single LED change means we're in per-LED mode, so just  |
    | refresh the whole buffer.                                 |
    \*---------------------------------------------------------*/
    DeviceUpdateLEDs();
}

/*---------------------------------------------------------*\
| Mode update routines                                      |
\*---------------------------------------------------------*/

void RGBController_LianLiUniHubSLInfinity::DeviceUpdateMode()
{
    /*---------------------------------------------------------*\
    | This is the main entry point for applying a mode change   |
    | to the whole device. We stage every active zone that      |
    | isn't in per-LED mode, then fire the global trigger.      |
    |                                                           |
    | If the new device mode is Merged (Tier 3), we skip        |
    | per-zone staging and hand off to SetMergedMode. If we're  |
    | coming out of Merged, or this is the very first update,   |
    | we call SendGlobalReset first to make sure no channels    |
    | are still stuck in Slave mode.                            |
    |                                                           |
    | Ring routing also applies: inner-only effects skip the    |
    | outer ring, outer-only effects skip the inner ring, and   |
    | Simultaneous effects go to the inner ring since the       |
    | hardware slaves the outer automatically.                  |
    \*---------------------------------------------------------*/
    bool         any_staged = false;
    unsigned int zone_idx;

    zone_initialized.assign(UNIHUB_SLINF_CHANNEL_COUNT, false);

    const mode& dev_mode = modes[active_mode];

    if(IsMergedEffect((unsigned char)dev_mode.value))
    {
        controller->SetMergedMode(dev_mode);
        initial_update_done = true;
        return;
    }

    if(controller->IsMerged() || !initial_update_done)
    {
        controller->SendGlobalReset();
    }
    initial_update_done = true;

    for(zone_idx = 0; zone_idx < zones.size(); zone_idx++)
    {
        if(zones[zone_idx].leds_count == 0)
        {
            continue;
        }

        const mode& effective = GetEffectiveModeForZone(zone_idx);

        if(effective.color_mode == MODE_COLORS_PER_LED)
        {
            continue;
        }

        bool          is_inner = IsInnerChannel((int)zone_idx);
        unsigned char eff_val  = (unsigned char)effective.value;

        if(IsMergedEffect(eff_val))
        {
            controller->SetMergedMode(effective);
            return;
        }

        if(IsInnerOnlyEffect(eff_val) && !is_inner)
        {
            continue;
        }

        if(IsOuterOnlyEffect(eff_val) && is_inner)
        {
            continue;
        }

        /*---------------------------------------------------------*\
        | 0-based fan index: leds_count=16 gives 0 (1 fan),         |
        | leds_count=32 gives 1 (2 fans), and so on.                |
        \*---------------------------------------------------------*/
        int fan_idx = (int)((zones[zone_idx].leds_count - 1) / 16);

        if(IsSimultaneousEffect(eff_val))
        {
            if(!is_inner)
            {
                int inner_ch = InnerChannelOf((int)zone_idx);

                if(zones[inner_ch].leds_count > 0)
                {
                    continue;   // The inner ring is active and will send the command itself
                }

                controller->SetChannelModeInnerOnly((unsigned char)inner_ch, effective, fan_idx);
                zone_initialized[zone_idx] = true;
                any_staged = true;
                continue;
            }

            controller->SetChannelModeInnerOnly((unsigned char)zone_idx, effective, fan_idx);
        }
        else
        {
            controller->SetChannelMode((unsigned char)zone_idx, effective, fan_idx);
        }

        zone_initialized[zone_idx] = true;
        any_staged                 = true;
    }

    if(any_staged)
    {
        controller->SendGlobalTrigger();
    }
}

void RGBController_LianLiUniHubSLInfinity::DeviceUpdateZoneMode(int zone)
{
    /*---------------------------------------------------------*\
    | Called when a single zone gets a new mode. We apply only  |
    | that zone's effective state to hardware, not the whole    |
    | device.                                                   |
    \*---------------------------------------------------------*/
    if((size_t)zone >= zones.size() || zones[zone].leds_count == 0)
    {
        return;
    }

    const mode& effective = GetEffectiveModeForZone(zone);

    if(effective.color_mode == MODE_COLORS_PER_LED)
    {
        /*---------------------------------------------------------*\
        | Switching to per-LED mode: push the current colors right  |
        | away to avoid a blank frame. Future color changes will    |
        | come through DeviceUpdateLEDs or DeviceUpdateZoneLEDs.    |
        \*---------------------------------------------------------*/
        if(controller->IsMerged())
        {
            /*---------------------------------------------------------*\
            | We're still in Merged mode, so un-merge first before      |
            | applying any independent zone effects.                    |
            \*---------------------------------------------------------*/
            controller->SendGlobalReset();
        }

        const PerLEDParams p = slinf_per_led_params(effective);

        controller->SetChannelLEDs((unsigned char)zone,
                                   zones[zone].colors,
                                   zones[zone].leds_count,
                                   p.effect,
                                   p.speed,
                                   p.brightness_hw);
        zone_initialized[zone] = false;
    }
    else if(IsMergedEffect((unsigned char)effective.value))
    {
        /*---------------------------------------------------------*\
        | A Merged effect on any zone is a device-level operation.  |
        | SetMergedMode handles the trigger itself, so we don't     |
        | fire one after.                                           |
        \*---------------------------------------------------------*/
        controller->SetMergedMode(effective);
        initial_update_done = true;
        zone_initialized.assign(UNIHUB_SLINF_CHANNEL_COUNT, false);
        return;
    }
    else
    {
        bool          is_inner = IsInnerChannel(zone);
        unsigned char eff_val  = (unsigned char)effective.value;

        if(controller->IsMerged())
        {
            /*---------------------------------------------------------*\
            | We're still in Merged mode, so un-merge first before      |
            | applying any independent zone effects.                    |
            \*---------------------------------------------------------*/
            controller->SendGlobalReset();
        }

        if(IsInnerOnlyEffect(eff_val) && !is_inner)
        {
            controller->SendGlobalTrigger();
            return;
        }

        if(IsOuterOnlyEffect(eff_val) && is_inner)
        {
            controller->SendGlobalTrigger();
            return;
        }

        if(IsSimultaneousEffect(eff_val))
        {
            /*---------------------------------------------------------*\
            | Simultaneous effects always go to the inner ring. We use  |
            | the inner ring's LED count if it's active, or fall back   |
            | to this zone's count if it isn't.                         |
            \*---------------------------------------------------------*/
            int          inner_ch  = InnerChannelOf(zone);
            unsigned int src_leds  = (zones[inner_ch].leds_count > 0)
                                     ? zones[inner_ch].leds_count
                                     : zones[zone].leds_count;
            int fan_idx = (src_leds > 0) ? (int)((src_leds - 1) / 16) : 0;

            controller->SetChannelModeInnerOnly((unsigned char)inner_ch, effective, fan_idx);
            zone_initialized[inner_ch] = true;
            zone_initialized[zone]     = true;
        }
        else
        {
            int fan_idx = (zones[zone].leds_count > 0)
                          ? (int)((zones[zone].leds_count - 1) / 16)
                          : 0;
            controller->SetChannelMode((unsigned char)zone, effective, fan_idx);
            zone_initialized[zone] = true;
        }
    }

    controller->SendGlobalTrigger();
}

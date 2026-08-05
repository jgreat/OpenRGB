/*---------------------------------------------------------*\
| RGBController_SkyloongGK68HEPro.cpp                       |
|                                                           |
|   RGBController for Skyloong GK68HE Pro keyboard          |
|                                                           |
|   Titan                                       05 Aug 2026 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include "RGBControllerKeyNames.h"
#include "RGBController_SkyloongGK68HEPro.h"

/**------------------------------------------------------------------*\
    @name Skyloong GK68HE Pro
    @category Keyboard
    @type USB
    @save :white_check_mark:
    @direct :white_check_mark:
    @effects :white_check_mark:
    @detectors DetectRoyuanGK68HEProKeyboardControllers
    @comment
        Global-color hardware lighting support for Skyloong GK68HE Pro
        keyboards using USB ID 3151:5029.
\*-------------------------------------------------------------------*/

RGBController_SkyloongGK68HEPro::RGBController_SkyloongGK68HEPro(RoyuanKeyboardController* controller_ptr)
{
    controller  = controller_ptr;

    name        = "Skyloong GK68HE Pro";
    vendor      = "Skyloong";
    type        = DEVICE_TYPE_KEYBOARD;
    description = "Skyloong GK68HE Pro lighting controller";
    serial      = controller->GetSerial();
    location    = controller->GetLocation();

    mode off;
    off.name                = "Off";
    off.value               = ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_OFF;
    off.flags               = MODE_FLAG_AUTOMATIC_SAVE;
    off.color_mode          = MODE_COLORS_NONE;
    modes.push_back(off);

    mode static_mode;
    static_mode.name                = "Static";
    static_mode.value               = ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_STATIC;
    static_mode.flags               = MODE_FLAG_AUTOMATIC_SAVE | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_PER_LED_COLOR;
    static_mode.color_mode          = MODE_COLORS_PER_LED;
    static_mode.brightness_min      = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_MIN;
    static_mode.brightness_max      = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_MAX;
    static_mode.brightness          = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_DEFAULT;
    modes.push_back(static_mode);

    mode breathing;
    breathing.name                  = "Breathing";
    breathing.value                 = ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_BREATHING;
    breathing.flags                 = MODE_FLAG_AUTOMATIC_SAVE | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_PER_LED_COLOR;
    breathing.color_mode            = MODE_COLORS_PER_LED;
    breathing.brightness_min        = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_MIN;
    breathing.brightness_max        = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_MAX;
    breathing.brightness            = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_DEFAULT;
    breathing.speed_min             = ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN;
    breathing.speed_max             = ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MAX;
    breathing.speed                 = ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT;
    modes.push_back(breathing);

    mode wave;
    wave.name                       = "Wave";
    wave.value                      = ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_WAVE;
    wave.flags                      = MODE_FLAG_AUTOMATIC_SAVE | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_PER_LED_COLOR;
    wave.color_mode                 = MODE_COLORS_PER_LED;
    wave.brightness_min             = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_MIN;
    wave.brightness_max             = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_MAX;
    wave.brightness                 = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_DEFAULT;
    wave.speed_min                  = ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN;
    wave.speed_max                  = ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MAX;
    wave.speed                      = ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT;
    modes.push_back(wave);

    mode ripple;
    ripple.name                     = "Ripple";
    ripple.value                    = ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_RIPPLE;
    ripple.flags                    = MODE_FLAG_AUTOMATIC_SAVE | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_PER_LED_COLOR;
    ripple.color_mode               = MODE_COLORS_PER_LED;
    ripple.brightness_min           = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_MIN;
    ripple.brightness_max           = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_MAX;
    ripple.brightness               = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_DEFAULT;
    ripple.speed_min                = ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN;
    ripple.speed_max                = ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MAX;
    ripple.speed                    = ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT;
    modes.push_back(ripple);

    mode reactive;
    reactive.name                   = "Reactive";
    reactive.value                  = ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_REACTIVE;
    reactive.flags                  = MODE_FLAG_AUTOMATIC_SAVE | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_PER_LED_COLOR;
    reactive.color_mode             = MODE_COLORS_PER_LED;
    reactive.brightness_min         = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_MIN;
    reactive.brightness_max         = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_MAX;
    reactive.brightness             = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_DEFAULT;
    reactive.speed_min              = ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN;
    reactive.speed_max              = ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MAX;
    reactive.speed                  = ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT;
    modes.push_back(reactive);

    mode direct;
    direct.name                     = "Direct";
    direct.value                    = controller->GetDirectModeID();
    direct.flags                    = MODE_FLAG_AUTOMATIC_SAVE | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_PER_LED_COLOR;
    direct.color_mode               = MODE_COLORS_PER_LED;
    direct.brightness_min           = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_MIN;
    direct.brightness_max           = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_MAX;
    direct.brightness               = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_DEFAULT;
    modes.push_back(direct);

    for(unsigned int mode_index = 0; mode_index < modes.size(); mode_index++)
    {
        if(modes[mode_index].value == controller->GetMode())
        {
            active_mode = mode_index;
            break;
        }
    }

    if(modes[active_mode].flags & MODE_FLAG_HAS_BRIGHTNESS)
    {
        modes[active_mode].brightness = controller->GetBrightness();
    }

    if(modes[active_mode].flags & MODE_FLAG_HAS_SPEED)
    {
        modes[active_mode].speed = controller->GetSpeed();
    }

    SetupZones();
    colors[0] = ToRGBColor(controller->GetRed(), controller->GetGreen(), controller->GetBlue());
}

RGBController_SkyloongGK68HEPro::~RGBController_SkyloongGK68HEPro()
{
    delete controller;
}

void RGBController_SkyloongGK68HEPro::SetupZones()
{
    zone keyboard_zone;
    keyboard_zone.name          = "Keyboard";
    keyboard_zone.type          = ZONE_TYPE_SINGLE;
    keyboard_zone.leds_min      = 1;
    keyboard_zone.leds_max      = 1;
    keyboard_zone.leds_count    = 1;
    keyboard_zone.matrix_map.Reset();
    zones.push_back(keyboard_zone);

    led keyboard_led;
    keyboard_led.name           = "Keyboard LEDs";
    keyboard_led.value          = 0x00;
    leds.push_back(keyboard_led);

    SetupColors();
}

void RGBController_SkyloongGK68HEPro::ResizeZone(int /*zone*/, int /*new_size*/)
{
}

void RGBController_SkyloongGK68HEPro::DeviceUpdateLEDs()
{
    unsigned char red = RGBGetRValue(colors[0]);
    unsigned char grn = RGBGetGValue(colors[0]);
    unsigned char blu = RGBGetBValue(colors[0]);

    controller->SetColor(red, grn, blu);
}

void RGBController_SkyloongGK68HEPro::UpdateZoneLEDs(int /*zone*/)
{
    DeviceUpdateLEDs();
}

void RGBController_SkyloongGK68HEPro::UpdateSingleLED(int /*led*/)
{
    DeviceUpdateLEDs();
}

void RGBController_SkyloongGK68HEPro::DeviceUpdateMode()
{
    controller->SetMode(
        modes[active_mode].value,
        modes[active_mode].speed,
        modes[active_mode].brightness
    );

    DeviceUpdateLEDs();
}

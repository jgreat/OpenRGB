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

    auto add_mode = [&](const char* mode_name, unsigned char value, unsigned char option,
                        unsigned char colour_option, unsigned char speed, unsigned int flags)
    {
        mode new_mode;

        new_mode.name               = mode_name;
        new_mode.value              = value;
        new_mode.flags              = MODE_FLAG_AUTOMATIC_SAVE | flags;

        if(flags & MODE_FLAG_HAS_RANDOM_COLOR)
        {
            new_mode.color_mode     = MODE_COLORS_RANDOM;
        }
        else if(flags & MODE_FLAG_HAS_PER_LED_COLOR)
        {
            new_mode.color_mode     = MODE_COLORS_PER_LED;
        }
        else
        {
            new_mode.color_mode     = MODE_COLORS_NONE;
        }

        new_mode.speed_min          = ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN;
        new_mode.speed_max          = ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MAX;
        new_mode.speed              = speed;

        new_mode.brightness_min     = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_MIN;
        new_mode.brightness_max     = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_MAX;
        new_mode.brightness         = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_DEFAULT;

        modes.push_back(new_mode);
        mode_options.push_back(option);
        colour_options.push_back(colour_option);
    };

    unsigned int speed_flags        = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_PER_LED_COLOR | MODE_FLAG_HAS_RANDOM_COLOR;
    unsigned int static_flags       = MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_PER_LED_COLOR;

    add_mode("Off",                 ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_OFF,                ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_DEFAULT,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_DEFAULT,            ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN, 0);

    add_mode("Static",              ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_ALWAYS_ON,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN, static_flags);
    add_mode("Breathing",           ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_DYNAMIC_BREATHING,  ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Spectrum Cycle",      ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_SPECTRUM_CYCLE,     ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS);

    add_mode("Wave",                ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_WAVE,               ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Wave Left",           ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_WAVE,               ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_2,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Wave Down",           ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_WAVE,               ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_4,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Wave Up",             ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_WAVE,               ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_6,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);

    add_mode("Ripple",              ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_RIPPLE,             ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Starlight",           ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_STARLIGHT,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);

    add_mode("Stream",              ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_STREAM,             ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Stream Loop",         ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_STREAM,             ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_2,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);

    add_mode("Reactive",            ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_SHADOW,             ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Mountain Wave",       ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_MOUNTAIN_WAVE,      ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Sine Wave",           ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_SINE_WAVE,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Color Spring",        ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_COLOR_SPRING,       ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);

    add_mode("Flower Wave",         ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_FLOWER_WAVE,        ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Flower Wave Left",    ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_FLOWER_WAVE,        ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_2,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);

    add_mode("Custom Pattern 1",    ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_CUSTOM,             ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_DEFAULT,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_DEFAULT,            ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN, static_flags);
    add_mode("Custom Pattern 2",    ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_CUSTOM,             ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_1,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_1,          ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN, static_flags);
    add_mode("Custom Pattern 3",    ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_CUSTOM,             ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_3,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_3,          ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN, static_flags);
    add_mode("Custom Pattern 4",    ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_CUSTOM,             ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_5,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_5,          ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN, static_flags);
    add_mode("Custom Pattern 5",    ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_CUSTOM,             ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_7,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_7,          ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN, static_flags);

    add_mode("Kill Two Birds",      ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_KILL_TWO_BIRDS,     ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);

    add_mode("Circle Wave",         ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_CIRCLE_WAVE,        ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Circle Wave Clockwise", ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_CIRCLE_WAVE,      ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_2,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);

    add_mode("Colorful Cross",      ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_COLORFUL_CROSS,     ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Snow Fall",           ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_SNOW_FALL,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Meteor",              ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_METEOR,             ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Traceless Snowstep",  ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_TRACELESS_SNOWSTEP, ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);

    add_mode("Direct",              controller->GetDirectModeID(),                         ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_DEFAULT,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_DEFAULT,            ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN, static_flags);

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

    if(modes[active_mode].color_mode == MODE_COLORS_PER_LED
    && (red != controller->GetRed() || grn != controller->GetGreen() || blu != controller->GetBlue()))
    {
        controller->SetOption(colour_options[active_mode]);
    }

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
    unsigned char option = mode_options[active_mode];

    if(modes[active_mode].color_mode == MODE_COLORS_RANDOM)
    {
        option = ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW;
    }

    controller->SetOption(option);
    controller->SetMode(
        modes[active_mode].value,
        modes[active_mode].speed,
        modes[active_mode].brightness
    );

    unsigned char red = RGBGetRValue(colors[0]);
    unsigned char grn = RGBGetGValue(colors[0]);
    unsigned char blu = RGBGetBValue(colors[0]);

    controller->SetOption(option);
    controller->SetColor(red, grn, blu);
}

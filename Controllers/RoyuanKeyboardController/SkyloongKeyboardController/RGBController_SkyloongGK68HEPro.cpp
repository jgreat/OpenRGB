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

static unsigned int matrix_map[5][16] =
{
    { 0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 0xFFFFFFFF, 0xFFFFFFFF},
    {14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 0xFFFFFFFF, 28},
    {29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 0xFFFFFFFF, 0xFFFFFFFF, 42},
    {43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 0xFFFFFFFF, 0xFFFFFFFF, 55, 56},
    {57, 58, 59, 60, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 61, 62, 63, 64, 65, 66}
};

static const unsigned char led_slots[GK68HE_PRO_LED_COUNT] =
{
     0,  6, 12, 18, 24, 30, 36, 42, 48, 54, 60, 66, 72, 78,
     1,  7, 13, 19, 25, 31, 37, 43, 49, 55, 61, 67, 73, 79, 85,
     2,  8, 14, 20, 26, 32, 38, 44, 50, 56, 62, 68, 80, 86,
     3, 15, 21, 27, 33, 39, 45, 51, 57, 63, 69, 75, 81, 87,
     4, 10, 16, 40, 58, 64, 70, 76, 82, 88
};

static const char* led_names[GK68HE_PRO_LED_COUNT] =
{
    KEY_EN_ESCAPE,          KEY_EN_1,           KEY_EN_2,           KEY_EN_3,           KEY_EN_4,
    KEY_EN_5,               KEY_EN_6,           KEY_EN_7,           KEY_EN_8,           KEY_EN_9,
    KEY_EN_0,               KEY_EN_MINUS,       KEY_EN_EQUALS,      KEY_EN_BACKSPACE,
    KEY_EN_TAB,             KEY_EN_Q,           KEY_EN_W,           KEY_EN_E,           KEY_EN_R,
    KEY_EN_T,               KEY_EN_Y,           KEY_EN_U,           KEY_EN_I,           KEY_EN_O,
    KEY_EN_P,               KEY_EN_LEFT_BRACKET,KEY_EN_RIGHT_BRACKET,KEY_EN_BACK_SLASH, KEY_EN_DELETE,
    KEY_EN_CAPS_LOCK,       KEY_EN_A,           KEY_EN_S,           KEY_EN_D,           KEY_EN_F,
    KEY_EN_G,               KEY_EN_H,           KEY_EN_J,           KEY_EN_K,           KEY_EN_L,
    KEY_EN_SEMICOLON,       KEY_EN_QUOTE,       KEY_EN_ANSI_ENTER,  KEY_EN_PAGE_UP,
    KEY_EN_LEFT_SHIFT,      KEY_EN_Z,           KEY_EN_X,           KEY_EN_C,           KEY_EN_V,
    KEY_EN_B,               KEY_EN_N,           KEY_EN_M,           KEY_EN_COMMA,       KEY_EN_PERIOD,
    KEY_EN_FORWARD_SLASH,   KEY_EN_RIGHT_SHIFT, KEY_EN_UP_ARROW,    KEY_EN_PAGE_DOWN,
    KEY_EN_LEFT_CONTROL,    KEY_EN_LEFT_WINDOWS,KEY_EN_LEFT_ALT,    KEY_EN_SPACE,       KEY_EN_RIGHT_ALT,
    KEY_EN_RIGHT_FUNCTION,  KEY_EN_RIGHT_CONTROL,KEY_EN_LEFT_ARROW, KEY_EN_DOWN_ARROW,  KEY_EN_RIGHT_ARROW
};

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
        else if(flags & MODE_FLAG_HAS_MODE_SPECIFIC_COLOR)
        {
            new_mode.color_mode     = MODE_COLORS_MODE_SPECIFIC;
        }
        else
        {
            new_mode.color_mode     = MODE_COLORS_NONE;
        }

        if(flags & MODE_FLAG_HAS_MODE_SPECIFIC_COLOR)
        {
            new_mode.colors_min     = 1;
            new_mode.colors_max     = 1;
            new_mode.colors.resize(1);
        }

        new_mode.speed_min          = ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN;
        new_mode.speed_max          = ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MAX;
        new_mode.speed              = speed;

        new_mode.brightness_min     = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_MIN;
        new_mode.brightness_max     = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_MAX;
        new_mode.brightness         = ROYUAN_SKYLOONG_GK68HE_PRO_BRIGHTNESS_DEFAULT;

        new_mode.direction          = MODE_DIRECTION_RIGHT;

        modes.push_back(new_mode);
        mode_options.push_back(option);
    };

    unsigned int speed_flags        = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_RANDOM_COLOR | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    unsigned int global_flags       = MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    unsigned int custom_flags       = MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_PER_LED_COLOR;
    unsigned int spectrum_flags     = MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS | MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
    unsigned int direction_lr_flags = speed_flags | MODE_FLAG_HAS_DIRECTION_LR;
    unsigned int direction_ud_flags = speed_flags | MODE_FLAG_HAS_DIRECTION_LR | MODE_FLAG_HAS_DIRECTION_UD;

    add_mode("Off",                 ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_OFF,                ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_DEFAULT,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_DEFAULT,            ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN, 0);

    add_mode("Static",              ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_ALWAYS_ON,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN, global_flags);
    add_mode("Breathing",           ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_DYNAMIC_BREATHING,  ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Spectrum Cycle",      ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_SPECTRUM_CYCLE,     ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, spectrum_flags);

    add_mode("Wave",                ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_WAVE,               ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, direction_ud_flags);

    add_mode("Ripple",              ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_RIPPLE,             ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Starlight",           ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_STARLIGHT,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);

    add_mode("Stream",              ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_STREAM,             ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, direction_lr_flags);

    add_mode("Reactive",            ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_SHADOW,             ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Mountain Wave",       ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_MOUNTAIN_WAVE,      ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Sine Wave",           ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_SINE_WAVE,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Color Spring",        ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_COLOR_SPRING,       ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);

    add_mode("Flower Wave",         ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_FLOWER_WAVE,        ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, direction_lr_flags);

    add_mode("Custom Static Profile 1", ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_CUSTOM,        ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_DEFAULT,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_DEFAULT,            ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN, custom_flags);
    add_mode("Custom Static Profile 2", ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_CUSTOM,        ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_1,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_1,          ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN, custom_flags);
    add_mode("Custom Static Profile 3", ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_CUSTOM,        ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_3,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_3,          ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN, custom_flags);
    add_mode("Custom Static Profile 4", ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_CUSTOM,        ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_5,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_5,          ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN, custom_flags);
    add_mode("Custom Static Profile 5", ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_CUSTOM,        ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_7,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_PATTERN_7,          ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN, custom_flags);

    add_mode("Kill Two Birds",      ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_KILL_TWO_BIRDS,     ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);

    add_mode("Circle Wave",         ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_CIRCLE_WAVE,        ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, direction_lr_flags);

    add_mode("Colorful Cross",      ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_COLORFUL_CROSS,     ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Snow Fall",           ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_SNOW_FALL,          ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Meteor",              ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_METEOR,             ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);
    add_mode("Traceless Snowstep",  ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_TRACELESS_SNOWSTEP, ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR,         ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_DEFAULT, speed_flags);

    add_mode("Direct",              controller->GetDirectModeID(),                         ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_DEFAULT,            ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_DEFAULT,            ROYUAN_SKYLOONG_GK68HE_PRO_SPEED_MIN, global_flags);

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

    RGBColor seed_color = ToRGBColor(controller->GetRed(), controller->GetGreen(), controller->GetBlue());

    for(unsigned int mode_index = 0; mode_index < modes.size(); mode_index++)
    {
        if(modes[mode_index].flags & MODE_FLAG_HAS_MODE_SPECIFIC_COLOR)
        {
            modes[mode_index].colors[0] = seed_color;
        }
    }

    SetupZones();

    for(unsigned int led_index = 0; led_index < GK68HE_PRO_LED_COUNT; led_index++)
    {
        colors[led_index] = seed_color;

        flashed_colors[(led_index * 3) + 0] = RGBGetRValue(seed_color);
        flashed_colors[(led_index * 3) + 1] = RGBGetGValue(seed_color);
        flashed_colors[(led_index * 3) + 2] = RGBGetBValue(seed_color);
    }

    layer_flashed = true;
}

RGBController_SkyloongGK68HEPro::~RGBController_SkyloongGK68HEPro()
{
    delete controller;
}

void RGBController_SkyloongGK68HEPro::SetupZones()
{
    zone keyboard_zone;
    keyboard_zone.name          = "Keyboard";
    keyboard_zone.type          = ZONE_TYPE_MATRIX;
    keyboard_zone.leds_min      = GK68HE_PRO_LED_COUNT;
    keyboard_zone.leds_max      = GK68HE_PRO_LED_COUNT;
    keyboard_zone.leds_count    = GK68HE_PRO_LED_COUNT;
    keyboard_zone.matrix_map.Set(5, 16, (unsigned int*)&matrix_map);
    zones.push_back(keyboard_zone);

    for(unsigned int led_index = 0; led_index < GK68HE_PRO_LED_COUNT; led_index++)
    {
        led keyboard_led;
        keyboard_led.name           = led_names[led_index];
        keyboard_led.value          = led_slots[led_index];
        leds.push_back(keyboard_led);
    }

    SetupColors();
}

void RGBController_SkyloongGK68HEPro::ResizeZone(int /*zone*/, int /*new_size*/)
{
}

void RGBController_SkyloongGK68HEPro::DeviceUpdateLEDs()
{
    if(modes[active_mode].value == ROYUAN_SKYLOONG_GK68HE_PRO_EFFECT_CUSTOM)
    {
        if(LayerColorsChanged())
        {
            SendCustomLayer();

            for(unsigned int led_index = 0; led_index < GK68HE_PRO_LED_COUNT; led_index++)
            {
                flashed_colors[(led_index * 3) + 0] = RGBGetRValue(colors[led_index]);
                flashed_colors[(led_index * 3) + 1] = RGBGetGValue(colors[led_index]);
                flashed_colors[(led_index * 3) + 2] = RGBGetBValue(colors[led_index]);
            }

            layer_flashed = true;
        }

        return;
    }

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
    unsigned char option = mode_options[active_mode];

    if(modes[active_mode].flags & (MODE_FLAG_HAS_DIRECTION_LR | MODE_FLAG_HAS_DIRECTION_UD))
    {
        unsigned int direction = modes[active_mode].direction;

        if(direction > MODE_DIRECTION_DOWN)
        {
            direction = MODE_DIRECTION_LEFT;
        }

        static const unsigned char direction_nibble[4] = { 1, 0, 3, 2 };

        if(modes[active_mode].color_mode == MODE_COLORS_RANDOM)
        {
            option = ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW;
        }
        else
        {
            option = ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR;
        }

        option = option | (direction_nibble[direction] << 4);
    }
    else if(modes[active_mode].color_mode == MODE_COLORS_RANDOM)
    {
        option = ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_RAINBOW;
    }
    else if(modes[active_mode].color_mode == MODE_COLORS_MODE_SPECIFIC)
    {
        option = ROYUAN_SKYLOONG_GK68HE_PRO_OPTION_USER_COLOR;
    }

    controller->SetOption(option);
    controller->SetMode(
        modes[active_mode].value,
        modes[active_mode].speed,
        modes[active_mode].brightness
    );

    RGBColor color = colors[0];

    if(modes[active_mode].color_mode == MODE_COLORS_MODE_SPECIFIC)
    {
        color = modes[active_mode].colors[0];
    }

    controller->SetColor(RGBGetRValue(color), RGBGetGValue(color), RGBGetBValue(color));
}

bool RGBController_SkyloongGK68HEPro::LayerColorsChanged()
{
    if(!layer_flashed)
    {
        return true;
    }

    for(unsigned int led_index = 0; led_index < GK68HE_PRO_LED_COUNT; led_index++)
    {
        if(RGBGetRValue(colors[led_index]) != flashed_colors[(led_index * 3) + 0]
        || RGBGetGValue(colors[led_index]) != flashed_colors[(led_index * 3) + 1]
        || RGBGetBValue(colors[led_index]) != flashed_colors[(led_index * 3) + 2])
        {
            return true;
        }
    }

    return false;
}

void RGBController_SkyloongGK68HEPro::SendCustomLayer()
{
    unsigned char slot_colors[ROYUAN_SKYLOONG_GK68HE_PRO_USERPIC_SLOTS * 3] = { 0x00 };

    for(unsigned int led_index = 0; led_index < GK68HE_PRO_LED_COUNT; led_index++)
    {
        unsigned int slot = led_slots[led_index];

        slot_colors[(slot * 3) + 0] = RGBGetRValue(colors[led_index]);
        slot_colors[(slot * 3) + 1] = RGBGetGValue(colors[led_index]);
        slot_colors[(slot * 3) + 2] = RGBGetBValue(colors[led_index]);
    }

    controller->SetUserPic(slot_colors, mode_options[active_mode] >> 4);
    controller->SetOption(mode_options[active_mode]);
    controller->SetMode(modes[active_mode].value, modes[active_mode].speed, modes[active_mode].brightness);
}

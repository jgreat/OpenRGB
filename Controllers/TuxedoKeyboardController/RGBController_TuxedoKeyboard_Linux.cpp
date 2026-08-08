/*---------------------------------------------------------*\
| RGBController_TuxedoKeyboard.cpp                          |
|                                                           |
|   SysFS controller for Tuxedo keyboard backlight          |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include "RGBController_TuxedoKeyboard_Linux.h"

RGBController_TuxedoKeyboard::RGBController_TuxedoKeyboard(const std::string& path)
{
    sysfs_path  = path;
    name        = "Tuxedo Keyboard Backlight";
    vendor      = "Tuxedo";
    type        = DEVICE_TYPE_KEYBOARD;
    description = "SysFS RGB Keyboard Controller";
    location    = sysfs_path;

    mode Direct;
    Direct.name       = "Direct";
    Direct.value      = 0;
    Direct.flags      = MODE_FLAG_HAS_PER_LED_COLOR;
    Direct.color_mode = MODE_COLORS_PER_LED;

    /* Set up direct mode limits */
    Direct.speed_min  = 0;
    Direct.speed_max  = 0;
    Direct.speed      = 0;
    Direct.colors_min = 0;
    Direct.colors_max = 0;

    modes.push_back(Direct);

    SetupZones();
}

RGBController_TuxedoKeyboard::~RGBController_TuxedoKeyboard() {}

void RGBController_TuxedoKeyboard::SetupZones()
{
    /* Set up the single keyboard zone */
    zone new_zone;
    new_zone.name       = "Keyboard";
    new_zone.type       = ZONE_TYPE_SINGLE;
    new_zone.leds_min   = 1;
    new_zone.leds_max   = 1;
    new_zone.leds_count = 1;
    zones.push_back(new_zone);

    /* Set up the single keyboard LED */
    led new_led;
    new_led.name        = "Keyboard Backlight";
    new_led.value       = 0;
    leds.push_back(new_led);

    SetupColors();
}

void RGBController_TuxedoKeyboard::ResizeZone(int zone, int new_size) { (void)zone; (void)new_size; }

void RGBController_TuxedoKeyboard::DeviceUpdateLEDs()
{
    std::ofstream sysfs_file(sysfs_path);
    if(sysfs_file.is_open())
    {
        RGBColor color = colors[0];
        sysfs_file << (int)RGBGetRValue(color) << " " 
                   << (int)RGBGetGValue(color) << " " 
                   << (int)RGBGetBValue(color) << std::endl;
        sysfs_file.close();
    }
}

void RGBController_TuxedoKeyboard::UpdateZoneLEDs(int zone) { (void)zone; DeviceUpdateLEDs(); }
void RGBController_TuxedoKeyboard::UpdateSingleLED(int led) { (void)led; DeviceUpdateLEDs(); }
void RGBController_TuxedoKeyboard::DeviceUpdateMode() {}

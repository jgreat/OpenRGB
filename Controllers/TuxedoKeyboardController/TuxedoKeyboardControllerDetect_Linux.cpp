/*---------------------------------------------------------*\
| TuxedoKeyboardControllerDetect.cpp                        |
|                                                           |
|   Detector for Tuxedo keyboard backlight                  |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include "DetectionManager.h"
#include "RGBController_TuxedoKeyboard_Linux.h"
#include <filesystem>
#include <string>
#include <unistd.h>
#include <vector>

std::vector<RGBController*> DetectTuxedoKeyboardControllers()
{
    std::vector<RGBController*> controllers;
    const std::string base_path = "/sys/devices/platform/tuxedo_keyboard/leds/";

    if(std::filesystem::exists(base_path))
    {
        for(const auto& entry : std::filesystem::directory_iterator(base_path))
        {
            std::string filename = entry.path().filename().string();
            if((filename == "rgb:kbd_backlight" || filename.find("rgb:kbd_backlight_") == 0) &&
               access((entry.path().string() + "/multi_intensity").c_str(), W_OK) == 0)
            {
                controllers.push_back(new RGBController_TuxedoKeyboard(entry.path().string() + "/multi_intensity"));
            }
        }
    }

    return controllers;
}

REGISTER_DETECTOR("Tuxedo Keyboard", DetectTuxedoKeyboardControllers);
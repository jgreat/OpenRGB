/*---------------------------------------------------------*\
| RGBController_TuxedoKeyboard.h                            |
|                                                           |
|   SysFS RGB keyboard controller for Tuxedo                |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#ifndef RGBCONTROLLER_TUXEDOKEYBOARD_H
#define RGBCONTROLLER_TUXEDOKEYBOARD_H

#include "RGBController.h"
#include <fstream>
#include <string>

class RGBController_TuxedoKeyboard : public RGBController
{
public:
    RGBController_TuxedoKeyboard(const std::string& sysfs_path);
    ~RGBController_TuxedoKeyboard();

    void        SetupZones();
    void        ResizeZone(int zone, int new_size);

    void        DeviceUpdateLEDs();
    void        UpdateZoneLEDs(int zone);
    void        UpdateSingleLED(int led);

    void        DeviceUpdateMode();

private:
    std::string sysfs_path;
};

#endif // RGBCONTROLLER_TUXEDOKEYBOARD_H

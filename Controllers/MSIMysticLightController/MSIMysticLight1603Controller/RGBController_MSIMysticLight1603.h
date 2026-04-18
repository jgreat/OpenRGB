/*---------------------------------------------------------*\
| RGBController_MSIMysticLight1603.h                        |
|                                                           |
|   RGBController for MSI Mystic Light MS-1603 keyboards    |
|                                                           |
|   hayatboj                                  18 April 2026 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include "MSIMysticLight1603Controller.h"
#include "RGBController.h"

enum MSI_1603_MODE
{
    MSI_1603_MODE_OFF        = 0,
    MSI_1603_MODE_STATIC     = 1,
    MSI_1603_MODE_BREATHING  = 2,
    MSI_1603_MODE_COLOR_CYCLE= 3,
    MSI_1603_MODE_WAVE       = 4,
    MSI_1603_MODE_DANCE      = 5,
    MSI_1603_MODE_WHEEL      = 6,
    MSI_1603_MODE_BOUNCY_WALL= 7,
};

class RGBController_MSIMysticLight1603 : public RGBController
{
public:
    static constexpr unsigned int MatrixWidth  = 13;
    static constexpr unsigned int MatrixHeight = 2;

    RGBController_MSIMysticLight1603(MSIMysticLight1603Controller* controller_ptr);
    ~RGBController_MSIMysticLight1603();

    void        SetupZones();
    void        ResizeZone(int zone, int new_size);

    void        DeviceUpdateLEDs();
    void        UpdateZoneLEDs(int zone);
    void        UpdateSingleLED(int led);

    void        DeviceUpdateMode();

private:
    void        SetupModes();
    Color       ColorFromRGB(RGBColor color) const;

    MSIMysticLight1603Controller* controller;
    matrix_map_type              zone_matrix_map;
    std::array<unsigned int, MatrixWidth * MatrixHeight> zone_matrix_map_data;
};

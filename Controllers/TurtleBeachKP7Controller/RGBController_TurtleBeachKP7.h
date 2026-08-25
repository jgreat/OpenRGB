/*---------------------------------------------------------*\
| RGBController_TurtleBeachKP7.h                            |
|                                                           |
|   RGBController for Turtle Beach Command Series KP7       |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <cstring>
#include "RGBController.h"
#include "TurtleBeachKP7Controller.h"

enum
{
    TURTLE_BEACH_KP7_MODE_DIRECT
};

class RGBController_TurtleBeachKP7 : public RGBController
{
public:
    RGBController_TurtleBeachKP7(TurtleBeachKP7Controller* controller_ptr);
    ~RGBController_TurtleBeachKP7();

    void        SetupZones();
    void        ResizeZone(int zone, int new_size);

    void        DeviceUpdateLEDs();
    void        UpdateZoneLEDs(int zone);
    void        UpdateSingleLED(int led);

    void        DeviceUpdateMode();

private:
    TurtleBeachKP7Controller*  controller;
};

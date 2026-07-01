/*---------------------------------------------------------*\
| RGBController_LianLiUniHubSLInfinity.h                    |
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

#pragma once

#include <vector>
#include "LianLiUniHubSLInfinityController.h"
#include "RGBController.h"

class RGBController_LianLiUniHubSLInfinity : public RGBController
{
public:
    RGBController_LianLiUniHubSLInfinity(LianLiUniHubSLInfinityController* controller_ptr);
    ~RGBController_LianLiUniHubSLInfinity();

    void SetupZones();

    void DeviceConfigureZone(int zone_idx);

    void DeviceUpdateLEDs();
    void DeviceUpdateZoneLEDs(int zone);
    void DeviceUpdateSingleLED(int led);

    void DeviceUpdateMode();
    void DeviceUpdateZoneMode(int zone);

private:
    const mode& GetEffectiveModeForZone(int zone_idx) const;

    LianLiUniHubSLInfinityController* controller;

    /*---------------------------------------------------------*\
    | Per-zone initialization state.                            |
    | true  = hardware effect has been staged for this zone.    |
    | false = zone needs (re)initialization on next update.     |
    \*---------------------------------------------------------*/
    std::vector<bool>       zone_initialized;

    /*---------------------------------------------------------*\
    | False until the first DeviceUpdateMode() completes.       |
    | Used to decide whether to run SendGlobalReset() on        |
    | startup (to guarantee the hardware is in a clean,         |
    | un-merged state when the saved profile is not Merged).    |
    \*---------------------------------------------------------*/
    bool                    initial_update_done;
};

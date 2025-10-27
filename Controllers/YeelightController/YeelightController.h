/*---------------------------------------------------------*\
| YeelightController.h                                      |
|                                                           |
|   Driver for Yeelight                                     |
|                                                           |
|   Adam Honse (CalcProgrammer1)                18 Jan 2021 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <string>
#include <thread>
#include <vector>
#include "RGBController.h"
#include "net_port.h"

#define YEELIGHT_BRIGHTNESS_MAX   100
#define YEELIGHT_BRIGHTNESS_MIN   1

enum
{
    YEELIGHT_MODE_DIRECT = 0,
    YEELIGHT_MODE_WHITE2000K = 1,
    YEELIGHT_MODE_WHITE3000K = 2,
    YEELIGHT_MODE_WHITE4000K = 3,
    YEELIGHT_MODE_WHITE5000K = 4,
    YEELIGHT_MODE_WHITE6500K = 5
};

class YeelightController
{
public:
    YeelightController(std::string ip);
    ~YeelightController();

    std::string GetLocation();
    std::string GetName();
    std::string GetVersion();
    std::string GetManufacturer();
    std::string GetUniqueID();

    void StartUDPSession();
    void SendKeepAlivePackets();
    void ListenForErrorsFunction();
    void SetPower(bool power = true, int transition_time = 50);
    void SetColor(unsigned char red, unsigned char green, unsigned char blue);
    void SetColorTemperature(int color_temperature, int brightness);

private:
    std::string         location;
    std::string         token;
    net_port            port;
    std::chrono::steady_clock::time_point last_command_time;
    std::atomic<bool>   session_active;
    std::thread*        ListenForErrors;
    std::atomic<bool>   ListenForErrorsRun;
    bool                current_power_state;
};

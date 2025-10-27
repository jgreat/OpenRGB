/*---------------------------------------------------------*\
| YeelightController.cpp                                    |
|                                                           |
|   Driver for Yeelight                                     |
|                                                           |
|   Adam Honse (CalcProgrammer1)                18 Jan 2021 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include "YeelightController.h"
#include <nlohmann/json.hpp>
#include "LogManager.h"

using json = nlohmann::json;

YeelightController::YeelightController(std::string ip)
{
    /*-----------------------------------------------------------------*\
    | Fill in location string with device's IP address                  |
    \*-----------------------------------------------------------------*/
    location    = "IP: " + ip;

    /*-----------------------------------------------------------------*
    | Open a UDP client sending to the device's IP, port 55444          |
    \*-----------------------------------------------------------------*/
    port.udp_client(ip.c_str(), "55444");
    port.set_receive_timeout(1, 0);

    /*-----------------------------------------------------------------*
    | Initialize session and power state                                |
    \*-----------------------------------------------------------------*/
    last_command_time = std::chrono::steady_clock::now();
    session_active = false;

    StartUDPSession();
    SetPower();
    ListenForErrorsRun = 1;
    ListenForErrors = new std::thread(&YeelightController::ListenForErrorsFunction, this);

}

YeelightController::~YeelightController()
{
}

std::string YeelightController::GetLocation()
{
    return(location);
}

std::string YeelightController::GetName()
{
    return("Yeelight");
}

std::string YeelightController::GetVersion()
{
    return("");
}

std::string YeelightController::GetManufacturer()
{
    return("Yeelight");
}

std::string YeelightController::GetUniqueID()
{
    return("");
}

void YeelightController::StartUDPSession()
{
    if (session_active)
    {
        LOG_DEBUG("[YeelightController] Session already active. Skipping reinitialization.");
        return;
    }

    char recv_buf[1024];
    session_active = false;

    json command;

    while (!session_active)
    {
        command["id"] = 0;
        command["method"] = "udp_sess_new";
        command["params"] = json::array();

        std::string command_str = command.dump() + "\r\n";
        port.udp_write((char*)command_str.c_str(), (int)command_str.length());

        int size = port.udp_listen(recv_buf, 1024);
        if (size > 0)
        {
            std::string response(recv_buf, size);
            try
            {
                json token_response = json::parse(response);
                if (token_response.contains("params") && token_response["params"].contains("token"))
                {
                    token = token_response["params"]["token"].get<std::string>();
                    session_active = true;

                    LOG_DEBUG("[YeelightController] Session successfully initialized.");
                    std::thread(&YeelightController::SendKeepAlivePackets, this).detach();
                    // std::thread(&YeelightController::ListenForErrors, this).detach();
                    return;
                }
            }
            catch (const std::exception& e)
            {
                LOG_ERROR("[YeelightController] Error during session initialization: %s", e.what());
            }
        }

        LOG_ERROR("[YeelightController] Failed to initialize session. Retrying...");
        std::this_thread::sleep_for(std::chrono::seconds(5));
    }
}

void YeelightController::SendKeepAlivePackets()
{
    const int keep_alive_interval = 10;
    //char recv_buf[1024];

    json command;

    LOG_DEBUG("[YeelightController] KeepAlive thread started.");

    while (session_active)
    {
        /*-----------------------------------------------------------------*\
        | Determine the time since the last command was sent                |
        \*-----------------------------------------------------------------*/
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::seconds>(now - last_command_time).count() >= keep_alive_interval)
        {
            /*-----------------------------------------------------------------*\
            | Send keep-alive packet if the interval has elapsed                |
            \*-----------------------------------------------------------------*/
            command["id"] = 1;
            command["method"] = "udp_sess_keep_alive";
            command["params"] = { "keeplive_interval", keep_alive_interval };
            command["token"] = token;

            std::string command_str = command.dump() + "\r\n";
            port.udp_write((char*)command_str.c_str(), (int)command_str.length());
            last_command_time = now;
        }

        std::this_thread::sleep_for(std::chrono::seconds(5));
    }

    LOG_DEBUG("[YeelightController] KeepAlive packet sender exiting.");
}

void YeelightController::ListenForErrorsFunction()
{
    char recv_buf[1024];

    LOG_DEBUG("[YeelightController] Error listener started.");

    port.set_receive_timeout(10, 0);

    while (ListenForErrorsRun.load())
    {
        /*-----------------------------------------------------------------*\
        | Receive packets with error                                        |
        \*-----------------------------------------------------------------*/
        int size = port.udp_listen(recv_buf, 1024);

        if (size > 0)
        {
            std::string response(recv_buf, size);
            try
            {
                /*-----------------------------------------------------------------*\
                | Responses are not null-terminated, so add termination             |
                \*-----------------------------------------------------------------*/
                recv_buf[size] = '\0';

                /*-----------------------------------------------------------------*\
                | Convert null-terminated response to JSON                          |
                \*-----------------------------------------------------------------*/
                json response = json::parse(recv_buf);

                /*-----------------------------------------------------------------*\
                | Check for error in the response                                   |
                \*-----------------------------------------------------------------*/
                if (response.contains("error"))
                {
                    LOG_ERROR("[YeelightController] Invalid session detected. Restarting...");
                    session_active = false;
                    StartUDPSession();
                }
            }
            catch (const std::exception& e)
            {
                LOG_ERROR("[YeelightController] Failed to parse response: %s", e.what());
            }
        }
    }

    LOG_DEBUG("[YeelightController] Listening thread exiting.");
}

void YeelightController::SetPower(bool power, int transition_time)
{
    if (!session_active) {
        return;
    }
    if (current_power_state == power) {
        LOG_DEBUG("[YeelightController] Skipping SetPower: already in the desired state.");
        return;
    }

    json command;

    /*-----------------------------------------------------------------*\
    | Fill in the set_rgb command with RGB information.                 |
    | The bulb will not respond to 0, 0, 0, so if all channels are zero,|
    | set the state to off.  Otherwise, set it to on.                   |
    \*-----------------------------------------------------------------*/
    command["id"]               = 1;
    command["method"]           = "set_power";
    command["params"][0]        = power ? "on" : "off";
    command["params"][1]        = "sudden";
    command["params"][2]        = transition_time;
    command["params"][3]        = 2;;
    command["token"] = token;

    /*-----------------------------------------------------------------*\
    | Convert the JSON object to a string and write it                  |
    \*-----------------------------------------------------------------*/
    std::string command_str     = command.dump().append("\r\n");

    try
    {
        port.udp_write((char*)command_str.c_str(), (int)command_str.length());
        last_command_time = std::chrono::steady_clock::now();
        current_power_state = power;
    }
    catch (const std::exception& e)
    {
        LOG_ERROR("[YeelightController] An error occurred while setting power: %s", e.what());
    }
}

void YeelightController::SetColor(unsigned char red, unsigned char green, unsigned char blue)
{
    if (!session_active) {
        return;
    }
    json command;

    /*-----------------------------------------------------------------*\
    | Yeelight doesn't seem to support proper RGB, it just uses RGB to  |
    | calculate hue and saturation.  It doesn't affect brightness.  To  |
    | work around this, determine the highest value and scale to 100 to |
    | use as brightness                                                 |
    \*-----------------------------------------------------------------*/
    float bright = red;

    if(green > bright)
    {
        bright          = green;
    }

    if(blue > bright)
    {
        bright          = blue;
    }

    bright = (100.0f * (bright / 255.0f));

    if (bright == 0)
    {
        SetPower(false); // Turn off the light with transition time
        return;
    }

    /*-----------------------------------------------------------------*\
    | Calculate the RGB field as 0x00RRGGBB                             |
    \*-----------------------------------------------------------------*/
    unsigned int rgb = (red << 16) | (green << 8) | (blue << 0);

    /*-----------------------------------------------------------------*\
    | Because of Yeelight's weird quirks with true RGB, we have to use  |
    | the Color Flow option but configure only one frame.  Because the  |
    | set_cf option provides both RGB and brightness in one command, it |
    | allows better RGB control than the set_rgb function.              |
    \*-----------------------------------------------------------------*/
    std::string cf = "50,1," + std::to_string(rgb) +"," + std::to_string((int)bright);

    /*-----------------------------------------------------------------*\
    | Fill in the set_rgb command with the color.                       |
    \*-----------------------------------------------------------------*/
    command["id"]               = 1;
    command["method"] = "set_scene";
    command["params"][0] = "color";
    command["params"][1] = rgb;
    command["params"][2] = bright;
    command["token"] = token;

    /*-----------------------------------------------------------------*\
    | Convert the JSON object to a string and write it                  |
    \*-----------------------------------------------------------------*/
    std::string command_str     = command.dump().append("\r\n");

    try
    {
        port.udp_write((char*)command_str.c_str(), (int)command_str.length());
        last_command_time = std::chrono::steady_clock::now();
    }
    catch (const std::exception& e)
    {
        LOG_ERROR("[YeelightController] An error occurred while setting color: %s", e.what());
    }
}

void YeelightController::SetColorTemperature(int temperature, int brightness)
{
    if (!session_active) {
        return;
    }
    json command;

    /*-----------------------------------------------------------------*
    | Construct color temperature control command                      |
    \*-----------------------------------------------------------------*/
    command["id"] = 1;
    command["method"] = "set_scene";
    command["params"][0] = "ct";
    command["params"][1] = temperature;
    command["params"][2] = brightness;
    command["token"] = token;

    std::string command_str = command.dump().append("\r\n");

    try
    {
        port.udp_write((char*)command_str.c_str(), (int)command_str.length());
        last_command_time = std::chrono::steady_clock::now();
        LOG_DEBUG("[YeelightController] Color temperature set to %dK.", temperature);
    }
    catch (const std::exception& e)
    {
        LOG_ERROR("[YeelightController] An error occurred while setting color temperature: %s", e.what());
    }
}

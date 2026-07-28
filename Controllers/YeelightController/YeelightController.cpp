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
    : session_active(false)
    , stop_requested(false)
    , port_open(false)
    , initial_power_pending(true)
    , current_power_state(false)
{
    /*-----------------------------------------------------------------*\
    | Fill in location string with device's IP address                  |
    \*-----------------------------------------------------------------*/
    location    = "IP: " + ip;

    /*-----------------------------------------------------------------*
    | Open a UDP client sending to the device's IP, port 55444          |
    \*-----------------------------------------------------------------*/
    port_open = port.udp_client(ip.c_str(), "55444");

    if(!port_open)
    {
        LOG_ERROR("[YeelightController] Failed to open UDP socket for %s.", ip.c_str());
        return;
    }

    port.set_receive_timeout(1, 0);

    /*-----------------------------------------------------------------*
    | Initialize session and power state                                |
    \*-----------------------------------------------------------------*/
    last_command_time = std::chrono::steady_clock::now();

    if(StartUDPSession())
    {
        SetPower();

        std::lock_guard<std::mutex> lock(state_mutex);
        initial_power_pending = false;
    }

    keepalive_thread = std::thread(&YeelightController::SendKeepAlivePackets, this);
    listen_thread    = std::thread(&YeelightController::ListenForErrorsFunction, this);
}

YeelightController::~YeelightController()
{
    {
        std::lock_guard<std::mutex> lock(state_mutex);
        stop_requested = true;
        session_active = false;
    }

    stop_condition.notify_all();

    if(listen_thread.joinable())
    {
        listen_thread.join();
    }

    if(keepalive_thread.joinable())
    {
        keepalive_thread.join();
    }

    if(port_open)
    {
        port.tcp_close();
    }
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

bool YeelightController::StartUDPSession()
{
    if(session_active)
    {
        LOG_DEBUG("[YeelightController] Session already active. Skipping reinitialization.");
        return(true);
    }

    if(stop_requested || !port_open)
    {
        return(false);
    }

    char recv_buf[1024];
    session_active = false;

    json command;

    command["id"]     = 0;
    command["method"] = "udp_sess_new";
    command["params"] = json::array();

    std::string command_str = command.dump() + "\r\n";

    {
        std::lock_guard<std::mutex> lock(state_mutex);

        if(stop_requested)
        {
            return(false);
        }

        if(port.udp_write((char*)command_str.c_str(), (int)command_str.length()) <= 0)
        {
            LOG_ERROR("[YeelightController] Failed to send session initialization command.");
            return(false);
        }

        last_command_time = std::chrono::steady_clock::now();
    }

    int size = port.udp_listen(recv_buf, 1024);

    if(size > 0)
    {
        std::string response(recv_buf, size);

        try
        {
            json token_response = json::parse(response);

            if(token_response.contains("params") && token_response["params"].contains("token"))
            {
                std::lock_guard<std::mutex> lock(state_mutex);

                if(stop_requested)
                {
                    return(false);
                }

                token             = token_response["params"]["token"].get<std::string>();
                last_command_time = std::chrono::steady_clock::now();
                session_active    = true;

                LOG_DEBUG("[YeelightController] Session successfully initialized.");
                return(true);
            }
        }
        catch(const std::exception& e)
        {
            LOG_ERROR("[YeelightController] Error during session initialization: %s", e.what());
        }
    }

    if(!stop_requested)
    {
        LOG_ERROR("[YeelightController] Failed to initialize session. Retrying...");
    }

    return(false);
}

void YeelightController::SendKeepAlivePackets()
{
    const int keep_alive_interval = 10;
    //char recv_buf[1024];

    json command;

    LOG_DEBUG("[YeelightController] KeepAlive thread started.");

    std::unique_lock<std::mutex> lock(state_mutex);

    while(!stop_requested)
    {
        stop_condition.wait_for(lock, std::chrono::seconds(1), [this]()
        {
            return(stop_requested.load());
        });

        if(stop_requested)
        {
            break;
        }

        if(!session_active)
        {
            continue;
        }

        /*-----------------------------------------------------------------*\
        | Determine the time since the last command was sent                |
        \*-----------------------------------------------------------------*/
        auto now = std::chrono::steady_clock::now();
        if(std::chrono::duration_cast<std::chrono::seconds>(now - last_command_time).count() >= keep_alive_interval)
        {
            /*-----------------------------------------------------------------*\
            | Send keep-alive packet if the interval has elapsed                |
            \*-----------------------------------------------------------------*/
            command["id"] = 1;
            command["method"] = "udp_sess_keep_alive";
            command["params"] = { "keeplive_interval", keep_alive_interval };
            command["token"] = token;

            std::string command_str = command.dump() + "\r\n";

            if(port.udp_write((char*)command_str.c_str(), (int)command_str.length()) > 0)
            {
                last_command_time = now;
            }
            else
            {
                LOG_ERROR("[YeelightController] Failed to send keep-alive packet.");
            }
        }
    }

    LOG_DEBUG("[YeelightController] KeepAlive packet sender exiting.");
}

void YeelightController::ListenForErrorsFunction()
{
    char recv_buf[1024];

    LOG_DEBUG("[YeelightController] Error listener started.");

    while(!stop_requested)
    {
        if(!session_active)
        {
            if(StartUDPSession())
            {
                bool power_on_initial_session;

                {
                    std::lock_guard<std::mutex> lock(state_mutex);
                    power_on_initial_session = initial_power_pending;
                    initial_power_pending    = false;
                }

                if(power_on_initial_session)
                {
                    SetPower();
                }
            }
            else
            {
                std::unique_lock<std::mutex> lock(state_mutex);
                stop_condition.wait_for(lock, std::chrono::seconds(5), [this]()
                {
                    return(stop_requested.load());
                });
            }

            continue;
        }

        /*-----------------------------------------------------------------*\
        | Receive packets with error                                        |
        \*-----------------------------------------------------------------*/
        int size = port.udp_listen(recv_buf, 1024);

        if(size > 0)
        {
            std::string response(recv_buf, size);

            try
            {
                /*-----------------------------------------------------------------*\
                | Convert response to JSON                                          |
                \*-----------------------------------------------------------------*/
                json response_json = json::parse(response);

                /*-----------------------------------------------------------------*\
                | Check for error in the response                                   |
                \*-----------------------------------------------------------------*/
                if(response_json.contains("error"))
                {
                    LOG_ERROR("[YeelightController] Invalid session detected. Restarting...");
                    session_active = false;
                }
            }
            catch(const std::exception& e)
            {
                LOG_ERROR("[YeelightController] Failed to parse response: %s", e.what());
            }
        }
    }

    LOG_DEBUG("[YeelightController] Listening thread exiting.");
}

void YeelightController::SetPower(bool power, int transition_time)
{
    if(!session_active)
    {
        return;
    }

    std::lock_guard<std::mutex> lock(state_mutex);

    if(!session_active || stop_requested)
    {
        return;
    }

    if(current_power_state == power)
    {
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
    command["params"][3]        = 2;
    command["token"]            = token;

    /*-----------------------------------------------------------------*\
    | Convert the JSON object to a string and write it                  |
    \*-----------------------------------------------------------------*/
    std::string command_str     = command.dump().append("\r\n");

    if(port.udp_write((char*)command_str.c_str(), (int)command_str.length()) > 0)
    {
        last_command_time = std::chrono::steady_clock::now();
        current_power_state = power;
    }
    else
    {
        LOG_ERROR("[YeelightController] Failed to send power command.");
    }
}

void YeelightController::SetColor(unsigned char red, unsigned char green, unsigned char blue)
{
    if(!session_active)
    {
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

    if(bright == 0)
    {
        SetPower(false); // Turn off the light with transition time
        return;
    }

    /*-----------------------------------------------------------------*\
    | Calculate the RGB field as 0x00RRGGBB                             |
    \*-----------------------------------------------------------------*/
    unsigned int rgb = (red << 16) | (green << 8) | (blue << 0);

    /*-----------------------------------------------------------------*\
    | Fill in the set_scene command with the color.                     |
    \*-----------------------------------------------------------------*/
    command["id"]               = 1;
    command["method"]           = "set_scene";
    command["params"][0] = "color";
    command["params"][1] = rgb;
    command["params"][2] = bright;

    std::lock_guard<std::mutex> lock(state_mutex);

    if(!session_active || stop_requested)
    {
        return;
    }

    command["token"] = token;

    /*-----------------------------------------------------------------*\
    | Convert the JSON object to a string and write it                  |
    \*-----------------------------------------------------------------*/
    std::string command_str     = command.dump().append("\r\n");

    if(port.udp_write((char*)command_str.c_str(), (int)command_str.length()) > 0)
    {
        last_command_time   = std::chrono::steady_clock::now();
        current_power_state = true;
    }
    else
    {
        LOG_ERROR("[YeelightController] Failed to send color command.");
    }
}

void YeelightController::SetColorTemperature(int temperature, int brightness)
{
    if(!session_active)
    {
        return;
    }

    json command;

    /*-----------------------------------------------------------------*
    | Construct color temperature control command                      |
    \*-----------------------------------------------------------------*/
    command["id"]        = 1;
    command["method"]    = "set_scene";
    command["params"][0] = "ct";
    command["params"][1] = temperature;
    command["params"][2] = brightness;

    std::lock_guard<std::mutex> lock(state_mutex);

    if(!session_active || stop_requested)
    {
        return;
    }

    command["token"] = token;

    std::string command_str = command.dump().append("\r\n");

    if(port.udp_write((char*)command_str.c_str(), (int)command_str.length()) > 0)
    {
        last_command_time   = std::chrono::steady_clock::now();
        current_power_state = true;
        LOG_DEBUG("[YeelightController] Color temperature set to %dK.", temperature);
    }
    else
    {
        LOG_ERROR("[YeelightController] Failed to send color temperature command.");
    }
}

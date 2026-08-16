/*---------------------------------------------------------*\
| LogitechHIDPP20ReceiverWatcher.h                          |
|                                                           |
|   Persistent per-receiver-node listener. Decodes the      |
|   dongle's connection notifications and nudges the built  |
|   sub-device controller awake. Never sends.               |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <atomic>
#include <string>
#include <thread>
#include <hidapi.h>

class LogitechHIDPP20Controller;

class LogitechHIDPP20ReceiverWatcher
{
public:
    /*-----------------------------------------------------*\
    | bridge_feat_idx == 0 reads HID++ 1.0 connection       |
    | notifications (standard receiver). Nonzero reads      |
    | CentPPBridge ConnectionStateChangedEvent in the       |
    | Centurion framing given by report_id/addressed.       |
    \*-----------------------------------------------------*/
    LogitechHIDPP20ReceiverWatcher(const std::string& node_path, uint8_t bridge_feat_idx,
                                   uint8_t bridge_report_id, bool bridge_addressed);
    ~LogitechHIDPP20ReceiverWatcher();

    bool        Start();
    bool        IsAlive();

    /*-----------------------------------------------------*\
    | Built sub-device registry, shared by all watchers.    |
    | A poke reaches a built controller; a controller       |
    | deregisters at the top of its destructor under the    |
    | same lock, so a poke can never touch a dying one.     |
    \*-----------------------------------------------------*/
    static void RegisterSubDevice(const std::string& node_path, uint8_t index, LogitechHIDPP20Controller* controller);
    static void UnregisterSubDevice(LogitechHIDPP20Controller* controller);

private:
    void        ReaderThreadFunc();
    void        OnConnection(uint8_t index, int direction);
    static bool PokeSubDevice(const std::string& node_path, uint8_t index, int direction);
    static void PokeNode(const std::string& node_path, int direction);

    std::string                     node_path;
    uint8_t                         bridge_feat_idx;
    uint8_t                         bridge_report_id;
    bool                            bridge_addressed;
    std::string                     log_tag;

    hid_device*                     dev;

    std::thread*                    reader_thread;
    std::atomic<bool>               running;
    std::atomic<bool>               alive;
};

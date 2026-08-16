/*---------------------------------------------------------*\
| LogitechHIDPP20ReceiverWatcher.cpp                        |
|                                                           |
|   Persistent per-receiver-node listener                   |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include "LogitechHIDPP20ReceiverWatcher.h"
#include "LogitechHIDPP20Controller.h"
#include "DetectionManager.h"
#include "LogManager.h"

#define LOG_TAG log_tag.c_str()

/*---------------------------------------------------------*\
| Give up on the node after this many consecutive read      |
| errors; the receiver was unplugged.                       |
\*---------------------------------------------------------*/
static const int WATCHER_READ_ERROR_LIMIT = 10;

/*---------------------------------------------------------*\
| Built sub-device registry. Keyed on node and index so one |
| watcher can poke any of the up-to-six devices paired to   |
| its receiver.                                             |
\*---------------------------------------------------------*/
static std::map<std::pair<std::string, uint8_t>, LogitechHIDPP20Controller*> subdevice_registry;
static std::mutex                                                            subdevice_registry_mutex;

void LogitechHIDPP20ReceiverWatcher::RegisterSubDevice(const std::string& node_path, uint8_t index, LogitechHIDPP20Controller* controller)
{
    std::lock_guard<std::mutex> lock(subdevice_registry_mutex);
    subdevice_registry[std::make_pair(node_path, index)] = controller;
}

void LogitechHIDPP20ReceiverWatcher::UnregisterSubDevice(LogitechHIDPP20Controller* controller)
{
    std::lock_guard<std::mutex> lock(subdevice_registry_mutex);

    for(std::map<std::pair<std::string, uint8_t>, LogitechHIDPP20Controller*>::iterator it = subdevice_registry.begin();
        it != subdevice_registry.end();)
    {
        if(it->second == controller)
        {
            it = subdevice_registry.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

bool LogitechHIDPP20ReceiverWatcher::PokeSubDevice(const std::string& node_path, uint8_t index, int direction)
{
    std::lock_guard<std::mutex> lock(subdevice_registry_mutex);

    std::map<std::pair<std::string, uint8_t>, LogitechHIDPP20Controller*>::iterator it =
        subdevice_registry.find(std::make_pair(node_path, index));

    if(it == subdevice_registry.end())
    {
        return false;
    }

    it->second->NudgeConnection(direction);

    return true;
}

bool LogitechHIDPP20ReceiverWatcher::HasSubDevice(const std::string& node_path, uint8_t index)
{
    std::lock_guard<std::mutex> lock(subdevice_registry_mutex);

    return subdevice_registry.count(std::make_pair(node_path, index)) != 0;
}

LogitechHIDPP20ReceiverWatcher::LogitechHIDPP20ReceiverWatcher(const std::string& node_path, uint8_t bridge_feat_idx,
                                                               uint8_t bridge_report_id, bool bridge_addressed)
{
    this->node_path        = node_path;
    this->bridge_feat_idx  = bridge_feat_idx;
    this->bridge_report_id = bridge_report_id;
    this->bridge_addressed = bridge_addressed;
    this->log_tag          = "[Logitech receiver watcher @ " + node_path + "]";
    this->dev              = nullptr;
    this->reader_thread     = nullptr;
    this->worker_thread     = nullptr;
    this->running           = false;
    this->alive             = false;
}

LogitechHIDPP20ReceiverWatcher::~LogitechHIDPP20ReceiverWatcher()
{
    running.store(false);
    queue_cv.notify_all();

    if(reader_thread)
    {
        reader_thread->join();
        delete reader_thread;
    }

    if(worker_thread)
    {
        worker_thread->join();
        delete worker_thread;
    }

    if(dev)
    {
        hid_close(dev);
    }
}

bool LogitechHIDPP20ReceiverWatcher::Start()
{
    dev = hid_open_path(node_path.c_str());

    if(dev == nullptr)
    {
        return false;
    }

    running.store(true);
    alive.store(true);

    reader_thread = new std::thread(&LogitechHIDPP20ReceiverWatcher::ReaderThreadFunc, this);
    worker_thread = new std::thread(&LogitechHIDPP20ReceiverWatcher::WorkerThreadFunc, this);

    LOG_INFO("%s Watching for connection events", LOG_TAG);

    return true;
}

bool LogitechHIDPP20ReceiverWatcher::IsAlive()
{
    return alive.load();
}

void LogitechHIDPP20ReceiverWatcher::SetSlots(const std::map<uint8_t, std::string>& new_slots)
{
    std::lock_guard<std::mutex> lock(slot_mutex);
    slots = new_slots;
}

/*---------------------------------------------------------*\
| A slot changed state. A built controller gets the nudge   |
| (its own threads take it from there); a booked one is     |
| queued for the worker to build. Nothing to do for a       |
| disconnect on a slot with no controller.                  |
\*---------------------------------------------------------*/
void LogitechHIDPP20ReceiverWatcher::OnConnection(uint8_t index, int direction)
{
    if(PokeSubDevice(node_path, index, direction))
    {
        LOG_DEBUG("%s index=0x%02X nudged %+d", LOG_TAG, index, direction);
        return;
    }

    if(direction < 0)
    {
        return;
    }

    std::string device_id;

    {
        std::lock_guard<std::mutex> lock(slot_mutex);

        std::map<uint8_t, std::string>::iterator it = slots.find(index);

        if(it == slots.end())
        {
            /*---------------------------------------------*\
            | Paired after our last scan. A rescan will     |
            | book it, same as before the watcher existed.  |
            \*---------------------------------------------*/
            LOG_DEBUG("%s index=0x%02X is not a slot we know", LOG_TAG, index);
            return;
        }

        device_id = it->second;
    }

    {
        std::lock_guard<std::mutex> lock(queue_mutex);
        realize_queue.push_back(device_id);
    }

    queue_cv.notify_all();
}

/*---------------------------------------------------------*\
| Sole reader of the watcher's handle. NEVER sends, never   |
| builds, decode, flag, continue. Realizing happens on the  |
| worker so a slow build cannot back the wire up.           |
\*---------------------------------------------------------*/
void LogitechHIDPP20ReceiverWatcher::ReaderThreadFunc()
{
    int errors = 0;

    while(running.load())
    {
        uint8_t buf[64] = {};
        int result = hid_read_timeout(dev, buf, sizeof(buf), 500);

        if(result < 0)
        {
            if(++errors >= WATCHER_READ_ERROR_LIMIT)
            {
                LOG_DEBUG("%s Node is gone, going dormant", LOG_TAG);
                break;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        errors = 0;

        if(result == 0)
        {
            continue;
        }

        if(bridge_feat_idx != 0)
        {
            /*---------------------------------------------*\
            | CentPPBridge event 0:                         |
            | ConnectionStateChangedEvent data[1] = number  |
            | of connected sub-devices for the whole        |
            | bridge, so every slot gets the direction.     |
            \*---------------------------------------------*/
            if(buf[0] != bridge_report_id)
            {
                continue;
            }

            int     hdr  = bridge_addressed ? 1 : 0;
            uint8_t feat = buf[3 + hdr];
            uint8_t func = buf[4 + hdr];

            if(feat != bridge_feat_idx || (func & 0xF0) != 0x00 || (func & 0x0F) == HIDPP20_SW_ID)
            {
                continue;
            }

            uint8_t num_devices = buf[6 + hdr];
            int     direction   = (num_devices > 0) ? 1 : -1;

            LOG_DEBUG("%s Bridge ConnectionStateChanged: %d sub-device(s)", LOG_TAG, num_devices);

            std::map<uint8_t, std::string> slots_copy;

            {
                std::lock_guard<std::mutex> lock(slot_mutex);
                slots_copy = slots;
            }

            for(std::map<uint8_t, std::string>::iterator it = slots_copy.begin(); it != slots_copy.end(); ++it)
            {
                OnConnection(it->first, direction);
            }

            continue;
        }

        /*-------------------------------------------------*\
        | HID++ 1.0 connection notifications from the       |
        | receiver: 0x41 device connection (flags bit       |
        | 0x40 = paired but not linked), 0x40 device        |
        | disconnection. Disconnects are logged only,       |
        | built controllers find out on their own and       |
        | booked slots have nothing to tear down.           |
        \*-------------------------------------------------*/
        if(buf[0] != LOGITECH_SHORT_MESSAGE && buf[0] != LOGITECH_LONG_MESSAGE)
        {
            continue;
        }

        uint8_t index  = buf[1];
        uint8_t sub_id = buf[2];
        uint8_t flags  = buf[4];

        if(sub_id == 0x41)
        {
            bool link_established = !(flags & 0x40);

            LOG_DEBUG("%s index=0x%02X connection notification flags=0x%02X link=%d",
                      LOG_TAG, index, flags, link_established);

            if(link_established)
            {
                OnConnection(index, 1);
            }
        }
        else if(sub_id == 0x40)
        {
            LOG_DEBUG("%s index=0x%02X disconnection notification", LOG_TAG, index);
        }
        else
        {
            continue;
        }
    }

    alive.store(false);
    queue_cv.notify_all();
}

/*---------------------------------------------------------*\
| Builds happen here, off the read loop. WaitForDetection   |
| first: a running pass may be building this very device,   |
| and RealizeLinkedDevice re-checks under its own lock.     |
\*---------------------------------------------------------*/
void LogitechHIDPP20ReceiverWatcher::WorkerThreadFunc()
{
    while(running.load())
    {
        std::string device_id;

        {
            std::unique_lock<std::mutex> lock(queue_mutex);

            queue_cv.wait(lock, [this]{ return !realize_queue.empty() || !running.load(); });

            if(!running.load())
            {
                return;
            }

            if(!realize_queue.empty())
            {
                device_id = realize_queue.front();
                realize_queue.pop_front();
            }
        }

        if(!device_id.empty())
        {
            LOG_INFO("%s Device %s connected, building it", LOG_TAG, device_id.c_str());

            DetectionManager::get()->WaitForDetection();

            /*---------------------------------------------*\
            | Name our node: a device that lost its         |
            | booking while it was away gets rebuilt from   |
            | the node that just reported it.               |
            \*---------------------------------------------*/
            DetectionManager::get()->RealizeLinkedDevice(device_id, node_path);

            continue;
        }
    }
}

/*---------------------------------------------------------*\
| RGBController_LogitechHIDPP20.h                           |
|                                                           |
|   RGBController for unified Logitech HID++ 2.0 devices    |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <map>
#include <mutex>
#include <set>
#include "RGBController.h"
#include "LogitechHIDPP20Controller.h"

class RGBController_LogitechHIDPP20 : public RGBController
{
public:
    RGBController_LogitechHIDPP20(LogitechHIDPP20Controller* controller_ptr);
    ~RGBController_LogitechHIDPP20();

    void        SetupZones();
    void        SetupZones8080();
    bool        PerKey8080Capable() const;

    void        DeviceUpdateLEDs();
    void        DeviceUpdateZoneLEDs(int zone);
    void        DeviceUpdateSingleLED(int led);

    void        DeviceUpdateMode();
    void        DeviceSaveMode();

    bool        ReapplyActiveMode();

    LogitechHIDPP20Controller*  GetController() const   { return controller; }

private:
    LogitechHIDPP20Controller*    controller;

    /*---------------------------------------------------------*\
    | A frame is one wire transaction, held from the prep       |
    | through the writes to the FrameEnd that matches their     |
    | ACKs back. The lock lives on the controller, because the  |
    | power thread sends on its own schedule and must wait for  |
    | the frame rather than cut into it — see TransactionMutex. |
    |                                                           |
    | Recursive: the mode and zone entry points call the LED    |
    | one, and the frame itself sends.                          |
    \*---------------------------------------------------------*/

    /*---------------------------------------------------------*\
    | Repaint callback handler. Registered with the controller  |
    | as request_repaint_fn and invoked from the power thread   |
    | for dim/wake when no animation is driving updates.        |
    \*---------------------------------------------------------*/
    void                        OnRepaintRequest();

    /*---------------------------------------------------------*\
    | Per-key frame body. Registered with the controller as the |
    | frame sender callback and invoked from its sender thread  |
    | with the newest submitted snapshot: diffs it against      |
    | sent_colors and puts the differences on the wire.         |
    \*---------------------------------------------------------*/
    void                        SendPerKeyFrame(std::vector<RGBColor>& snapshot);

    /*---------------------------------------------------------*\
    | Build one matrix (map != nullptr) or linear zone from a   |
    | name + geometry + (led name, wire value) list, appending  |
    | to zones / leds / led_to_zone_id. Shared by the static-   |
    | table layout paths (mouse, headset).                      |
    |                                                           |
    | TODO: once the G522 and the 0x8080 keyboards are both     |
    | hardware-confirmed working as-is, fold the per-type       |
    | layout tables (MouseLayout / HeadsetLayout / keyboard)    |
    | into one generic DeviceLayout table + resolver keyed by   |
    | name|PID, with a feature tag selecting the wire-address   |
    | interpretation. Deferred to avoid disturbing the tested   |
    | wire paths during a refactor.                             |
    \*---------------------------------------------------------*/
    void                        AddLayoutZone(const std::string&                                   zone_name,
                                              zone_type                                            type,
                                              unsigned int                                         rows,
                                              unsigned int                                         cols,
                                              const unsigned int*                                  map,
                                              const std::vector<std::pair<std::string, uint16_t>>& zone_leds);

    /*---------------------------------------------------------*\
    | When true, the next DeviceUpdateMode cycle sends its      |
    | SetZoneEffect calls with persist=true instead of the      |
    | default ephemeral write. Used by DeviceSaveMode to replay |
    | the active mode as a NVM-committed effect on 0x8070       |
    | devices, which default to non-persistent live writes.     |
    \*---------------------------------------------------------*/
    bool                        save_pending = false;

    /*---------------------------------------------------------*\
    | Maps OpenRGB LED index -> HID++ per-key zone ID           |
    \*---------------------------------------------------------*/
    std::vector<uint16_t>       led_to_zone_id;

    /*---------------------------------------------------------*\
    | Reverse map: zone_id -> LED index (-1 if no LED).         |
    | Indexed 0..255 (zone IDs are bytes). Built once in        |
    | SetupZones to avoid scanning led_to_zone_id at commit     |
    | time, which would be O(N) per acked zone.                 |
    \*---------------------------------------------------------*/
    std::vector<int>            zone_id_to_led_idx;

    /*---------------------------------------------------------*\
    | Last successfully committed colors for delta updates.     |
    | An entry of HIDPP20_UNCOMMITTED (0xFF000000) marks an LED |
    | whose last write didn't ACK and which therefore needs to  |
    | be re-pushed in the next frame regardless of color delta. |
    | The high byte (0xFF) is impossible for any value produced |
    | by ToRGBColor() so it never collides with a real color.   |
    \*---------------------------------------------------------*/
    std::vector<RGBColor>       sent_colors;
    uint32_t                    last_init_gen = 0;

    /*-----------------------------------------------------*\
    | Rolling resync cursor (see HIDPP20_RESYNC_KEYS_MIN).  |
    | Walks the LED list one frame at a time so every key   |
    | is repainted within a bounded number of frames.       |
    \*-----------------------------------------------------*/
    size_t                      resync_cursor = 0;

    /*---------------------------------------------------------*\
    | Zones the firmware refuses. Surfacing unknown zones means |
    | some may be positions the device rejects or never ACKs —  |
    | left in the delta they would re-send every frame and hold |
    | the buffer-complete gate open forever. A zone that misses |
    | its ACK too many times in a row is muted: kept in the UI, |
    | dropped from the wire and the gate. Reset on reinit, in   |
    | case the firmware behaves differently on a new claim.     |
    \*---------------------------------------------------------*/
    std::map<uint16_t, uint8_t> zone_miss_counts;
    std::set<uint16_t>          dead_zones;

    /*---------------------------------------------------------*\
    | Feature 0x8080 per-key addressing: maps OpenRGB LED       |
    | index -> (keyType, keyId) wire pair. Built in SetupZones  |
    | from the runtime enumeration; an entry with keyType 0 +   |
    | keyId 0 marks an LED that the device did not enumerate    |
    | (present in the matrix but unaddressable). Parallel to    |
    | led_to_zone_id, used only on the 0x8080 path.             |
    \*---------------------------------------------------------*/
    std::vector<std::pair<uint16_t, uint8_t>> led_to_keytype_keyid_8080;
};

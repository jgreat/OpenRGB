/*---------------------------------------------------------*\
| LianLiUniHubSLInfinityController.h                        |
|                                                           |
|   Driver for Lian Li SL Infinity Uni Hub                  |
|                                                           |
|   Pau Verdeguer                               13 May 2026 |
|   Simon McKenna                               21 Oct 2023 |
|   Will Kennedy                                17 Jan 2023 |
|   Oliver P                                    26 Apr 2022 |
|   Credit to Luca Lovisa for original work.                |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#pragma once

#include <string>
#include <hidapi.h>
#include "RGBController.h"

/*---------------------------------------------------------*\
| Zone / LED dimensions                                     |
\*---------------------------------------------------------*/
enum
{
    UNIHUB_SLINF_CHANNEL_COUNT              = 0x08,         // 4 ports x 2 rings
    UNIHUB_SLINF_CHAN_LED_COUNT             = 0x10 * 6,
};

/*---------------------------------------------------------*\
| Hardware effect IDs                                       |
\*---------------------------------------------------------*/
enum
{
    UNIHUB_SLINF_LED_MODE_STATIC_COLOR             = 0x01,
    UNIHUB_SLINF_LED_MODE_BREATHING                = 0x02,
    UNIHUB_SLINF_LED_MODE_RAINBOW_MORPH            = 0x04,
    UNIHUB_SLINF_LED_MODE_RAINBOW                  = 0x05,
    UNIHUB_SLINF_LED_MODE_BREATHING_RAINBOW        = 0x06,
    UNIHUB_SLINF_LED_MODE_METEOR_RAINBOW           = 0x08,
    UNIHUB_SLINF_LED_MODE_COLOR_CYCLE              = 0x18,
    UNIHUB_SLINF_LED_MODE_METEOR                   = 0x19,
    UNIHUB_SLINF_LED_MODE_RUNWAY                   = 0x1A,
    UNIHUB_SLINF_LED_MODE_MOP_UP                   = 0x1B,
    UNIHUB_SLINF_LED_MODE_TAICHI                   = 0x1C,
    UNIHUB_SLINF_LED_MODE_DOUBLE_METEOR            = 0x1D,
    UNIHUB_SLINF_LED_MODE_METEOR_CONTEST           = 0x1E,
    UNIHUB_SLINF_LED_MODE_METEOR_MIX               = 0x1F,
    UNIHUB_SLINF_LED_MODE_RETURN_ARC               = 0x20,
    UNIHUB_SLINF_LED_MODE_DOUBLE_ARC               = 0x21,
    UNIHUB_SLINF_LED_MODE_DOOR                     = 0x22,
    UNIHUB_SLINF_LED_MODE_DISCO                    = 0x23,
    UNIHUB_SLINF_LED_MODE_HEART_BEAT               = 0x24,
    UNIHUB_SLINF_LED_MODE_LOTTERY                  = 0x26,
    UNIHUB_SLINF_LED_MODE_COLORFUL_METEOR          = 0x27,
    UNIHUB_SLINF_LED_MODE_WARNING                  = 0x29,
    UNIHUB_SLINF_LED_MODE_VOICE                    = 0x2A,
    UNIHUB_SLINF_LED_MODE_MIXING                   = 0x2B,
    UNIHUB_SLINF_LED_MODE_STACK                    = 0x2C,
    UNIHUB_SLINF_LED_MODE_TIDE                     = 0x2D,
    UNIHUB_SLINF_LED_MODE_SCAN                     = 0x2E,
    UNIHUB_SLINF_LED_MODE_REFLECT                  = 0x30,
    UNIHUB_SLINF_LED_MODE_RAINBOW_SIM              = 0x32,
    UNIHUB_SLINF_LED_MODE_WARNING_SIM              = 0x36,
    UNIHUB_SLINF_LED_MODE_VOICE_SIM                = 0x37,
    UNIHUB_SLINF_LED_MODE_MIXING_SIM               = 0x38,
    UNIHUB_SLINF_LED_MODE_STACK_SIM                = 0x39,
    UNIHUB_SLINF_LED_MODE_TIDE_SIM                 = 0x3A,
    UNIHUB_SLINF_LED_MODE_SCAN_SIM                 = 0x3B,
    UNIHUB_SLINF_LED_MODE_DOOR_SIM                 = 0x3C,
    UNIHUB_SLINF_LED_MODE_RAINBOW_MORPH_SIM        = 0x3F,
    UNIHUB_SLINF_LED_MODE_ELECTRIC_CURRENT_SIM     = 0x41,
    UNIHUB_SLINF_LED_MODE_HEART_BEAT_SIM           = 0x42,
    UNIHUB_SLINF_LED_MODE_HEART_BEAT_RUNWAY_SIM    = 0x43,
    UNIHUB_SLINF_LED_MODE_MOP_UP_SIM               = 0x44,
    UNIHUB_SLINF_LED_MODE_HEART_BEAT_RUNWAY        = 0x45,
    UNIHUB_SLINF_LED_MODE_RUNWAY_MERGED            = 0x46,
    UNIHUB_SLINF_LED_MODE_MOP_UP_MERGED            = 0x47,
    UNIHUB_SLINF_LED_MODE_MIXING_MERGED            = 0x48,
    UNIHUB_SLINF_LED_MODE_STACK_MERGED             = 0x49,
    UNIHUB_SLINF_LED_MODE_TIDE_MERGED              = 0x4A,
    UNIHUB_SLINF_LED_MODE_SCAN_MERGED              = 0x4B,
    UNIHUB_SLINF_LED_MODE_DOOR_MERGED              = 0x4C,
    UNIHUB_SLINF_LED_MODE_HEART_BEAT_RUNWAY_MERGED = 0x4D,
    UNIHUB_SLINF_LED_MODE_ELECTRIC_CURRENT_MERGED  = 0x4E,
};

/*---------------------------------------------------------*\
| Parameter codes: speed, direction, brightness             |
\*---------------------------------------------------------*/
enum
{
    UNIHUB_SLINF_LED_SPEED_000              = 0x02,
    UNIHUB_SLINF_LED_SPEED_025              = 0x01,
    UNIHUB_SLINF_LED_SPEED_050              = 0x00,
    UNIHUB_SLINF_LED_SPEED_075              = 0xFF,
    UNIHUB_SLINF_LED_SPEED_100              = 0xFE,
};

enum
{
    UNIHUB_SLINF_LED_DIRECTION_LTR          = 0x00,
    UNIHUB_SLINF_LED_DIRECTION_RTL          = 0x01,
};

enum
{
    UNIHUB_SLINF_LED_BRIGHTNESS_000         = 0x08,
    UNIHUB_SLINF_LED_BRIGHTNESS_025         = 0x03,
    UNIHUB_SLINF_LED_BRIGHTNESS_050         = 0x02,
    UNIHUB_SLINF_LED_BRIGHTNESS_075         = 0x01,
    UNIHUB_SLINF_LED_BRIGHTNESS_100         = 0x00,
};

/*---------------------------------------------------------*\
| Protocol                                                  |
\*---------------------------------------------------------*/
enum
{
    UNIHUB_SLINF_TRANSACTION_ID             = 0xE0,   // First byte of every packet
};

/*---------------------------------------------------------*\
| Uni Hub SL Infinity controller                            |
\*---------------------------------------------------------*/
class LianLiUniHubSLInfinityController
{
public:
    LianLiUniHubSLInfinityController(hid_device* dev_handle, const char* path, std::string dev_name);
    ~LianLiUniHubSLInfinityController();

    std::string         GetDeviceLocation();
    std::string         GetFirmwareVersionString();
    std::string         GetName();
    std::string         GetSerialString();

    /*----------------------------------------------------*\
    | Per-LED mode (for modes Custom and Breathing): push  |
    | raw color data to one zone.                          |
    \*----------------------------------------------------*/
    void                SetChannelLEDs
                                (
                                unsigned char       channel,
                                RGBColor*           colors,
                                unsigned int        num_colors,
                                unsigned char       effect,
                                unsigned char       speed,
                                unsigned int        brightness_hw
                                );

    void                SendColorData
                                (
                                unsigned char       channel,
                                unsigned int        num_leds,
                                unsigned char*      led_data
                                );

    void                SendEffectStage
                                (
                                unsigned char       channel,
                                unsigned char       effect,
                                unsigned char       speed,
                                unsigned int        direction,
                                unsigned int        brightness
                                );

    void                SendGlobalTrigger();

    /*---------------------------------------------------------------*\
    | Tier 1 effect: send an independent hardware effect to one zone. |
    \*---------------------------------------------------------------*/
    void                SetChannelMode
                                (
                                unsigned char       channel,
                                const mode&         active_mode,
                                unsigned int        num_fans
                                );

    /*---------------------------------------------------------------*\
    | Tier 2 effect (Simultaneous): only stage the inner ring. The    |
    | hardware automatically mirrors the animation to the outer ring. |
    \*---------------------------------------------------------------*/
    void                SetChannelModeInnerOnly
                                (
                                unsigned char       inner_channel,
                                const mode&         active_mode,
                                unsigned int        num_fans
                                );



    /*----------------------------------------------------------------*\
    | Tier 3 effect (Merged): run a single effect across all fans.     |
    | The hardware enters a special Merged mode where the channels are |
    | linked together. Channels 1-7 become "Slaves" of channel 0, so   |
    | any updates to channel 0 automatically propagate to the rest of  |
    | the controller.                                                  |
    \*----------------------------------------------------------------*/
    void                SetMergedMode(const mode& active_mode);

    /*---------------------------------------------------------------*\
    | Un-merge: re-stage all 8 zones from cache and trigger           |
    \*---------------------------------------------------------------*/
    void                SendGlobalReset();

    bool                IsMerged() const { return is_merged; }

private:
    /*----------------------------------------------------*\
    | Re-sends the last committed data for a zone without  |
    | changing its cache. This keeps a partner zone's      |
    | current state alive while we update its sibling.     |
    \*----------------------------------------------------*/
    void                SendCachedZoneData(unsigned char channel);

    /*----------------------------------------------------*\
    | Stages a port pair in even-first order. The updated  |
    | channel gets new data, and the partner channel is    |
    | replayed from its cache so we don't lose its state.  |
    \*----------------------------------------------------*/
    void                StagePortPair
                                (
                                unsigned char       channel,
                                unsigned int        num_leds,
                                unsigned char*      led_data,
                                unsigned char       effect,
                                unsigned char       speed,
                                unsigned int        direction,
                                unsigned int        brightness
                                );

    hid_device*         dev;
    std::string         location;
    std::string         name;

    /*----------------------------------------------------*\
    | Per-zone state caches.                               |
    | The controller needs both zones of a port staged     |
    | before each trigger. zone_color_cache holds the last |
    | committed color payload (96 LEDs x 3 bytes = 288     |
    | bytes per zone).                                     |
    |                                                      |
    | zone_effect_cache holds:                             |
    | [effect, speed, direction, brt].                     |
    \*----------------------------------------------------*/
    unsigned char       zone_color_cache [UNIHUB_SLINF_CHANNEL_COUNT][UNIHUB_SLINF_CHAN_LED_COUNT * 3];
    unsigned char       zone_effect_cache[UNIHUB_SLINF_CHANNEL_COUNT][4];

    bool                is_merged;  // To keep track of whether the hardware is in Merged mode.
};

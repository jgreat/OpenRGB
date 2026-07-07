/*---------------------------------------------------------*\
| MSIMysticLight1603Controller.cpp                          |
|                                                           |
|   Driver for MSI Mystic Light MS-1603 keyboards           |
|                                                           |
|   hayatboj                                  18 April 2026 |
|                                                           |
|   This file is part of the OpenRGB project                |
|   SPDX-License-Identifier: GPL-2.0-or-later               |
\*---------------------------------------------------------*/

#include "MSIMysticLight1603Controller.h"

#include <algorithm>
#include <thread>
#include <utility>

#include "StringUtils.h"

namespace
{
const std::array<MSIMysticLight1603Controller::ZoneMask, MSIMysticLight1603Controller::ZoneCount> zone_masks =
{{
    {{0x01, 0x00, 0x00}},
    {{0x02, 0x00, 0x00}},
    {{0x04, 0x00, 0x00}},
    {{0x08, 0x00, 0x00}},
    {{0x10, 0x00, 0x00}},
    {{0x20, 0x00, 0x00}},
    {{0x40, 0x00, 0x00}},
    {{0x80, 0x00, 0x00}},
    {{0x00, 0x01, 0x00}},
    {{0x00, 0x02, 0x00}},
    {{0x00, 0x04, 0x00}},
    {{0x00, 0x08, 0x00}},
    {{0x00, 0x10, 0x00}},
    {{0x00, 0x20, 0x00}},
    {{0x00, 0x40, 0x00}},
    {{0x00, 0x80, 0x00}},
    {{0x00, 0x00, 0x01}},
    {{0x00, 0x00, 0x02}},
    {{0x00, 0x00, 0x04}},
    {{0x00, 0x00, 0x08}},
    {{0x00, 0x00, 0x10}},
    {{0x00, 0x00, 0x20}},
    {{0x00, 0x00, 0x40}},
    {{0x00, 0x00, 0x80}},
}};

const std::array<std::array<unsigned char, 2>, 3> breathing_speeds =
{{
    {{0x20, 0x03}},
    {{0x58, 0x02}},
    {{0x90, 0x01}},
}};

const std::array<std::array<unsigned char, 2>, 3> dance_speeds =
{{
    {{0x2C, 0x01}},
    {{0xC8, 0x00}},
    {{0x64, 0x00}},
}};

const std::array<std::array<unsigned char, 2>, 3> wheel_speeds =
{{
    {{0xF4, 0x01}},
    {{0x5E, 0x01}},
    {{0xC8, 0x00}},
}};

const std::array<std::array<unsigned char, 2>, 3> wave_speeds =
{{
    {{0xF4, 0x01}},
    {{0x5E, 0x01}},
    {{0xC8, 0x00}},
}};

const std::array<Color, 7> dance_colors =
{{
    {0xFF, 0x00, 0x00},
    {0xFF, 0xFF, 0x00},
    {0x00, 0xFF, 0x00},
    {0x00, 0xFF, 0xFF},
    {0x00, 0x00, 0xFF},
    {0xFF, 0x00, 0xFF},
    {0xFF, 0x00, 0x00},
}};

const std::array<unsigned char, 6> dance_markers = {{0x11, 0x21, 0x32, 0x43, 0x53, 0x64}};

const std::array<unsigned char, 4> wheel_markers = {{0x0F, 0x32, 0x55, 0x64}};

const std::array<unsigned char, 6> rainbow_wheel_markers = {{0x11, 0x21, 0x32, 0x43, 0x53, 0x64}};

constexpr unsigned int wheel_direction_right = 1;
constexpr unsigned int wave_direction_right  = 1;

const std::array<unsigned char, 5> wave_markers = {{0x14, 0x28, 0x3C, 0x50, 0x64}};
const std::array<unsigned char, 3> color_cycle_markers = {{0x21, 0x42, 0x64}};

const std::array<Color, 7> rainbow_wheel_colors =
{{
    {0xFF, 0x00, 0x00},
    {0xFF, 0xFF, 0x00},
    {0x00, 0xFF, 0x00},
    {0x00, 0xFF, 0xFF},
    {0x00, 0x00, 0xFF},
    {0xFF, 0x00, 0xFF},
    {0xFF, 0x00, 0x00},
}};

const std::array<std::pair<MSIMysticLight1603Controller::ZoneMask, Color>, MSIMysticLight1603Controller::ZoneCount> rainbow_breathing_sequence =
{{
    {{{0x01, 0x00, 0x00}}, {0xFF, 0x00, 0x00}},
    {{{0x00, 0x08, 0x00}}, {0xFF, 0x00, 0x00}},
    {{{0x00, 0x10, 0x00}}, {0xFF, 0x00, 0x00}},
    {{{0x02, 0x00, 0x00}}, {0xFF, 0x80, 0x00}},
    {{{0x00, 0x20, 0x00}}, {0xFF, 0x80, 0x00}},
    {{{0x00, 0x40, 0x00}}, {0xFF, 0x80, 0x00}},
    {{{0x04, 0x00, 0x00}}, {0x80, 0xFF, 0x00}},
    {{{0x00, 0x80, 0x00}}, {0x80, 0xFF, 0x00}},
    {{{0x08, 0x00, 0x00}}, {0x00, 0xFF, 0x00}},
    {{{0x00, 0x00, 0x01}}, {0x00, 0xFF, 0x00}},
    {{{0x10, 0x00, 0x00}}, {0x00, 0xFF, 0x80}},
    {{{0x00, 0x00, 0x02}}, {0x00, 0xFF, 0x00}},
    {{{0x20, 0x00, 0x00}}, {0x00, 0x80, 0xFF}},
    {{{0x00, 0x00, 0x04}}, {0x00, 0x80, 0xFF}},
    {{{0x40, 0x00, 0x00}}, {0x00, 0x00, 0xFF}},
    {{{0x00, 0x00, 0x08}}, {0x00, 0x80, 0xFF}},
    {{{0x80, 0x00, 0x00}}, {0x80, 0x00, 0xFF}},
    {{{0x00, 0x01, 0x00}}, {0x80, 0x00, 0xFF}},
    {{{0x00, 0x00, 0x10}}, {0x80, 0x00, 0xFF}},
    {{{0x00, 0x00, 0x20}}, {0x80, 0x00, 0xFF}},
    {{{0x00, 0x02, 0x00}}, {0xFF, 0x00, 0x80}},
    {{{0x00, 0x04, 0x00}}, {0xFF, 0x00, 0x80}},
    {{{0x00, 0x00, 0x40}}, {0xFF, 0x00, 0x80}},
    {{{0x00, 0x00, 0x80}}, {0xFF, 0x00, 0x80}},
}};
}

MSIMysticLight1603Controller::MSIMysticLight1603Controller
(
    hid_device* handle,
    const char* path
)
{
    dev = handle;

    if(dev && path)
    {
        location = path;
    }
}

MSIMysticLight1603Controller::~MSIMysticLight1603Controller()
{
    hid_close(dev);
}

void MSIMysticLight1603Controller::SetStatic(Color color, std::size_t zone)
{
    Initialize();
    ApplyStaticColor(zone, color);
}

void MSIMysticLight1603Controller::SetStatic(const std::vector<Color>& colors)
{
    Initialize();

    const std::size_t count = std::min(colors.size(), ZoneCount);

    for(std::size_t zone = 0; zone < count; zone++)
    {
        ApplyStaticColor(zone, colors[zone]);
    }
}

void MSIMysticLight1603Controller::SetBreathing(Color color, unsigned int speed)
{
    Initialize();
    SendPacket(BuildAllSelectorPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
    SendPacket(BuildBreathingPacket(color, speed));
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
}

void MSIMysticLight1603Controller::SetBreathing(Color primary, Color secondary, unsigned int speed)
{
    Initialize();
    SendPacket(BuildAllSelectorPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
    SendPacket(BuildBreathingPacket(primary, secondary, speed));
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
}

void MSIMysticLight1603Controller::SetRainbowBreathing(unsigned int speed)
{
    Initialize();

    for(const auto& step : rainbow_breathing_sequence)
    {
        Packet selector = {};
        selector[0] = 0x02;
        selector[1] = 0x01;
        selector[2] = step.first[0];
        selector[3] = step.first[1];
        selector[4] = step.first[2];

        SendPacket(selector);
        std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
        SendPacket(BuildBreathingPacket(step.second, speed));
        std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
    }
}

void MSIMysticLight1603Controller::SetBouncyWall(Color color)
{
    SendPacket(BuildAllSelectorPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
    SendPacket(BuildBouncyWallPacket(color));
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
}

void MSIMysticLight1603Controller::SetRainbowBouncyWall()
{
    SendPacket(BuildAllSelectorPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
    SendPacket(BuildRainbowBouncyWallPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
}

void MSIMysticLight1603Controller::SetColorCycle(Color primary, Color secondary, Color tertiary, unsigned int speed)
{
    SendPacket(BuildAllSelectorPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
    SendPacket(BuildColorCyclePacket(primary, secondary, tertiary, speed));
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
}

void MSIMysticLight1603Controller::SetRainbowColorCycle(unsigned int speed)
{
    SendPacket(BuildAllSelectorPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
    SendPacket(BuildRainbowColorCyclePacket(speed));
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
}

void MSIMysticLight1603Controller::SetWave(const std::array<Color, 5>& colors, unsigned int speed, unsigned int direction)
{
    SendPacket(BuildAllSelectorPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
    SendPacket(BuildWavePacket(colors, speed, direction));
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
}

void MSIMysticLight1603Controller::SetRainbowWave(unsigned int speed, unsigned int direction)
{
    SendPacket(BuildAllSelectorPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
    SendPacket(BuildRainbowWavePacket(speed, direction));
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
}

void MSIMysticLight1603Controller::SetDance(unsigned int speed)
{
    Initialize();
    SendPacket(BuildAllSelectorPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
    SendPacket(BuildEffectResetPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
    SendPacket(BuildAllSelectorPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
    SendPacket(BuildDancePacket(speed));
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
}

void MSIMysticLight1603Controller::SetWheel(Color primary, Color secondary, Color tertiary, unsigned int speed, unsigned int direction)
{
    SendPacket(BuildAllSelectorPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
    SendPacket(BuildWheelPacket(primary, secondary, tertiary, speed, direction));
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
}

void MSIMysticLight1603Controller::SetRainbowWheel(unsigned int speed, unsigned int direction)
{
    SendPacket(BuildAllSelectorPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
    SendPacket(BuildRainbowWheelPacket(speed, direction));
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
}

void MSIMysticLight1603Controller::SetOff(std::size_t zone)
{
    (void)zone;
    SetOff();
}

void MSIMysticLight1603Controller::SetOff()
{
    SendPacket(BuildAllSelectorPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
    SendPacket(BuildOffPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
}

std::string MSIMysticLight1603Controller::GetDeviceName()
{
    wchar_t tname[256];

    hid_get_manufacturer_string(dev, tname, 256);
    std::string name = StringUtils::wstring_to_string(tname);

    hid_get_product_string(dev, tname, 256);
    name.append(" ").append(StringUtils::wstring_to_string(tname));

    return(name);
}

std::string MSIMysticLight1603Controller::GetDeviceLocation()
{
    return("HID: " + location);
}

std::string MSIMysticLight1603Controller::GetFWVersion()
{
    return("");
}

std::string MSIMysticLight1603Controller::GetSerial()
{
    wchar_t serial_string[128];
    int ret = hid_get_serial_number_string(dev, serial_string, 128);

    if(ret != 0)
    {
        return("");
    }

    return(StringUtils::wstring_to_string(serial_string));
}

void MSIMysticLight1603Controller::SendPacket(const Packet& packet)
{
    hid_send_feature_report(dev, const_cast<unsigned char*>(packet.data()), packet.size());
}

void MSIMysticLight1603Controller::Initialize()
{
    SendPacket(BuildInitPacket());
    std::this_thread::sleep_for(std::chrono::milliseconds(InitializeDelayMs));
}

void MSIMysticLight1603Controller::ApplyStaticColor(std::size_t zone, Color color)
{
    if(zone >= ZoneCount)
    {
        return;
    }

    SendPacket(BuildSelectorPacket(zone));
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));

    SendPacket(BuildStaticPacket(color));
    std::this_thread::sleep_for(std::chrono::milliseconds(PacketDelayMs));
}

std::size_t MSIMysticLight1603Controller::NormalizeSpeed(unsigned int speed)
{
    return(std::min<std::size_t>(speed, 2));
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildInitPacket() const
{
    Packet packet = {};

    packet[0] = 0x02;
    packet[1] = 0xA0;

    return(packet);
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildEffectResetPacket() const
{
    Packet packet = {};

    packet[0] = 0x02;
    packet[1] = 0x02;

    return(packet);
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildOffPacket() const
{
    Packet packet = {};

    packet[0]  = 0x02;
    packet[1]  = 0x02;
    packet[2]  = 0x00;
    packet[3]  = 0x64;
    packet[4]  = 0x00;
    packet[5]  = 0x00;
    packet[6]  = 0x32;
    packet[7]  = 0x08;
    packet[8]  = 0x01;
    packet[9]  = 0x01;
    packet[10] = 0x00;
    packet[11] = 0xFF;
    packet[12] = 0xFF;
    packet[13] = 0xFF;
    packet[14] = 0x64;
    packet[15] = 0xFF;
    packet[16] = 0xFF;
    packet[17] = 0xFF;

    return(packet);
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildSelectorPacket(std::size_t zone) const
{
    Packet packet = {};
    const ZoneMask& mask = GetZoneMasks()[zone];

    packet[0] = 0x02;
    packet[1] = 0x01;
    packet[2] = mask[0];
    packet[3] = mask[1];
    packet[4] = mask[2];

    return(packet);
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildAllSelectorPacket() const
{
    Packet packet = {};

    packet[0] = 0x02;
    packet[1] = 0x01;

    for(std::size_t idx = 2; idx < 34; idx++)
    {
        packet[idx] = 0xFF;
    }

    return(packet);
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildStaticPacket(Color color) const
{
    Packet packet = {};

    packet[0]  = 0x02;
    packet[1]  = 0x02;
    packet[2]  = 0x01;
    packet[3]  = 0x90;
    packet[4]  = 0x01;
    packet[5]  = 0x00;
    packet[6]  = 0x00;
    packet[7]  = 0x0A;
    packet[8]  = 0x01;
    packet[9]  = 0x00;
    packet[10] = 0x00;
    packet[11] = color.R;
    packet[12] = color.G;
    packet[13] = color.B;
    packet[14] = 0x64;
    packet[15] = color.R;
    packet[16] = color.G;
    packet[17] = color.B;

    return(packet);
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildBreathingPacket(Color color, unsigned int speed) const
{
    Packet packet = {};
    const std::array<unsigned char, 2>& selected_speed = breathing_speeds[NormalizeSpeed(speed)];

    packet[0]  = 0x02;
    packet[1]  = 0x02;
    packet[2]  = 0x02;
    packet[3]  = selected_speed[0];
    packet[4]  = selected_speed[1];
    packet[5]  = 0x00;
    packet[6]  = 0x32;
    packet[7]  = 0x08;
    packet[8]  = 0x01;
    packet[9]  = 0x01;
    packet[10] = 0x00;
    packet[11] = color.R;
    packet[12] = color.G;
    packet[13] = color.B;
    packet[14] = 0x64;
    packet[15] = color.R;
    packet[16] = color.G;
    packet[17] = color.B;

    return(packet);
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildBreathingPacket(Color primary, Color secondary, unsigned int speed) const
{
    Packet packet = {};
    const std::array<unsigned char, 2>& selected_speed = breathing_speeds[NormalizeSpeed(speed)];

    packet[0]  = 0x02;
    packet[1]  = 0x02;
    packet[2]  = 0x02;
    packet[3]  = selected_speed[0];
    packet[4]  = selected_speed[1];
    packet[5]  = 0x00;
    packet[6]  = 0x32;
    packet[7]  = 0x08;
    packet[8]  = 0x01;
    packet[9]  = 0x01;
    packet[10] = 0x00;
    packet[11] = primary.R;
    packet[12] = primary.G;
    packet[13] = primary.B;
    packet[14] = 0x32;
    packet[15] = secondary.R;
    packet[16] = secondary.G;
    packet[17] = secondary.B;
    packet[18] = 0x64;
    packet[19] = primary.R;
    packet[20] = primary.G;
    packet[21] = primary.B;
    packet[22] = 0x00;

    return(packet);
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildBouncyWallPacket(Color color) const
{
    Packet packet = {};

    packet[0]  = 0x02;
    packet[1]  = 0x02;
    packet[2]  = 0x07;
    packet[3]  = 0x64;
    packet[4]  = 0x00;
    packet[5]  = 0x00;
    packet[6]  = 0x32;
    packet[7]  = 0x02;
    packet[8]  = 0x00;
    packet[9]  = 0x00;
    packet[10] = 0x00;
    packet[11] = 0x00;
    packet[12] = 0x00;
    packet[13] = 0x00;
    packet[14] = 0x32;
    packet[15] = color.R;
    packet[16] = color.G;
    packet[17] = color.B;
    packet[18] = 0x64;

    return(packet);
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildRainbowBouncyWallPacket() const
{
    Packet packet = {};

    packet[0]  = 0x02;
    packet[1]  = 0x02;
    packet[2]  = 0x07;
    packet[3]  = 0x64;
    packet[4]  = 0x00;
    packet[5]  = 0x00;
    packet[6]  = 0x32;
    packet[7]  = 0x02;
    packet[8]  = 0x01;
    packet[9]  = 0x00;
    packet[10] = 0x00;
    packet[11] = 0x00;
    packet[12] = 0x00;
    packet[13] = 0x00;
    packet[14] = 0x64;

    return(packet);
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildColorCyclePacket(Color primary, Color secondary, Color tertiary, unsigned int speed) const
{
    Packet packet = {};
    const std::array<unsigned char, 2>& selected_speed = breathing_speeds[NormalizeSpeed(speed)];

    packet[0]  = 0x02;
    packet[1]  = 0x02;
    packet[2]  = 0x03;
    packet[3]  = selected_speed[0];
    packet[4]  = selected_speed[1];
    packet[5]  = 0x00;
    packet[6]  = 0x32;
    packet[7]  = 0x08;
    packet[8]  = 0x00;
    packet[9]  = 0x00;
    packet[10] = 0x00;
    packet[11] = primary.R;
    packet[12] = primary.G;
    packet[13] = primary.B;
    packet[14] = color_cycle_markers[0];
    packet[15] = secondary.R;
    packet[16] = secondary.G;
    packet[17] = secondary.B;
    packet[18] = color_cycle_markers[1];
    packet[19] = tertiary.R;
    packet[20] = tertiary.G;
    packet[21] = tertiary.B;
    packet[22] = color_cycle_markers[2];
    packet[23] = primary.R;
    packet[24] = primary.G;
    packet[25] = primary.B;

    return(packet);
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildRainbowColorCyclePacket(unsigned int speed) const
{
    Packet packet = {};
    const std::array<unsigned char, 2>& selected_speed = breathing_speeds[NormalizeSpeed(speed)];

    packet[0]  = 0x02;
    packet[1]  = 0x02;
    packet[2]  = 0x03;
    packet[3]  = selected_speed[0];
    packet[4]  = selected_speed[1];
    packet[5]  = 0x00;
    packet[6]  = 0x32;
    packet[7]  = 0x08;
    packet[8]  = 0x00;
    packet[9]  = 0x00;
    packet[10] = 0x00;
    packet[11] = rainbow_wheel_colors[0].R;
    packet[12] = rainbow_wheel_colors[0].G;
    packet[13] = rainbow_wheel_colors[0].B;

    std::size_t offset = 14;

    for(std::size_t idx = 0; idx < rainbow_wheel_markers.size(); idx++)
    {
        packet[offset]     = rainbow_wheel_markers[idx];
        packet[offset + 1] = rainbow_wheel_colors[idx + 1].R;
        packet[offset + 2] = rainbow_wheel_colors[idx + 1].G;
        packet[offset + 3] = rainbow_wheel_colors[idx + 1].B;
        offset += 4;
    }

    return(packet);
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildWavePacket(const std::array<Color, 5>& colors, unsigned int speed, unsigned int direction) const
{
    Packet packet = {};
    const std::array<unsigned char, 2>& selected_speed = wave_speeds[NormalizeSpeed(speed)];

    packet[0]  = 0x02;
    packet[1]  = 0x02;
    packet[2]  = 0x04;
    packet[3]  = selected_speed[0];
    packet[4]  = selected_speed[1];
    packet[5]  = 0x00;
    packet[6]  = 0x32;
    packet[7]  = 0x08;
    packet[8]  = 0x00;
    packet[9]  = direction == wave_direction_right ? 0x01 : 0x00;
    packet[10] = 0x00;
    packet[11] = colors[0].R;
    packet[12] = colors[0].G;
    packet[13] = colors[0].B;

    std::size_t offset = 14;

    for(std::size_t idx = 0; idx < wave_markers.size(); idx++)
    {
        packet[offset]     = wave_markers[idx];
        packet[offset + 1] = colors[(idx + 1) % colors.size()].R;
        packet[offset + 2] = colors[(idx + 1) % colors.size()].G;
        packet[offset + 3] = colors[(idx + 1) % colors.size()].B;
        offset += 4;
    }

    return(packet);
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildRainbowWavePacket(unsigned int speed, unsigned int direction) const
{
    Packet packet = {};
    const std::array<unsigned char, 2>& selected_speed = wave_speeds[NormalizeSpeed(speed)];

    packet[0]  = 0x02;
    packet[1]  = 0x02;
    packet[2]  = 0x04;
    packet[3]  = selected_speed[0];
    packet[4]  = selected_speed[1];
    packet[5]  = 0x00;
    packet[6]  = 0x32;
    packet[7]  = 0x08;
    packet[8]  = 0x00;
    packet[9]  = direction == wave_direction_right ? 0x01 : 0x00;
    packet[10] = 0x00;
    packet[11] = rainbow_wheel_colors[0].R;
    packet[12] = rainbow_wheel_colors[0].G;
    packet[13] = rainbow_wheel_colors[0].B;

    std::size_t offset = 14;

    for(std::size_t idx = 0; idx < rainbow_wheel_markers.size(); idx++)
    {
        packet[offset]     = rainbow_wheel_markers[idx];
        packet[offset + 1] = rainbow_wheel_colors[idx + 1].R;
        packet[offset + 2] = rainbow_wheel_colors[idx + 1].G;
        packet[offset + 3] = rainbow_wheel_colors[idx + 1].B;
        offset += 4;
    }

    return(packet);
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildDancePacket(unsigned int speed) const
{
    Packet packet = {};
    const std::array<unsigned char, 2>& selected_speed = dance_speeds[NormalizeSpeed(speed)];

    packet[0]  = 0x02;
    packet[1]  = 0x02;
    packet[2]  = 0x05;
    packet[3]  = selected_speed[0];
    packet[4]  = selected_speed[1];
    packet[5]  = 0x00;
    packet[6]  = 0x32;
    packet[7]  = 0x08;
    packet[8]  = 0x01;
    packet[9]  = 0x01;
    packet[10] = 0x00;
    packet[11] = dance_colors[0].R;
    packet[12] = dance_colors[0].G;
    packet[13] = dance_colors[0].B;

    std::size_t offset = 14;

    for(std::size_t idx = 0; idx < dance_markers.size(); idx++)
    {
        packet[offset]     = dance_markers[idx];
        packet[offset + 1] = dance_colors[idx + 1].R;
        packet[offset + 2] = dance_colors[idx + 1].G;
        packet[offset + 3] = dance_colors[idx + 1].B;
        offset += 4;
    }

    return(packet);
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildWheelPacket(Color primary, Color secondary, Color tertiary, unsigned int speed, unsigned int direction) const
{
    Packet packet = {};
    const std::array<unsigned char, 2>& selected_speed = wheel_speeds[NormalizeSpeed(speed)];

    packet[0]  = 0x02;
    packet[1]  = 0x02;
    packet[2]  = 0x06;
    packet[3]  = selected_speed[0];
    packet[4]  = selected_speed[1];
    packet[5]  = 0x00;
    packet[6]  = 0x00;
    packet[7]  = 0x03;
    packet[8]  = 0x00;
    packet[9]  = direction == wheel_direction_right ? 0x00 : 0x01;
    packet[10] = 0x00;
    packet[11] = 0x00;
    packet[12] = 0x00;
    packet[13] = 0x00;
    packet[14] = wheel_markers[0];
    packet[15] = primary.R;
    packet[16] = primary.G;
    packet[17] = primary.B;
    packet[18] = wheel_markers[1];
    packet[19] = secondary.R;
    packet[20] = secondary.G;
    packet[21] = secondary.B;
    packet[22] = wheel_markers[2];
    packet[23] = tertiary.R;
    packet[24] = tertiary.G;
    packet[25] = tertiary.B;
    packet[26] = wheel_markers[3];

    return(packet);
}

MSIMysticLight1603Controller::Packet MSIMysticLight1603Controller::BuildRainbowWheelPacket(unsigned int speed, unsigned int direction) const
{
    Packet packet = {};
    const std::array<unsigned char, 2>& selected_speed = wheel_speeds[NormalizeSpeed(speed)];

    packet[0]  = 0x02;
    packet[1]  = 0x02;
    packet[2]  = 0x06;
    packet[3]  = selected_speed[0];
    packet[4]  = selected_speed[1];
    packet[5]  = 0x00;
    packet[6]  = 0x00;
    packet[7]  = 0x05;
    packet[8]  = 0x01;
    packet[9]  = direction == wheel_direction_right ? 0x00 : 0x01;
    packet[10] = 0x00;
    packet[11] = rainbow_wheel_colors[0].R;
    packet[12] = rainbow_wheel_colors[0].G;
    packet[13] = rainbow_wheel_colors[0].B;

    std::size_t offset = 14;

    for(std::size_t idx = 0; idx < rainbow_wheel_markers.size(); idx++)
    {
        packet[offset]     = rainbow_wheel_markers[idx];
        packet[offset + 1] = rainbow_wheel_colors[idx + 1].R;
        packet[offset + 2] = rainbow_wheel_colors[idx + 1].G;
        packet[offset + 3] = rainbow_wheel_colors[idx + 1].B;
        offset += 4;
    }

    return(packet);
}

const std::array<MSIMysticLight1603Controller::ZoneMask, MSIMysticLight1603Controller::ZoneCount>& MSIMysticLight1603Controller::GetZoneMasks()
{
    return(zone_masks);
}

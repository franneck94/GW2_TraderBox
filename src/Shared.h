#ifndef SHARED_H
#define SHARED_H

#include <windows.h>

#include <filesystem>
#include <vector>

#include "mumble/Mumble.h"
#include "nexus/Nexus.h"
#include "rtapi/RTAPI.hpp"

namespace Globals
{
    extern AddonAPI_t *APIDefs;
    extern NexusLinkData_t *NexusLink;
    extern RTAPI::RealTimeData *RTAPIData;
    extern Mumble::Identity *MumbleIdentity;

    extern const char *KB_TOGGLE_WINDOW;
    extern const char *ADDON_NAME;

    extern std::filesystem::path AddonPath;
    extern std::filesystem::path SettingsPath;

    extern std::vector<uint32_t> CurrentlyPressedKeys;

    bool IsInCombat();
}

#endif

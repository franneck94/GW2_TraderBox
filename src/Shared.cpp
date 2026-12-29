#include "Shared.h"

namespace Globals
{
    AddonAPI_t *APIDefs = nullptr;
    NexusLinkData_t *NexusLink = nullptr;
    RTAPI::RealTimeData *RTAPIData = nullptr;
    Mumble::Identity *MumbleIdentity = nullptr;

    const char *KB_TOGGLE_WINDOW = "KB_TOGGLE_GW2_TRADERBOX";
    const char *ADDON_NAME = "GW2_TraderBox";

    std::filesystem::path AddonPath = {};
    std::filesystem::path SettingsPath = {};

    std::vector<uint32_t> CurrentlyPressedKeys;

    bool IsInCombat()
    {
        if (RTAPIData == nullptr || RTAPIData->GameBuild == 0)
            return false;

        return (static_cast<uint32_t>(RTAPIData->CharacterState) & static_cast<uint32_t>(RTAPI::ECharacterState::IsInCombat)) != 0;
    }
}

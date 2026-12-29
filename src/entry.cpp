#include <filesystem>

#include <windows.h>

#include "httpclient/httpclient.h"
#include "imgui.h"
#include "mumble/Mumble.h"
#include "nexus/Nexus.h"
#include "rtapi/RTAPI.hpp"

#include "KeyboardCapture.h"
#include "Render.h"
#include "RenderUI.h"
#include "Settings.h"
#include "Shared.h"
#include "TraderBox_Hover_data.h"
#include "TraderBox_Normal_data.h"
#include "Version.h"

namespace Globals
{
    const char *KB_TOGGLE_WINDOW = "KB_TOGGLE_GW2_TRADERBOX";
    const char *ADDON_NAME = "GW2_TraderBox";
}

namespace
{
    constexpr auto SHORTCUT = "SHORTCUT_GW2_TRADERBOX";
    constexpr auto NORMAL_TEXTURE = "TEX_GW2_TRADERBOX_NORMAL";
    constexpr auto HOVER_TEXTURE = "TEX_GW2_TRADERBOX_HOVER";

    AddonDefinition_t addon_definition{};
    Render render{Settings::ShowWindow};

    void toggle_window(const char *, const bool is_release)
    {
        if (!is_release)
            Settings::ToggleShowWindow(Globals::SettingsPath);
    }

    /* The RealTime API is only used to hold back popups in combat. */
    void on_addon_loaded(void *event_arguments)
    {
        const auto *signature = static_cast<const int *>(event_arguments);
        if (signature != nullptr && *signature == RTAPI_SIG)
            Globals::RTAPIData = static_cast<RTAPI::RealTimeData *>(Globals::APIDefs->DataLink_Get(DL_RTAPI));
    }

    void on_addon_unloaded(void *event_arguments)
    {
        const auto *signature = static_cast<const int *>(event_arguments);
        if (signature != nullptr && *signature == RTAPI_SIG)
            Globals::RTAPIData = nullptr;
    }

    void render_addon()
    {
        if (!Globals::NexusLink)
            return;

        const auto &io = ImGui::GetIO();
        /* IsGameplay drops out on map open, chat focus and alt-tab. Skipping a frame means our widgets
           are never submitted, which makes ImGui clear the active ID and kicks the caret out of input
           fields, so keep drawing while the user is interacting. */
        const auto interacting = io.WantTextInput || ImGui::IsAnyItemActive();
        if (!Globals::NexusLink->IsGameplay && !interacting)
            return;

        if (Settings::ShowWindow)
        {
            /* always drain the latch, but ESC has to cancel the edit while an ImGui field owns the keyboard */
            const auto escape_pressed = KeyboardCapture::GetInstance().WasKeyPressed(VK_ESCAPE);
            if (escape_pressed && !interacting)
            {
                Settings::ShowWindow = false;
                Settings::Save(Globals::SettingsPath);
                return;
            }

            render.data.requesting();
            render.data.storing();
        }

        /* runs even while the main window is hidden, so the popups keep working */
        render.render();
    }

    void load(AddonAPI_t *api)
    {
        Globals::APIDefs = api;
        ImGui::SetCurrentContext(static_cast<ImGuiContext *>(api->ImguiContext));
        ImGui::SetAllocatorFunctions((void *(*)(size_t, void *))api->ImguiMalloc, (void (*)(void *, void *))api->ImguiFree); // on imgui 1.80+

        Globals::NexusLink = static_cast<NexusLinkData_t *>(api->DataLink_Get("DL_NEXUS_LINK"));
        Globals::MumbleIdentity = static_cast<Mumble::Identity *>(api->DataLink_Get(DL_MUMBLE_LINK_IDENTITY));
        Globals::RTAPIData = static_cast<RTAPI::RealTimeData *>(api->DataLink_Get(DL_RTAPI));
        api->Events_Subscribe("EV_ADDON_LOADED", on_addon_loaded);
        api->Events_Subscribe("EV_ADDON_UNLOADED", on_addon_unloaded);

        Globals::AddonPath = api->Paths_GetAddonDirectory(Globals::ADDON_NAME);
        Globals::SettingsPath = Globals::AddonPath / "settings.json";
        std::filesystem::create_directory(Globals::AddonPath);
        if (std::filesystem::exists(Globals::SettingsPath))
            Settings::Load(Globals::SettingsPath);
        else
            Settings::Import(api->Paths_GetAddonDirectory("GW2HB/settings.json"));
        Settings::ShowWindow = false;

        KeyboardCapture::GetInstance().Initialize(api->WndProc_Register, api->WndProc_Deregister);

        api->Textures_LoadFromMemory(NORMAL_TEXTURE, (void *)TRADERBOX_NORMAL, TRADERBOX_NORMAL_size, nullptr);
        api->Textures_LoadFromMemory(HOVER_TEXTURE, (void *)TRADERBOX_HOVER, TRADERBOX_HOVER_size, nullptr);
        api->InputBinds_RegisterWithString(Globals::KB_TOGGLE_WINDOW, toggle_window, "(null)");
        api->QuickAccess_Add(SHORTCUT, NORMAL_TEXTURE, HOVER_TEXTURE, Globals::KB_TOGGLE_WINDOW, "Toggle GW2 TraderBox Window");

        api->GUI_Register(RT_Render, render_addon);
    }

    void unload()
    {
        auto *api = Globals::APIDefs;
        api->GUI_Deregister(render_addon);

        RenderUI::shutdown_download_threads();
        render.data.shutdown();
        HTTPClient::Shutdown();

        api->Events_Unsubscribe("EV_ADDON_LOADED", on_addon_loaded);
        api->Events_Unsubscribe("EV_ADDON_UNLOADED", on_addon_unloaded);
        Globals::NexusLink = nullptr;
        Globals::RTAPIData = nullptr;
        Globals::MumbleIdentity = nullptr;

        KeyboardCapture::GetInstance().Shutdown();
        Settings::Save(Globals::SettingsPath);

        api->QuickAccess_Remove(SHORTCUT);
        api->InputBinds_Deregister(Globals::KB_TOGGLE_WINDOW);
    }
}

extern "C" __declspec(dllexport) AddonDefinition_t *GetAddonDef()
{
    addon_definition.Signature = -1245536; // GW2 HelperBox++ has the two numbers before it
    addon_definition.APIVersion = NEXUS_API_VERSION;
    addon_definition.Name = "GW2 TraderBox";
    addon_definition.Version.Major = MAJOR;
    addon_definition.Version.Minor = MINOR;
    addon_definition.Version.Build = BUILD;
    addon_definition.Version.Revision = REVISION;
    addon_definition.Author = "Franneck.1274";
    addon_definition.Description = "Trading post prices, orders, and calculators.";
    addon_definition.Load = load;
    addon_definition.Unload = unload;
    addon_definition.Flags = AF_None;
    addon_definition.Provider = UP_GitHub;
    addon_definition.UpdateLink = "https://github.com/franneck94/GW2_TraderBox/releases/latest";

    return &addon_definition;
}

#include <windows.h>

#include <shellapi.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <string>
#include <string_view>

#include "imgui.h"
#include "imgui_internal.h"

#include "Accounts.h"
#include "Conversions.h"
#include "Render.h"
#include "RenderUI.h"
#include "Settings.h"
#include "Shared.h"
#include "Theme.h"
#include "Trading.h"

namespace
{
    constexpr auto POPUP_START_Y = 10.0f;

    /* as they are passed to render_tab in Render::render */
    constexpr std::array<std::string_view, 4> TAB_NAMES = {"Prices", "Orders", "Calculators", "Settings"};

    void render_appearance_settings()
    {
        const auto begin_combo = [](const char *label, const std::string &preview)
        {
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(label);
            ImGui::SameLine(Theme::Scaled(90.0f));
            ImGui::SetNextItemWidth(Theme::Scaled(160.0f));
            return Theme::BeginCombo((std::string("##") + label).c_str(), preview.c_str());
        };

        if (begin_combo("Theme", Settings::ThemeName))
        {
            for (const auto *name : Theme::Names())
            {
                if (ImGui::Selectable(name, Settings::ThemeName == name))
                {
                    Settings::ThemeName = name;
                    Settings::Save(Globals::SettingsPath);
                }
            }
            ImGui::EndCombo();
        }

        const auto percent_text = [](const int percent)
        { return std::to_string(percent) + "%"; };
        if (begin_combo("Font Size", percent_text(Settings::FontSizePercent)))
        {
            for (auto percent = Theme::MIN_FONT_SIZE_PERCENT; percent <= Theme::MAX_FONT_SIZE_PERCENT; percent += 10)
            {
                if (ImGui::Selectable(percent_text(percent).c_str(), Settings::FontSizePercent == percent))
                {
                    Settings::FontSizePercent = percent;
                    Settings::Save(Globals::SettingsPath);
                }
            }
            ImGui::EndCombo();
        }
    }

    void render_api_keys()
    {
        static char main_key[256] = {};
        static char new_label[64] = {};
        static char new_key[256] = {};
        static auto initialized = false;
        if (!initialized)
        {
            strncpy_s(main_key, Settings::APIKey.c_str(), _TRUNCATE);
            initialized = true;
        }

        const auto key_flags = Settings::ShowAPIKeys ? ImGuiInputTextFlags_None : ImGuiInputTextFlags_Password;
        ImGui::TextDisabled("API keys: \"Main\" is used in all tabs, the others in Orders.");

        const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg;
        if (ImGui::BeginTable("APIKeysTable", 3, flags))
        {
            ImGui::TableSetupColumn("Account", ImGuiTableColumnFlags_WidthFixed, Theme::Scaled(150.0f));
            ImGui::TableSetupColumn("API Key", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("##Action", ImGuiTableColumnFlags_WidthFixed, ImGui::CalcTextSize("Remove").x + ImGui::GetStyle().FramePadding.x * 2.0f);
            ImGui::TableHeadersRow();

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted("Main");
            ImGui::TableNextColumn();
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputTextWithHint("##MainKey", "No API key set", main_key, sizeof(main_key), key_flags);
            ImGui::TableNextColumn();
            if (Theme::Button("Save", ImVec2(-FLT_MIN, 0.0f)))
            {
                Settings::APIKey = main_key;
                Settings::Save(Globals::SettingsPath);
            }

            auto remove_index = -1;
            for (auto i = 0; i < static_cast<int>(Settings::SecondaryAPIKeys.size()); ++i)
            {
                auto &account = Settings::SecondaryAPIKeys[i];
                ImGui::PushID(i);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::AlignTextToFramePadding();
                ImGui::TextUnformatted(account.name.c_str());
                ImGui::TableNextColumn();
                ImGui::SetNextItemWidth(-FLT_MIN);
                ImGui::InputText("##Key", account.api_key.data(), account.api_key.size() + 1, key_flags | ImGuiInputTextFlags_ReadOnly);
                ImGui::TableNextColumn();
                if (Theme::Button("Remove", ImVec2(-FLT_MIN, 0.0f)))
                    remove_index = i;
                ImGui::PopID();
            }

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputTextWithHint("##NewLabel", "Account name", new_label, sizeof(new_label));
            ImGui::TableNextColumn();
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputTextWithHint("##NewKey", "API key of another account", new_key, sizeof(new_key), key_flags);
            ImGui::TableNextColumn();
            if (Theme::Button("Add", ImVec2(-FLT_MIN, 0.0f)) && new_key[0] != '\0')
            {
                const auto label = new_label[0] != '\0'
                                       ? std::string(new_label)
                                       : "Account " + std::to_string(Settings::SecondaryAPIKeys.size() + 1);
                Settings::SecondaryAPIKeys.push_back(SecondaryAccount{label, new_key});
                Settings::Save(Globals::SettingsPath);
                new_label[0] = '\0';
                new_key[0] = '\0';
            }
            ImGui::EndTable();

            if (remove_index != -1)
            {
                Settings::SecondaryAPIKeys.erase(Settings::SecondaryAPIKeys.begin() + remove_index);
                Settings::Save(Globals::SettingsPath);
            }
        }

        if (Theme::Checkbox("Show API Keys", &Settings::ShowAPIKeys))
            Settings::Save(Globals::SettingsPath);
    }
}

void Render::calculators_child()
{
    const auto window_width = ImGui::GetWindowContentRegionWidth();

    ImGui::BeginChild("CalculatorsContent", ImVec2(window_width, -1.0), false, ImGuiWindowFlags_AlwaysAutoResize);

    const auto available_width = ImGui::GetContentRegionAvail().x;
    const auto item_spacing = ImGui::GetStyle().ItemSpacing.x;
    const auto side_by_side = available_width >= Theme::Scaled(688.0f);
    const auto child_width = side_by_side ? (available_width - item_spacing) * 0.5f : available_width;

    RenderUI::render_profit_calculator(child_width);
    if (side_by_side)
        ImGui::SameLine();
    RenderUI::render_gem_gold_calculator(child_width);

    RenderUI::render_krait_materials_calculator(data, child_width, side_by_side);
    Conversions::render_currency_converter(available_width);
    Conversions::render_salvage_calculator(available_width);

    ImGui::EndChild();
}

void Render::settings_child()
{
    const auto checkbox = [](const char *label, bool &value)
    {
        if (Theme::Checkbox(label, &value))
            Settings::Save(Globals::SettingsPath);
    };

    const auto available_width = ImGui::GetContentRegionAvail().x;
    const auto side_by_side = available_width >= Theme::Scaled(688.0f);
    const auto card_width = side_by_side ? (available_width - ImGui::GetStyle().ItemSpacing.x) * 0.5f : available_width;
    const auto card_size = ImVec2(card_width, Theme::CardHeight(0, 4));
    constexpr auto GENERAL_ROWS = 7;
    /* a label and a list to choose from */
    const auto begin_choice = [](const char *label, const std::string &preview)
    {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(Theme::Scaled(160.0f));
        return Theme::BeginCombo((std::string("##") + label).c_str(), preview.c_str());
    };

    /* header, main account, the other accounts and the row to add one */
    const auto &style = ImGui::GetStyle();
    const auto api_keys_table_height = ImGui::GetTextLineHeight() + style.CellPadding.y * 2.0f +
                                       (ImGui::GetFrameHeight() + style.CellPadding.y * 2.0f) * static_cast<float>(Settings::SecondaryAPIKeys.size() + 2);
    Theme::BeginCard("General", ImVec2(available_width, Theme::CardHeight(1, GENERAL_ROWS, api_keys_table_height + style.ItemSpacing.y * 3.0f)));
    render_api_keys();
    ImGui::Spacing();
    render_appearance_settings();
    checkbox("Hide Notifications While In Combat", Settings::HideNotificationsInCombat);
    const auto seconds_text = [](const int seconds)
    { return std::to_string(seconds) + " seconds"; };
    if (begin_choice("Popup Duration", seconds_text(Settings::PopupSeconds)))
    {
        for (const auto seconds : {5, 10, 15, 20, 30, 60})
        {
            if (ImGui::Selectable(seconds_text(seconds).c_str(), Settings::PopupSeconds == seconds))
            {
                Settings::PopupSeconds = seconds;
                Settings::Save(Globals::SettingsPath);
            }
        }
        ImGui::EndCombo();
    }
    if (begin_choice("Start Tab", Settings::StartTab.empty() ? "Last Used" : Settings::StartTab))
    {
        const auto choice = [](const char *label, const std::string &tab)
        {
            if (ImGui::Selectable(label, Settings::StartTab == tab))
            {
                Settings::StartTab = tab;
                Settings::Save(Globals::SettingsPath);
            }
        };
        choice("Last Used", "");
        for (const auto tab : TAB_NAMES)
            choice(tab.data(), std::string(tab));
        ImGui::EndCombo();
    }
    if (Theme::Button("Open Settings Folder"))
    {
        const auto settings_folder = Globals::SettingsPath.parent_path().string();
        ShellExecuteA(nullptr, "open", settings_folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
    Theme::EndCard();

    Theme::BeginCard("Prices", card_size);
    checkbox("Launch Scripts in Background", Settings::ScriptsInBackground);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Ecto Rate for Salvaging");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(Theme::Scaled(120.0f));
    if (ImGui::InputFloat("##EctoRate", &Settings::EctoRate, 0.01f, 1.0f, "%.2f"))
    {
        Settings::EctoRate = std::clamp(Settings::EctoRate, 0.0f, 1.0f);
        Settings::Save(Globals::SettingsPath);
    }
    if (Theme::Button("Update Scripts"))
        ImGui::OpenPopup("Confirm Script Update");
    if (ImGui::BeginPopupModal("Confirm Script Update", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::TextUnformatted("Download the latest scripts?");
        if (Theme::Button("OK"))
        {
            RenderUI::update_scripts(Globals::AddonPath);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (Theme::Button("Cancel"))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    Theme::EndCard();

    if (side_by_side)
        ImGui::SameLine();
    Theme::BeginCard("Orders", card_size);
    checkbox("Show Outdated Orders Popup", Settings::ShowOutdatedOrders);
    checkbox("Show Filled Orders Popup", Settings::ShowFilledOrders);
    checkbox("Popups for All Accounts", Settings::OrderPopupsForAllAccounts);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Also for the linked accounts. Their API keys need the \"tradingpost\" permission.");
    if (begin_choice("Account in Orders Tab", Settings::OrdersAccount.empty() ? "Main" : Settings::OrdersAccount))
    {
        const auto accounts = Accounts::Linked();
        for (auto index = 0; index < static_cast<int>(accounts.size()); ++index)
        {
            ImGui::PushID(index);
            const auto name = index == 0 ? std::string{} : accounts[index].first;
            if (ImGui::Selectable(accounts[index].first.c_str(), Settings::OrdersAccount == name))
            {
                Settings::OrdersAccount = name;
                orders_account_index = -1;
                Settings::Save(Globals::SettingsPath);
            }
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
    Theme::EndCard();

    Theme::BeginCard("Label at Trading Post", ImVec2(available_width, Theme::CardHeight(0, 10)));
    Theme::Checkbox("Unlock to Drag", &is_pin_unlocked);
    ImGui::SameLine();
    if (Theme::Button("Reset Position"))
    {
        Settings::PinOffsetX = 6.0f;
        Settings::PinOffsetY = 60.0f;
        Settings::Save(Globals::SettingsPath);
    }
    checkbox("Compact (Only the Number of Orders)", Settings::PinCompact);
    checkbox("Buy Orders", Settings::PinShowBuys);
    checkbox("Sell Orders", Settings::PinShowSells);
    checkbox("Quantity", Settings::PinShowQuantity);
    checkbox("Current Price", Settings::ShowPinCurrentPrice);
    checkbox("Difference to Current Price", Settings::PinShowDifference);
    checkbox("Hide When All Orders Are up to Date", Settings::PinHideUpToDate);
    ImGui::SetNextItemWidth(Theme::Scaled(160.0f));
    ImGui::SliderInt("Orders per List", &Settings::PinMaxOrders, 1, 20);
    if (ImGui::IsItemDeactivatedAfterEdit())
        Settings::Save(Globals::SettingsPath);
    Theme::EndCard();
}

void Render::render()
{
    const auto font_scale = Theme::FontScale{Settings::FontSizePercent};

    const auto theme = Theme::Scope{Settings::ThemeName};

    Trading::UpdateItemNames();
    update_outdated_order_notifications();
    update_filled_order_notifications();
    update_watchlist_price_alerts();
    render_trading_pin();
    auto popup_offset_y = POPUP_START_Y;
    render_filled_order_notifications(popup_offset_y);
    render_outdated_order_notifications(popup_offset_y);
    render_watchlist_price_alert_notifications(popup_offset_y);

    if (!show_window)
        return;

    /* the imported start tab can be one of GW2 HelperBox++ */
    if (std::ranges::find(TAB_NAMES, Settings::StartTab) == TAB_NAMES.end())
        Settings::StartTab.clear();

    ImGui::SetNextWindowSize(ImVec2(Theme::Scaled(900.0f), Theme::Scaled(700.0f)), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("GW2 TraderBox", &show_window))
    {
        /* ImGui would keep the mouse wheel on the list it started in for 2 seconds, even when another one is under the mouse by now */
        auto &wheeling_window = ImGui::GetCurrentContext()->WheelingWindow;
        if (wheeling_window != nullptr && wheeling_window->RootWindow == ImGui::GetCurrentWindow())
            wheeling_window = nullptr;

        if (ImGui::BeginTabBar("GW2TraderBoxTabs"))
        {
            const auto start_tab = is_start_tab_opened ? std::string{} : (Settings::StartTab.empty() ? Settings::LastTab : Settings::StartTab);
            const auto render_tab = [this, &start_tab](const char *name, const auto &render_content)
            {
                if (!Theme::BeginTabItem(name, start_tab == name ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None))
                    return;
                /* in the first frame ImGui still shows the first tab and not the start tab */
                if (is_start_tab_opened && Settings::LastTab != name)
                {
                    Settings::LastTab = name;
                    Settings::Save(Globals::SettingsPath);
                }

                /* only the content scrolls, so the tabs stay visible */
                ImGui::BeginChild(name);
                render_content();
                ImGui::EndChild();
                ImGui::EndTabItem();
            };

            render_tab("Prices", [this]
                       {
                           top_section_child();
                           table_child(); });
            render_tab("Orders", [this]
                       { orders_child(); });
            render_tab("Calculators", [this]
                       { calculators_child(); });
            render_tab("Settings", [this]
                       { settings_child(); });
            is_start_tab_opened = true;

            ImGui::EndTabBar();
        }
    }

    ImGui::End();
}

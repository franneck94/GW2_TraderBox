#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

#include "API.h"
#include "Render.h"
#include "RenderUI.h"
#include "Settings.h"
#include "Shared.h"
#include "Theme.h"

/* The Prices tab with the watchlist */
namespace
{
    std::string get_url_for_request_id(const std::string &request_id)
    {
        static const std::map<std::string, std::string> url_map = {
            {"rare_gear_salvage", "https://wiki.guildwars2.com/wiki/Piece_of_Rare_Unidentified_Gear/Salvage_Rate"},
            {"gear_salvage", "https://wiki.guildwars2.com/wiki/Piece_of_Unidentified_Gear/Salvage_Rate"},
            {"common_gear_salvage", "https://wiki.guildwars2.com/wiki/Piece_of_Common_Unidentified_Gear/Salvage_Rate"},
            {"lodestone_forge", "https://fast.farming-community.eu/conversions/spirit-shard"},
            {"charm_brilliance_forge", "https://fast.farming-community.eu/conversions/spirit-shard/charm-of-brilliance"},
            {"krait_shield_craft", "https://wiki.guildwars2.com/wiki/Krait_Shell"},
            {"krait_trident_craft", "https://wiki.guildwars2.com/wiki/Krait_Trident"},
            {"krait_focus_craft", "https://wiki.guildwars2.com/wiki/Krait_Star"},
            {"thesis_on_masterful_malice", "https://wiki.guildwars2.com/wiki/Thesis_on_Masterful_Malice"},
            {"symbol_enh_forge", "https://fast.farming-community.eu/conversions/spirit-shard/symbol-of-enhancement"},
            {"scholar_rune", "https://wiki.guildwars2.com/wiki/Superior_Rune_of_the_Scholar"},
            {"guardian_rune", "https://wiki.guildwars2.com/wiki/Superior_Rune_of_the_Guardian"},
            {"dragonhunter_rune", "https://wiki.guildwars2.com/wiki/Superior_Rune_of_the_Dragonhunter"},
            {"relic_of_fireworks", "https://wiki.guildwars2.com/wiki/Relic_of_Fireworks"},
            {"relic_of_thief", "https://wiki.guildwars2.com/wiki/Relic_of_the_Thief"},
            {"relic_of_aristocracy", "https://wiki.guildwars2.com/wiki/Relic_of_the_Aristocracy"},
            {"hard_leather_strap", "https://fast.farming-community.eu/conversions/spirit-shard/charm-of-brilliance"},
            {"sigil_of_impact", "https://wiki.guildwars2.com/wiki/Superior_Sigil_of_Impact"},
            {"sigil_of_doom", "https://wiki.guildwars2.com/wiki/Superior_Sigil_of_Doom"},
            {"sigil_of_torment", "https://wiki.guildwars2.com/wiki/Superior_Sigil_of_Torment"},
            {"sigil_of_bursting", "https://wiki.guildwars2.com/wiki/Superior_Sigil_of_Bursting"},
            {"sigil_of_paralyzation", "https://wiki.guildwars2.com/wiki/Superior_Sigil_of_Paralyzation"}};

        auto it = url_map.find(request_id);
        return (it != url_map.end()) ? it->second : "";
    }

    std::string get_tooltip_for_request(const std::string &request_id, const Data &data)
    {
        const auto it = data.api_string_data.find(request_id);
        if (it == data.api_string_data.end())
            return {};

        const auto it2 = std::find_if(it->second.begin(), it->second.end(), [](const auto &entry)
                                      { return entry.first == "tooltip_str"; });
        return (it2 == it->second.end()) ? std::string{} : it2->second;
    }

    void sort_rows_for_request(std::vector<std::pair<std::string, Price>> &rows, const std::string &request_id)
    {
        const auto to_total_copper = [](const Price &price) -> long long
        {
            return static_cast<long long>(price.gold) * 10000LL + static_cast<long long>(price.silver) * 100LL + price.copper;
        };

        std::stable_sort(rows.begin(), rows.end(), [&](const auto &lhs, const auto &rhs)
                         {
                             const auto lhs_total = to_total_copper(lhs.second);
                             const auto rhs_total = to_total_copper(rhs.second);
                             if (lhs_total == rhs_total)
                                 return lhs.first < rhs.first;

                             return lhs_total < rhs_total; });
    }

    void add_row(const std::string &name, const Price &price, const std::string &tooltip = "")
    {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        if (const auto color = Theme::ChangeColor(ImGui::GetID(name.c_str()), price.gold * 10000LL + price.silver * 100LL + price.copper))
            ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg1, *color);
        ImGui::Text(name.c_str());
        if (ImGui::IsItemHovered() && !tooltip.empty())
        {
            ImGui::BeginTooltip();
            ImGui::TextUnformatted(tooltip.c_str());
            ImGui::EndTooltip();
        }
        ImGui::TableNextColumn();
        ImGui::TextColored(Theme::GOLD_COLOR, "%d", price.gold);
        ImGui::TableNextColumn();
        ImGui::TextColored(Theme::SILVER_COLOR, "%d", price.silver);
        ImGui::TableNextColumn();
        ImGui::TextColored(Theme::COPPER_COLOR, "%d", price.copper);
    }

    Price copper_to_price(int copper)
    {
        const auto negative = copper < 0;
        const auto abs_copper = std::abs(copper);

        auto price = Price{
            .copper = abs_copper % 100,
            .silver = (abs_copper % 10000) / 100,
            .gold = abs_copper / 10000,
        };

        if (negative)
        {
            price.gold = -price.gold;
            price.silver = -price.silver;
            price.copper = -price.copper;
        }

        return price;
    }

    bool render_price_threshold_input(const char *label, const char *id, int &total_copper)
    {
        auto price = copper_to_price(total_copper);
        ImGui::TextUnformatted(label);
        ImGui::SameLine();
        ImGui::PushID(id);

        auto changed = false;
        ImGui::SetNextItemWidth(Theme::Scaled(58.0f));
        changed |= ImGui::InputInt("##Gold", &price.gold, 0, 0, ImGuiInputTextFlags_CharsDecimal);
        Theme::Coin(Theme::GOLD_COLOR);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(Theme::Scaled(42.0f));
        changed |= ImGui::InputInt("##Silver", &price.silver, 0, 0, ImGuiInputTextFlags_CharsDecimal);
        Theme::Coin(Theme::SILVER_COLOR);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(Theme::Scaled(42.0f));
        changed |= ImGui::InputInt("##Copper", &price.copper, 0, 0, ImGuiInputTextFlags_CharsDecimal);
        Theme::Coin(Theme::COPPER_COLOR);

        if (changed)
        {
            price.gold = std::clamp(price.gold, 0, 200000);
            price.silver = std::clamp(price.silver, 0, 99);
            price.copper = std::clamp(price.copper, 0, 99);
            total_copper = price.gold * 10000 + price.silver * 100 + price.copper;
        }

        ImGui::PopID();
        return changed;
    }

    template <size_t N>
    void _get_ordered_row_data(const std::array<const char *, N> &keys,
                               const std::vector<std::pair<std::string, Price>> &rows,
                               const std::string &tooltip = "")
    {
        for (const auto &row : rows)
        {
            const auto name = RenderUI::get_clean_category_name(row.first, false);
            const auto price = row.second;

            add_row(name, price, tooltip);
        }
    }

    std::vector<std::pair<std::string, Price>> build_rows_for_rendering(const OrderedIntValues &kv)
    {
        auto rows = std::vector<std::pair<std::string, Price>>{};

        if (kv.size() < 3)
            return rows;

        for (size_t i = 0; i + 2 < kv.size();)
        {
            if (kv[i].first.find("_g") == std::string::npos && kv[i].first.find("_s") == std::string::npos && kv[i].first.find("_c") == std::string::npos)
            {
                ++i;
                continue;
            }

            if (i + 2 >= kv.size())
                break;

            const auto &name0 = kv[i].first;
            const auto &name1 = kv[i + 1].first;
            const auto &name2 = kv[i + 2].first;

            const auto val0 = kv[i].second;
            const auto val1 = kv[i + 1].second;
            const auto val2 = kv[i + 2].second;

            const auto gold = name0.ends_with("_g") ? val0 : name1.ends_with("_g") ? val1
                                                                                   : val2;
            const auto silver = name0.ends_with("_s") ? val0 : name1.ends_with("_s") ? val1
                                                                                     : val2;
            const auto copper = name0.ends_with("_c") ? val0 : name1.ends_with("_c") ? val1
                                                                                     : val2;

            const auto transformed_name = std::string{name0.substr(0, name0.size() - 2)};

            const auto price = Price{
                .copper = copper,
                .silver = silver,
                .gold = gold,
            };

            rows.emplace_back(transformed_name, price);
            i += 3;
        }

        return rows;
    }

    void render_rows_for_request(std::vector<std::pair<std::string, Price>> &rows,
                                 const std::string &request_id,
                                 const Data &data)
    {
        const auto tooltip = get_tooltip_for_request(request_id, data);

        if (request_id == "thesis_on_masterful_malice")
            _get_ordered_row_data(API::THESIS_MASTERFUL_MALICE, rows, tooltip);
        // runes
        else if (request_id == "scholar_rune")
            _get_ordered_row_data(API::SCHOLAR_RUNE_NAMES, rows, tooltip);
        else if (request_id == "dragonhunter_rune")
            _get_ordered_row_data(API::DRAGONHUNTER_RUNE_NAMES, rows, tooltip);
        else if (request_id == "guardian_rune")
            _get_ordered_row_data(API::GUARDIAN_RUNE_NAMES, rows, tooltip);
        // relics
        else if (request_id == "relic_of_fireworks")
            _get_ordered_row_data(API::FIREWORKS_NAMES, rows, tooltip);
        else if (request_id == "relic_of_thief")
            _get_ordered_row_data(API::THIEF_NAMES, rows, tooltip);
        else if (request_id == "relic_of_aristocracy")
            _get_ordered_row_data(API::ARISTOCRACY_NAMES, rows, tooltip);
        // sigil
        else if (request_id == "sigil_of_impact")
            _get_ordered_row_data(API::SIGIL_OF_IMPACT_NAMES, rows, tooltip);
        else if (request_id == "sigil_of_torment")
            _get_ordered_row_data(API::SIGIL_OF_TORMENT_NAMES, rows, tooltip);
        else if (request_id == "sigil_of_doom")
            _get_ordered_row_data(API::SIGIL_OF_DOOM_NAMES, rows, tooltip);
        else if (request_id == "sigil_of_bursting")
            _get_ordered_row_data(API::SIGIL_OF_BURSTING_NAMES, rows, tooltip);
        else if (request_id == "sigil_of_paralyzation")
            _get_ordered_row_data(API::SIGIL_OF_PARALYZATION_NAMES, rows, tooltip);
        // gear
        else if (request_id == "krait_shield_craft")
            _get_ordered_row_data(API::KRAIT_SHIELD_CRAFT_NAMES, rows, tooltip);
        else if (request_id == "krait_trident_craft")
            _get_ordered_row_data(API::KRAIT_TRIDENT_CRAFT_NAMES, rows, tooltip);
        else if (request_id == "krait_focus_craft")
            _get_ordered_row_data(API::KRAIT_FOCUS_CRAFT_NAMES, rows, tooltip);
        else if (request_id == "rare_gear_salvage")
            _get_ordered_row_data(API::RARE_GEAR_NAMES, rows, tooltip);
        // gear
        else if (request_id == "gear_salvage")
            _get_ordered_row_data(API::GEAR_SALVAGE_NAMES, rows, tooltip);
        else if (request_id == "common_gear_salvage")
            _get_ordered_row_data(API::COMMON_GEAR_NAMES, rows, tooltip);
        // t5
        else if (request_id == "t5_mats_buy")
        {
            sort_rows_for_request(rows, request_id);
            _get_ordered_row_data(API::T5_MATS_BUY_NAMES, rows, tooltip);
        }
        else if (request_id == "mats_crafting_compare")
        {
            sort_rows_for_request(rows, request_id);
            _get_ordered_row_data(API::MATS_CRAFTING_COMPARE_NAMES, rows, tooltip);
        }
        // forge
        else if (request_id == "symbol_enh_forge")
            _get_ordered_row_data(API::FORGE_ENH_NAMES, rows, tooltip);
        else if (request_id == "charm_brilliance_forge")
            _get_ordered_row_data(API::FORGE_CHARM_NAMES, rows, tooltip);
        else if (request_id == "lodestone_forge")
            _get_ordered_row_data(API::LODESTONE_NAMES, rows, tooltip);
        else if (request_id == "ecto" || request_id == "rare_gear")
        {
            for (const auto &[name, price] : rows)
                add_row(name, price);
        }
    }

    void get_row_data(const OrderedIntValues &kv, const std::string &request_id, const Data &data)
    {
        auto rows = build_rows_for_rendering(kv);
        render_rows_for_request(rows, request_id, data);
    }
}

void Render::render_table(const std::string &request_id, const float width)
{
    const auto &kv = data.api_data[request_id];
    if (API::COMMANDS.find(request_id) == API::COMMANDS.end() || data.api_data.find(request_id) == data.api_data.end() || data.api_data[request_id].empty())
    {
        ImGui::Text("No data yet for %s", request_id.c_str());

        return;
    }

    ImGuiTableFlags flags = ImGuiTableFlags_Borders;
    if (ImGui::BeginTable(("Prices##" + request_id).c_str(), 4, flags, ImVec2(width, 0.0f)))
    {
        const std::string url = get_url_for_request_id(request_id);
        RenderUI::render_table_header(request_id, url);

        if (API::COMMANDS.find(request_id) != API::COMMANDS.end())
            get_row_data(kv, request_id, data);

        ImGui::EndTable();
    }
}

void Render::render_custom_item_table(const std::string &request_id, const std::string &display_name, const float width)
{
    const auto it = data.api_data.find(request_id);
    if (it == data.api_data.end() || it->second.empty())
    {
        ImGui::Text("No data yet for item %s", display_name.c_str());

        return;
    }

    ImGuiTableFlags flags = ImGuiTableFlags_Borders;
    if (ImGui::BeginTable(("Prices##" + request_id).c_str(), 4, flags, ImVec2(width, 0.0f)))
    {
        RenderUI::render_table_header(display_name, "", true);

        const auto rows = build_rows_for_rendering(it->second);
        for (const auto &[name, price] : rows)
            add_row(name, price);

        ImGui::EndTable();
    }
}

void Render::top_section_child()
{
    if (!show_window)
        return;

    static auto last_refresh_time = std::chrono::steady_clock::now();
    static bool server_started = false;

    if (!server_started)
    {
        const auto server_exe_path = (Globals::AddonPath / "GW2TP_Python.exe").string();
        if (std::filesystem::exists(server_exe_path))
        {
            RenderUI::start_executable(server_exe_path, "server.exe", false);
            (void)Globals::APIDefs->Log(LOGL_INFO, Globals::ADDON_NAME, "Auto-started localhost server on first render");
            server_started = true;
        }
    }

    const auto window_width = ImGui::GetWindowContentRegionWidth();
    const auto top_section_height = ImGui::GetFrameHeightWithSpacing() * 2.0f + ImGui::GetStyle().ItemSpacing.y * 4.0f;
    ImGui::BeginChild("TopSection", ImVec2(window_width, top_section_height), false, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    RenderUI::render_top_controls(data, last_refresh_time);
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::EndChild();
}

void Render::render_tables_for_commands(const std::set<std::string> &commands, Theme::ColumnLayout &layout)
{
    for (const auto command : commands)
    {
        const auto category_it = API::COMMAND_CATEGORY.find(command);
        const auto category = category_it != API::COMMAND_CATEGORY.end() ? category_it->second : API::PriceCategory::Other;
        const auto matches_filter = price_filter == PriceFilter::All ||
                                    (price_filter == PriceFilter::Favourites && Settings::FavouritePrices.contains(command)) ||
                                    (price_filter == PriceFilter::Gear && category == API::PriceCategory::Gear) ||
                                    (price_filter == PriceFilter::Craft && category == API::PriceCategory::Craft) ||
                                    (price_filter == PriceFilter::Runes && category == API::PriceCategory::Rune) ||
                                    (price_filter == PriceFilter::Forges && category == API::PriceCategory::Forge) ||
                                    (price_filter == PriceFilter::Sigils && category == API::PriceCategory::Sigil) ||
                                    (price_filter == PriceFilter::Relics && category == API::PriceCategory::Relic);
        if (!matches_filter)
            continue;

        layout.BeginItem();
        render_table(command, layout.ItemWidth());
        layout.EndItem();
    }
}

void Render::table_child()
{
    const auto window_width = ImGui::GetWindowContentRegionWidth();

    const auto filter_width = Theme::Scaled(160.0f);
    if (!price_filter.has_value())
        price_filter = Settings::FavouritePrices.empty() ? PriceFilter::All : PriceFilter::Favourites;

    const char *filter_labels[] = {"Favourites", "All", "Gear", "Craft", "Runes", "Forges", "Sigils", "Relics"};
    auto filter_index = static_cast<int>(*price_filter);
    ImGui::SetCursorPosX(max(0.0f, (window_width - filter_width) * 0.5f));
    ImGui::SetNextItemWidth(filter_width);
    if (Theme::Combo("##PriceFilter", &filter_index, filter_labels, IM_ARRAYSIZE(filter_labels)))
        price_filter = static_cast<PriceFilter>(filter_index);

    ImGui::Spacing();

    ImGui::BeginChild("ScrollableContent", ImVec2(window_width, -1.0), false, ImGuiWindowFlags_AlwaysAutoResize);

    if (price_filter == PriceFilter::Favourites && Settings::FavouritePrices.empty())
        ImGui::TextDisabled("No favourites yet. Click the star of a table to add it here.");

    if (data.api_data.empty() && !data.loaded)
        ImGui::TextWrapped("%s", data.is_server_missing ? "Waiting for the price server, a small program on your computer. The first start takes longer, because it has to be downloaded. The prices appear here on their own."
                                                        : "Loading the prices...");
    else
    {
        auto layout = Theme::ColumnLayout{};
        render_tables_for_commands(API::CRAFT_COMMANDS, layout);
        render_tables_for_commands(API::GEAR_COMMANDS, layout);
        render_tables_for_commands(API::FORGE_COMMANDS, layout);
        render_tables_for_commands(API::RUNE_COMMANDS, layout);
        render_tables_for_commands(API::SIGIL_COMMANDS, layout);
        render_tables_for_commands(API::RELIC_COMMANDS, layout);
        layout.End();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextColored(Theme::AccentColor(), "Watchlist");
    watchlist_child();

    ImGui::EndChild();
}

void Render::watchlist_child()
{
    static char item_id_input[16] = {};
    static char item_name_input[64] = {};

    ImGui::TextUnformatted("Add Item ID");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(Theme::Scaled(120.0f));
    const auto id_submitted = ImGui::InputText("##WatchlistItemId", item_id_input, sizeof(item_id_input), ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    ImGui::TextUnformatted("Name");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(Theme::Scaled(160.0f));
    const auto name_submitted = ImGui::InputText("##WatchlistItemName", item_name_input, sizeof(item_name_input), ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    if (Theme::Button("Add##Watchlist") || id_submitted || name_submitted)
    {
        const auto item_id = std::atoi(item_id_input);
        auto &custom_items = Settings::CustomItems;
        const auto already_tracked = std::find_if(custom_items.begin(), custom_items.end(), [item_id](const auto &custom_item)
                                                  { return custom_item.item_id == item_id; });
        if (item_id > 0 && already_tracked == custom_items.end())
        {
            custom_items.push_back(CustomItem{item_id, item_name_input});
            Settings::WatchlistPriceAlerts.push_back(WatchlistPriceAlert{.item_id = item_id});
            Settings::Save(Globals::SettingsPath);
            data.requested = false;
        }
        item_id_input[0] = '\0';
        item_name_input[0] = '\0';
    }

    ImGui::Spacing();

    if (Settings::CustomItems.empty())
    {
        ImGui::TextUnformatted("No custom item IDs added yet. GW2 TP prices (buy/sell/flip) will show here.");
        return;
    }

    auto settings_changed = false;
    for (const auto &custom_item : Settings::CustomItems)
    {
        const auto alert = std::find_if(Settings::WatchlistPriceAlerts.begin(), Settings::WatchlistPriceAlerts.end(), [&](const auto &candidate)
                                        { return candidate.item_id == custom_item.item_id; });
        if (alert == Settings::WatchlistPriceAlerts.end())
        {
            Settings::WatchlistPriceAlerts.push_back(WatchlistPriceAlert{.item_id = custom_item.item_id});
            settings_changed = true;
        }
    }

    auto remove_id = -1;
    auto layout = Theme::ColumnLayout{};
    for (const auto &custom_item : Settings::CustomItems)
    {
        const auto item_id = custom_item.item_id;
        const auto display_name = custom_item.name.empty() ? std::to_string(item_id) : custom_item.name;
        layout.BeginItem();
        ImGui::PushID(item_id);

        if (Theme::SmallButton(("Remove##" + std::to_string(item_id)).c_str()))
            remove_id = item_id;

        auto &alert = *std::find_if(Settings::WatchlistPriceAlerts.begin(), Settings::WatchlistPriceAlerts.end(), [item_id](const auto &candidate)
                                    { return candidate.item_id == item_id; });
        ImGui::SameLine();
        ImGui::TextDisabled("Price alerts (0 disables)");
        if (render_price_threshold_input("Buy >=", "BuyAlert", alert.buy_threshold))
        {
            alert.buy_crossed = false;
            watchlist_poll_time.reset();
            settings_changed = true;
        }
        if (render_price_threshold_input("Sell <=", "SellAlert", alert.sell_threshold))
        {
            alert.sell_crossed = false;
            watchlist_poll_time.reset();
            settings_changed = true;
        }

        render_custom_item_table("custom_" + std::to_string(item_id), display_name, layout.ItemWidth());

        ImGui::PopID();
        layout.EndItem();
    }
    layout.End();

    if (remove_id != -1)
    {
        auto &custom_items = Settings::CustomItems;
        custom_items.erase(std::remove_if(custom_items.begin(), custom_items.end(), [remove_id](const auto &custom_item)
                                          { return custom_item.item_id == remove_id; }),
                           custom_items.end());
        Settings::WatchlistPriceAlerts.erase(
            std::remove_if(Settings::WatchlistPriceAlerts.begin(), Settings::WatchlistPriceAlerts.end(), [remove_id](const auto &alert)
                           { return alert.item_id == remove_id; }),
            Settings::WatchlistPriceAlerts.end());
        watchlist_price_alert_notifications.erase(
            std::remove_if(watchlist_price_alert_notifications.begin(), watchlist_price_alert_notifications.end(), [remove_id](const auto &notification)
                           { return notification.item_id == remove_id; }),
            watchlist_price_alert_notifications.end());
        pending_watchlist_price_alert_notifications.erase(
            std::remove_if(pending_watchlist_price_alert_notifications.begin(), pending_watchlist_price_alert_notifications.end(), [remove_id](const auto &notification)
                           { return notification.item_id == remove_id; }),
            pending_watchlist_price_alert_notifications.end());
        data.api_data.erase("custom_" + std::to_string(remove_id));
        settings_changed = true;
    }

    if (settings_changed)
        Settings::Save(Globals::SettingsPath);
}

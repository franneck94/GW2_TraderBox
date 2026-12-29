#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <format>
#include <map>
#include <ranges>
#include <set>
#include <string>
#include <vector>

#include "httpclient/httpclient.h"
#include "imgui.h"
#include "nlohmann/json.hpp"

#include "Accounts.h"
#include "ItemIDs.h"
#include "Render.h"
#include "Settings.h"
#include "Theme.h"
#include "TradeHistory.h"

/* The Orders tab with the delivery box */
namespace
{
    bool copied_name_popup_requested = false;
    auto copied_name_until = std::chrono::steady_clock::now();

    void render_account_picker(const char *id, const AccountKeys &accounts, int &selected_index)
    {
        ImGui::TextUnformatted("Account");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(Theme::Scaled(200.0f));
        if (!Theme::BeginCombo(id, accounts[selected_index].first.c_str()))
            return;

        for (auto index = 0; index < static_cast<int>(accounts.size()); ++index)
        {
            ImGui::PushID(index);
            const auto is_selected = selected_index == index;
            if (ImGui::Selectable(accounts[index].first.c_str(), is_selected))
                selected_index = index;
            if (is_selected)
                ImGui::SetItemDefaultFocus();
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }

    bool render_section_header(const std::string &label, const ImVec4 &color, const ImGuiTreeNodeFlags flags = 0)
    {
        const auto hovered_color = ImVec4(color.x + 0.08f, color.y + 0.08f, color.z + 0.08f, color.w);
        ImGui::PushStyleColor(ImGuiCol_Header, color);
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, hovered_color);
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, hovered_color);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, 6.0f));
        const auto open = Theme::CollapsingHeader(label.c_str(), flags);
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);
        return open;
    }

    long long orders_total(const std::vector<MyOrderEntry> &orders)
    {
        auto total = 0LL;
        for (const auto &order : orders)
            total += static_cast<long long>(order.my_price) * order.quantity;
        return total;
    }

    bool render_orders_header(const std::string &title, const std::string &id, const std::vector<MyOrderEntry> &orders, const ImVec4 &color)
    {
        const auto open = render_section_header(std::format("{} ({})###{}", title, orders.size(), id), color);
        if (!orders.empty())
        {
            ImGui::SameLine(0.0f, Theme::Scaled(16.0f));
            ImGui::TextUnformatted("Total");
            ImGui::SameLine(0.0f, Theme::Scaled(5.0f));
            Theme::CoinText(orders_total(orders));
        }
        return open;
    }

    /* How much gold is on the trading post */
    void render_my_orders_summary(const MyOrders &orders)
    {
        const auto buy_total = orders_total(orders.buys) + orders_total(orders.buys_current);
        const auto sell_total = orders_total(orders.sells) + orders_total(orders.sells_current);

        ImGui::TextDisabled("In Buy Orders");
        ImGui::SameLine(0.0f, Theme::Scaled(5.0f));
        Theme::CoinText(buy_total);
        ImGui::SameLine(0.0f, Theme::Scaled(16.0f));
        ImGui::TextDisabled("When Everything Is Sold");
        ImGui::SameLine(0.0f, Theme::Scaled(5.0f));
        Theme::CoinText(sell_total * 90 / 100);
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("What you get for your sell listings after the exchange fee of 10%%.\nYou already paid the listing fee of 5%%.");
    }

    void render_my_orders_table(const char *table_id, const std::vector<MyOrderEntry> &orders, const bool show_difference)
    {
        const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg;
        if (!ImGui::BeginTable(table_id, show_difference ? 5 : 4, flags))
            return;

        ImGui::TableSetupColumn("Item", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Qty", ImGuiTableColumnFlags_WidthFixed, Theme::Scaled(50.0f));
        ImGui::TableSetupColumn("My Price", ImGuiTableColumnFlags_WidthFixed, Theme::Scaled(110.0f));
        ImGui::TableSetupColumn("Curr Price", ImGuiTableColumnFlags_WidthFixed, Theme::Scaled(110.0f));
        if (show_difference)
            ImGui::TableSetupColumn("Diff", ImGuiTableColumnFlags_WidthFixed, Theme::Scaled(110.0f));
        ImGui::TableHeadersRow();

        if (orders.empty())
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled(show_difference ? "No outdated orders found." : "No orders found.");
        }

        for (const auto &order : orders)
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(order.item_name.c_str());
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            {
                ImGui::SetClipboardText(order.item_name.c_str());
                copied_name_until = std::chrono::steady_clock::now() + std::chrono::seconds(1);
                copied_name_popup_requested = true;
            }
            ImGui::TableNextColumn();
            ImGui::Text("%d", order.quantity);
            ImGui::TableNextColumn();
            if (show_difference)
                Theme::CoinText(order.my_price, {.color = Theme::WARNING_TEXT_COLOR});
            else
                Theme::CoinText(order.my_price);
            ImGui::TableNextColumn();
            if (const auto color = Theme::ChangeColor(static_cast<ImGuiID>(order.order_id), order.curr_price))
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, *color);
            Theme::CoinText(order.curr_price);
            if (show_difference)
            {
                ImGui::TableNextColumn();
                Theme::CoinText(std::abs(order.curr_price - order.my_price));
            }
        }

        ImGui::EndTable();
    }

    bool is_tracked_crafting_material(int item_id)
    {
        static const std::set<int> other_materials = {
            ItemIDs::ELDER_WOOD_LOG, ItemIDs::ELDER_WOOD_PLANK,
            ItemIDs::MITHRIL_ORE, ItemIDs::MITHRIL_INGOT};

        static const std::set<int> t5_materials = {
            ItemIDs::LARGE_CLAW, ItemIDs::POTENT_BLOOD, ItemIDs::LARGE_BONE, ItemIDs::INTRICATE_TOTEM,
            ItemIDs::LARGE_FANG, ItemIDs::POTENT_VENOM_SAC, ItemIDs::LARGE_SCALE};

        static const std::set<int> t6_materials = {
            ItemIDs::THICK_LEATHER, ItemIDs::GOSSAMER_SCRAP, ItemIDs::GOSSAMER_THREAD, ItemIDs::SILK_SCRAP,
            ItemIDs::HARDENED_LEATHER, ItemIDs::COARSE_LEATHER, ItemIDs::RUGGED_LEATHER, ItemIDs::ANCIENT_WOOD_LOG,
            ItemIDs::CURED_HARDENED_LEATHER_SQUARE, ItemIDs::ORICHALCUM_ORE, ItemIDs::ECTOPLASM,
            ItemIDs::ELABORATE_TOTEM, ItemIDs::CRYSTALLINE_DUST};

        return other_materials.count(item_id) > 0 || t5_materials.count(item_id) > 0 || t6_materials.count(item_id) > 0;
    }

    void render_my_orders_material_totals_table(const std::vector<MyOrderEntry> &buys, const std::vector<MyOrderEntry> &sells)
    {
        std::map<std::string, int> totals;

        const auto accumulate = [&](const std::vector<MyOrderEntry> &orders)
        {
            for (const auto &order : orders)
                if (is_tracked_crafting_material(order.item_id))
                    totals[order.item_name] += order.quantity;
        };

        accumulate(buys);
        accumulate(sells);

        const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg;
        if (!ImGui::BeginTable("MyOrdersMaterialTotalsTable", 3, flags))
            return;

        ImGui::TableSetupColumn("Material", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Total Ordered", ImGuiTableColumnFlags_WidthFixed, Theme::Scaled(110.0f));
        ImGui::TableSetupColumn("Stacks", ImGuiTableColumnFlags_WidthFixed, Theme::Scaled(70.0f));
        ImGui::TableHeadersRow();

        if (totals.empty())
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextDisabled("No tracked materials in outdated orders.");
        }

        for (const auto &[name, qty] : totals)
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(name.c_str());
            ImGui::TableNextColumn();
            ImGui::Text("%d", qty);
            ImGui::TableNextColumn();
            ImGui::Text("%.2f", qty / 250.0);
        }

        ImGui::EndTable();
    }
}

void Render::orders_child()
{
    const auto accounts = Accounts::Linked();
    if (orders_account_index < 0 || orders_account_index >= static_cast<int>(accounts.size()))
    {
        const auto chosen = std::ranges::find(accounts, Settings::OrdersAccount, [](const auto &account)
                                              { return account.first; });
        orders_account_index = chosen != accounts.end() ? static_cast<int>(chosen - accounts.begin()) : 0;
    }
    if (accounts.size() > 1)
    {
        render_account_picker("##OrdersAccount", accounts, orders_account_index);
        ImGui::Spacing();
    }

    const auto &api_key = accounts[orders_account_index].second;
    delivery_child(api_key);
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    my_orders_child(api_key);
}

void Render::my_orders_child(const std::string &api_key)
{
    auto &orders = data.my_orders[api_key];
    if (!orders.requested)
        orders.request(api_key);
    orders.store();

    if (Theme::Button("Refresh My Orders"))
    {
        orders.requested = false;
        orders.request(api_key);
    }

    ImGui::SameLine();
    if (!orders.loaded)
        ImGui::TextUnformatted("Loading...");
    else if (!orders.error.empty())
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "%s", orders.error.c_str());
    else
        render_my_orders_summary(orders);

    ImGui::Spacing();

    ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (render_orders_header("Buy Orders (Not Highest Bid)", "MyOrdersBuysHeader", orders.buys, Theme::OUTDATED_SECTION_COLOR))
        render_my_orders_table("MyOrdersBuysTable", orders.buys, true);

    ImGui::Spacing();

    ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (render_orders_header("Sell Orders (Not Lowest Sell)", "MyOrdersSellsHeader", orders.sells, Theme::OUTDATED_SECTION_COLOR))
        render_my_orders_table("MyOrdersSellsTable", orders.sells, true);

    ImGui::Spacing();

    ImGui::SetNextItemOpen(false, ImGuiCond_Once);
    if (render_orders_header("Buy Orders (Highest Bid)", "MyOrdersBuysCurrentHeader", orders.buys_current, Theme::CURRENT_SECTION_COLOR))
        render_my_orders_table("MyOrdersBuysCurrentTable", orders.buys_current, false);

    ImGui::Spacing();

    ImGui::SetNextItemOpen(false, ImGuiCond_Once);
    if (render_orders_header("Sell Orders (Lowest Sell)", "MyOrdersSellsCurrentHeader", orders.sells_current, Theme::CURRENT_SECTION_COLOR))
        render_my_orders_table("MyOrdersSellsCurrentTable", orders.sells_current, false);

    ImGui::Spacing();

    ImGui::SetNextItemOpen(false, ImGuiCond_Once);
    if (render_section_header("Tracked Material Totals (Elder Wood, Mithril, T5 & T6 Mats)###MyOrdersMaterialTotalsHeader", ImGui::GetStyleColorVec4(ImGuiCol_Header)))
        render_my_orders_material_totals_table(orders.buys, orders.sells);

    ImGui::Spacing();

    ImGui::SetNextItemOpen(false, ImGuiCond_Once);
    if (render_section_header("Trade History and Profit###TradeHistoryHeader", ImGui::GetStyleColorVec4(ImGuiCol_Header)))
        TradeHistory::Render(api_key);

    if (copied_name_popup_requested)
    {
        ImGui::OpenPopup("NameCopiedPopup");
        copied_name_popup_requested = false;
    }

    if (ImGui::BeginPopup("NameCopiedPopup", ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::TextUnformatted("Name copied");
        if (std::chrono::steady_clock::now() >= copied_name_until)
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

void Render::delivery_child(const std::string &api_key)
{
    auto &delivery = delivery_boxes[api_key];
    if (!delivery.requested)
    {
        if (api_key.empty())
        {
            ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "Set an API key in the Settings tab to check the delivery box.");
            return;
        }
        const auto url = L"https://api.guildwars2.com/v2/commerce/delivery?access_token=" +
                         std::wstring(api_key.begin(), api_key.end());
        delivery.future = HTTPClient::GetRequestAsync(url);
        delivery.requested = true;
        delivery.loaded = false;
        delivery.error.clear();
        delivery.names_requested = false;
        delivery.names_loaded = false;
    }

    if (delivery.future.has_value() &&
        delivery.future->wait_for(std::chrono::seconds(0)) == std::future_status::ready)
    {
        try
        {
            const auto j = json::parse(delivery.future->get());
            if (j.is_object() && j.contains("items"))
            {
                delivery.coins = j.value("coins", 0LL);
                delivery.items.clear();
                for (const auto &item : j["items"])
                    delivery.items.emplace_back(item.value("id", 0), item.value("count", 0));
            }
            else if (j.contains("text"))
                delivery.error = j["text"].get<std::string>();
            else
                delivery.error = "Unexpected response from GW2 API.";
        }
        catch (const std::exception &e)
        {
            delivery.error = std::string("Failed to parse response: ") + e.what();
        }
        delivery.future.reset();
        delivery.loaded = true;
    }

    /* resolve item names for everything currently sitting in the delivery box */
    if (delivery.loaded && delivery.error.empty() && !delivery.names_requested)
    {
        delivery.name_futures.clear();

        std::vector<int> ids;
        for (const auto &[id, count] : delivery.items)
            if (delivery_item_names.find(id) == delivery_item_names.end())
                ids.push_back(id);

        constexpr size_t batch_size = 200;
        for (size_t start = 0; start < ids.size(); start += batch_size)
        {
            std::string id_param;
            for (size_t i = start; i < ids.size() && i < start + batch_size; ++i)
            {
                if (!id_param.empty())
                    id_param += ",";
                id_param += std::to_string(ids[i]);
            }
            const auto url = L"https://api.guildwars2.com/v2/items?ids=" +
                             std::wstring(id_param.begin(), id_param.end());
            delivery.name_futures.push_back(HTTPClient::GetRequestAsync(url));
        }

        delivery.names_requested = true;
        delivery.names_loaded = delivery.name_futures.empty();
    }

    if (delivery.names_requested && !delivery.names_loaded)
    {
        const auto all_ready = std::all_of(delivery.name_futures.begin(), delivery.name_futures.end(),
                                           [](std::future<std::string> &f)
                                           { return f.wait_for(std::chrono::seconds(0)) == std::future_status::ready; });
        if (all_ready)
        {
            for (auto &f : delivery.name_futures)
            {
                try
                {
                    const auto j = json::parse(f.get());
                    if (!j.is_array())
                        continue;
                    for (const auto &entry : j)
                        delivery_item_names[entry.value("id", 0)] = entry.value("name", std::string{});
                }
                catch (const std::exception &)
                {
                    /* skip a malformed batch; those items just fall back to their id */
                }
            }
            delivery.name_futures.clear();
            delivery.names_loaded = true;
        }
    }

    if (Theme::Button("Refresh Delivery Box"))
    {
        delivery.requested = false;
        delivery.names_requested = false;
        delivery.names_loaded = false;
    }

    ImGui::SameLine();
    if (!delivery.loaded)
        ImGui::TextUnformatted("Loading...");
    else if (!delivery.error.empty())
        ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "%s", delivery.error.c_str());

    ImGui::Spacing();

    if (!delivery.loaded || !delivery.error.empty())
        return;

    ImGui::TextUnformatted("Coins to collect:");
    ImGui::SameLine();
    Theme::CoinText(delivery.coins);

    ImGui::Spacing();

    const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg;
    if (!ImGui::BeginTable("DeliveryItemsTable", 2, flags))
        return;

    ImGui::TableSetupColumn("Item", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableSetupColumn("Count", ImGuiTableColumnFlags_WidthFixed, Theme::Scaled(80.0f));
    ImGui::TableHeadersRow();

    if (delivery.items.empty())
    {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextDisabled("No items to pick up.");
    }

    for (const auto &[id, count] : delivery.items)
    {
        const auto name_it = delivery_item_names.find(id);
        const auto name = name_it != delivery_item_names.end() && !name_it->second.empty()
                              ? name_it->second
                              : std::string("Item #") + std::to_string(id);

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(name.c_str());
        ImGui::TableNextColumn();
        ImGui::Text("%d", count);
    }

    ImGui::EndTable();
}

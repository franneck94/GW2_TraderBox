#include <algorithm>
#include <chrono>
#include <cstddef>
#include <functional>
#include <ranges>
#include <set>
#include <string>
#include <vector>

#include "imgui.h"

#include "Accounts.h"
#include "Icons.h"
#include "Popup.h"
#include "Render.h"
#include "Settings.h"
#include "Shared.h"
#include "Theme.h"
#include "TradeHistory.h"
#include "Trading.h"

/* The popups are on the right side, as the ones of GW2 HelperBox++ are on the left. */
namespace
{
    float seconds_since(const std::chrono::steady_clock::time_point time)
    {
        return std::chrono::duration<float>(std::chrono::steady_clock::now() - time).count();
    }

    void render_popup_price(const char *label, const long long copper)
    {
        ImGui::TextDisabled("%s", label);
        ImGui::SameLine(0.0f, Theme::Scaled(6.0f));
        Theme::CoinText(copper);
    }

    /* Moves the pending ones to the visible ones, unless they have to wait for the end of a fight. */
    template <typename Notification>
    void show_pending_notifications(std::vector<Notification> &pending, std::vector<Notification> &visible)
    {
        /* visible ones count as shown, so they don't come back after the fight */
        if (Settings::HideNotificationsInCombat && Globals::IsInCombat())
        {
            visible.clear();
            return;
        }

        for (auto &notification : pending)
        {
            notification.created_at = std::chrono::steady_clock::now();
            visible.push_back(std::move(notification));
        }
        pending.clear();
    }

    /* with the name of the account if it is not the main one */
    std::string order_popup_title(const char *title, const std::string &account)
    {
        return account.empty() ? title : std::format("{} ({})", title, account);
    }
}

void Render::update_watchlist_price_alerts()
{
    static constexpr auto POLL_INTERVAL = std::chrono::seconds(60);

    /* wait until a threshold is typed to the end */
    if (ImGui::IsAnyItemActive())
        return;

    const auto now = std::chrono::steady_clock::now();
    if (!watchlist_poll_time.has_value() || now - *watchlist_poll_time >= POLL_INTERVAL)
    {
        std::vector<int> item_ids;
        for (const auto &alert : Settings::WatchlistPriceAlerts)
        {
            if ((alert.buy_threshold > 0 && !alert.buy_crossed) || (alert.sell_threshold > 0 && !alert.sell_crossed))
                item_ids.push_back(alert.item_id);
        }
        watchlist_prices.Request(item_ids);
        watchlist_poll_time = now;
        watchlist_alerts_evaluated = item_ids.empty();
    }

    if (watchlist_alerts_evaluated || watchlist_prices.IsLoading())
        return;

    watchlist_alerts_evaluated = true;
    auto settings_changed = false;

    for (auto &alert : Settings::WatchlistPriceAlerts)
    {
        const auto custom_item = std::find_if(Settings::CustomItems.begin(), Settings::CustomItems.end(), [&](const auto &item)
                                              { return item.item_id == alert.item_id; });
        const auto *price = watchlist_prices.Find(alert.item_id);
        if (custom_item == Settings::CustomItems.end() || price == nullptr || watchlist_prices.HasFailed(alert.item_id))
            continue;

        const auto item_name = custom_item->name.empty() ? "Item #" + std::to_string(alert.item_id) : custom_item->name;
        const auto evaluate = [&](const int current_price, const int threshold, bool &was_crossed, const bool is_buy_alert)
        {
            if (current_price <= 0)
                return;

            const auto crossed = threshold > 0 && (is_buy_alert ? current_price >= threshold : current_price <= threshold);
            /* only once, until the threshold is changed */
            if (crossed && !was_crossed)
            {
                was_crossed = true;
                settings_changed = true;
                pending_watchlist_price_alert_notifications.push_back(PriceAlertNotification{
                    .item_id = alert.item_id,
                    .item_name = item_name,
                    .current_price = current_price,
                    .threshold = threshold,
                    .is_buy_alert = is_buy_alert,
                    .created_at = now,
                });
            }
        };

        evaluate(price->buy_order, alert.buy_threshold, alert.buy_crossed, true);
        evaluate(price->instant_buy, alert.sell_threshold, alert.sell_crossed, false);
    }

    if (settings_changed)
        Settings::Save(Globals::SettingsPath);
}

void Render::update_outdated_order_notifications()
{
    static constexpr auto POLL_INTERVAL = std::chrono::seconds(60);
    static constexpr std::size_t MAX_REMEMBERED_ORDERS = 1000;

    const auto now = std::chrono::steady_clock::now();
    const auto accounts = Accounts::WithOrderPopups();
    auto settings_changed = false;
    auto are_all_loaded = true;
    if (Settings::APIKey.empty())
        outdated_order_count.reset();
    for (const auto &[account_name, api_key] : accounts)
    {
        auto &my_orders = data.my_orders[api_key];
        auto &poll = outdated_polls[api_key];

        if (!poll.is_started || (now - poll.time) >= POLL_INTERVAL)
        {
            /* force a fresh poll, but only every POLL_INTERVAL so we don't clobber the tab's request each frame */
            my_orders.requested = false;
            my_orders.request(api_key);
            poll.time = now;
            poll.is_started = true;
        }

        my_orders.store();

        /* a failed poll says nothing about the orders */
        if (!my_orders.loaded || !my_orders.error.empty())
        {
            are_all_loaded = false;
            continue;
        }

        if (api_key == Settings::APIKey)
            outdated_order_count = static_cast<int>(my_orders.buys.size() + my_orders.sells.size());

        const auto account = api_key == Settings::APIKey ? std::string{} : account_name;
        const auto add_new_notifications = [&](const std::vector<MyOrderEntry> &outdated, const std::vector<MyOrderEntry> &leading, const bool is_buy)
        {
            for (const auto &order : outdated)
            {
                if (Settings::NotifiedOutdatedOrderIds.contains(order.order_id))
                    continue;

                /* one popup per item, no matter how many orders it has or how often they get outdated */
                const auto announced = [&](const MyOrderEntry &other)
                { return other.item_id == order.item_id && Settings::NotifiedOutdatedOrderIds.contains(other.order_id); };
                const auto item_announced = std::ranges::any_of(outdated, announced) || std::ranges::any_of(leading, announced);

                /* persisted so a restart won't re-trigger a popup already shown for this order */
                Settings::NotifiedOutdatedOrderIds.insert(order.order_id);
                settings_changed = true;

                /* don't spam notifications for orders that were already outdated when the addon started */
                if (item_announced || !poll.has_baseline || !Settings::ShowOutdatedOrders)
                    continue;

                pending_outdated_order_notifications.push_back(OutdatedOrderNotification{
                    .item_id = order.item_id,
                    .item_name = order.item_name,
                    .my_price = order.my_price,
                    .curr_price = order.curr_price,
                    .is_buy = is_buy,
                    .created_at = now,
                    .account = account,
                });
            }
        };

        add_new_notifications(my_orders.buys, my_orders.buys_current, true);
        add_new_notifications(my_orders.sells, my_orders.sells_current, false);
        poll.has_baseline = true;
    }

    if (!settings_changed)
        return;

    /* an order can be missing in a single response, so only forget the gone ones when the list gets long */
    if (are_all_loaded && Settings::NotifiedOutdatedOrderIds.size() > MAX_REMEMBERED_ORDERS)
    {
        std::set<long long> current_ids;
        for (const auto &[account_name, api_key] : accounts)
        {
            const auto &my_orders = data.my_orders[api_key];
            for (const auto *orders : {&my_orders.buys, &my_orders.sells, &my_orders.buys_current, &my_orders.sells_current})
                for (const auto &order : *orders)
                    current_ids.insert(order.order_id);
        }
        std::erase_if(Settings::NotifiedOutdatedOrderIds, [&](const long long order_id)
                      { return !current_ids.contains(order_id); });
    }
    Settings::Save(Globals::SettingsPath);
}

void Render::update_filled_order_notifications()
{
    static constexpr std::size_t MAX_POPUPS = 4; // at once

    if (!Settings::ShowFilledOrders)
        return;

    for (const auto &[account_name, api_key] : Accounts::WithOrderPopups())
    {
        auto filled_orders = TradeHistory::PollFilledOrders(api_key);
        std::ranges::sort(filled_orders, std::greater{}, &TradeHistory::FilledOrder::total);
        for (const auto &order : filled_orders | std::views::take(MAX_POPUPS))
        {
            pending_filled_order_notifications.push_back(FilledOrderNotification{
                .item_id = order.item_id,
                .item_name = Trading::ItemName(order.item_id),
                .quantity = order.quantity,
                .total = order.is_buy ? order.total : Trading::AfterFees(order.total),
                .is_buy = order.is_buy,
                .account = api_key == Settings::APIKey ? std::string{} : account_name,
            });
        }
        if (filled_orders.size() > MAX_POPUPS)
            pending_filled_order_notifications.back().other_items = filled_orders.size() - MAX_POPUPS;
    }
}

void Render::render_filled_order_notifications(float &offset_y)
{
    if (!Settings::ShowFilledOrders)
        return;

    show_pending_notifications(pending_filled_order_notifications, filled_order_notifications);
    std::erase_if(filled_order_notifications, [&offset_y](const FilledOrderNotification &notification)
                  {
                      const auto popup = Popup{
                          .id = "FilledOrder" + notification.account + std::to_string(notification.item_id) + (notification.is_buy ? "Buy" : "Sell") + std::to_string(notification.created_at.time_since_epoch().count()),
                          .title = order_popup_title(notification.is_buy ? "Bought" : "Sold", notification.account),
                          .color = ImVec4(0.4f, 1.0f, 0.4f, 1.0f),
                          .icon = Icons::FromItem(notification.item_id),
                          .icon_letter = notification.item_name.empty() ? '?' : notification.item_name.front(),
                          .on_right_side = true,
                          .age = seconds_since(notification.created_at),
                          .duration = static_cast<float>(Settings::PopupSeconds),
                      };
                      return !popup.Render(offset_y, [&notification]
                                           {
                                               ImGui::Text("%dx %s", notification.quantity, notification.item_name.c_str());
                                               render_popup_price(notification.is_buy ? "Paid" : "After Fees", notification.total);
                                               if (notification.other_items > 0)
                                                   ImGui::TextDisabled("and %zu more in the delivery box", notification.other_items); }); });
}

void Render::render_outdated_order_notifications(float &offset_y)
{
    if (!Settings::ShowOutdatedOrders)
        return;

    show_pending_notifications(pending_outdated_order_notifications, outdated_order_notifications);
    std::erase_if(outdated_order_notifications, [&offset_y](const OutdatedOrderNotification &notification)
                  {
                      const auto popup = Popup{
                          .id = "OutdatedOrder" + notification.account + std::to_string(notification.item_id) + (notification.is_buy ? "Buy" : "Sell"),
                          .title = order_popup_title(notification.is_buy ? "Outdated Buy Order" : "Outdated Sell Order", notification.account),
                          .color = ImVec4(1.0f, 0.8f, 0.2f, 1.0f),
                          .icon = Icons::FromItem(notification.item_id),
                          .icon_letter = notification.item_name.empty() ? '?' : notification.item_name.front(),
                          .on_right_side = true,
                          .age = seconds_since(notification.created_at),
                          .duration = static_cast<float>(Settings::PopupSeconds),
                      };
                      return !popup.Render(offset_y, [&notification]
                                           {
                                               ImGui::TextUnformatted(notification.item_name.c_str());
                                               render_popup_price("My Price", notification.my_price);
                                               render_popup_price("Curr Price", notification.curr_price); }); });
}

void Render::render_watchlist_price_alert_notifications(float &offset_y)
{
    show_pending_notifications(pending_watchlist_price_alert_notifications, watchlist_price_alert_notifications);
    std::erase_if(watchlist_price_alert_notifications, [&offset_y](const PriceAlertNotification &notification)
                  {
                      const auto popup = Popup{
                          .id = "PriceAlert" + std::to_string(notification.item_id) + (notification.is_buy_alert ? "Buy" : "Sell"),
                          .title = notification.is_buy_alert ? "Buy Price Alert" : "Sell Price Alert",
                          .color = ImVec4(0.4f, 1.0f, 0.4f, 1.0f),
                          .icon = Icons::FromItem(notification.item_id),
                          .icon_letter = notification.item_name.empty() ? '?' : notification.item_name.front(),
                          .on_right_side = true,
                          .width = 280.0f,
                          .age = seconds_since(notification.created_at),
                          .duration = static_cast<float>(Settings::PopupSeconds),
                      };
                      return !popup.Render(offset_y, [&notification]
                                           {
                                               ImGui::TextUnformatted(notification.item_name.c_str());
                                               render_popup_price("Current", notification.current_price);
                                               render_popup_price("Threshold", notification.threshold); }); });
}

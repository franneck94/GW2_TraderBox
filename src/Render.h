#pragma once

#include <chrono>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "Data.h"
#include "ItemPrices.h"
#include "gw2re/game/TradingPostWindow.h"
#include "Theme.h"
#include "Types.h"

class Render
{
public:
    constexpr static auto NUMBER_COLUMN_WIDTH_PX = 25.0F;

    Data data;
    bool &show_window;

    void render();

    Render(bool &show_window) : show_window(show_window) {}

private:
    enum class PriceFilter
    {
        Favourites,
        All,
        Gear,
        Craft,
        Runes,
        Forges,
        Sigils,
        Relics,
    };

    /* PricesTab.cpp */
    void top_section_child();
    void table_child();
    void render_tables_for_commands(const std::set<std::string> &commands, Theme::ColumnLayout &layout);
    void render_table(const std::string &request_id, float width);
    void render_custom_item_table(const std::string &request_id, const std::string &display_name, float width);
    void watchlist_child();

    /* OrdersTab.cpp */
    void orders_child();
    void my_orders_child(const std::string &api_key);
    void delivery_child(const std::string &api_key);

    /* Render.cpp */
    void calculators_child();
    void settings_child();

    /* TradingPin.cpp */
    void render_trading_pin();

    /* Notifications.cpp, all popups are below each other */
    void update_outdated_order_notifications();
    void render_outdated_order_notifications(float &offset_y);
    void update_filled_order_notifications();
    void render_filled_order_notifications(float &offset_y);
    void update_watchlist_price_alerts();
    void render_watchlist_price_alert_notifications(float &offset_y);

    struct OutdatedOrders
    {
        std::vector<MyOrderEntry> buys;
        std::vector<MyOrderEntry> sells;
    };
    std::optional<OutdatedOrders> pinned_orders; // of the main account
    TradingPostWindow trading_post;
    bool is_pin_unlocked = false;
    bool is_pin_dragged = false;
    std::vector<OutdatedOrderNotification> outdated_order_notifications;
    std::vector<OutdatedOrderNotification> pending_outdated_order_notifications;
    std::vector<FilledOrderNotification> filled_order_notifications;
    std::vector<FilledOrderNotification> pending_filled_order_notifications;
    struct OutdatedPoll
    {
        std::chrono::steady_clock::time_point time{};
        bool is_started = false;
        bool has_baseline = false; // orders that were already outdated at the start get no popup
    };
    std::map<std::string, OutdatedPoll> outdated_polls; // by API key
    std::vector<PriceAlertNotification> watchlist_price_alert_notifications;
    std::vector<PriceAlertNotification> pending_watchlist_price_alert_notifications;
    ItemPrices watchlist_prices; // only for the alerts, the tables have their own ones
    std::optional<std::chrono::steady_clock::time_point> watchlist_poll_time;
    bool watchlist_alerts_evaluated = true;

    std::optional<PriceFilter> price_filter; // active filter for the Prices tab tables, chosen when the tab is first shown

    int orders_account_index = -1; // 0 = main account, 1..N = secondary keys, -1 for the one of the settings
    bool is_start_tab_opened = false;
    std::map<std::string, DeliveryBox> delivery_boxes; // by API key
    std::map<int, std::string> delivery_item_names;    // item_id -> name
};

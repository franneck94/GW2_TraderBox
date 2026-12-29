#pragma once

#include <chrono>
#include <cstddef>
#include <future>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "nlohmann/json.hpp"

using json = nlohmann::json;

struct Price
{
    int copper;
    int silver;
    int gold;
};

struct MyOrderEntry
{
    int item_id;
    std::string item_name;
    int quantity;
    int my_price;
    int curr_price;
    long long order_id = 0;
};

using OrderedIntValues = std::vector<std::pair<std::string, int>>;
using OrderedStringValues = std::vector<std::pair<std::string, std::string>>;

struct Request
{
    std::string request_id;
    std::future<std::string> future;

    Request(Request &&other) noexcept
        : request_id(std::move(other.request_id)),
          future(std::move(other.future))
    {
    }

    Request(std::string &&request_id, std::future<std::string> &&future) noexcept
        : request_id(std::move(request_id)),
          future(std::move(future))
    {
    }

    Request(const Request &) = delete;
    Request() = delete;
};

struct CustomItem
{
    int item_id = 0;
    std::string name; // user-defined display name shown in the table header instead of the raw item ID
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CustomItem, item_id, name)

struct WatchlistPriceAlert
{
    int item_id = 0;
    int buy_threshold = 0;
    int sell_threshold = 0;
    bool buy_crossed = false;
    bool sell_crossed = false;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(WatchlistPriceAlert, item_id, buy_threshold, sell_threshold, buy_crossed, sell_crossed)

struct SecondaryAccount
{
    std::string name; // user-defined label shown in the account pickers
    std::string api_key;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(SecondaryAccount, name, api_key)

/* What can be picked up at the trading post, of one account */
struct DeliveryBox
{
    std::optional<std::future<std::string>> future;
    long long coins = 0;
    std::vector<std::pair<int, int>> items; // {item_id, count}
    bool requested = false;
    bool loaded = false;
    std::string error;

    std::vector<std::future<std::string>> name_futures;
    bool names_requested = false;
    bool names_loaded = false;
};

struct OutdatedOrderNotification
{
    int item_id;
    std::string item_name;
    int my_price;
    int curr_price;
    bool is_buy;
    std::chrono::steady_clock::time_point created_at;
    std::string account; // empty for the main account
};

struct FilledOrderNotification
{
    int item_id;
    std::string item_name;
    int quantity;
    long long total; // after fees for sold items
    bool is_buy;
    std::size_t other_items = 0; // that were filled at the same time, but have no own popup
    std::chrono::steady_clock::time_point created_at;
    std::string account; // empty for the main account
};

struct PriceAlertNotification
{
    int item_id;
    std::string item_name;
    int current_price;
    int threshold;
    bool is_buy_alert;
    std::chrono::steady_clock::time_point created_at;
};

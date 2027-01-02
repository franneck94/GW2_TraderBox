#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>

#include "Settings.h"
#include "Shared.h"
#include "Theme.h"

namespace
{
    /* the same names as in GW2 HelperBox++, so that its settings can be imported */
    constexpr auto SHOW_WINDOW = "ShowWindow";
    constexpr auto THEME_NAME = "Theme";
    constexpr auto FONT_SIZE_PERCENT = "FontSizePercent";
    constexpr auto FORGE_VERSION = "ForgeVersion";
    constexpr auto BACKEND_VERSION = "BackendVersion";
    constexpr auto CLICKER_VERSION = "ClickerVersion";
    constexpr auto ECTO_RATE = "EctoRate";
    constexpr auto API_KEY = "APIKey";
    constexpr auto SHOW_API_KEYS = "ShowAPIKeys";
    constexpr auto SCRIPTS_IN_BACKGROUND = "ScriptsInBackground";
    constexpr auto SHOW_OUTDATED_ORDERS = "ShowOutdatedOrders";
    constexpr auto SHOW_FILLED_ORDERS = "ShowFilledOrders";
    constexpr auto SHOW_PIN_CURRENT_PRICE = "ShowPinCurrentPrice";
    constexpr auto PIN_COMPACT = "PinCompact";
    constexpr auto PIN_SHOW_BUYS = "PinShowBuys";
    constexpr auto PIN_SHOW_SELLS = "PinShowSells";
    constexpr auto PIN_SHOW_QUANTITY = "PinShowQuantity";
    constexpr auto PIN_SHOW_DIFFERENCE = "PinShowDifference";
    constexpr auto PIN_HIDE_UP_TO_DATE = "PinHideUpToDate";
    constexpr auto PIN_MAX_ORDERS = "PinMaxOrders";
    constexpr auto PIN_OFFSET_X = "PinOffsetX";
    constexpr auto PIN_OFFSET_Y = "PinOffsetY";
    constexpr auto ORDER_POPUPS_FOR_ALL_ACCOUNTS = "OrderPopupsForAllAccounts";
    constexpr auto ORDERS_ACCOUNT = "OrdersAccount";
    constexpr auto TRADE_HISTORY_DAYS = "TradeHistoryDays";
    constexpr auto POPUP_SECONDS = "PopupSeconds";
    constexpr auto START_TAB = "StartTab";
    constexpr auto LAST_TAB = "LastTab";
    constexpr auto HIDE_NOTIFICATIONS_IN_COMBAT = "HideNotificationsInCombat";
    constexpr auto NOTIFIED_OUTDATED_ORDER_IDS = "NotifiedOutdatedOrderIds";
    constexpr auto CUSTOM_ITEMS = "CustomItems";
    constexpr auto WATCHLIST_PRICE_ALERTS = "WatchlistPriceAlerts";
    constexpr auto FAVOURITE_PRICES = "FavouritePrices";
    constexpr auto SECONDARY_API_KEYS = "SecondaryAPIKeys";
    constexpr auto CUSTOM_ITEM_IDS_LEGACY = "CustomItemIds"; // of old versions of GW2 HelperBox++: plain list of item IDs

    /* without the versions of the programs, they are downloaded into the new folder */
    constexpr std::array IMPORTED = {
        THEME_NAME, FONT_SIZE_PERCENT, ECTO_RATE, API_KEY, SHOW_API_KEYS, SCRIPTS_IN_BACKGROUND, SHOW_OUTDATED_ORDERS, SHOW_FILLED_ORDERS,
        ORDER_POPUPS_FOR_ALL_ACCOUNTS, ORDERS_ACCOUNT, TRADE_HISTORY_DAYS, POPUP_SECONDS, START_TAB, LAST_TAB, HIDE_NOTIFICATIONS_IN_COMBAT,
        NOTIFIED_OUTDATED_ORDER_IDS, CUSTOM_ITEMS, WATCHLIST_PRICE_ALERTS, FAVOURITE_PRICES, SECONDARY_API_KEYS, CUSTOM_ITEM_IDS_LEGACY};

    json read_file(const std::filesystem::path &path)
    {
        try
        {
            std::ifstream file(path);
            auto content = json::parse(file);
            if (content.is_object())
                return content;
        }
        catch (const json::exception &error)
        {
            Globals::APIDefs->Log(LOGL_WARNING, Globals::ADDON_NAME, ("The settings could not be parsed: " + path.string()).c_str());
            Globals::APIDefs->Log(LOGL_WARNING, Globals::ADDON_NAME, error.what());
        }
        return json::object();
    }

    template <typename Value>
    void read(const char *name, Value &value)
    {
        const auto entry = Settings::Settings.find(name);
        if (entry != Settings::Settings.end() && !entry->is_null())
            entry->get_to(value);
    }

    void read_all()
    {
        using namespace Settings;

        read(SHOW_WINDOW, ::Settings::ShowWindow);
        read(THEME_NAME, ThemeName);
        read(FONT_SIZE_PERCENT, FontSizePercent);
        FontSizePercent = std::clamp(FontSizePercent, Theme::MIN_FONT_SIZE_PERCENT, Theme::MAX_FONT_SIZE_PERCENT);
        read(FORGE_VERSION, ForgeVersion);
        read(BACKEND_VERSION, BackendVersion);
        read(CLICKER_VERSION, ClickerVersion);
        read(ECTO_RATE, EctoRate);
        read(API_KEY, APIKey);
        read(SHOW_API_KEYS, ShowAPIKeys);
        read(SCRIPTS_IN_BACKGROUND, ScriptsInBackground);
        read(SHOW_OUTDATED_ORDERS, ShowOutdatedOrders);
        read(SHOW_FILLED_ORDERS, ShowFilledOrders);
        read(SHOW_PIN_CURRENT_PRICE, ShowPinCurrentPrice);
        read(PIN_COMPACT, PinCompact);
        read(PIN_SHOW_BUYS, PinShowBuys);
        read(PIN_SHOW_SELLS, PinShowSells);
        read(PIN_SHOW_QUANTITY, PinShowQuantity);
        read(PIN_SHOW_DIFFERENCE, PinShowDifference);
        read(PIN_HIDE_UP_TO_DATE, PinHideUpToDate);
        read(PIN_MAX_ORDERS, PinMaxOrders);
        read(PIN_OFFSET_X, PinOffsetX);
        read(PIN_OFFSET_Y, PinOffsetY);
        read(ORDER_POPUPS_FOR_ALL_ACCOUNTS, OrderPopupsForAllAccounts);
        read(ORDERS_ACCOUNT, OrdersAccount);
        read(TRADE_HISTORY_DAYS, TradeHistoryDays);
        read(POPUP_SECONDS, PopupSeconds);
        read(START_TAB, StartTab);
        read(LAST_TAB, LastTab);
        read(HIDE_NOTIFICATIONS_IN_COMBAT, HideNotificationsInCombat);
        read(NOTIFIED_OUTDATED_ORDER_IDS, NotifiedOutdatedOrderIds);
        read(CUSTOM_ITEMS, CustomItems);
        if (!Settings::Settings.contains(CUSTOM_ITEMS))
        {
            std::vector<int> legacy_ids;
            read(CUSTOM_ITEM_IDS_LEGACY, legacy_ids);
            for (const auto item_id : legacy_ids)
                CustomItems.push_back(CustomItem{item_id, ""});
        }
        read(WATCHLIST_PRICE_ALERTS, WatchlistPriceAlerts);
        read(FAVOURITE_PRICES, FavouritePrices);
        read(SECONDARY_API_KEYS, SecondaryAPIKeys);
    }
}

namespace Settings
{
    std::mutex Mutex;
    json Settings = json::object();

    void Load(const std::filesystem::path &settings_path)
    {
        if (!std::filesystem::exists(settings_path))
            return;

        const auto lock = std::scoped_lock{Mutex};
        Settings = read_file(settings_path);
        read_all();
    }

    void Import(const std::filesystem::path &helper_box_settings_path)
    {
        if (!std::filesystem::exists(helper_box_settings_path))
            return;

        const auto lock = std::scoped_lock{Mutex};
        const auto source = read_file(helper_box_settings_path);
        for (const auto *name : IMPORTED)
        {
            if (source.contains(name))
                Settings[name] = source[name];
        }
        read_all();
        Globals::APIDefs->Log(LOGL_INFO, Globals::ADDON_NAME, "Imported the settings of GW2 HelperBox++.");
    }

    void Save(const std::filesystem::path &settings_path)
    {
        const auto lock = std::scoped_lock{Mutex};
        Settings[SHOW_WINDOW] = ShowWindow;
        Settings[THEME_NAME] = ThemeName;
        Settings[FONT_SIZE_PERCENT] = FontSizePercent;
        Settings[FORGE_VERSION] = ForgeVersion;
        Settings[BACKEND_VERSION] = BackendVersion;
        Settings[CLICKER_VERSION] = ClickerVersion;
        Settings[ECTO_RATE] = EctoRate;
        Settings[API_KEY] = APIKey;
        Settings[SHOW_API_KEYS] = ShowAPIKeys;
        Settings[SCRIPTS_IN_BACKGROUND] = ScriptsInBackground;
        Settings[SHOW_OUTDATED_ORDERS] = ShowOutdatedOrders;
        Settings[SHOW_FILLED_ORDERS] = ShowFilledOrders;
        Settings[SHOW_PIN_CURRENT_PRICE] = ShowPinCurrentPrice;
        Settings[PIN_COMPACT] = PinCompact;
        Settings[PIN_SHOW_BUYS] = PinShowBuys;
        Settings[PIN_SHOW_SELLS] = PinShowSells;
        Settings[PIN_SHOW_QUANTITY] = PinShowQuantity;
        Settings[PIN_SHOW_DIFFERENCE] = PinShowDifference;
        Settings[PIN_HIDE_UP_TO_DATE] = PinHideUpToDate;
        Settings[PIN_MAX_ORDERS] = PinMaxOrders;
        Settings[PIN_OFFSET_X] = PinOffsetX;
        Settings[PIN_OFFSET_Y] = PinOffsetY;
        Settings[ORDER_POPUPS_FOR_ALL_ACCOUNTS] = OrderPopupsForAllAccounts;
        Settings[ORDERS_ACCOUNT] = OrdersAccount;
        Settings[TRADE_HISTORY_DAYS] = TradeHistoryDays;
        Settings[POPUP_SECONDS] = PopupSeconds;
        Settings[START_TAB] = StartTab;
        Settings[LAST_TAB] = LastTab;
        Settings[HIDE_NOTIFICATIONS_IN_COMBAT] = HideNotificationsInCombat;
        Settings[NOTIFIED_OUTDATED_ORDER_IDS] = NotifiedOutdatedOrderIds;
        Settings[CUSTOM_ITEMS] = CustomItems;
        Settings[WATCHLIST_PRICE_ALERTS] = WatchlistPriceAlerts;
        Settings[FAVOURITE_PRICES] = FavouritePrices;
        Settings[SECONDARY_API_KEYS] = SecondaryAPIKeys;

        std::ofstream file(settings_path);
        file << Settings.dump(1, '\t') << std::endl;
    }

    void ToggleShowWindow(const std::filesystem::path &settings_path)
    {
        ShowWindow = !ShowWindow;

        Save(settings_path);
    }

    bool ShowWindow = false;
    std::string ThemeName = Theme::DEFAULT_NAME;
    int FontSizePercent = 100;
    std::string ForgeVersion = "0.1.0";
    std::string BackendVersion = "0.1.0";
    std::string ClickerVersion = "0.1.0";
    float EctoRate = 0.90f;
    std::string APIKey;
    bool ShowAPIKeys = false;
    bool ScriptsInBackground = true;
    bool ShowOutdatedOrders = true;
    bool ShowFilledOrders = true;
    bool ShowPinCurrentPrice = false;
    bool PinCompact = false;
    bool PinShowBuys = true;
    bool PinShowSells = true;
    bool PinShowQuantity = true;
    bool PinShowDifference = false;
    bool PinHideUpToDate = false;
    int PinMaxOrders = 8;
    float PinOffsetX = 6.0f;
    float PinOffsetY = 60.0f;
    bool OrderPopupsForAllAccounts = false;
    std::string OrdersAccount;
    int TradeHistoryDays = 7;
    int PopupSeconds = 10;
    std::string StartTab;
    std::string LastTab;
    bool HideNotificationsInCombat = true;
    std::set<long long> NotifiedOutdatedOrderIds;
    std::vector<CustomItem> CustomItems;
    std::vector<WatchlistPriceAlert> WatchlistPriceAlerts;
    std::set<std::string> FavouritePrices;
    std::vector<SecondaryAccount> SecondaryAPIKeys;
}

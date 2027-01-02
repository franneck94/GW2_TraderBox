#ifndef SETTINGS_H
#define SETTINGS_H

#include <filesystem>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "Types.h"

namespace Settings
{
    extern std::mutex Mutex;
    extern json Settings;

    void Load(const std::filesystem::path &settings_path);
    /* Takes over what GW2 HelperBox++ saved while the trading tabs were a part of it, its file is not changed. */
    void Import(const std::filesystem::path &helper_box_settings_path);
    void Save(const std::filesystem::path &settings_path);

    void ToggleShowWindow(const std::filesystem::path &settings_path);

    extern bool ShowWindow;
    extern std::string ThemeName;
    extern int FontSizePercent;
    extern std::string ForgeVersion;
    extern std::string BackendVersion;
    extern std::string ClickerVersion;
    extern float EctoRate;
    extern std::string APIKey;
    extern bool ShowAPIKeys;
    extern bool ScriptsInBackground;
    extern bool ShowOutdatedOrders;
    extern bool ShowFilledOrders;
    extern bool ShowPinCurrentPrice; // in the label next to the trading post
    extern bool PinCompact;
    extern bool PinShowBuys;
    extern bool PinShowSells;
    extern bool PinShowQuantity;
    extern bool PinShowDifference;
    extern bool PinHideUpToDate;
    extern int PinMaxOrders; // of each kind
    extern float PinOffsetX; // from the upper right corner of the trading post window, without the font scale
    extern float PinOffsetY;
    extern bool OrderPopupsForAllAccounts;
    extern std::string OrdersAccount; // the name of the one that the Orders tab shows first, empty for the main account
    extern int TradeHistoryDays;      // the last chosen period
    extern int PopupSeconds;          // how long a popup stays
    extern std::string StartTab;      // empty for the one that was used last
    extern std::string LastTab;
    extern bool HideNotificationsInCombat;
    extern std::set<long long> NotifiedOutdatedOrderIds;
    extern std::vector<CustomItem> CustomItems;
    extern std::vector<WatchlistPriceAlert> WatchlistPriceAlerts;
    extern std::set<std::string> FavouritePrices;
    extern std::vector<SecondaryAccount> SecondaryAPIKeys;
}

#endif

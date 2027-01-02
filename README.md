# GW2 TraderBox

An addon for Guild Wars 2 with prices, orders, and calculators for the trading post. It was a part of [GW2 HelperBox++](https://github.com/franneck94/GW2HelperBox) before, and both can be used together.

| Tab | What it is for |
| --- | --- |
| [Prices](#prices) | Prices and profits, watchlist, scripts |
| [Orders](#orders) | Your orders, delivery box, and trade history |
| [Calculators](#calculators) | Profit, gems, currencies, and salvaging |
| [Settings](#settings) | API keys, design, and popups |

The changes of each version are in the [changelog](CHANGELOG.md).

## Installation

You need [Nexus](https://raidcore.gg/Nexus), the addon loader for Guild Wars 2.

1. Close the game.
2. Put `GW2_TraderBox.dll` into the `addons` folder of your Guild Wars 2 installation, for example `C:\Program Files\Guild Wars 2\addons`.
3. Start the game and load **GW2 TraderBox** in the addon list of Nexus.

When you open the Prices tab for the first time, the addon downloads three programs from GitHub to `addons\GW2_TraderBox`: the price server (`GW2TP_Python.exe`), the forge script (`GW2_Forge.exe`), and the auto clicker (`GW2_AutoClicker.exe`). The price server starts on its own, the other two only when you click their buttons.

**Optional:** install the **RealTime API** addon in Nexus. With it, popups can wait until a fight is over.

### Coming from GW2 HelperBox++

At its first start, GW2 TraderBox copies your API keys, watchlist, favourites, and the other trading settings from `addons\GW2HB\settings.json`. After that, both addons have their own settings: add a new API key in both. To copy the settings again, close the game and delete `addons\GW2_TraderBox\settings.json`.

GW2 HelperBox++ 1.10.0 and older still have the trading tabs. Update it as well, or you get each popup twice.

## Open the window

- Click the golden bag in the Nexus quick access bar at the top of the screen.
- Or set a key for `KB_TOGGLE_GW2_TRADERBOX` in the keybinds of Nexus. There is none at the start.
- `Esc` closes the window.

## Add your API key

1. Create a key on [account.arena.net/applications](https://account.arena.net/applications) with the permissions from the table.
2. Open the **Settings** tab, paste the key into the row **Main**, and click **Save**.
3. To add more accounts, enter a name and a key in the last row and click **Add**. You can choose these accounts in Orders.

| Permission | Needed for |
| --- | --- |
| account | Everything, it is always included |
| tradingpost | Orders, delivery box, trade history, and order popups |
| wallet | Currency Converter in Calculators |

The addon only reads your data, an API key cannot change anything in your account. Prices work without a key.

## The tabs

### Prices

- Tables with the prices and profits of gear, crafting, runes, sigils, relics, and Mystic Forge recipes. Choose a group in the list at the top.
- Click the star of a table to add it to **Favourites**.
- **Refresh Data** loads all prices again.
- **Watchlist:** add any item by its item ID, with a name of your choice. With **Price alerts** you get a popup when the price reaches your limit. Each alert comes once until you change its limit, and 0 turns it off.
- **Start Forge Script** and **Start Auto Clicker** start these programs with the number that you enter.

> **Be careful with the scripts.** ArenaNet has rules against programs that play or click for you, and breaking them can cost you your account. Read the [policy on third-party programs](https://help.guildwars2.com/hc/en-us/articles/360013625034-Policy-Third-Party-Programs) first. You do not need the scripts for anything else in the addon.

### Orders

- Choose one of your accounts at the top.
- **Delivery box:** what you can pick up.
- **Buy and sell orders:** those that were outbid or undercut come first. The summary shows how much gold is in your orders. Each list shows its total next to its name, for sell orders before the fees.
- **Tracked Material Totals:** how many materials you ordered, also in stacks.
- **Trade History and Profit:** what you spent and earned in up to 90 days, and the profit of your flips after the fees of 15%.
- A label next to the Trading Post window shows which orders of your main account are outdated, with your price. In the settings you can drag the label to another place and choose what it shows. To find the window, the addon reads the memory of the game. ArenaNet's rules for addons do not cover this, use it at your own risk. After a game update the label can be missing until the addon is updated.
- Popups tell you when an order was filled or is outdated. Instant buys and sells get none. You can turn them off in the settings.

### Calculators

- **Profit Calculator:** the profit from a buy and a sell price after the fees.
- **Gem <-> Gold Exchange:** both directions, with the current rate.
- **Krait materials:** what you need for the krait weapons.
- **Currency Converter:** what the currencies in your wallet are worth in gold. Click the name of a currency, an item, or a vendor to open its wiki page.
- **Salvage or Sell:** search an item to see if you should salvage or sell it. It uses the ecto rate from the settings.

### Settings

- API keys, theme, and font size.
- **Popup Duration** and **Hide Notifications While In Combat** for all popups.
- **Start Tab:** the tab that the window opens with.
- **Prices:** run the scripts without a window, the ecto rate for salvaging, and **Update Scripts** to download the programs again.
- **Orders:** which popups you get, also for your other accounts, the current price in the label next to the Trading Post, and the account that the Orders tab shows first.

## Your data

- Everything is saved on your computer in `addons\GW2_TraderBox`. Your API keys are in `settings.json` there **as plain text**, so do not share this file.
- API keys are only sent to the official Guild Wars 2 API.

## Troubleshooting

- **"The API key needs the ... permission":** create a new key with this permission and save it. A key cannot be changed later.
- **"Waiting for the price server":** the first start takes longer because of the download. If nothing happens, check if your antivirus blocked `GW2TP_Python.exe`, then click **Update Scripts** in the settings.
- **A program cannot be updated:** check in the Task Manager if it is still running and stop it.

## Building

You need Visual Studio 2022 and CMake. The code that is shared with GW2 HelperBox++ is in the submodule [common](https://github.com/franneck94/GW2_AddonCommon). The build also needs the private submodule `GW2_RE`, so it only works with access to it.

```
git submodule update --init --recursive
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

This writes `bin/release/GW2_TraderBox.dll` and copies it to `D:/GW2/addons`. Set `GW2_INSTALL_PATH` for another folder.

## Good to know

GW2 TraderBox is a fan project and not made or supported by ArenaNet. You use it at your own risk. It is licensed under the MIT License, see the LICENSE file.

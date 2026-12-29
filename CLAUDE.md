# GW2 TraderBox

An addon for Guild Wars 2: C++23, Dear ImGui 1.80, loaded by Nexus. Windows and Visual Studio 2022 only, there are no automated tests. It was split from `../GW2HelperBox`.

@.github/copilot-instructions.md

- `common` is the submodule `GW2_AddonCommon` with the code that GW2 HelperBox++ uses, too: Theme, Popup, Icons, Wiki, ItemPrices, Professions, KeyboardCapture, Shared, and `httpclient`. After a change there build both addons, and commit and push it in `common` before the addon.
- Changelog and readme are for players: one line per change in `CHANGELOG.md` under the version in `src/Version.h`. If a git tag with that version exists, ask for the next version.
- A new `.cpp` file has to be added to `CMakeLists.txt`.
- Build: `cmake --build build --config Release -- -m -v:minimal -nologo`. MSB3073 means that the game holds the DLL in `addons`, the one in `bin/release` is new. Never stop the game.
- Do not edit or read `src/ItemNames.h` and `src/ConversionData.h` as a whole, they are large. `scripts/scrape_tradeable_items.py` writes the first one, then `scripts/scrape_conversions.py` the second one from it.
- Nothing may block the render thread. Requests go through `HTTPClient`, slow work into its own thread that ends before the DLL is unloaded.
- Do not rename the keys in `src/Settings.cpp`, the import from GW2 HelperBox++ needs them.

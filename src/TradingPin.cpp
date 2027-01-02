#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <format>
#include <vector>

#include "imgui.h"

#include "Render.h"
#include "Settings.h"
#include "Shared.h"
#include "Theme.h"

namespace
{
    void render_orders(const char *kind, const std::vector<MyOrderEntry> &orders)
    {
        const auto max_listed = static_cast<std::size_t>((std::max)(Settings::PinMaxOrders, 0));
        for (std::size_t index = 0; index < orders.size() && index < max_listed; ++index)
        {
            const auto &order = orders[index];
            ImGui::Spacing();
            if (Settings::PinShowQuantity)
                ImGui::Text("%s: %dx %s", kind, order.quantity, order.item_name.c_str());
            else
                ImGui::Text("%s: %s", kind, order.item_name.c_str());
            ImGui::TextDisabled("Mine");
            ImGui::SameLine();
            Theme::CoinText(order.my_price);
            if (Settings::ShowPinCurrentPrice)
            {
                ImGui::SameLine(0.0f, Theme::Scaled(12.0f));
                ImGui::TextDisabled("Now");
                ImGui::SameLine();
                Theme::CoinText(order.curr_price);
            }
            if (Settings::PinShowDifference)
            {
                const auto difference = order.curr_price - order.my_price;
                ImGui::SameLine(0.0f, Theme::Scaled(12.0f));
                ImGui::TextDisabled(difference < 0 ? "Diff -" : "Diff +");
                ImGui::SameLine();
                Theme::CoinText(std::abs(difference));
            }
        }
        if (orders.size() > max_listed)
            ImGui::TextDisabled("and %zu more %s orders", orders.size() - max_listed, kind);
    }
}

/* A label next to the trading post window. */
void Render::render_trading_pin()
{
    const auto window = trading_post.Read();
    if (!window.has_value() || !pinned_orders.has_value())
        return;

    static const std::vector<MyOrderEntry> NONE;
    const auto &buys = Settings::PinShowBuys ? pinned_orders->buys : NONE;
    const auto &sells = Settings::PinShowSells ? pinned_orders->sells : NONE;
    const auto count = buys.size() + sells.size();
    if (count == 0 && Settings::PinHideUpToDate && !is_pin_unlocked)
        return;

    const auto display = ImGui::GetIO().DisplaySize;
    const auto x = window->right * display.x / window->screen_width + Theme::Scaled(Settings::PinOffsetX);
    const auto y = (window->screen_height - window->top) * display.y / window->screen_height + Theme::Scaled(Settings::PinOffsetY);

    ImGui::SetNextWindowPos(ImVec2(x, y));
    auto flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove |
                 ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing;
    if (!is_pin_unlocked)
        flags |= ImGuiWindowFlags_NoInputs;
    if (ImGui::Begin("##TradingPin", nullptr, flags))
    {
        if (is_pin_unlocked)
        {
            ImGui::TextDisabled("Drag to move");
            if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
                is_pin_dragged = true;
        }
        if (count > 0)
        {
            ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "%s", std::format("Orders outdated ({})", count).c_str());
            if (!Settings::PinCompact)
            {
                render_orders("Buy", buys);
                render_orders("Sell", sells);
            }
        }
        else
            ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "Orders up to date");
    }
    ImGui::End();

    if (!is_pin_dragged)
        return;

    if (is_pin_unlocked && ImGui::IsMouseDown(ImGuiMouseButton_Left))
    {
        const auto delta = ImGui::GetIO().MouseDelta;
        Settings::PinOffsetX += delta.x / Theme::Scaled(1.0f);
        Settings::PinOffsetY += delta.y / Theme::Scaled(1.0f);
    }
    else
    {
        is_pin_dragged = false;
        Settings::Save(Globals::SettingsPath);
    }
}

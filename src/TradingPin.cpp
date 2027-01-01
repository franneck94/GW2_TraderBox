#include <cstddef>
#include <format>
#include <vector>

#include "imgui.h"

#include "Render.h"
#include "Settings.h"
#include "Theme.h"

namespace
{
    constexpr std::size_t MAX_LISTED = 8; // of each kind

    void render_orders(const char *kind, const std::vector<MyOrderEntry> &orders)
    {
        for (std::size_t index = 0; index < orders.size() && index < MAX_LISTED; ++index)
        {
            const auto &order = orders[index];
            ImGui::Spacing();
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
        }
        if (orders.size() > MAX_LISTED)
            ImGui::TextDisabled("and %zu more %s orders", orders.size() - MAX_LISTED, kind);
    }
}

/* A label next to the trading post window. */
void Render::render_trading_pin()
{
    const auto window = trading_post.Read();
    if (!window.has_value() || !pinned_orders.has_value())
        return;

    const auto display = ImGui::GetIO().DisplaySize;
    const auto x = window->right * display.x / window->screen_width + Theme::Scaled(6.0f);
    const auto y = (window->screen_height - window->top) * display.y / window->screen_height + Theme::Scaled(60.0f);

    ImGui::SetNextWindowPos(ImVec2(x, y));
    const auto flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs |
                       ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing;
    if (ImGui::Begin("##TradingPin", nullptr, flags))
    {
        const auto count = pinned_orders->buys.size() + pinned_orders->sells.size();
        if (count > 0)
        {
            ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "%s", std::format("Orders outdated ({})", count).c_str());
            render_orders("Buy", pinned_orders->buys);
            render_orders("Sell", pinned_orders->sells);
        }
        else
            ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "Orders up to date");
    }
    ImGui::End();
}

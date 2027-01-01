#include <format>

#include "imgui.h"

#include "Render.h"
#include "Theme.h"

/* A label next to the trading post window, only in builds with the window lookup. */
void Render::render_trading_pin()
{
#ifdef HAS_TRADING_PIN
    const auto window = trading_post.Read();
    if (!window.has_value() || !outdated_order_count.has_value())
        return;

    const auto display = ImGui::GetIO().DisplaySize;
    const auto x = window->right * display.x / window->screen_width + Theme::Scaled(6.0f);
    const auto y = (window->screen_height - window->top) * display.y / window->screen_height + Theme::Scaled(60.0f);

    ImGui::SetNextWindowPos(ImVec2(x, y));
    const auto flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs |
                       ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing;
    if (ImGui::Begin("##TradingPin", nullptr, flags))
    {
        if (*outdated_order_count > 0)
            ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "%s", std::format("Orders outdated ({})", *outdated_order_count).c_str());
        else
            ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "Orders up to date");
    }
    ImGui::End();
#endif
}

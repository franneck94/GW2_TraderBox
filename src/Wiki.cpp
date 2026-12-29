#include <windows.h>
#include <shellapi.h>

#include <string>

#include "imgui.h"

#include "httpclient/httpclient.h"
#include "Theme.h"
#include "Wiki.h"

void Wiki::Open(const std::string &name)
{
    const auto url = "https://wiki.guildwars2.com/index.php?title=Special:Search&go=Go&search=" + HTTPClient::EncodeUrl(name);
    ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

void Wiki::Link(const char *text, const std::string &page)
{
    const auto start = ImGui::GetCursorScreenPos();
    const auto size = ImGui::CalcTextSize(text);
    if (ImGui::InvisibleButton(text, size))
        Open(page);
    const auto is_hovered = ImGui::IsItemHovered();
    const auto color = is_hovered ? ImGui::GetColorU32(Theme::AccentColor()) : ImGui::GetColorU32(ImGuiCol_Text);
    auto *draw_list = ImGui::GetWindowDrawList();
    draw_list->AddText(start, color, text);
    if (is_hovered)
    {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        draw_list->AddLine(ImVec2(start.x, start.y + size.y), ImVec2(start.x + size.x, start.y + size.y), color);
    }
}

void Wiki::Link(const char *text)
{
    Link(text, text);
}

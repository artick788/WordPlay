#include "Ui.hpp"
#include "Theme.hpp"

#include <algorithm>
#include <cctype>

namespace WordPlay::Ui {

    namespace {

        ImVec4 brighter(const ImVec4& color, const float amount) {
            return {std::min(color.x + amount, 1.0f), std::min(color.y + amount, 1.0f), std::min(color.z + amount, 1.0f), color.w};
        }

    }

    float scaled(const float pixels) {
        return pixels * ImGui::GetStyle().FontScaleDpi;
    }

    void centeredText(const std::string& text, const float fontSize, const ImVec4* color) {
        const float available = ImGui::GetContentRegionAvail().x;

        ImGui::PushFont(nullptr, fontSize);
        const ImVec2 size = ImGui::CalcTextSize(text.c_str(), nullptr, false, available * 0.9f);
        const float startX = ImGui::GetCursorPosX() + std::max(0.0f, (available - size.x) * 0.5f);
        ImGui::SetCursorPosX(startX);
        ImGui::PushTextWrapPos(startX + size.x + 1.0f);
        if (color != nullptr) {
            ImGui::PushStyleColor(ImGuiCol_Text, *color);
        }
        ImGui::TextUnformatted(text.c_str());
        if (color != nullptr) {
            ImGui::PopStyleColor();
        }
        ImGui::PopTextWrapPos();
        ImGui::PopFont();
    }

    void panelTitle(const char* title, const std::string& subtitle) {
        ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.35f);
        ImGui::TextUnformatted(title);
        ImGui::PopFont();
        if (!subtitle.empty()) {
            ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            Ui::alignRight(ImGui::CalcTextSize(subtitle.c_str()).x);
            ImGui::TextColored(Theme::Muted, "%s", subtitle.c_str());
        }
        ImGui::Spacing();
    }

    bool emptyState(const char* title, const char* message, const char* buttonLabel) {
        const float baseSize = ImGui::GetStyle().FontSizeBase;
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + ImGui::GetContentRegionAvail().y * 0.28f);
        centeredText(title, baseSize * 1.6f);
        ImGui::Spacing();
        centeredText(message, baseSize, &Theme::Muted);
        if (buttonLabel == nullptr) {
            return false;
        }
        ImGui::Spacing();
        ImGui::Spacing();
        const float width = buttonWidth(buttonLabel) + scaled(24.0f);
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, (ImGui::GetContentRegionAvail().x - width) * 0.5f));
        return ImGui::Button(buttonLabel, ImVec2(width, 0.0f));
    }

    bool coloredButton(const char* label, const ImVec4& color, const ImVec4& hovered, const ImVec2& size) {
        ImGui::PushStyleColor(ImGuiCol_Button, color);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hovered);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, brighter(hovered, 0.06f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
        const bool pressed = ImGui::Button(label, size);
        ImGui::PopStyleColor(4);
        return pressed;
    }

    float buttonWidth(const char* label) {
        return ImGui::CalcTextSize(label, nullptr, true).x + ImGui::GetStyle().FramePadding.x * 2.0f;
    }

    void alignRight(const float itemsWidth) {
        const float available = ImGui::GetContentRegionAvail().x;
        if (available > itemsWidth) {
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + available - itemsWidth);
        }
    }

    void helpMarker(const char* text) {
        ImGui::TextColored(Theme::Muted, "(?)");
        if (ImGui::BeginItemTooltip()) {
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
            ImGui::TextUnformatted(text);
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }
    }

    bool inputText(const char* label, std::string& text, const ImGuiInputTextFlags flags) {
        return ImGui::InputText(label, &text, flags);
    }

    bool inputTextWithHint(const char* label, const char* hint, std::string& text, const ImGuiInputTextFlags flags) {
        return ImGui::InputTextWithHint(label, hint, &text, flags);
    }

    bool containsIgnoreCase(const std::string& text, const std::string& needle) {
        const auto found = std::ranges::search(text, needle, [](const char a, const char b) {
            return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
        });
        return needle.empty() || !found.empty();
    }

    std::string accuracy(const int correct, const int missed) {
        const int total = correct + missed;
        if (total == 0) {
            return "-";
        }
        return std::to_string(100 * correct / total) + "%";
    }

    ImVec4 accuracyColor(const int correct, const int missed) {
        const int total = correct + missed;
        if (total == 0) {
            return Theme::Muted;
        }
        const int percentage = 100 * correct / total;
        if (percentage >= 80) {
            return Theme::Positive;
        }
        return percentage >= 50 ? Theme::Warning : Theme::Negative;
    }

}

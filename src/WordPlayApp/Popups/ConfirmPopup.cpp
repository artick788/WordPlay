#include "ConfirmPopup.hpp"
#include "../Theme.hpp"
#include "../Ui.hpp"

namespace WordPlay {

    ConfirmPopup::ConfirmPopup(App::AppData& appData):
    Popup(appData, "Are you sure?") {

    }

    void ConfirmPopup::open(std::string message, std::string confirmLabel, std::function<void()> onConfirm) {
        m_Message = std::move(message);
        m_ConfirmLabel = std::move(confirmLabel);
        m_OnConfirm = std::move(onConfirm);
        setOpen(true);
    }

    void ConfirmPopup::drawContent() {
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted(m_Message.c_str());
        ImGui::PopTextWrapPos();
        ImGui::TextColored(Theme::Muted, "This cannot be undone.");

        const ImGuiStyle& style = ImGui::GetStyle();
        const float buttonHeight = ImGui::GetFrameHeight();
        ImGui::SetCursorPosY(std::max(ImGui::GetCursorPosY(), ImGui::GetWindowHeight() - buttonHeight - style.WindowPadding.y));

        const float width = Ui::scaled(110.0f);
        Ui::alignRight(width * 2.0f + style.ItemSpacing.x);
        if (ImGui::Button("Cancel", ImVec2(width, 0.0f)) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            reset();
            setOpen(false);
            return;
        }
        ImGui::SameLine();
        if (Ui::coloredButton(m_ConfirmLabel.c_str(), Theme::Missed, Theme::MissedHovered, ImVec2(width, 0.0f))) {
            if (m_OnConfirm) {
                m_OnConfirm();
            }
            reset();
            setOpen(false);
        }
    }

    ImVec2 ConfirmPopup::getInitialSize(const ImVec2&) const {
        return {Ui::scaled(420.0f), Ui::scaled(150.0f)};
    }

    void ConfirmPopup::reset() {
        m_OnConfirm = nullptr;
    }

}

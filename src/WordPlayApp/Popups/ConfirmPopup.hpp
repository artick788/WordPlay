#pragma once

#include <VelyraAppFramework/Widgets/Popup.hpp>

#include <functional>
#include <string>

namespace WordPlay {

    /**
     * @brief Asks the user to confirm something that cannot be undone, like deleting a chapter
     */
    class ConfirmPopup: public App::Widgets::Popup {
    public:
        explicit ConfirmPopup(App::AppData& appData);

        ~ConfirmPopup() override = default;

        void open(std::string message, std::string confirmLabel, std::function<void()> onConfirm);

    protected:
        void drawContent() override;

        ImVec2 getInitialSize(const ImVec2& mainViewportSize) const override;

        void reset() override;

    private:
        std::string m_Message;
        std::string m_ConfirmLabel;
        std::function<void()> m_OnConfirm;
    };

}

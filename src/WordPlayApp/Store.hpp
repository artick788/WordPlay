#pragma once

#include <WordPlay/Session.hpp>
#include <VelyraCore/ImGui/ImGui.hpp>
#include <VelyraUtils/Clock/Clock.hpp>

#include <optional>
#include <string>

namespace WordPlay {

    /**
     * @brief Everything the panels share: the saved library, the running session and a bit of UI state
     */
    struct Store {
        Library library;
        Session session;

        std::optional<Size> editedChapter; // Shown in the Words panel

        std::string message; // Last result of an action, shown in the menu bar for a while
        ImVec4 messageColor;
        Duration messageAge{};

        void notify(std::string text, const ImVec4& color) {
            message = std::move(text);
            messageColor = color;
            messageAge = Duration{};
        }

        Chapter* getEditedChapter() {
            if (editedChapter.has_value() && *editedChapter < library.chapters.size()) {
                return &library.chapters[*editedChapter];
            }
            return nullptr;
        }
    };

}

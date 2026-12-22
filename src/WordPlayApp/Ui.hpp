#pragma once

#include <WordPlay/WordPlayInclude.hpp>
#include <VelyraCore/ImGui/ImGui.hpp>

#include <string>

/*
 * Small widgets shared by the panels, so every panel looks the same
 */

namespace WordPlay::Ui {

    /**
     * @brief Scales a size designed for 100% DPI, fonts scale automatically but fixed sizes do not
     */
    float scaled(float pixels);

    /**
     * @brief Wrapped text, horizontally centered in the current content region
     */
    void centeredText(const std::string& text, float fontSize, const ImVec4* color = nullptr);

    /**
     * @brief Large title of a panel with a muted subtitle next to it
     */
    void panelTitle(const char* title, const std::string& subtitle = {});

    /**
     * @brief Centered message for panels without data, with an optional call to action
     * @return true if the button was clicked
     */
    bool emptyState(const char* title, const char* message, const char* buttonLabel = nullptr);

    /**
     * @brief Button with its own colors, the hovered and active colors are derived from them when not given
     */
    bool coloredButton(const char* label, const ImVec4& color, const ImVec4& hovered, const ImVec2& size = ImVec2(0, 0));

    /**
     * @return The width of a button with this label
     */
    float buttonWidth(const char* label);

    /**
     * @brief Moves the cursor so the following items, with the given total width, end at the right edge
     */
    void alignRight(float itemsWidth);

    void helpMarker(const char* text);

    /**
     * @brief Text input on a std::string (imgui_stdlib)
     */
    bool inputText(const char* label, std::string& text, ImGuiInputTextFlags flags = 0);

    bool inputTextWithHint(const char* label, const char* hint, std::string& text, ImGuiInputTextFlags flags = 0);

    /**
     * @return true if the text contains the needle, ignoring the case of ASCII letters. An empty needle is always found.
     */
    bool containsIgnoreCase(const std::string& text, const std::string& needle);

    /**
     * @return The accuracy as text, e.g. "75%", or "-" if the word was never practiced
     */
    std::string accuracy(int correct, int missed);

    /**
     * @return Green for a good accuracy, amber in between and red for a bad one
     */
    ImVec4 accuracyColor(int correct, int missed);

}

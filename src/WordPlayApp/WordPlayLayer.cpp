#include "WordPlayLayer.hpp"

#include "Theme.hpp"
#include "Ui.hpp"
#include "WordPlayLayout.hpp"
#include "Popups/ConfirmPopup.hpp"
#include "Popups/StatsPopup.hpp"

#include <VelyraAppFramework/AppData.hpp>
#include <VelyraCore/Window/Window.hpp>

namespace WordPlay {

    namespace {

        constexpr Duration MESSAGE_DURATION = 12s;

    }

    WordPlayLayer::WordPlayLayer(App::AppData& appData):
    Layer(appData),
    m_Persistence(appData.getSettings(), m_Store),
    m_ConfirmPopup(createSP<ConfirmPopup>(appData)),
    m_StatsPopup(createSP<StatsPopup>(appData, m_Store)),
    m_Layout(createSP<WordPlayLayout>(appData, m_Store, *m_ConfirmPopup)) {

    }

    WordPlayLayer::~WordPlayLayer() = default;

    void WordPlayLayer::onAttach() {
        Theme::Dusk::apply(m_AppData.getContext());
        m_Persistence.load();
        loadProgramArgs();

        m_AppData.addPopup(m_ConfirmPopup);
        m_AppData.addPopup(m_StatsPopup);
        m_AppData.registerLayout(m_Layout);
        m_AppData.setActiveLayout(m_Layout->getID());
    }

    void WordPlayLayer::onDetach() {
        // The settings are saved by the framework when the application closes
        m_Persistence.commit();
        m_AppData.unregisterLayout(m_Layout->getID());
    }

    void WordPlayLayer::onUpdate(const Duration deltaTime) {
        m_Persistence.onUpdate(deltaTime);
        m_Store.messageAge += deltaTime;
        if (m_Store.messageAge > MESSAGE_DURATION) {
            m_Store.message.clear();
        }
    }

    void WordPlayLayer::loadProgramArgs() {
        const App::ProgramArgs& args = m_AppData.getProgramArgs();
        if (args.size() < 2) {
            return; // args[0] is the executable
        }
        // Word files or folders on the command line are imported, and only they are practiced
        std::vector<fs::path> paths;
        for (Size i = 1; i < args.size(); ++i) {
            paths.emplace_back(std::string(args[i]));
        }
        m_Layout->importPaths(paths, true);
    }

    void WordPlayLayer::mainMenuBar() {
        handleShortcuts();
        if (!ImGui::BeginMainMenuBar()) {
            return;
        }
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("New chapter", "Ctrl+N")) {
                m_Layout->newChapter();
            }
            if (ImGui::MenuItem("Import word files...", "Ctrl+O")) {
                m_Layout->importFilesDialog();
            }
            if (ImGui::MenuItem("Import folder...")) {
                m_Layout->importFolderDialog();
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Save", "Ctrl+S", false, !m_Persistence.isReadOnly())) {
                m_Persistence.save();
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Quit", "Ctrl+Q")) {
                m_AppData.getWindow().close();
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Practice")) {
            if (ImGui::MenuItem("Start session", "Ctrl+Enter", false, countCards(m_Store.library) > 0)) {
                m_Layout->startSession();
            }
            if (ImGui::MenuItem("Statistics...", "Ctrl+T")) {
                m_StatsPopup->setOpen(true);
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("View")) {
            if (ImGui::MenuItem("Reset panel sizes")) {
                m_Layout->resetResizes();
            }
            ImGui::EndMenu();
        }
        drawStatus();
        ImGui::EndMainMenuBar();
    }

    void WordPlayLayer::handleShortcuts() {
        constexpr ImGuiInputFlags flags = ImGuiInputFlags_RouteGlobal;
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_N, flags)) {
            m_Layout->newChapter();
        }
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_O, flags)) {
            m_Layout->importFilesDialog();
        }
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S, flags) && !m_Persistence.isReadOnly()) {
            m_Persistence.save();
        }
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Q, flags)) {
            m_AppData.getWindow().close();
        }
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Enter, flags)) {
            m_Layout->startSession();
        }
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_T, flags)) {
            m_StatsPopup->setOpen(true);
        }
    }

    void WordPlayLayer::drawStatus() const {
        std::string saveState;
        if (m_Persistence.isReadOnly()) {
            saveState = "Not saving";
        }
        else if (m_Persistence.hasUnsavedChanges()) {
            saveState = m_Persistence.isGitSyncActive() ? "Unsaved (Ctrl+S)" : "Saving...";
        }
        else {
            saveState = "Saved";
        }

        // The save state stays at the right edge, the last message fills the space up to it and is cut off when it is
        // too long, the full text is in its tooltip
        const ImGuiStyle& style = ImGui::GetStyle();
        const float saveWidth = ImGui::CalcTextSize(saveState.c_str()).x + style.ItemSpacing.x;
        const float available = ImGui::GetContentRegionAvail().x;
        if (!m_Store.message.empty()) {
            const float messageWidth = available - saveWidth - style.ItemSpacing.x * 3.0f;
            std::string text = m_Store.message;
            const bool cut = ImGui::CalcTextSize(text.c_str()).x > messageWidth;
            while (cut && !text.empty() && ImGui::CalcTextSize((text + "...").c_str()).x > messageWidth) {
                text.pop_back();
                while (!text.empty() && (static_cast<unsigned char>(text.back()) & 0xC0) == 0x80) {
                    text.pop_back(); // Never cut an accented letter in half
                }
            }
            if (cut && text.size() > 3) {
                text += "...";
            }
            if (!cut || text.size() > 3) {
                Ui::alignRight(ImGui::CalcTextSize(text.c_str()).x + saveWidth + style.ItemSpacing.x * 2.0f);
                ImGui::TextColored(m_Store.messageColor, "%s", text.c_str());
                if (cut) {
                    ImGui::SetItemTooltip("%s", m_Store.message.c_str());
                }
            }
        }
        ImGui::SameLine();
        Ui::alignRight(saveWidth);
        ImGui::TextColored(m_Persistence.isReadOnly() ? Theme::Negative : Theme::Muted, "%s", saveState.c_str());
    }

}

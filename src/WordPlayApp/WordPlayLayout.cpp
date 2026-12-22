#include "WordPlayLayout.hpp"

#include "Theme.hpp"
#include "Ui.hpp"
#include "Popups/ConfirmPopup.hpp"

#include <VelyraAppFramework/AppData.hpp>
#include <VelyraCore/Window/Window.hpp>

#include <algorithm>
#include <cfloat>
#include <cstdio>

namespace WordPlay {

    namespace {

        constexpr auto PRACTICE_PANEL = "Practice###Practice";
        constexpr auto WORDS_PANEL_ID = "###Words";

        float actionButtonHeight() {
            return Ui::scaled(44.0f);
        }

        bool centeredButton(const char* label, const float width, const bool enabled = true, const bool primary = false) {
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, (ImGui::GetContentRegionAvail().x - width) * 0.5f));
            ImGui::BeginDisabled(!enabled);
            const ImVec2 size(width, actionButtonHeight() * 0.8f);
            const bool pressed = primary
                ? Ui::coloredButton(label, Theme::KnewIt, Theme::KnewItHovered, size)
                : ImGui::Button(label, size);
            ImGui::EndDisabled();
            return pressed;
        }

        std::string plural(const Size count, const char* singular, const char* pluralForm) {
            return std::to_string(count) + " " + (count == 1 ? singular : pluralForm);
        }

    }

    WordPlayLayout::WordPlayLayout(App::AppData& appData, Store& store, ConfirmPopup& confirmPopup):
    m_AppData(appData),
    m_Store(store),
    m_ConfirmPopup(confirmPopup) {

    }

    SP<App::Node> WordPlayLayout::getLayout() {
        using namespace Velyra::App;

        const Chapter* edited = m_Store.getEditedChapter();
        const std::string wordsTitle = (edited != nullptr ? "Words: " + edited->name : std::string("Words")) + WORDS_PANEL_ID;

        return createLayout(
            horizontalSplit(
                verticalSplit({.name = "Sidebar", .sizeRatio = 0.31f},
                    createPanel({
                        .name = "Chapters",
                        .drawFunction = bindDraw(this, &WordPlayLayout::drawChapters),
                        .sizeRatio = 0.6f
                    }),
                    createPanel({
                        .name = "Game setup",
                        .drawFunction = bindDraw(this, &WordPlayLayout::drawGameSetup),
                        .sizeRatio = 0.4f
                    })
                ),
                tabGroup({.name = "Main", .sizeRatio = 0.69f},
                    createPanel({
                        .name = PRACTICE_PANEL,
                        .drawFunction = bindDraw(this, &WordPlayLayout::drawPractice)
                    }),
                    createPanel({
                        .name = wordsTitle,
                        .drawFunction = bindDraw(this, &WordPlayLayout::drawWords)
                    })
                )
            )
        );
    }

    // -----------------------------------------------------------------------------------------------------------------
    // Actions

    void WordPlayLayout::newChapter() {
        const Size index = m_Store.library.addChapter("New chapter");
        openChapter(index);
        m_FocusChapterName = true;
        m_Store.notify("Created " + m_Store.library.chapters[index].name + ", give it a name and add words", Theme::Accent);
    }

    void WordPlayLayout::importFilesDialog() {
        Core::OpenFileDesc desc;
        desc.title = "Import word files as chapters";
        desc.filterPatterns = {"*.txt"};
        desc.filterDescription = "Word files (*.txt)";
        desc.allowMultipleSelects = true;
        const std::vector<fs::path> files = m_AppData.getWindow().openFileDialog(desc);
        if (!files.empty()) {
            importPaths(files, false);
        }
    }

    void WordPlayLayout::importFolderDialog() {
        Core::OpenFolderDesc desc;
        desc.title = "Import every .txt file in a folder as a chapter";
        if (const std::optional<fs::path> folder = m_AppData.getWindow().openFolderDialog(desc)) {
            importPaths({*folder}, false);
        }
    }

    void WordPlayLayout::importPaths(const std::vector<fs::path>& paths, const bool selectOnlyImported) {
        std::vector<fs::path> files;
        for (const fs::path& path: paths) {
            std::error_code ec;
            if (fs::is_directory(path, ec)) {
                const std::vector<fs::path> found = findWordFiles(path);
                files.insert(files.end(), found.begin(), found.end());
            }
            else {
                files.push_back(path);
            }
        }
        std::ranges::stable_sort(files, [](const fs::path& a, const fs::path& b) {
            return naturalLess(a.filename().string(), b.filename().string());
        });

        Library& library = m_Store.library;
        if (selectOnlyImported) {
            library.setAllSelected(false);
        }
        Size created = 0;
        Size added = 0;
        Size skipped = 0;
        std::vector<std::string> unreadable;
        std::optional<Size> last;
        for (const fs::path& path: files) {
            const std::optional<WordFile> file = loadWordFile(path);
            if (!file.has_value()) {
                unreadable.push_back(path.filename().string());
                continue;
            }
            const ImportResult result = library.importWords(*file);
            library.chapters[result.chapter].selected = true;
            created += result.created ? 1 : 0;
            added += result.added;
            skipped += result.skippedLines;
            last = result.chapter;
        }

        if (files.empty()) {
            m_Store.notify("No .txt files found", Theme::Warning);
            return;
        }
        std::string text = "Imported " + plural(added, "word", "words");
        if (created > 0) {
            text += " in " + plural(created, "new chapter", "new chapters");
        }
        if (skipped > 0) {
            text += ", skipped " + plural(skipped, "line", "lines") + " that are not \"spanish = english\"";
        }
        if (!unreadable.empty()) {
            text += ", could not read " + unreadable.front() + (unreadable.size() > 1 ? " and others" : "");
        }
        m_Store.notify(text, unreadable.empty() && skipped == 0 ? Theme::Positive : Theme::Warning);
        if (last.has_value() && files.size() == 1) {
            openChapter(*last);
        }
    }

    void WordPlayLayout::openChapter(const Size index) {
        if (index >= m_Store.library.chapters.size()) {
            return;
        }
        if (m_Store.editedChapter != index) {
            m_CellEdit = {};
            m_WordFilter.clear();
            m_FormMessage.clear();
        }
        m_Store.editedChapter = index;
        focusPanel(WORDS_PANEL_ID);
    }

    void WordPlayLayout::startSession() {
        if (m_Store.session.start(m_Store.library)) {
            focusPanel(PRACTICE_PANEL);
        }
    }

    // -----------------------------------------------------------------------------------------------------------------
    // Chapters

    void WordPlayLayout::drawChapters() {
        Library& library = m_Store.library;
        Ui::panelTitle("Chapters", library.chapters.empty() ? std::string() : plural(library.wordCount(), "word", "words"));

        const ImGuiStyle& style = ImGui::GetStyle();
        const float half = (ImGui::GetContentRegionAvail().x - style.ItemSpacing.x) * 0.5f;
        if (ImGui::Button("+ New", ImVec2(half, 0.0f))) {
            newChapter();
        }
        ImGui::SetItemTooltip("Create an empty chapter and type the words yourself (Ctrl+N)");
        ImGui::SameLine();
        if (ImGui::Button("Import...", ImVec2(half, 0.0f))) {
            ImGui::OpenPopup("##ImportMenu");
        }
        ImGui::SetItemTooltip("Import word files, every file becomes a chapter.\n"
                              "Lines look like \"hola = hello\", lines starting with # are ignored.");
        if (ImGui::BeginPopup("##ImportMenu")) {
            if (ImGui::MenuItem("Word files...", "Ctrl+O")) {
                importFilesDialog();
            }
            if (ImGui::MenuItem("Every file in a folder...")) {
                importFolderDialog();
            }
            ImGui::EndPopup();
        }
        ImGui::Spacing();

        if (library.chapters.empty()) {
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextColored(Theme::Muted, "No chapters yet. Import a word file, or create a chapter and add the words yourself.");
            ImGui::PopTextWrapPos();
            return;
        }

        const float footerHeight = ImGui::GetFrameHeightWithSpacing();
        std::optional<Size> clicked;
        if (ImGui::BeginChild("##ChapterList", ImVec2(0.0f, -footerHeight), ImGuiChildFlags_Borders)) {
            for (Size i = 0; i < library.chapters.size(); ++i) {
                Chapter& chapter = library.chapters[i];
                ImGui::PushID(static_cast<int>(i));

                ImGui::Checkbox("##Practice", &chapter.selected);
                ImGui::SetItemTooltip("Practice this chapter");
                ImGui::SameLine();

                const std::string count = std::to_string(chapter.words.size());
                const float countWidth = ImGui::CalcTextSize(count.c_str()).x;
                const float nameWidth = std::max(1.0f, ImGui::GetContentRegionAvail().x - countWidth - style.ItemSpacing.x);
                const bool edited = m_Store.editedChapter == i;
                if (edited) {
                    ImGui::PushStyleColor(ImGuiCol_Header, Theme::Selected);
                }
                if (ImGui::Selectable(chapter.name.c_str(), edited, ImGuiSelectableFlags_None, ImVec2(nameWidth, 0.0f))) {
                    clicked = i;
                }
                if (edited) {
                    ImGui::PopStyleColor();
                }
                ImGui::SetItemTooltip("Click to see and edit the words, right click for more");
                drawChapterContextMenu(i);
                ImGui::SameLine();
                ImGui::TextColored(Theme::Muted, "%s", count.c_str());

                ImGui::PopID();
            }
        }
        ImGui::EndChild();
        if (clicked.has_value()) {
            openChapter(*clicked);
        }

        ImGui::TextColored(Theme::Muted, "Practice");
        ImGui::SameLine();
        if (ImGui::SmallButton("all")) {
            library.setAllSelected(true);
        }
        ImGui::SetItemTooltip("Tick every chapter");
        ImGui::SameLine();
        if (ImGui::SmallButton("none")) {
            library.setAllSelected(false);
        }
        ImGui::SetItemTooltip("Untick every chapter");
    }

    void WordPlayLayout::drawChapterContextMenu(const Size index) {
        if (!ImGui::BeginPopupContextItem("##ChapterMenu")) {
            return;
        }
        const Size count = m_Store.library.chapters.size();
        if (ImGui::MenuItem("Edit words")) {
            openChapter(index);
        }
        if (ImGui::MenuItem("Add words from file...")) {
            addWordsFromFileDialog(index);
        }
        if (ImGui::MenuItem("Export to file...")) {
            exportChapterDialog(index);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Move up", nullptr, false, index > 0)) {
            moveChapter(index, -1);
        }
        if (ImGui::MenuItem("Move down", nullptr, false, index + 1 < count)) {
            moveChapter(index, 1);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Delete...")) {
            confirmDeleteChapter(index);
        }
        ImGui::EndPopup();
    }

    void WordPlayLayout::moveChapter(const Size index, const int offset) {
        const Size target = m_Store.library.moveChapter(index, offset);
        if (m_Store.editedChapter == index) {
            m_Store.editedChapter = target;
        }
        else if (m_Store.editedChapter == target) {
            m_Store.editedChapter = index;
        }
        m_ChapterNameOf.reset();
    }

    void WordPlayLayout::confirmDeleteChapter(const Size index) {
        if (index >= m_Store.library.chapters.size()) {
            return;
        }
        const Chapter& chapter = m_Store.library.chapters[index];
        const std::string message = "Delete the chapter \"" + chapter.name + "\" with its " +
                                    plural(chapter.words.size(), "word", "words") + "? The statistics of the words are kept.";
        const std::string name = chapter.name;
        m_ConfirmPopup.open(message, "Delete", [this, name] {
            // Found by name, the chapters may have changed while the popup was open
            const std::optional<Size> current = m_Store.library.findChapter(name);
            if (!current.has_value()) {
                return;
            }
            m_Store.library.removeChapter(*current);
            if (m_Store.editedChapter == current) {
                m_Store.editedChapter.reset();
            }
            else if (m_Store.editedChapter.has_value() && *m_Store.editedChapter > *current) {
                --*m_Store.editedChapter;
            }
            m_ChapterNameOf.reset();
            m_CellEdit = {};
            m_Store.notify("Deleted " + name, Theme::Muted);
        });
    }

    void WordPlayLayout::addWordsFromFileDialog(const Size chapter) {
        if (chapter >= m_Store.library.chapters.size()) {
            return;
        }
        Core::OpenFileDesc desc;
        desc.title = "Add the words of files to " + m_Store.library.chapters[chapter].name;
        desc.filterPatterns = {"*.txt"};
        desc.filterDescription = "Word files (*.txt)";
        desc.allowMultipleSelects = true;
        const std::vector<fs::path> files = m_AppData.getWindow().openFileDialog(desc);
        if (files.empty()) {
            return;
        }
        Size added = 0;
        Size duplicates = 0;
        Size skipped = 0;
        for (const fs::path& path: files) {
            if (const std::optional<WordFile> file = loadWordFile(path)) {
                const ImportResult result = m_Store.library.importWords(*file, chapter);
                added += result.added;
                duplicates += result.duplicates;
                skipped += result.skippedLines;
            }
            else {
                ++skipped;
            }
        }
        std::string text = "Added " + plural(added, "word", "words") + " to " + m_Store.library.chapters[chapter].name;
        if (duplicates > 0) {
            text += ", " + std::to_string(duplicates) + " were already in it";
        }
        if (skipped > 0) {
            text += ", skipped " + plural(skipped, "line", "lines");
        }
        m_Store.notify(text, skipped == 0 ? Theme::Positive : Theme::Warning);
        openChapter(chapter);
    }

    void WordPlayLayout::exportChapterDialog(const Size chapter) {
        if (chapter >= m_Store.library.chapters.size()) {
            return;
        }
        const Chapter& source = m_Store.library.chapters[chapter];
        Core::SaveFileDesc desc;
        desc.title = "Export " + source.name;
        desc.defaultPath = source.name + ".txt";
        desc.filterPatterns = {"*.txt"};
        desc.filterDescription = "Word files (*.txt)";
        std::optional<fs::path> path = m_AppData.getWindow().saveFileDialog(desc);
        if (!path.has_value()) {
            return;
        }
        if (!path->has_extension()) {
            path->replace_extension(".txt");
        }
        if (saveWordFile(*path, source.words)) {
            m_Store.notify("Exported " + plural(source.words.size(), "word", "words") + " to " + path->string(), Theme::Positive);
        }
        else {
            m_Store.notify("Could not write " + path->string(), Theme::Negative);
        }
    }

    // -----------------------------------------------------------------------------------------------------------------
    // Game setup

    void WordPlayLayout::drawGameSetup() {
        GameConfig& config = m_Store.library.config;

        ImGui::SeparatorText("Direction");
        ImGui::RadioButton("Spanish > English", &config.mode, static_cast<int>(GameMode::SpanishToEnglish));
        ImGui::RadioButton("English > Spanish", &config.mode, static_cast<int>(GameMode::EnglishToSpanish));
        ImGui::RadioButton("Both directions", &config.mode, static_cast<int>(GameMode::Mixed));

        ImGui::SeparatorText("Options");
        ImGui::Checkbox("Shuffle", &config.shuffle);
        ImGui::Checkbox("Hard words only", &config.hardOnly);
        ImGui::SetItemTooltip("Only words you missed at least as often as you got right");

        const Size cards = countCards(m_Store.library);
        if (cards > 0) {
            ImGui::SeparatorText("Length");
            int length = static_cast<int>(sessionLength(config, cards));
            ImGui::SetNextItemWidth(-FLT_MIN);
            if (ImGui::SliderInt("##Length", &length, 1, static_cast<int>(cards), "%d cards")) {
                config.maxCards = length >= static_cast<int>(cards) ? 0 : length;
            }
            ImGui::SetItemTooltip("Number of cards in a session. Ctrl+click to type a number.");
        }

        ImGui::Spacing();
        const Size selected = m_Store.library.selectedCount();
        if (selected == 0) {
            ImGui::TextColored(Theme::Warning, "Tick the chapters you want to practice");
        }
        else {
            ImGui::TextColored(Theme::Muted, "%s from %s", plural(cards, "card", "cards").c_str(),
                               plural(selected, "chapter", "chapters").c_str());
        }

        ImGui::BeginDisabled(cards == 0);
        const char* label = m_Store.session.active ? "Restart session" : "Start session";
        if (Ui::coloredButton(label, Theme::KnewIt, Theme::KnewItHovered, ImVec2(-FLT_MIN, actionButtonHeight() * 0.8f))) {
            startSession();
        }
        ImGui::EndDisabled();
    }

    // -----------------------------------------------------------------------------------------------------------------
    // Practice

    void WordPlayLayout::drawPractice() {
        handlePracticeShortcuts();

        const Session& session = m_Store.session;
        if (!session.active) {
            drawIdle();
        }
        else if (session.finished()) {
            drawSummary();
        }
        else {
            drawCard();
        }
    }

    void WordPlayLayout::handlePracticeShortcuts() {
        Session& session = m_Store.session;
        if (!session.active || session.finished() || ImGui::GetIO().WantTextInput) {
            return;
        }
        if (!session.revealed) {
            if (ImGui::IsKeyPressed(ImGuiKey_Space, false)) {
                session.reveal();
            }
        }
        else if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, false)) {
            session.answer(m_Store.library, true);
        }
        else if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, false)) {
            session.answer(m_Store.library, false);
        }
    }

    void WordPlayLayout::drawIdle() {
        if (m_Store.library.wordCount() == 0) {
            if (Ui::emptyState("No words yet", "Import a word file as a chapter, or create a chapter and type the words yourself.", "New chapter")) {
                newChapter();
            }
            return;
        }
        const bool canStart = countCards(m_Store.library) > 0;
        const char* message = canStart
            ? "Tick the chapters to practice on the left, pick a direction and start. Say the translation out loud, reveal it and be honest!"
            : "Tick the chapters you want to practice on the left.";
        if (Ui::emptyState("Ready to practice?", message, canStart ? "Start session" : nullptr)) {
            startSession();
        }
    }

    void WordPlayLayout::drawCard() {
        Session& session = m_Store.session;
        const Card& card = session.current();
        const ImGuiStyle& style = ImGui::GetStyle();
        const float baseSize = style.FontSizeBase;

        // Progress
        char overlay[96];
        std::snprintf(overlay, sizeof(overlay), "%zu / %zu known   %zu missed", session.correct, session.initialSize, session.missed);
        const float progress = session.initialSize > 0
            ? static_cast<float>(session.correct) / static_cast<float>(session.initialSize) : 0.0f;
        const float endWidth = Ui::buttonWidth("End session");
        ImGui::PushStyleColor(ImGuiCol_PlotHistogram, Theme::Positive);
        ImGui::ProgressBar(progress, ImVec2(ImGui::GetContentRegionAvail().x - endWidth - style.ItemSpacing.x, 0.0f), overlay);
        ImGui::PopStyleColor();
        ImGui::SameLine();
        if (ImGui::Button("End session")) {
            session.end();
            return;
        }
        ImGui::Spacing();

        // The card
        const float cardHeight = std::max(Ui::scaled(120.0f), ImGui::GetContentRegionAvail().y - actionButtonHeight() - style.ItemSpacing.y * 2.0f);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CardBg);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Ui::scaled(10.0f));
        if (ImGui::BeginChild("##Card", ImVec2(0.0f, cardHeight), ImGuiChildFlags_Borders)) {
            ImGui::SetCursorPosY(ImGui::GetWindowHeight() * 0.18f);
            const char* directionLabel = card.direction == Direction::SpanishToEnglish ? "SPANISH  ->  ENGLISH" : "ENGLISH  ->  SPANISH";
            Ui::centeredText(directionLabel, baseSize * 1.05f, &Theme::Muted);
            ImGui::Dummy(ImVec2(0.0f, Ui::scaled(baseSize * 1.2f)));

            Ui::centeredText(card.prompt, baseSize * 3.0f);
            ImGui::Dummy(ImVec2(0.0f, Ui::scaled(baseSize * 1.8f)));

            if (session.revealed) {
                Ui::centeredText(card.answer, baseSize * 3.0f, &Theme::Accent);
            }
            else {
                Ui::centeredText("Say the translation, then reveal it", baseSize * 1.1f, &Theme::Muted);
            }

            const std::string remaining = plural(session.remaining(), "card", "cards") + " to go";
            ImGui::SetCursorPosY(ImGui::GetWindowHeight() - ImGui::GetTextLineHeight() - style.WindowPadding.y);
            Ui::centeredText(remaining, baseSize * 0.9f, &Theme::Muted);
        }
        ImGui::EndChild();
        ImGui::PopStyleVar();
        ImGui::PopStyleColor();
        ImGui::Spacing();

        // Answer buttons
        const float fullWidth = ImGui::GetContentRegionAvail().x;
        if (!session.revealed) {
            if (ImGui::Button("Reveal  (Space)", ImVec2(fullWidth, actionButtonHeight()))) {
                session.reveal();
            }
            return;
        }
        const float halfWidth = (fullWidth - style.ItemSpacing.x) * 0.5f;
        if (Ui::coloredButton("Missed it  (Left)", Theme::Missed, Theme::MissedHovered, ImVec2(halfWidth, actionButtonHeight()))) {
            session.answer(m_Store.library, false);
        }
        ImGui::SameLine();
        if (Ui::coloredButton("Got it  (Right)", Theme::KnewIt, Theme::KnewItHovered, ImVec2(halfWidth, actionButtonHeight()))) {
            session.answer(m_Store.library, true);
        }
    }

    void WordPlayLayout::drawSummary() {
        Session& session = m_Store.session;
        const float baseSize = ImGui::GetStyle().FontSizeBase;
        const Size answered = session.correct + session.missed;
        const Size accuracy = answered > 0 ? 100 * session.correct / answered : 0;

        ImGui::Dummy(ImVec2(0.0f, ImGui::GetContentRegionAvail().y * 0.05f));
        Ui::centeredText(session.ended ? "Session ended" : "Session complete", baseSize * 2.5f);
        ImGui::Dummy(ImVec2(0.0f, Ui::scaled(baseSize * 0.5f)));

        const ImVec4 accuracyColor = Ui::accuracyColor(static_cast<int>(session.correct), static_cast<int>(session.missed));
        Ui::centeredText(std::to_string(accuracy) + "%", baseSize * 3.5f, &accuracyColor);
        char line[96];
        std::snprintf(line, sizeof(line), "%zu correct, %zu missed", session.correct, session.missed);
        Ui::centeredText(line, baseSize * 1.2f, &Theme::Muted);
        ImGui::Dummy(ImVec2(0.0f, Ui::scaled(baseSize * 1.2f)));

        const float buttonWidth = Ui::scaled(280.0f);
        if (centeredButton("Restart", buttonWidth, true, true)) {
            startSession();
            return;
        }
        const std::string missedLabel = "Practice missed words (" + std::to_string(session.missedCards.size()) + ")";
        if (centeredButton(missedLabel.c_str(), buttonWidth, !session.missedCards.empty())) {
            session.practiceMissed(m_Store.library);
            return;
        }
        if (centeredButton("Back to setup", buttonWidth)) {
            session.close();
            return;
        }

        if (!session.missedCards.empty()) {
            ImGui::Spacing();
            ImGui::SeparatorText("Missed words");
            if (ImGui::BeginChild("##MissedWords")) {
                for (const Card& card: session.missedCards) {
                    ImGui::BulletText("%s", card.describe().c_str());
                }
            }
            ImGui::EndChild();
        }
    }

    // -----------------------------------------------------------------------------------------------------------------
    // Words

    void WordPlayLayout::drawWords() {
        if (m_Store.getEditedChapter() == nullptr) {
            m_Store.editedChapter.reset();
            const bool hasChapters = !m_Store.library.chapters.empty();
            const char* message = hasChapters
                ? "Click a chapter on the left to see its words, or create a new one."
                : "Create a chapter and type its words, or import a word file on the left.";
            if (Ui::emptyState("No chapter selected", message, "New chapter")) {
                newChapter();
            }
            return;
        }
        const Size chapter = *m_Store.editedChapter;
        ImGui::PushID(static_cast<int>(chapter));
        drawChapterHeader(chapter);
        drawAddWordForm(chapter);
        drawWordTable(chapter);
        ImGui::PopID();
    }

    void WordPlayLayout::drawChapterHeader(const Size chapter) {
        Chapter& current = m_Store.library.chapters[chapter];
        if (m_ChapterNameOf != chapter) {
            m_ChapterName = current.name;
            m_ChapterNameOf = chapter;
        }

        // Name on the first line, the actions right aligned below it, wrapping to their own line when narrow
        const ImGuiStyle& style = ImGui::GetStyle();
        ImGui::PushFont(nullptr, style.FontSizeBase * 1.35f);
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (m_FocusChapterName) {
            ImGui::SetKeyboardFocusHere();
            m_FocusChapterName = false;
        }
        Ui::inputTextWithHint("##ChapterName", "Chapter name", m_ChapterName, ImGuiInputTextFlags_AutoSelectAll);
        ImGui::PopFont();
        if (ImGui::IsItemDeactivated()) {
            if (m_ChapterName != current.name && !m_Store.library.renameChapter(chapter, m_ChapterName)) {
                m_Store.notify(trim(m_ChapterName).empty() ? "A chapter needs a name" : "There already is a chapter called " + trim(m_ChapterName), Theme::Warning);
            }
            m_ChapterName = current.name;
        }
        else if (!ImGui::IsItemActive() && m_ChapterName != current.name) {
            m_ChapterName = current.name; // Renamed elsewhere
        }
        ImGui::SetItemTooltip("Click to rename");

        ImGui::Checkbox("Practice", &current.selected);
        ImGui::SetItemTooltip("Practice this chapter in the next session");
        ImGui::SameLine();
        ImGui::TextColored(Theme::Muted, "%s", plural(current.words.size(), "word", "words").c_str());

        const float actionsWidth = Ui::buttonWidth("Add from file...") + Ui::buttonWidth("Export...") + Ui::buttonWidth("Delete") +
                                   style.ItemSpacing.x * 2.0f;
        ImGui::SameLine();
        if (ImGui::GetContentRegionAvail().x < actionsWidth + style.ItemSpacing.x) {
            ImGui::NewLine();
        }
        Ui::alignRight(actionsWidth);
        if (ImGui::Button("Add from file...")) {
            addWordsFromFileDialog(chapter);
        }
        ImGui::SetItemTooltip("Add the words of a word file to this chapter, words it already has are skipped");
        ImGui::SameLine();
        if (ImGui::Button("Export...")) {
            exportChapterDialog(chapter);
        }
        ImGui::SetItemTooltip("Save the words as a word file, to share them or keep a copy");
        ImGui::SameLine();
        if (Ui::coloredButton("Delete", Theme::Missed, Theme::MissedHovered)) {
            confirmDeleteChapter(chapter);
        }
        ImGui::SetItemTooltip("Delete this chapter");
        ImGui::Spacing();
    }

    void WordPlayLayout::drawAddWordForm(const Size chapter) {
        ImGui::SeparatorText("Add a word");
        const ImGuiStyle& style = ImGui::GetStyle();
        const float addWidth = Ui::scaled(90.0f);
        const float fieldWidth = (ImGui::GetContentRegionAvail().x - addWidth - style.ItemSpacing.x * 2.0f) * 0.5f;

        bool submit = false;
        ImGui::SetNextItemWidth(fieldWidth);
        if (m_FocusNewSpanish) {
            ImGui::SetKeyboardFocusHere();
            m_FocusNewSpanish = false;
        }
        submit |= Ui::inputTextWithHint("##NewSpanish", "Spanish, or \"hola = hello\"", m_NewSpanish, ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(fieldWidth);
        submit |= Ui::inputTextWithHint("##NewEnglish", "Translation", m_NewEnglish, ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        submit |= Ui::coloredButton("Add", Theme::KnewIt, Theme::KnewItHovered, ImVec2(addWidth, 0.0f));
        if (submit) {
            addWordFromForm(chapter);
        }

        if (!m_FormMessage.empty()) {
            ImGui::TextColored(m_FormMessageColor, "%s", m_FormMessage.c_str());
        }
        else {
            ImGui::TextColored(Theme::Muted, "Press Enter to add. Double-click a word below to change it.");
        }
        ImGui::Spacing();
    }

    void WordPlayLayout::addWordFromForm(const Size chapter) {
        WordEntry entry{m_NewSpanish, m_NewEnglish};
        // "hola = hello" in the first field, as in a word file
        if (trim(entry.english).empty()) {
            if (const std::optional<WordEntry> parsed = parseWordLine(entry.spanish)) {
                entry = *parsed;
            }
        }
        switch (m_Store.library.addWord(chapter, entry)) {
            case WordResult::Added:
                m_FormMessage = "Added " + trim(entry.spanish) + " = " + trim(entry.english);
                m_FormMessageColor = Theme::Positive;
                m_NewSpanish.clear();
                m_NewEnglish.clear();
                break;
            case WordResult::Duplicate:
                m_FormMessage = "This chapter already has " + trim(entry.spanish) + " = " + trim(entry.english);
                m_FormMessageColor = Theme::Warning;
                break;
            case WordResult::Invalid:
                m_FormMessage = "Fill in both the Spanish word and its translation";
                m_FormMessageColor = Theme::Warning;
                break;
        }
        m_FocusNewSpanish = true;
    }

    void WordPlayLayout::drawWordTable(const Size chapter) {
        Chapter& current = m_Store.library.chapters[chapter];
        if (current.words.empty()) {
            ImGui::TextColored(Theme::Muted, "No words in this chapter yet.");
            return;
        }

        const float filterWidth = Ui::scaled(220.0f);
        ImGui::SetNextItemWidth(filterWidth);
        Ui::inputTextWithHint("##WordFilter", "Search...", m_WordFilter);

        std::optional<Size> toRemove;
        constexpr ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY |
                                          ImGuiTableFlags_Resizable | ImGuiTableFlags_PadOuterX;
        if (ImGui::BeginTable("##Words", 4, flags)) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Spanish", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("English", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Known", ImGuiTableColumnFlags_WidthFixed, Ui::scaled(70.0f));
            ImGui::TableSetupColumn("##Remove", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFrameHeight());
            ImGui::TableHeadersRow();

            for (Size i = 0; i < current.words.size(); ++i) {
                const WordEntry& entry = current.words[i];
                if (!m_WordFilter.empty() && !Ui::containsIgnoreCase(entry.spanish, m_WordFilter) && !Ui::containsIgnoreCase(entry.english, m_WordFilter)
                    && m_CellEdit.word != i) {
                    continue;
                }
                ImGui::PushID(static_cast<int>(i));
                ImGui::TableNextRow();

                // A removal is done after the table, so the rows stay valid while they are drawn
                ImGui::TableSetColumnIndex(0);
                if (drawEditableCell(chapter, i, 0)) {
                    toRemove = i;
                }
                ImGui::TableSetColumnIndex(1);
                if (drawEditableCell(chapter, i, 1)) {
                    toRemove = i;
                }

                ImGui::TableSetColumnIndex(2);
                const WordStats* stats = m_Store.library.findStats(current.words[i].key());
                const int correct = stats != nullptr ? stats->correct : 0;
                const int missed = stats != nullptr ? stats->missed : 0;
                ImGui::TextColored(Ui::accuracyColor(correct, missed), "%s", Ui::accuracy(correct, missed).c_str());
                if (stats != nullptr) {
                    ImGui::SetItemTooltip("%d correct, %d missed", correct, missed);
                }

                ImGui::TableSetColumnIndex(3);
                ImGui::PushStyleColor(ImGuiCol_Button, Theme::Transparent);
                ImGui::PushStyleColor(ImGuiCol_Text, Theme::Muted);
                if (ImGui::SmallButton("x")) {
                    toRemove = i;
                }
                ImGui::PopStyleColor(2);
                ImGui::SetItemTooltip("Remove this word");

                ImGui::PopID();
            }
            ImGui::EndTable();
        }

        if (toRemove.has_value()) {
            m_Store.library.removeWord(chapter, *toRemove);
            m_CellEdit = {};
        }
    }

    bool WordPlayLayout::drawEditableCell(const Size chapter, const Size word, const int column) {
        bool removeRequested = false;
        const WordEntry& entry = m_Store.library.chapters[chapter].words[word];
        const std::string& value = column == 0 ? entry.spanish : entry.english;
        ImGui::PushID(column);

        if (m_CellEdit.word == word && m_CellEdit.column == column) {
            ImGui::SetNextItemWidth(-FLT_MIN);
            if (m_CellEdit.focus) {
                ImGui::SetKeyboardFocusHere();
                m_CellEdit.focus = false;
            }
            Ui::inputText("##Edit", m_CellEdit.buffer, ImGuiInputTextFlags_AutoSelectAll);
            if (ImGui::IsItemDeactivated()) {
                // Escape restores the original text, so only a real change is committed
                if (m_CellEdit.buffer != value) {
                    commitCellEdit(chapter);
                }
                m_CellEdit = {};
            }
        }
        else {
            ImGui::Selectable(value.c_str(), false, ImGuiSelectableFlags_AllowDoubleClick);
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                m_CellEdit = {word, column, value, true};
            }
            if (ImGui::BeginPopupContextItem("##WordMenu")) {
                if (ImGui::MenuItem("Edit")) {
                    m_CellEdit = {word, column, value, true};
                }
                if (ImGui::MenuItem("Remove")) {
                    removeRequested = true;
                }
                ImGui::EndPopup();
            }
        }
        ImGui::PopID();
        return removeRequested;
    }

    void WordPlayLayout::commitCellEdit(const Size chapter) {
        const Size word = *m_CellEdit.word;
        const std::vector<WordEntry>& words = m_Store.library.chapters[chapter].words;
        if (word >= words.size()) {
            return;
        }
        WordEntry entry = words[word];
        (m_CellEdit.column == 0 ? entry.spanish : entry.english) = m_CellEdit.buffer;
        switch (m_Store.library.updateWord(chapter, word, entry)) {
            case WordResult::Added:
                break;
            case WordResult::Duplicate:
                m_FormMessage = "Not changed, this chapter already has " + trim(entry.spanish) + " = " + trim(entry.english);
                m_FormMessageColor = Theme::Warning;
                break;
            case WordResult::Invalid:
                m_FormMessage = "Not changed, a word cannot be empty";
                m_FormMessageColor = Theme::Warning;
                break;
        }
    }

}

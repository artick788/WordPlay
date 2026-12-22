#pragma once

#include "Store.hpp"

#include <VelyraAppFramework/Layout.hpp>

#include <string>
#include <vector>

namespace WordPlay {

    class ConfirmPopup;

    /**
     * @brief The one layout of the app: the chapters and the game options on the left, the practice cards and the
     *        word editor as tabs on the right
     */
    class WordPlayLayout: public App::Layout {
    public:
        WordPlayLayout(App::AppData& appData, Store& store, ConfirmPopup& confirmPopup);

        ~WordPlayLayout() override = default;

        SP<App::Node> getLayout() override;

        // Actions, also used by the main menu

        void newChapter();

        void importFilesDialog();

        void importFolderDialog();

        /**
         * @brief Imports word files, and the .txt files in folders, as chapters
         * @param selectOnlyImported Only the imported chapters are practiced, as when files are given on the command line
         */
        void importPaths(const std::vector<fs::path>& paths, bool selectOnlyImported);

        void openChapter(Size index);

        void startSession();

    private:
        // Panels
        void drawChapters();

        void drawGameSetup();

        void drawPractice();

        void drawWords();

        // Chapters
        void drawChapterContextMenu(Size index);

        void moveChapter(Size index, int offset);

        void confirmDeleteChapter(Size index);

        void addWordsFromFileDialog(Size chapter);

        void exportChapterDialog(Size chapter);

        // Practice
        void handlePracticeShortcuts();

        void drawIdle();

        void drawCard();

        void drawSummary();

        // Words
        void drawChapterHeader(Size chapter);

        void drawAddWordForm(Size chapter);

        void addWordFromForm(Size chapter);

        void drawWordTable(Size chapter);

        /**
         * @return true if the user asked to remove the word
         */
        bool drawEditableCell(Size chapter, Size word, int column);

        void commitCellEdit(Size chapter);

    private:
        App::AppData& m_AppData;
        Store& m_Store;
        ConfirmPopup& m_ConfirmPopup;

        // Words panel
        std::string m_ChapterName;           // Edit buffer of the name of the edited chapter
        std::optional<Size> m_ChapterNameOf; // The chapter m_ChapterName belongs to
        bool m_FocusChapterName = false;

        std::string m_NewSpanish;
        std::string m_NewEnglish;
        bool m_FocusNewSpanish = false;
        std::string m_FormMessage;
        ImVec4 m_FormMessageColor;

        std::string m_WordFilter;

        struct CellEdit {
            std::optional<Size> word;
            int column = 0; // 0 = Spanish, 1 = English
            std::string buffer;
            bool focus = false;
        };
        CellEdit m_CellEdit;
    };

}

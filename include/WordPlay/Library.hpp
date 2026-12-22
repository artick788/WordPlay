#pragma once

#include <WordPlay/WordFile.hpp>

#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace WordPlay {

    /**
     * @brief A chapter (or unit) groups the words of one lesson. It is usually imported from a word file, but words can
     *        also be added, edited and removed by hand. The words are stored in the settings, the file is only read
     *        when it is imported.
     */
    struct Chapter {
        std::string name;
        std::vector<WordEntry> words;
        bool selected = true; // Practiced in the next session

        VL_GENERATE_JSON_SERIALIZER_RELAXED(Chapter, name, words, selected)
    };

    enum class GameMode : int {
        SpanishToEnglish = 0,
        EnglishToSpanish = 1,
        Mixed = 2
    };

    struct WordStats {
        int correct = 0;
        int missed = 0;

        int total() const { return correct + missed; }

        VL_GENERATE_JSON_SERIALIZER_RELAXED(WordStats, correct, missed)
    };

    struct GameConfig {
        int mode = static_cast<int>(GameMode::Mixed); // GameMode, kept as int for ImGui::RadioButton
        bool shuffle = true;
        bool hardOnly = false;
        int maxCards = 0; // 0 = all available cards

        VL_GENERATE_JSON_SERIALIZER_RELAXED(GameConfig, mode, shuffle, hardOnly, maxCards)
    };

    enum class WordResult {
        Added,     // Or updated
        Duplicate, // The chapter already has this word
        Invalid    // One of the sides is empty
    };

    struct ImportResult {
        Size chapter = 0;       // Index of the chapter the words were added to
        bool created = false;   // The chapter did not exist yet
        Size added = 0;
        Size duplicates = 0;    // Words the chapter already had
        Size skippedLines = 0;  // Lines of the file that are not "spanish = english"
    };

    /**
     * @brief All chapters with their words, the statistics per word and the game options. This is what is saved.
     */
    struct Library {
        std::vector<Chapter> chapters;
        std::unordered_map<std::string, WordStats> stats; // Keyed by WordEntry::key()
        GameConfig config;

        VL_GENERATE_JSON_SERIALIZER_RELAXED(Library, chapters, stats, config)

        // Chapters

        /**
         * @brief Adds an empty chapter, the name is made unique by appending a number
         * @return The index of the new chapter
         */
        Size addChapter(std::string_view name);

        /**
         * @return The name, or the name with the lowest number appended that no chapter uses yet
         */
        std::string uniqueChapterName(std::string_view name) const;

        std::optional<Size> findChapter(std::string_view name) const;

        void removeChapter(Size index);

        /**
         * @return false if the name is empty or used by another chapter, the chapter is not renamed then
         */
        bool renameChapter(Size index, std::string_view name);

        /**
         * @brief Moves the chapter one place up (-1) or down (+1)
         * @return The new index of the chapter
         */
        Size moveChapter(Size index, int offset);

        /**
         * @brief Adds the words of the file to a chapter, skipping the ones it already has
         * @param into The chapter to add the words to. Without it, the words go to the chapter named after the file,
         *             which is created if there is none.
         */
        ImportResult importWords(const WordFile& file, std::optional<Size> into = std::nullopt);

        void setAllSelected(bool selected);

        Size selectedCount() const;

        // Words

        /**
         * @brief Adds the word, trimmed, to the chapter
         */
        WordResult addWord(Size chapter, WordEntry entry);

        /**
         * @brief Changes a word. The statistics of the word move along, unless another word still uses the old ones.
         */
        WordResult updateWord(Size chapter, Size word, WordEntry entry);

        /**
         * @brief Removes the word, its statistics are kept so they come back when the word is added again
         */
        void removeWord(Size chapter, Size word);

        Size wordCount() const;

        // Statistics

        /**
         * @return The statistics of the word, nullptr if it was never practiced
         */
        const WordStats* findStats(const std::string& key) const;

        /**
         * @return true if the word was missed at least as often as it was answered correctly
         */
        bool isHard(const std::string& key) const;

        /**
         * @brief Validates values that may come from an older or hand edited settings file
         */
        void sanitize();

    private:
        bool isKeyUsed(const std::string& key) const;
    };

}

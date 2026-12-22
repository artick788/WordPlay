#pragma once

#include <WordPlay/WordPlayInclude.hpp>
#include <VelyraUtils/DevUtils/JsonSerializer.hpp>

#include <iosfwd>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

/*
 * Word files are plain text, one word per line: "hola = hello". Blank lines and lines starting with '#' are ignored.
 * A file is imported as one chapter, named after the file.
 */

namespace WordPlay {

    struct WordEntry {
        std::string spanish;
        std::string english;

        /**
         * @return The key of the statistics of this word, shared by both directions
         */
        std::string key() const { return spanish + " = " + english; }

        bool operator==(const WordEntry& other) const = default;

        VL_GENERATE_JSON_SERIALIZER_RELAXED(WordEntry, spanish, english)
    };

    struct WordFile {
        std::string name; // The file name without extension
        std::vector<WordEntry> entries;
        Size skippedLines = 0; // Lines that are not "spanish = english"
    };

    /**
     * @return The text without leading and trailing whitespace
     */
    std::string trim(std::string_view text);

    /**
     * @brief Parses one line of a word file. Only the first '=' splits, so a translation may contain '='.
     * @return The word, nullopt if the line is not "spanish = english" with both sides filled in
     */
    std::optional<WordEntry> parseWordLine(std::string_view line);

    WordFile parseWordFile(std::istream& stream, std::string name);

    /**
     * @return The parsed file, nullopt if it cannot be opened
     */
    std::optional<WordFile> loadWordFile(const fs::path& path);

    /**
     * @brief Writes the words in the format of a word file, so an exported chapter can be imported again
     * @return false if the file cannot be written
     */
    bool saveWordFile(const fs::path& path, const std::vector<WordEntry>& entries);

    /**
     * @return The .txt files in the folder, in natural order
     */
    std::vector<fs::path> findWordFiles(const fs::path& folder);

    /**
     * @brief Case insensitive comparison that compares digit runs numerically, so unidad_2 sorts before unidad_10
     */
    bool naturalLess(const std::string& a, const std::string& b);

}

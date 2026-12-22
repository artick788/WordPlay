#include <WordPlay/Library.hpp>

#include <algorithm>

namespace WordPlay {

    namespace {

        WordEntry trimmed(const WordEntry& entry) {
            return {trim(entry.spanish), trim(entry.english)};
        }

        bool isValid(const WordEntry& entry) {
            return !entry.spanish.empty() && !entry.english.empty();
        }

        bool contains(const Chapter& chapter, const WordEntry& entry) {
            return std::ranges::find(chapter.words, entry) != chapter.words.end();
        }

    }

    Size Library::addChapter(const std::string_view name) {
        const std::string trimmedName = trim(name);
        chapters.push_back({uniqueChapterName(trimmedName.empty() ? "New chapter" : trimmedName), {}, true});
        return chapters.size() - 1;
    }

    std::string Library::uniqueChapterName(const std::string_view name) const {
        std::string candidate(name);
        for (int number = 2; findChapter(candidate).has_value(); ++number) {
            candidate = std::string(name) + " " + std::to_string(number);
        }
        return candidate;
    }

    std::optional<Size> Library::findChapter(const std::string_view name) const {
        for (Size i = 0; i < chapters.size(); ++i) {
            if (chapters[i].name == name) {
                return i;
            }
        }
        return std::nullopt;
    }

    void Library::removeChapter(const Size index) {
        if (index < chapters.size()) {
            chapters.erase(chapters.begin() + static_cast<std::ptrdiff_t>(index));
        }
    }

    bool Library::renameChapter(const Size index, const std::string_view name) {
        const std::string trimmedName = trim(name);
        if (index >= chapters.size() || trimmedName.empty()) {
            return false;
        }
        if (const std::optional<Size> existing = findChapter(trimmedName); existing.has_value() && *existing != index) {
            return false;
        }
        chapters[index].name = trimmedName;
        return true;
    }

    Size Library::moveChapter(const Size index, const int offset) {
        if (index >= chapters.size()) {
            return index;
        }
        const auto target = static_cast<std::ptrdiff_t>(index) + offset;
        if (target < 0 || target >= static_cast<std::ptrdiff_t>(chapters.size())) {
            return index;
        }
        std::swap(chapters[index], chapters[static_cast<Size>(target)]);
        return static_cast<Size>(target);
    }

    ImportResult Library::importWords(const WordFile& file, const std::optional<Size> into) {
        ImportResult result;
        result.skippedLines = file.skippedLines;
        if (into.has_value() && *into < chapters.size()) {
            result.chapter = *into;
        }
        else if (const std::optional<Size> existing = findChapter(file.name)) {
            result.chapter = *existing;
        }
        else {
            result.chapter = addChapter(file.name);
            result.created = true;
        }

        for (const WordEntry& entry: file.entries) {
            switch (addWord(result.chapter, entry)) {
                case WordResult::Added: ++result.added; break;
                case WordResult::Duplicate: ++result.duplicates; break;
                case WordResult::Invalid: ++result.skippedLines; break;
            }
        }
        return result;
    }

    void Library::setAllSelected(const bool selected) {
        for (Chapter& chapter: chapters) {
            chapter.selected = selected;
        }
    }

    Size Library::selectedCount() const {
        return static_cast<Size>(std::ranges::count_if(chapters, [](const Chapter& c) { return c.selected; }));
    }

    WordResult Library::addWord(const Size chapter, WordEntry entry) {
        entry = trimmed(entry);
        if (chapter >= chapters.size() || !isValid(entry)) {
            return WordResult::Invalid;
        }
        if (contains(chapters[chapter], entry)) {
            return WordResult::Duplicate;
        }
        chapters[chapter].words.push_back(std::move(entry));
        return WordResult::Added;
    }

    WordResult Library::updateWord(const Size chapter, const Size word, WordEntry entry) {
        entry = trimmed(entry);
        if (chapter >= chapters.size() || word >= chapters[chapter].words.size() || !isValid(entry)) {
            return WordResult::Invalid;
        }
        std::vector<WordEntry>& words = chapters[chapter].words;
        if (words[word] == entry) {
            return WordResult::Added;
        }
        if (contains(chapters[chapter], entry)) {
            return WordResult::Duplicate;
        }

        const std::string oldKey = words[word].key();
        words[word] = std::move(entry);

        // A fixed typo keeps its statistics, unless another chapter still has the old word
        if (const auto oldStats = stats.find(oldKey); oldStats != stats.end() && !isKeyUsed(oldKey)) {
            const WordStats moved = oldStats->second;
            stats.erase(oldStats);
            WordStats& newStats = stats[words[word].key()];
            newStats.correct += moved.correct;
            newStats.missed += moved.missed;
        }
        return WordResult::Added;
    }

    void Library::removeWord(const Size chapter, const Size word) {
        if (chapter < chapters.size() && word < chapters[chapter].words.size()) {
            std::vector<WordEntry>& words = chapters[chapter].words;
            words.erase(words.begin() + static_cast<std::ptrdiff_t>(word));
        }
    }

    Size Library::wordCount() const {
        Size count = 0;
        for (const Chapter& chapter: chapters) {
            count += chapter.words.size();
        }
        return count;
    }

    const WordStats* Library::findStats(const std::string& key) const {
        const auto it = stats.find(key);
        return it != stats.end() ? &it->second : nullptr;
    }

    bool Library::isHard(const std::string& key) const {
        const WordStats* wordStats = findStats(key);
        return wordStats != nullptr && wordStats->missed > 0 && wordStats->missed >= wordStats->correct;
    }

    void Library::sanitize() {
        config.mode = std::clamp(config.mode, 0, static_cast<int>(GameMode::Mixed));
        config.maxCards = std::max(config.maxCards, 0);
        for (Chapter& chapter: chapters) {
            std::erase_if(chapter.words, [](const WordEntry& entry) { return !isValid(entry); });
            if (trim(chapter.name).empty()) {
                chapter.name = uniqueChapterName("Chapter");
            }
        }
    }

    bool Library::isKeyUsed(const std::string& key) const {
        return std::ranges::any_of(chapters, [&](const Chapter& chapter) {
            return std::ranges::any_of(chapter.words, [&](const WordEntry& entry) { return entry.key() == key; });
        });
    }

}

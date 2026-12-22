#include <gtest/gtest.h>
#include <WordPlay/Library.hpp>

using namespace WordPlay;

TEST(TestLibrary, AddChapterMakesNamesUnique) {
    Library library;
    EXPECT_EQ(library.addChapter("Unidad 1"), 0);
    EXPECT_EQ(library.addChapter("Unidad 1"), 1);
    EXPECT_EQ(library.addChapter("  "), 2);
    EXPECT_EQ(library.chapters[0].name, "Unidad 1");
    EXPECT_EQ(library.chapters[1].name, "Unidad 1 2");
    EXPECT_EQ(library.chapters[2].name, "New chapter");
    EXPECT_TRUE(library.chapters[0].selected);
}

TEST(TestLibrary, RenameChapter) {
    Library library;
    library.addChapter("A");
    library.addChapter("B");
    EXPECT_TRUE(library.renameChapter(0, "  C "));
    EXPECT_EQ(library.chapters[0].name, "C");
    EXPECT_FALSE(library.renameChapter(0, "B"));
    EXPECT_FALSE(library.renameChapter(0, ""));
    EXPECT_TRUE(library.renameChapter(0, "C")); // Its own name
    EXPECT_FALSE(library.renameChapter(5, "D"));
    EXPECT_EQ(library.chapters[0].name, "C");
}

TEST(TestLibrary, MoveAndRemoveChapter) {
    Library library;
    library.addChapter("A");
    library.addChapter("B");
    library.addChapter("C");
    EXPECT_EQ(library.moveChapter(0, 1), 1);
    EXPECT_EQ(library.chapters[0].name, "B");
    EXPECT_EQ(library.chapters[1].name, "A");
    EXPECT_EQ(library.moveChapter(0, -1), 0); // Already first
    EXPECT_EQ(library.moveChapter(2, 1), 2);  // Already last

    library.removeChapter(1);
    ASSERT_EQ(library.chapters.size(), 2);
    EXPECT_EQ(library.chapters[1].name, "C");
    library.removeChapter(7); // Ignored
    EXPECT_EQ(library.chapters.size(), 2);
}

TEST(TestLibrary, AddWord) {
    Library library;
    const Size chapter = library.addChapter("A");
    EXPECT_EQ(library.addWord(chapter, {" hola ", "hello "}), WordResult::Added);
    EXPECT_EQ(library.addWord(chapter, {"hola", "hello"}), WordResult::Duplicate);
    EXPECT_EQ(library.addWord(chapter, {"hola", "hi"}), WordResult::Added); // Same word, other translation
    EXPECT_EQ(library.addWord(chapter, {"hola", " "}), WordResult::Invalid);
    EXPECT_EQ(library.addWord(3, {"hola", "hello"}), WordResult::Invalid);
    ASSERT_EQ(library.chapters[chapter].words.size(), 2);
    EXPECT_EQ(library.chapters[chapter].words[0], (WordEntry{"hola", "hello"}));
    EXPECT_EQ(library.wordCount(), 2);
}

TEST(TestLibrary, ImportCreatesOrMergesChapterNamedAfterFile) {
    Library library;
    const WordFile file{"unidad1", {{"hola", "hello"}, {"adios", "goodbye"}}, 2};
    const ImportResult first = library.importWords(file);
    EXPECT_TRUE(first.created);
    EXPECT_EQ(first.added, 2);
    EXPECT_EQ(first.skippedLines, 2);
    ASSERT_EQ(library.chapters.size(), 1);
    EXPECT_EQ(library.chapters[0].name, "unidad1");

    // Importing the file again only adds what is new
    const WordFile updated{"unidad1", {{"hola", "hello"}, {"gracias", "thanks"}}, 0};
    const ImportResult second = library.importWords(updated);
    EXPECT_FALSE(second.created);
    EXPECT_EQ(second.chapter, 0);
    EXPECT_EQ(second.added, 1);
    EXPECT_EQ(second.duplicates, 1);
    EXPECT_EQ(library.chapters[0].words.size(), 3);
}

TEST(TestLibrary, ImportIntoGivenChapter) {
    Library library;
    library.addChapter("Mine");
    const ImportResult result = library.importWords({"other", {{"hola", "hello"}}, 0}, 0);
    EXPECT_FALSE(result.created);
    EXPECT_EQ(result.chapter, 0);
    EXPECT_EQ(library.chapters.size(), 1);
    EXPECT_EQ(library.chapters[0].words.size(), 1);
}

TEST(TestLibrary, UpdateWordMovesStatistics) {
    Library library;
    const Size chapter = library.addChapter("A");
    library.addWord(chapter, {"hola", "helo"});
    library.addWord(chapter, {"adios", "goodbye"});
    library.stats["hola = helo"] = {3, 1};

    EXPECT_EQ(library.updateWord(chapter, 0, {"hola", "hello"}), WordResult::Added);
    EXPECT_EQ(library.chapters[chapter].words[0], (WordEntry{"hola", "hello"}));
    EXPECT_EQ(library.findStats("hola = helo"), nullptr);
    ASSERT_NE(library.findStats("hola = hello"), nullptr);
    EXPECT_EQ(library.findStats("hola = hello")->correct, 3);
    EXPECT_EQ(library.findStats("hola = hello")->missed, 1);

    EXPECT_EQ(library.updateWord(chapter, 0, {"adios", "goodbye"}), WordResult::Duplicate);
    EXPECT_EQ(library.updateWord(chapter, 0, {"", "goodbye"}), WordResult::Invalid);
    EXPECT_EQ(library.updateWord(chapter, 9, {"a", "b"}), WordResult::Invalid);
}

TEST(TestLibrary, UpdateWordKeepsStatisticsUsedByAnotherChapter) {
    Library library;
    library.addChapter("A");
    library.addChapter("B");
    library.addWord(0, {"hola", "hello"});
    library.addWord(1, {"hola", "hello"});
    library.stats["hola = hello"] = {2, 0};

    library.updateWord(0, 0, {"hola", "hi"});
    ASSERT_NE(library.findStats("hola = hello"), nullptr);
    EXPECT_EQ(library.findStats("hola = hello")->correct, 2);
    EXPECT_EQ(library.findStats("hola = hi"), nullptr);
}

TEST(TestLibrary, RemoveWordKeepsStatistics) {
    Library library;
    library.addChapter("A");
    library.addWord(0, {"hola", "hello"});
    library.stats["hola = hello"] = {1, 1};
    library.removeWord(0, 0);
    library.removeWord(0, 0); // Ignored
    EXPECT_TRUE(library.chapters[0].words.empty());
    EXPECT_NE(library.findStats("hola = hello"), nullptr);
}

TEST(TestLibrary, Selection) {
    Library library;
    library.addChapter("A");
    library.addChapter("B");
    EXPECT_EQ(library.selectedCount(), 2);
    library.setAllSelected(false);
    EXPECT_EQ(library.selectedCount(), 0);
    library.chapters[1].selected = true;
    EXPECT_EQ(library.selectedCount(), 1);
}

TEST(TestLibrary, IsHard) {
    Library library;
    library.stats["a = a"] = {1, 1};
    library.stats["b = b"] = {2, 1};
    library.stats["c = c"] = {0, 0};
    EXPECT_TRUE(library.isHard("a = a"));
    EXPECT_FALSE(library.isHard("b = b"));
    EXPECT_FALSE(library.isHard("c = c"));
    EXPECT_FALSE(library.isHard("never practiced"));
}

TEST(TestLibrary, JsonRoundTrip) {
    Library library;
    library.addChapter("Unidad 1");
    library.addWord(0, {"hola", "hello"});
    library.chapters[0].selected = false;
    library.stats["hola = hello"] = {4, 2};
    library.config.mode = static_cast<int>(GameMode::EnglishToSpanish);
    library.config.maxCards = 10;

    const Library copy = Utils::fromJson<Library>(library.toJson());
    ASSERT_EQ(copy.chapters.size(), 1);
    EXPECT_EQ(copy.chapters[0].name, "Unidad 1");
    EXPECT_FALSE(copy.chapters[0].selected);
    EXPECT_EQ(copy.chapters[0].words, library.chapters[0].words);
    EXPECT_EQ(copy.stats.at("hola = hello").missed, 2);
    EXPECT_EQ(copy.config.mode, static_cast<int>(GameMode::EnglishToSpanish));
    EXPECT_EQ(copy.config.maxCards, 10);
}

TEST(TestLibrary, Sanitize) {
    Library library;
    library.chapters.push_back({"", {{"hola", "hello"}, {"", "empty"}}, true});
    library.config.mode = 7;
    library.config.maxCards = -3;
    library.sanitize();
    EXPECT_EQ(library.chapters[0].name, "Chapter");
    EXPECT_EQ(library.chapters[0].words.size(), 1);
    EXPECT_EQ(library.config.mode, static_cast<int>(GameMode::Mixed));
    EXPECT_EQ(library.config.maxCards, 0);
}

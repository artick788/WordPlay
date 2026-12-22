#include <gtest/gtest.h>
#include <WordPlay/WordFile.hpp>

#include <fstream>
#include <sstream>

using namespace WordPlay;

TEST(TestWordFile, ParseLine) {
    const auto entry = parseWordLine("  hola =  hello ");
    ASSERT_TRUE(entry.has_value());
    EXPECT_EQ(entry->spanish, "hola");
    EXPECT_EQ(entry->english, "hello");
    EXPECT_EQ(entry->key(), "hola = hello");
}

TEST(TestWordFile, ParseLineOnlySplitsOnFirstEquals) {
    const auto entry = parseWordLine("igual = equal = same");
    ASSERT_TRUE(entry.has_value());
    EXPECT_EQ(entry->spanish, "igual");
    EXPECT_EQ(entry->english, "equal = same");
}

TEST(TestWordFile, ParseLineRejectsIncompleteLines) {
    EXPECT_FALSE(parseWordLine("hola").has_value());
    EXPECT_FALSE(parseWordLine("hola =").has_value());
    EXPECT_FALSE(parseWordLine(" = hello").has_value());
}

TEST(TestWordFile, ParseFileSkipsCommentsBlankAndBadLines) {
    std::istringstream stream("\xEF\xBB\xBFhola = hello\n\n# A comment\r\nadios = goodbye\r\nnot a word\n");
    const WordFile file = parseWordFile(stream, "unidad1");
    EXPECT_EQ(file.name, "unidad1");
    ASSERT_EQ(file.entries.size(), 2);
    EXPECT_EQ(file.entries[0], (WordEntry{"hola", "hello"})); // Byte order mark removed
    EXPECT_EQ(file.entries[1], (WordEntry{"adios", "goodbye"})); // \r removed
    EXPECT_EQ(file.skippedLines, 1);
}

TEST(TestWordFile, SaveAndLoadRoundTrip) {
    const fs::path path = fs::temp_directory_path() / "WordPlayTestRoundTrip.txt";
    const std::vector<WordEntry> words = {{"hola", "hello"}, {"manzana", "apple"}};
    ASSERT_TRUE(saveWordFile(path, words));

    const auto file = loadWordFile(path);
    ASSERT_TRUE(file.has_value());
    EXPECT_EQ(file->name, "WordPlayTestRoundTrip");
    EXPECT_EQ(file->entries, words);
    fs::remove(path);
}

TEST(TestWordFile, LoadMissingFile) {
    EXPECT_FALSE(loadWordFile(fs::temp_directory_path() / "WordPlayDoesNotExist.txt").has_value());
}

TEST(TestWordFile, FindWordFilesInNaturalOrder) {
    const fs::path folder = fs::temp_directory_path() / "WordPlayTestFolder";
    fs::remove_all(folder);
    fs::create_directories(folder);
    for (const char* name: {"unidad10.txt", "unidad2.txt", "unidad1.txt", "notes.md"}) {
        std::ofstream(folder / name) << "hola = hello\n";
    }

    const std::vector<fs::path> files = findWordFiles(folder);
    ASSERT_EQ(files.size(), 3);
    EXPECT_EQ(files[0].filename(), "unidad1.txt");
    EXPECT_EQ(files[1].filename(), "unidad2.txt");
    EXPECT_EQ(files[2].filename(), "unidad10.txt");
    fs::remove_all(folder);
}

TEST(TestWordFile, NaturalLess) {
    EXPECT_TRUE(naturalLess("unidad_2", "unidad_10"));
    EXPECT_FALSE(naturalLess("unidad_10", "unidad_2"));
    EXPECT_TRUE(naturalLess("Apple", "banana"));
    EXPECT_TRUE(naturalLess("unidad", "unidad 2"));
    EXPECT_FALSE(naturalLess("unidad_02", "unidad_2"));
    EXPECT_FALSE(naturalLess("unidad_2", "unidad_02"));
}

#include <gtest/gtest.h>
#include <WordPlay/LibraryStorage.hpp>

#include <fstream>

using namespace WordPlay;

namespace {

    // json converts to almost anything, so wrapping it in an optional must be explicit
    std::optional<nlohmann::json> saved(nlohmann::json json) {
        return std::optional<nlohmann::json>(std::in_place, std::move(json));
    }

}

TEST(TestLibraryStorage, NothingSaved) {
    const LibraryLoadResult result = loadLibrary(std::nullopt, std::nullopt);
    EXPECT_EQ(result.source, LibrarySource::Empty);
    EXPECT_TRUE(result.error.empty());
    EXPECT_TRUE(result.library.chapters.empty());
}

TEST(TestLibraryStorage, LoadsCurrentLibrary) {
    Library library;
    library.addChapter("Unidad 1");
    library.addWord(0, {"hola", "hello"});
    const LibraryLoadResult result = loadLibrary(saved(library.toJson()), saved({{"Store", nlohmann::json::object()}}));
    EXPECT_EQ(result.source, LibrarySource::Current);
    ASSERT_EQ(result.library.chapters.size(), 1);
    EXPECT_EQ(result.library.chapters[0].words.size(), 1);
}

TEST(TestLibraryStorage, UnreadableLibraryIsAnError) {
    const nlohmann::json broken = {{"chapters", "not a list"}};
    const LibraryLoadResult result = loadLibrary(saved(broken), std::nullopt);
    EXPECT_FALSE(result.error.empty());
    EXPECT_TRUE(result.library.chapters.empty());

    EXPECT_FALSE(loadLibrary(saved(42), std::nullopt).error.empty());
    const nlohmann::json badWord = {{"chapters", {{{"name", "A"}, {"words", {{{"spanish", "hola"}}}}}}}};
    EXPECT_FALSE(loadLibrary(saved(badWord), std::nullopt).error.empty());
}

TEST(TestLibraryStorage, MigratesWordFilesOfTheOldVersion) {
    const fs::path folder = fs::temp_directory_path() / "WordPlayTestMigration";
    fs::remove_all(folder);
    fs::create_directories(folder);
    const fs::path unidad1 = folder / "unidad1.txt";
    const fs::path unidad2 = folder / "unidad2.txt";
    std::ofstream(unidad1) << "hola = hallo\nhuevos = eieren\n";
    std::ofstream(unidad2) << "manzana = appel\n";

    // What the settings file of the old version holds under "AppSettings"
    const nlohmann::json appSettings = {{"Store", {
        {"config", {{"hardOnly", false}, {"maxCards", 5}, {"mode", 2}, {"shuffle", true}}},
        {"folderPath", ""},
        {"listPaths", {unidad2.string(), unidad1.string(), (folder / "gone.txt").string()}},
        {"selectedPaths", {unidad1.string()}},
        {"stats", {{"hola = hallo", {{"correct", 6}, {"missed", 5}}}}}
    }}};

    const LibraryLoadResult result = loadLibrary(std::nullopt, saved(appSettings));
    EXPECT_EQ(result.source, LibrarySource::Legacy);
    EXPECT_TRUE(result.error.empty());
    ASSERT_EQ(result.library.chapters.size(), 2);
    EXPECT_EQ(result.library.chapters[0].name, "unidad1");
    EXPECT_TRUE(result.library.chapters[0].selected);
    EXPECT_EQ(result.library.chapters[0].words.size(), 2);
    EXPECT_EQ(result.library.chapters[1].name, "unidad2");
    EXPECT_FALSE(result.library.chapters[1].selected);
    ASSERT_EQ(result.missingFiles.size(), 1);
    EXPECT_EQ(result.library.config.maxCards, 5);
    EXPECT_EQ(result.library.stats.at("hola = hallo").correct, 6);

    // The words live in the library now, the files are no longer needed
    fs::remove_all(folder);
    const LibraryLoadResult reloaded = loadLibrary(saved(result.library.toJson()), saved(appSettings));
    EXPECT_EQ(reloaded.source, LibrarySource::Current);
    EXPECT_EQ(reloaded.library.wordCount(), 3);
}

TEST(TestLibraryStorage, LegacyWithoutStore) {
    const LibraryLoadResult result = loadLibrary(std::nullopt, saved(nlohmann::json::object()));
    EXPECT_EQ(result.source, LibrarySource::Empty);
}

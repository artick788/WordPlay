#include <WordPlay/LibraryStorage.hpp>

#include <algorithm>

namespace WordPlay {

    namespace {

        void expect(const bool condition, const char* what) {
            if (!condition) {
                throw std::runtime_error(what);
            }
        }

        /**
         * @brief The json reader of VelyraUtils is relaxed: a value of the wrong type is read as an empty value, which
         *        would silently drop words. The structure is checked first, so a damaged file is reported instead.
         */
        void validateLibrary(const nlohmann::json& json) {
            expect(json.is_object(), "expected an object");
            if (json.contains("chapters")) {
                expect(json.at("chapters").is_array(), "chapters is not a list");
                for (const nlohmann::json& chapter: json.at("chapters")) {
                    expect(chapter.is_object(), "a chapter is not an object");
                    if (chapter.contains("name")) {
                        expect(chapter.at("name").is_string(), "the name of a chapter is not text");
                    }
                    if (chapter.contains("words")) {
                        expect(chapter.at("words").is_array(), "the words of a chapter are not a list");
                        for (const nlohmann::json& word: chapter.at("words")) {
                            expect(word.is_object() && word.contains("spanish") && word.at("spanish").is_string() &&
                                   word.contains("english") && word.at("english").is_string(), "a word is not spanish = english");
                        }
                    }
                }
            }
            if (json.contains("stats")) {
                expect(json.at("stats").is_object(), "the statistics are not an object");
            }
        }

        // What the version before chapters saved under "AppSettings"/"Store"
        struct LegacyStore {
            std::vector<std::string> listPaths;
            std::vector<std::string> selectedPaths;
            std::unordered_map<std::string, WordStats> stats;
            GameConfig config;

            VL_GENERATE_JSON_SERIALIZER_RELAXED(LegacyStore, listPaths, selectedPaths, stats, config)
        };

        LibraryLoadResult importLegacy(const nlohmann::json& appSettings) {
            LibraryLoadResult result;
            if (!appSettings.is_object() || !appSettings.contains("Store")) {
                return result;
            }
            LegacyStore legacy;
            try {
                legacy = Utils::fromJson<LegacyStore>(appSettings.at("Store"));
            }
            catch (const std::exception&) {
                return result; // Nothing usable, start with an empty library
            }

            result.source = LibrarySource::Legacy;
            result.library.stats = std::move(legacy.stats);
            result.library.config = legacy.config;

            std::ranges::sort(legacy.listPaths, [](const std::string& a, const std::string& b) {
                return naturalLess(fs::path(a).filename().string(), fs::path(b).filename().string());
            });
            for (const std::string& path: legacy.listPaths) {
                const std::optional<WordFile> file = loadWordFile(path);
                if (!file.has_value()) {
                    result.missingFiles.push_back(path);
                    continue;
                }
                const ImportResult imported = result.library.importWords(*file);
                result.library.chapters[imported.chapter].selected =
                    std::ranges::find(legacy.selectedPaths, path) != legacy.selectedPaths.end();
            }
            result.library.sanitize();
            return result;
        }

    }

    LibraryLoadResult loadLibrary(const std::optional<nlohmann::json>& library,
                                  const std::optional<nlohmann::json>& legacyAppSettings) {
        if (library.has_value() && !library->is_null()) {
            LibraryLoadResult result;
            try {
                validateLibrary(*library);
                result.library = Utils::fromJson<Library>(*library);
                result.library.sanitize();
                result.source = LibrarySource::Current;
            }
            catch (const std::exception& e) {
                result.library = Library{};
                result.error = std::string("The saved words could not be read: ") + e.what();
            }
            return result;
        }
        if (legacyAppSettings.has_value()) {
            return importLegacy(*legacyAppSettings);
        }
        return {};
    }

}

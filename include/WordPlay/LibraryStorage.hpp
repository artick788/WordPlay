#pragma once

#include <WordPlay/Library.hpp>

#include <nlohmann/json.hpp>

#include <optional>
#include <string>
#include <vector>

namespace WordPlay {

    enum class LibrarySource {
        Empty,   // Nothing saved yet
        Current, // The library saved by this version
        Legacy   // Imported from the word files of the version before chapters
    };

    struct LibraryLoadResult {
        Library library;
        LibrarySource source = LibrarySource::Empty;
        std::string error;                     // Set if the saved library cannot be read, the library is empty then
        std::vector<std::string> missingFiles; // Legacy: word files that no longer exist, their words are lost
    };

    /**
     * @brief Reads the saved library. Before chapters, the app only remembered the paths of the word files under
     *        "AppSettings"/"Store". When there is no library yet, those files are imported as chapters, keeping the
     *        statistics, game options and which files were selected.
     * @param library The saved library, nullopt if there is none
     * @param legacyAppSettings The "AppSettings" object of the settings file of the old version, nullopt if there is none
     */
    LibraryLoadResult loadLibrary(const std::optional<nlohmann::json>& library,
                                  const std::optional<nlohmann::json>& legacyAppSettings);

}

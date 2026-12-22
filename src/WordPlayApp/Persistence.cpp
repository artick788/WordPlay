#include "Persistence.hpp"
#include "Theme.hpp"

#include <WordPlay/LibraryStorage.hpp>
#include <VelyraUtils/Clock/Clock.hpp>

namespace WordPlay {

    namespace {

        constexpr auto APP_NAME = "WordPlay";

        constexpr Duration AUTO_SAVE_DELAY = 3s; // After the last change, so typing a word does not save every key
        constexpr Duration DIRTY_CHECK_INTERVAL = 500ms;

        std::optional<nlohmann::json> readJson(const App::Settings& settings, const std::string& key) {
            nlohmann::json json = settings.getSetting<nlohmann::json>(key);
            if (json.is_null()) {
                return std::nullopt;
            }
            return std::optional<nlohmann::json>(std::in_place, std::move(json));
        }

    }

    fs::path getSettingsFilePath() {
        // Same as the default of the framework, which fills in an empty SettingsDesc::settingsFile with this path
        return App::getAppdataPath(APP_NAME) / (std::string("settings_") + APP_NAME + ".json");
    }

    Persistence::Persistence(App::Settings& settings, Store& store):
    m_Settings(settings),
    m_Store(store) {

    }

    void Persistence::load() {
        LibraryLoadResult result = loadLibrary(
            readJson(m_Settings, SettingKeys::LIBRARY),
            readJson(m_Settings, SettingKeys::LEGACY_APP_SETTINGS));

        m_LoadError = result.error;
        m_Store.library = std::move(result.library);
        markSaved();

        if (!m_LoadError.empty()) {
            m_Store.notify(m_LoadError + ". Nothing is saved until this is fixed.", Theme::Negative);
            return;
        }
        if (result.source == LibrarySource::Legacy) {
            backupBeforeMigration();
            commit();
            m_SavedLibrary = nlohmann::json(); // Counts as unsaved, so it reaches the disk soon
            std::string text = "Your word files were imported as chapters, they are now saved by WordPlay";
            if (!result.missingFiles.empty()) {
                text += " (" + std::to_string(result.missingFiles.size()) + " file(s) no longer exist)";
            }
            m_Store.notify(text, Theme::Accent);
        }
    }

    void Persistence::commit() {
        if (!isReadOnly()) {
            m_Settings.setSetting(SettingKeys::LIBRARY, m_Store.library);
        }
    }

    void Persistence::save() {
        if (isReadOnly()) {
            m_Store.notify("Not saved: " + m_LoadError, Theme::Negative);
            return;
        }
        commit();
        m_Settings.save();
        markSaved();
    }

    void Persistence::onUpdate(const Duration deltaTime) {
        if (isReadOnly()) {
            return;
        }
        m_SinceCheck += deltaTime;
        if (m_SinceCheck < DIRTY_CHECK_INTERVAL) {
            return;
        }
        const Duration elapsed = m_SinceCheck;
        m_SinceCheck = Duration{};

        nlohmann::json current = m_Store.library.toJson();
        if (current == m_SavedLibrary) {
            m_Dirty = false;
            m_UnchangedFor = Duration{};
            return;
        }
        m_Dirty = true;
        // Restart the delay on every change
        if (current != m_LastSeen) {
            m_LastSeen = std::move(current);
            m_UnchangedFor = Duration{};
            return;
        }
        m_UnchangedFor += elapsed;
        if (m_UnchangedFor >= AUTO_SAVE_DELAY && !isGitSyncActive()) {
            save();
        }
    }

    bool Persistence::isGitSyncActive() const {
        const GitSyncDesc gitSync = m_Settings.getGitSync();
        return gitSync.enableGitSync && !gitSync.remoteUrl.empty();
    }

    void Persistence::backupBeforeMigration() const {
        const fs::path settingsFile = getSettingsFilePath();
        const fs::path backup = settingsFile.parent_path() / (settingsFile.stem().string() + ".pre-chapters-backup.json");
        std::error_code error;
        if (fs::exists(settingsFile, error) && !fs::exists(backup, error)) {
            fs::copy_file(settingsFile, backup, error);
        }
    }

    void Persistence::markSaved() {
        m_SavedLibrary = m_Store.library.toJson();
        m_Dirty = false;
        m_UnchangedFor = Duration{};
    }

}

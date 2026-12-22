#pragma once

#include "Store.hpp"

#include <VelyraAppFramework/Settings/Settings.hpp>

namespace WordPlay {

    namespace SettingKeys {
        constexpr auto LIBRARY = "Library"; // Library: chapters, words, statistics and game options

        // Written by the app before chapters, only read to migrate
        constexpr auto LEGACY_APP_SETTINGS = "AppSettings";
    }

    /**
     * @return The settings file of the app, the default file of the framework, which is also the file the app used
     *         before chapters
     */
    fs::path getSettingsFilePath();

    /**
     * @brief Moves the library between the Store and the Settings. The library is only written back if it was read
     *        successfully, so a file that cannot be parsed is never overwritten with an empty library.
     */
    class Persistence {
    public:
        Persistence(App::Settings& settings, Store& store);

        /**
         * @brief Reads the library, or imports the word files of the old version when there is no library yet
         */
        void load();

        /**
         * @brief Writes the library into the settings, without saving them to disk
         */
        void commit();

        /**
         * @brief Commits and saves to disk, syncing with git if that is enabled in the settings file
         */
        void save();

        /**
         * @brief Tracks unsaved changes and saves them automatically a few seconds after the last change. With git
         *        sync, saving is slow, so it is left to Ctrl+S and closing the app.
         */
        void onUpdate(Duration deltaTime);

        bool hasUnsavedChanges() const { return m_Dirty; }

        bool isReadOnly() const { return !m_LoadError.empty(); }

        const std::string& getLoadError() const { return m_LoadError; }

        bool isGitSyncActive() const;

    private:
        void backupBeforeMigration() const;

        void markSaved();

    private:
        App::Settings& m_Settings;
        Store& m_Store;

        nlohmann::json m_SavedLibrary;
        nlohmann::json m_LastSeen; // The library at the previous check, to know when the user stopped changing it
        std::string m_LoadError;
        bool m_Dirty = false;

        Duration m_SinceCheck{};
        Duration m_UnchangedFor{};
    };

}

#pragma once

#include <VelyraAppFramework/Widgets/Popup.hpp>

#include "../Store.hpp"

namespace WordPlay {

    /**
     * @brief How well every word of the library is known, hardest first
     */
    class StatsPopup: public App::Widgets::Popup {
    public:
        StatsPopup(App::AppData& appData, Store& store);

        ~StatsPopup() override = default;

    protected:
        void drawContent() override;

        ImVec2 getInitialSize(const ImVec2& mainViewportSize) const override;

        void onOpen() override;

        void reset() override;

    private:
        void rebuildRows();

        void sortRows(const ImGuiTableSortSpecs* specs);

    private:
        struct Row {
            std::string spanish;
            std::string english;
            std::string chapter;
            int correct = 0;
            int missed = 0;
        };

        Store& m_Store;
        std::vector<Row> m_Rows;
        std::string m_Filter;
        int m_Practiced = 0;
        bool m_ConfirmReset = false;
        bool m_NeedsSort = true; // The rows were rebuilt, the table only reports a sort when the user clicks a header
    };

}

#include "StatsPopup.hpp"
#include "../Theme.hpp"
#include "../Ui.hpp"

#include <algorithm>
#include <unordered_set>

namespace WordPlay {

    namespace {

        enum Column {
            ColumnSpanish,
            ColumnEnglish,
            ColumnChapter,
            ColumnCorrect,
            ColumnMissed,
            ColumnAccuracy
        };

        // Fraction known, words that were never practiced sort as the hardest
        double score(const int correct, const int missed) {
            const int total = correct + missed;
            return total > 0 ? static_cast<double>(correct) / total : -1.0;
        }

    }

    StatsPopup::StatsPopup(App::AppData& appData, Store& store):
    Popup(appData, "Statistics"),
    m_Store(store) {

    }

    void StatsPopup::onOpen() {
        rebuildRows();
        m_ConfirmReset = false;
    }

    void StatsPopup::reset() {
        m_ConfirmReset = false;
        m_Filter.clear();
    }

    ImVec2 StatsPopup::getInitialSize(const ImVec2& mainViewportSize) const {
        return {std::min(Ui::scaled(820.0f), mainViewportSize.x * 0.9f), mainViewportSize.y * 0.75f};
    }

    void StatsPopup::rebuildRows() {
        m_Rows.clear();
        m_Practiced = 0;
        m_NeedsSort = true;
        std::unordered_set<std::string> seen; // A word in several chapters is shown once
        for (const Chapter& chapter: m_Store.library.chapters) {
            for (const WordEntry& entry: chapter.words) {
                const std::string key = entry.key();
                if (!seen.insert(key).second) {
                    continue;
                }
                Row row{entry.spanish, entry.english, chapter.name};
                if (const WordStats* stats = m_Store.library.findStats(key)) {
                    row.correct = stats->correct;
                    row.missed = stats->missed;
                    if (stats->total() > 0) {
                        ++m_Practiced;
                    }
                }
                m_Rows.push_back(std::move(row));
            }
        }
    }

    void StatsPopup::sortRows(const ImGuiTableSortSpecs* specs) {
        if (specs == nullptr || specs->SpecsCount == 0) {
            return;
        }
        const ImGuiTableColumnSortSpecs& spec = specs->Specs[0];
        const bool ascending = spec.SortDirection == ImGuiSortDirection_Ascending;
        std::ranges::stable_sort(m_Rows, [&](const Row& a, const Row& b) {
            int cmp = 0;
            switch (spec.ColumnIndex) {
                case ColumnSpanish: cmp = a.spanish.compare(b.spanish); break;
                case ColumnEnglish: cmp = a.english.compare(b.english); break;
                case ColumnChapter: cmp = naturalLess(a.chapter, b.chapter) ? -1 : (naturalLess(b.chapter, a.chapter) ? 1 : 0); break;
                case ColumnCorrect: cmp = a.correct - b.correct; break;
                case ColumnMissed: cmp = a.missed - b.missed; break;
                default: {
                    const double sa = score(a.correct, a.missed);
                    const double sb = score(b.correct, b.missed);
                    cmp = sa < sb ? -1 : (sa > sb ? 1 : b.missed - a.missed);
                }
            }
            return ascending ? cmp < 0 : cmp > 0;
        });
    }

    void StatsPopup::drawContent() {
        ImGui::Text("%zu word(s), %d practiced", m_Rows.size(), m_Practiced);
        ImGui::SameLine();
        const float filterWidth = Ui::scaled(220.0f);
        Ui::alignRight(filterWidth);
        ImGui::SetNextItemWidth(filterWidth);
        Ui::inputTextWithHint("##Filter", "Search...", m_Filter);

        const ImGuiStyle& style = ImGui::GetStyle();
        const float footerHeight = ImGui::GetFrameHeight() + style.ItemSpacing.y + style.WindowPadding.y;
        constexpr ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY |
                                          ImGuiTableFlags_Resizable | ImGuiTableFlags_Sortable | ImGuiTableFlags_SizingStretchProp;
        if (ImGui::BeginTable("##Stats", 6, flags, ImVec2(0.0f, -footerHeight))) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Spanish", ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableSetupColumn("English", ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableSetupColumn("Chapter", ImGuiTableColumnFlags_WidthStretch, 0.7f);
            ImGui::TableSetupColumn("Correct", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending, Ui::scaled(64.0f));
            ImGui::TableSetupColumn("Missed", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending, Ui::scaled(64.0f));
            ImGui::TableSetupColumn("Known", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_DefaultSort, Ui::scaled(64.0f));
            ImGui::TableHeadersRow();

            if (ImGuiTableSortSpecs* specs = ImGui::TableGetSortSpecs(); specs != nullptr && (specs->SpecsDirty || m_NeedsSort)) {
                sortRows(specs);
                specs->SpecsDirty = false;
                m_NeedsSort = false;
            }

            for (const Row& row: m_Rows) {
                if (!m_Filter.empty() && !Ui::containsIgnoreCase(row.spanish, m_Filter) && !Ui::containsIgnoreCase(row.english, m_Filter)
                    && !Ui::containsIgnoreCase(row.chapter, m_Filter)) {
                    continue;
                }
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(ColumnSpanish);
                ImGui::TextUnformatted(row.spanish.c_str());
                ImGui::TableSetColumnIndex(ColumnEnglish);
                ImGui::TextUnformatted(row.english.c_str());
                ImGui::TableSetColumnIndex(ColumnChapter);
                ImGui::TextColored(Theme::Muted, "%s", row.chapter.c_str());
                ImGui::TableSetColumnIndex(ColumnCorrect);
                ImGui::Text("%d", row.correct);
                ImGui::TableSetColumnIndex(ColumnMissed);
                ImGui::Text("%d", row.missed);
                ImGui::TableSetColumnIndex(ColumnAccuracy);
                ImGui::TextColored(Ui::accuracyColor(row.correct, row.missed), "%s", Ui::accuracy(row.correct, row.missed).c_str());
            }
            ImGui::EndTable();
        }

        ImGui::Checkbox("Confirm reset", &m_ConfirmReset);
        ImGui::SameLine();
        ImGui::BeginDisabled(!m_ConfirmReset);
        if (Ui::coloredButton("Reset statistics", Theme::Missed, Theme::MissedHovered)) {
            m_Store.library.stats.clear();
            rebuildRows();
            m_ConfirmReset = false;
        }
        ImGui::EndDisabled();

        const float closeWidth = Ui::scaled(100.0f);
        ImGui::SameLine();
        Ui::alignRight(closeWidth);
        if (ImGui::Button("Close", ImVec2(closeWidth, 0.0f))) {
            reset();
            setOpen(false);
        }
    }

}

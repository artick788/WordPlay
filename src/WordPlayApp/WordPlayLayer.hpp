#pragma once

#include "Persistence.hpp"
#include "Store.hpp"

#include <VelyraAppFramework/Layer.hpp>

namespace WordPlay {

    class WordPlayLayout;
    class StatsPopup;
    class ConfirmPopup;

    class WordPlayLayer: public App::Layer {
    public:
        explicit WordPlayLayer(App::AppData& appData);

        ~WordPlayLayer() override;

        void onAttach() override;

        void onDetach() override;

        void onUpdate(Duration deltaTime) override;

        void mainMenuBar() override;

    private:
        void loadProgramArgs();

        void handleShortcuts();

        void drawStatus() const;

    private:
        // Declared before everything that keeps a reference to it
        Store m_Store;
        Persistence m_Persistence;
        SP<ConfirmPopup> m_ConfirmPopup;
        SP<StatsPopup> m_StatsPopup;
        SP<WordPlayLayout> m_Layout;
    };

}

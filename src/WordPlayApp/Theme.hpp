#pragma once

#include <VelyraAppFramework/Themes/Dusk.hpp>
#include <VelyraAppFramework/Themes/ThemeUtils.hpp>

/**
 * @brief WordPlay uses the Dusk theme of the framework (the same as FinanceManager), apply it with Dusk::apply(context).
 *        This file names the colors the way the app uses them.
 */
namespace WordPlay::Theme {

    namespace Dusk = Velyra::App::Themes::Dusk;

    constexpr auto Accent   = Dusk::Accent;
    constexpr auto Positive = Dusk::Positive;
    constexpr auto Negative = Dusk::Negative;
    constexpr auto Warning  = Dusk::Warning;
    constexpr auto Muted    = Dusk::Muted;
    constexpr auto Text     = Dusk::Text;
    constexpr auto CardBg   = Dusk::CardBg;
    constexpr auto Transparent = Velyra::App::Themes::Transparent;

    // Buttons that answer a card, a bit darker than the semantic colors so the white text stays readable
    constexpr auto KnewIt        = Velyra::App::Themes::rgb(46, 140, 88);
    constexpr auto KnewItHovered = Velyra::App::Themes::rgb(58, 168, 106);
    constexpr auto Missed        = Velyra::App::Themes::rgb(176, 64, 64);
    constexpr auto MissedHovered = Velyra::App::Themes::rgb(204, 78, 78);

    constexpr auto Selected = Velyra::App::Themes::withAlpha(Dusk::Accent, 0.22f); // The chapter that is being edited

}

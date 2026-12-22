#include <WordPlay/Session.hpp>

#include <algorithm>
#include <random>
#include <unordered_set>

namespace WordPlay {

    namespace {

        template<typename Fn>
        void forEachCard(const Library& library, Fn&& fn) {
            const auto mode = static_cast<GameMode>(library.config.mode);
            std::unordered_set<std::string> seen; // The same word may be in several chapters

            const auto visit = [&](const Direction direction) {
                const char* suffix = direction == Direction::SpanishToEnglish ? "|0" : "|1";
                for (const Chapter& chapter: library.chapters) {
                    if (!chapter.selected) {
                        continue;
                    }
                    for (const WordEntry& entry: chapter.words) {
                        std::string key = entry.key();
                        if (library.config.hardOnly && !library.isHard(key)) {
                            continue;
                        }
                        if (!seen.insert(key + suffix).second) {
                            continue;
                        }
                        fn(entry, std::move(key), direction);
                    }
                }
            };

            // Mixed shows every word in both directions, all of one direction first
            if (mode == GameMode::SpanishToEnglish || mode == GameMode::Mixed) {
                visit(Direction::SpanishToEnglish);
            }
            if (mode == GameMode::EnglishToSpanish || mode == GameMode::Mixed) {
                visit(Direction::EnglishToSpanish);
            }
        }

        void shuffleCards(std::vector<Card>& cards) {
            // Utils::Random is seeded with a constant, which would repeat the same order every run
            static std::mt19937 generator{std::random_device{}()};
            std::ranges::shuffle(cards, generator);
        }

    }

    std::string Card::describe() const {
        return direction == Direction::SpanishToEnglish ? prompt + " = " + answer : answer + " = " + prompt;
    }

    Size countCards(const Library& library) {
        Size count = 0;
        forEachCard(library, [&](const WordEntry&, std::string&&, Direction) { ++count; });
        return count;
    }

    std::vector<Card> buildDeck(const Library& library) {
        std::vector<Card> deck;
        forEachCard(library, [&](const WordEntry& entry, std::string&& key, const Direction direction) {
            Card card;
            card.key = std::move(key);
            card.direction = direction;
            if (direction == Direction::SpanishToEnglish) {
                card.prompt = entry.spanish;
                card.answer = entry.english;
            }
            else {
                card.prompt = entry.english;
                card.answer = entry.spanish;
            }
            deck.push_back(std::move(card));
        });
        return deck;
    }

    Size sessionLength(const GameConfig& config, const Size available) {
        return config.maxCards > 0 ? std::min(available, static_cast<Size>(config.maxCards)) : available;
    }

    bool Session::start(const Library& library) {
        std::vector<Card> cards = buildDeck(library);
        if (cards.empty()) {
            return false;
        }
        if (library.config.shuffle) {
            shuffleCards(cards);
        }
        cards.resize(sessionLength(library.config, cards.size()));
        begin(std::move(cards));
        return true;
    }

    bool Session::practiceMissed(const Library& library) {
        std::vector<Card> cards = missedCards;
        if (cards.empty()) {
            return false;
        }
        if (library.config.shuffle) {
            shuffleCards(cards);
        }
        begin(std::move(cards));
        return true;
    }

    void Session::reveal() {
        if (active && !finished()) {
            revealed = true;
        }
    }

    void Session::answer(Library& library, const bool knewIt) {
        if (!active || finished() || !revealed) {
            return;
        }
        const Card card = deck[position];
        WordStats& wordStats = library.stats[card.key];
        if (knewIt) {
            ++wordStats.correct;
            ++correct;
        }
        else {
            ++wordStats.missed;
            ++missed;
            deck.push_back(card); // Asked again at the end of the session
            const bool known = std::ranges::any_of(missedCards, [&](const Card& c) {
                return c.key == card.key && c.direction == card.direction;
            });
            if (!known) {
                missedCards.push_back(card);
            }
        }
        ++position;
        revealed = false;
    }

    void Session::end() {
        if (active) {
            ended = true;
        }
    }

    void Session::close() {
        *this = Session{};
    }

    void Session::begin(std::vector<Card> cards) {
        *this = Session{};
        initialSize = cards.size();
        deck = std::move(cards);
        active = true;
    }

}

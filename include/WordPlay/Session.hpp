#pragma once

#include <WordPlay/Library.hpp>

#include <string>
#include <vector>

namespace WordPlay {

    enum class Direction {
        SpanishToEnglish,
        EnglishToSpanish
    };

    /**
     * @brief Cards hold copies of the words, so a session survives chapters being edited or removed
     */
    struct Card {
        std::string prompt;
        std::string answer;
        std::string key; // WordEntry::key(), the statistics are shared by both directions of a word
        Direction direction = Direction::SpanishToEnglish;

        /**
         * @return The word as "spanish = english", whatever the direction of the card
         */
        std::string describe() const;
    };

    /**
     * @return The number of cards a session would have with the selected chapters and the game options, before the
     *         maximum session length is applied
     */
    Size countCards(const Library& library);

    /**
     * @brief Builds the cards of the selected chapters, in chapter order. A word that is in several chapters is only
     *        asked once per direction. Mixed asks every word in both directions.
     */
    std::vector<Card> buildDeck(const Library& library);

    /**
     * @return The number of cards of a session when the given number of cards is available
     */
    Size sessionLength(const GameConfig& config, Size available);

    /**
     * @brief A practice session: cards are revealed one by one and the player says whether they knew the answer. A
     *        missed card comes back at the end of the session.
     */
    struct Session {
        std::vector<Card> deck;
        std::vector<Card> missedCards; // Every missed card once, to practice them again afterwards
        Size position = 0;
        Size initialSize = 0;
        Size correct = 0;
        Size missed = 0;
        bool active = false;
        bool revealed = false;
        bool ended = false;

        bool finished() const { return active && (ended || position >= deck.size()); }

        const Card& current() const { return deck[position]; }

        Size remaining() const { return deck.size() - position; }

        /**
         * @brief Starts a session with the selected chapters and the game options of the library
         * @return false if there are no cards
         */
        bool start(const Library& library);

        /**
         * @brief Starts a new session with the cards that were missed in this one
         * @return false if no card was missed
         */
        bool practiceMissed(const Library& library);

        void reveal();

        /**
         * @brief Records the answer to the revealed card in the session and in the statistics of the library
         */
        void answer(Library& library, bool knewIt);

        /**
         * @brief Stops the session early, it shows the summary of the cards answered so far
         */
        void end();

        /**
         * @brief Back to no session at all
         */
        void close();

    private:
        void begin(std::vector<Card> cards);
    };

}

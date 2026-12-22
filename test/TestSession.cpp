#include <gtest/gtest.h>
#include <WordPlay/Session.hpp>

using namespace WordPlay;

namespace {

    Library makeLibrary() {
        Library library;
        library.addChapter("A");
        library.addWord(0, {"hola", "hello"});
        library.addWord(0, {"adios", "goodbye"});
        library.addChapter("B");
        library.addWord(1, {"hola", "hello"}); // In both chapters
        library.addWord(1, {"gracias", "thanks"});
        library.config.shuffle = false;
        return library;
    }

}

TEST(TestSession, DeckPerMode) {
    Library library = makeLibrary();
    library.config.mode = static_cast<int>(GameMode::SpanishToEnglish);
    std::vector<Card> deck = buildDeck(library);
    ASSERT_EQ(deck.size(), 3); // hola only once
    EXPECT_EQ(deck[0].prompt, "hola");
    EXPECT_EQ(deck[0].answer, "hello");
    EXPECT_EQ(deck[2].prompt, "gracias");

    library.config.mode = static_cast<int>(GameMode::EnglishToSpanish);
    deck = buildDeck(library);
    ASSERT_EQ(deck.size(), 3);
    EXPECT_EQ(deck[0].prompt, "hello");
    EXPECT_EQ(deck[0].direction, Direction::EnglishToSpanish);
    EXPECT_EQ(deck[0].key, "hola = hello");
    EXPECT_EQ(deck[0].describe(), "hola = hello");

    library.config.mode = static_cast<int>(GameMode::Mixed);
    EXPECT_EQ(buildDeck(library).size(), 6);
    EXPECT_EQ(countCards(library), 6);
}

TEST(TestSession, DeckOnlyHasSelectedChapters) {
    Library library = makeLibrary();
    library.config.mode = static_cast<int>(GameMode::SpanishToEnglish);
    library.chapters[0].selected = false;
    const std::vector<Card> deck = buildDeck(library);
    ASSERT_EQ(deck.size(), 2);
    EXPECT_EQ(deck[0].prompt, "hola");
    EXPECT_EQ(deck[1].prompt, "gracias");

    library.setAllSelected(false);
    EXPECT_EQ(countCards(library), 0);
}

TEST(TestSession, DeckHardOnly) {
    Library library = makeLibrary();
    library.config.mode = static_cast<int>(GameMode::SpanishToEnglish);
    library.config.hardOnly = true;
    library.stats["adios = goodbye"] = {0, 2};
    library.stats["hola = hello"] = {5, 1};
    const std::vector<Card> deck = buildDeck(library);
    ASSERT_EQ(deck.size(), 1);
    EXPECT_EQ(deck[0].prompt, "adios");
}

TEST(TestSession, SessionLength) {
    GameConfig config;
    EXPECT_EQ(sessionLength(config, 12), 12);
    config.maxCards = 5;
    EXPECT_EQ(sessionLength(config, 12), 5);
    EXPECT_EQ(sessionLength(config, 3), 3);
}

TEST(TestSession, StartRespectsMaxCards) {
    Library library = makeLibrary();
    library.config.shuffle = true;
    library.config.maxCards = 4;
    Session session;
    ASSERT_TRUE(session.start(library));
    EXPECT_TRUE(session.active);
    EXPECT_EQ(session.deck.size(), 4);
    EXPECT_EQ(session.initialSize, 4);
}

TEST(TestSession, StartWithoutCards) {
    Library library;
    Session session;
    EXPECT_FALSE(session.start(library));
    EXPECT_FALSE(session.active);
}

TEST(TestSession, AnswerFlow) {
    Library library = makeLibrary();
    library.config.mode = static_cast<int>(GameMode::SpanishToEnglish);
    Session session;
    ASSERT_TRUE(session.start(library));
    ASSERT_EQ(session.deck.size(), 3);

    session.answer(library, true); // Not revealed yet, ignored
    EXPECT_EQ(session.position, 0);

    session.reveal();
    session.answer(library, true);  // hola
    session.reveal();
    session.answer(library, false); // adios, comes back at the end
    session.reveal();
    session.answer(library, true);  // gracias
    EXPECT_EQ(session.correct, 2);
    EXPECT_EQ(session.missed, 1);
    EXPECT_FALSE(session.finished());
    EXPECT_EQ(session.current().prompt, "adios");

    session.reveal();
    session.answer(library, false); // adios again, only listed once as missed
    session.reveal();
    session.answer(library, true);
    EXPECT_TRUE(session.finished());
    ASSERT_EQ(session.missedCards.size(), 1);
    EXPECT_EQ(session.missedCards[0].prompt, "adios");

    EXPECT_EQ(library.stats.at("hola = hello").correct, 1);
    EXPECT_EQ(library.stats.at("adios = goodbye").missed, 2);
    EXPECT_EQ(library.stats.at("adios = goodbye").correct, 1);

    ASSERT_TRUE(session.practiceMissed(library));
    EXPECT_EQ(session.deck.size(), 1);
    EXPECT_EQ(session.correct, 0);
    EXPECT_TRUE(session.missedCards.empty());
}

TEST(TestSession, EndAndClose) {
    Library library = makeLibrary();
    Session session;
    session.start(library);
    session.end();
    EXPECT_TRUE(session.finished());
    EXPECT_FALSE(session.practiceMissed(library));
    session.close();
    EXPECT_FALSE(session.active);
    EXPECT_TRUE(session.deck.empty());
}

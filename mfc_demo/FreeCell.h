#pragma once

#include <vector>
#include <stack>
#include <algorithm>
#include <random>
#include <ctime>

enum Suit {
    SPADE = 0,
    HEART = 1,
    DIAMOND = 2,
    CLUB = 3
};

enum CardValue {
    ACE = 1,
    TWO = 2,
    THREE = 3,
    FOUR = 4,
    FIVE = 5,
    SIX = 6,
    SEVEN = 7,
    EIGHT = 8,
    NINE = 9,
    TEN = 10,
    JACK = 11,
    QUEEN = 12,
    KING = 13
};

struct Card {
    Suit suit;
    CardValue value;
    bool faceUp;

    Card() : suit(SPADE), value(ACE), faceUp(true) {}
    Card(Suit s, CardValue v) : suit(s), value(v), faceUp(true) {}

    bool IsRed() const {
        return (suit == HEART || suit == DIAMOND);
    }

    bool IsBlack() const {
        return !IsRed();
    }
};

enum class GameState {
    NOT_STARTED,
    PLAYING,
    WON,
    LOST
};

struct SelectedCard {
    int sourceType;
    int sourceIndex;
    int cardCount;
    std::vector<Card> cards;
};

class FreeCellGame {
public:
    FreeCellGame();
    ~FreeCellGame();

    void NewGame();
    bool IsGameWon() const;
    GameState GetState() const { return m_state; }

    std::vector<Card>& GetColumn(int col);
    Card* GetFreeCell(int index);
    Card* GetFoundation(int index);

    bool CanMoveToColumn(const std::vector<Card>& movingCards, int targetCol) const;
    bool CanMoveToFreeCell(const Card& card, int freeCellIndex) const;
    bool CanMoveToFoundation(const Card& card, int foundationIndex) const;

    bool MoveFromColumnToColumn(int srcCol, int srcCardIndex, int targetCol);
    bool MoveFromColumnToFreeCell(int srcCol, int srcCardIndex, int freeCellIndex);
    bool MoveFromColumnToFoundation(int srcCol, int srcCardIndex, int foundationIndex);
    bool MoveFromFreeCellToColumn(int freeCellIndex, int targetCol);
    bool MoveFromFreeCellToFoundation(int freeCellIndex, int foundationIndex);
    bool MoveFromFoundationToColumn(int foundationIndex, int targetCol);

    void AutoMoveToFoundation();

    int GetColumnCount() const { return 8; }
    int GetFreeCellCount() const { return 4; }
    int GetFoundationCount() const { return 4; }

private:
    std::vector<Card> m_columns[8];
    Card* m_freeCells[4];
    Card* m_foundations[4];
    GameState m_state;

    void ClearGame();
    void CreateDeck();
    void ShuffleDeck();
    void DealCards();
    bool CanPlaceOnColumn(const Card& bottomCard, const Card& topCard) const;
    int GetMaxMovableCards(int targetFreeCells, int emptyCols) const;
    bool CheckAutoMoveConstraint(int newCardValue, int suit);
};

#include "framework.h"
#include "FreeCell.h"

FreeCellGame::FreeCellGame() {
    for (int i = 0; i < 4; i++) {
        m_freeCells[i] = nullptr;
        m_foundations[i] = nullptr;
    }
    m_state = GameState::NOT_STARTED;
}

FreeCellGame::~FreeCellGame() {
    ClearGame();
}

void FreeCellGame::ClearGame() {
    for (int i = 0; i < 8; i++) {
        m_columns[i].clear();
    }
    for (int i = 0; i < 4; i++) {
        if (m_freeCells[i] != nullptr) {
            delete m_freeCells[i];
            m_freeCells[i] = nullptr;
        }
        if (m_foundations[i] != nullptr) {
            delete m_foundations[i];
            m_foundations[i] = nullptr;
        }
    }
}

void FreeCellGame::CreateDeck() {
    ClearGame();
    for (int suit = 0; suit < 4; suit++) {
        for (int value = 1; value <= 13; value++) {
            Card card(static_cast<Suit>(suit), static_cast<CardValue>(value));
            card.faceUp = true;
            m_columns[0].push_back(card);
        }
    }
}

void FreeCellGame::ShuffleDeck() {
    std::vector<Card> deck;
    for (int i = 0; i < 8; i++) {
        for (auto& card : m_columns[i]) {
            deck.push_back(card);
        }
        m_columns[i].clear();
    }

    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(deck.begin(), deck.end(), g);

    for (size_t i = 0; i < deck.size(); i++) {
        int col = i % 8;
        m_columns[col].push_back(deck[i]);
    }
}

void FreeCellGame::DealCards() {
}

void FreeCellGame::NewGame() {
    CreateDeck();
    ShuffleDeck();
    DealCards();
    m_state = GameState::PLAYING;
}

bool FreeCellGame::IsGameWon() const {
    for (int i = 0; i < 4; i++) {
        if (m_foundations[i] == nullptr || m_foundations[i]->value != KING) {
            return false;
        }
    }
    return true;
}

std::vector<Card>& FreeCellGame::GetColumn(int col) {
    return m_columns[col];
}

Card* FreeCellGame::GetFreeCell(int index) {
    return m_freeCells[index];
}

Card* FreeCellGame::GetFoundation(int index) {
    return m_foundations[index];
}

bool FreeCellGame::CanPlaceOnColumn(const Card& bottomCard, const Card& topCard) const {
    if (bottomCard.IsRed() == topCard.IsRed()) {
        return false;
    }
    return (bottomCard.value - 1 == topCard.value);
}

int FreeCellGame::GetMaxMovableCards(int targetFreeCells, int emptyCols) const {
    int availableFreeCells = 0;
    for (int i = 0; i < 4; i++) {
        if (m_freeCells[i] == nullptr) {
            availableFreeCells++;
        }
    }

    int emptyColumns = 0;
    for (int i = 0; i < 8; i++) {
        if (m_columns[i].empty()) {
            emptyColumns++;
        }
    }

    return (availableFreeCells + 1) * (emptyColumns + 1);
}

bool FreeCellGame::CanMoveToColumn(const std::vector<Card>& movingCards, int targetCol) const {
    if (movingCards.empty()) {
        return false;
    }

    if (m_columns[targetCol].empty()) {
        return true;
    }

    const Card& targetBottom = m_columns[targetCol].back();
    const Card& movingTop = movingCards.front();

    return CanPlaceOnColumn(targetBottom, movingTop);
}

bool FreeCellGame::CanMoveToFreeCell(const Card& card, int freeCellIndex) const {
    return (m_freeCells[freeCellIndex] == nullptr);
}

bool FreeCellGame::CanMoveToFoundation(const Card& card, int foundationIndex) const {
    if (m_foundations[foundationIndex] == nullptr) {
        return (card.value == ACE);
    }

    const Card& foundationTop = *m_foundations[foundationIndex];
    return (card.suit == foundationTop.suit && card.value == foundationTop.value + 1);
}

bool FreeCellGame::MoveFromColumnToColumn(int srcCol, int srcCardIndex, int targetCol) {
    if (srcCardIndex < 0 || srcCardIndex >= static_cast<int>(m_columns[srcCol].size())) {
        return false;
    }

    std::vector<Card> movingCards;
    for (size_t i = srcCardIndex; i < m_columns[srcCol].size(); i++) {
        movingCards.push_back(m_columns[srcCol][i]);
    }

    if (!CanMoveToColumn(movingCards, targetCol)) {
        return false;
    }

    for (size_t i = 0; i < movingCards.size(); i++) {
        m_columns[srcCol].pop_back();
    }

    for (const auto& card : movingCards) {
        m_columns[targetCol].push_back(card);
    }

    return true;
}

bool FreeCellGame::MoveFromColumnToFreeCell(int srcCol, int srcCardIndex, int freeCellIndex) {
    if (m_columns[srcCol].empty() || m_freeCells[freeCellIndex] != nullptr) {
        return false;
    }

    if (srcCardIndex != static_cast<int>(m_columns[srcCol].size() - 1)) {
        return false;
    }

    Card card = m_columns[srcCol].back();
    m_columns[srcCol].pop_back();
    m_freeCells[freeCellIndex] = new Card(card);

    return true;
}

bool FreeCellGame::MoveFromColumnToFoundation(int srcCol, int srcCardIndex, int foundationIndex) {
    if (m_columns[srcCol].empty()) {
        return false;
    }

    if (srcCardIndex != static_cast<int>(m_columns[srcCol].size() - 1)) {
        return false;
    }

    Card card = m_columns[srcCol].back();

    if (!CanMoveToFoundation(card, foundationIndex)) {
        return false;
    }

    m_columns[srcCol].pop_back();

    if (m_foundations[foundationIndex] != nullptr) {
        delete m_foundations[foundationIndex];
    }
    m_foundations[foundationIndex] = new Card(card);

    return true;
}

bool FreeCellGame::MoveFromFreeCellToColumn(int freeCellIndex, int targetCol) {
    if (m_freeCells[freeCellIndex] == nullptr) {
        return false;
    }

    std::vector<Card> movingCards;
    movingCards.push_back(*m_freeCells[freeCellIndex]);

    if (!CanMoveToColumn(movingCards, targetCol)) {
        return false;
    }

    m_columns[targetCol].push_back(*m_freeCells[freeCellIndex]);
    delete m_freeCells[freeCellIndex];
    m_freeCells[freeCellIndex] = nullptr;

    return true;
}

bool FreeCellGame::MoveFromFreeCellToFoundation(int freeCellIndex, int foundationIndex) {
    if (m_freeCells[freeCellIndex] == nullptr) {
        return false;
    }

    Card card = *m_freeCells[freeCellIndex];

    if (!CanMoveToFoundation(card, foundationIndex)) {
        return false;
    }

    if (m_foundations[foundationIndex] != nullptr) {
        delete m_foundations[foundationIndex];
    }
    m_foundations[foundationIndex] = new Card(card);

    delete m_freeCells[freeCellIndex];
    m_freeCells[freeCellIndex] = nullptr;

    return true;
}

bool FreeCellGame::MoveFromFoundationToColumn(int foundationIndex, int targetCol) {
    if (m_foundations[foundationIndex] == nullptr) {
        return false;
    }

    std::vector<Card> movingCards;
    movingCards.push_back(*m_foundations[foundationIndex]);

    if (!CanMoveToColumn(movingCards, targetCol)) {
        return false;
    }

    m_columns[targetCol].push_back(*m_foundations[foundationIndex]);

    CardValue currentValue = m_foundations[foundationIndex]->value;
    Suit suit = m_foundations[foundationIndex]->suit;

    delete m_foundations[foundationIndex];

    if (currentValue == ACE) {
        m_foundations[foundationIndex] = nullptr;
    }
    else {
        m_foundations[foundationIndex] = new Card(suit, static_cast<CardValue>(currentValue - 1));
    }

    return true;
}

bool FreeCellGame::CheckAutoMoveConstraint(int newCardValue, int suit) {
    int minValue = KING;
    int maxValue = ACE;
    int nonEmptyCount = 0;

    for (int i = 0; i < 4; i++) {
        if (m_foundations[i] != nullptr) {
            nonEmptyCount++;
            if (m_foundations[i]->value < minValue) {
                minValue = m_foundations[i]->value;
            }
            if (m_foundations[i]->value > maxValue) {
                maxValue = m_foundations[i]->value;
            }
        }
    }

    if (nonEmptyCount == 0) {
        if (newCardValue == ACE) {
            return true;
        }
        return false;
    }

    int newMin = minValue;
    int newMax = maxValue;

    int currentSuitValue = ACE - 1;
    if (m_foundations[suit] != nullptr) {
        currentSuitValue = m_foundations[suit]->value;
    }

    if (newCardValue < newMin) {
        newMin = newCardValue;
    }
    if (newCardValue > newMax) {
        newMax = newCardValue;
    }

    int gap = newMax - newMin;

    return (gap <= 2);
}

void FreeCellGame::AutoMoveToFoundation() {
    bool moved = true;
    while (moved) {
        moved = false;

        for (int i = 0; i < 4; i++) {
            if (m_freeCells[i] != nullptr) {
                Card card = *m_freeCells[i];
                int foundationIdx = card.suit;
                if (CanMoveToFoundation(card, foundationIdx) && 
                    CheckAutoMoveConstraint(card.value, foundationIdx)) {
                    if (m_foundations[foundationIdx] != nullptr) {
                        delete m_foundations[foundationIdx];
                    }
                    m_foundations[foundationIdx] = new Card(card);
                    delete m_freeCells[i];
                    m_freeCells[i] = nullptr;
                    moved = true;
                }
            }
        }

        for (int col = 0; col < 8; col++) {
            if (!m_columns[col].empty()) {
                Card card = m_columns[col].back();
                int foundationIdx = card.suit;
                if (CanMoveToFoundation(card, foundationIdx) &&
                    CheckAutoMoveConstraint(card.value, foundationIdx)) {
                    if (m_foundations[foundationIdx] != nullptr) {
                        delete m_foundations[foundationIdx];
                    }
                    m_foundations[foundationIdx] = new Card(card);
                    m_columns[col].pop_back();
                    moved = true;
                }
            }
        }
    }
}

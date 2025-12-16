#pragma once
#include <vector>
#include "Card.h"
#include "BustException.h"

class Hand {
    std::vector<Card> cards;
public:
    void addCard(const Card& c) { cards.push_back(c); }

    int  total() const;
    void clear() { cards.clear(); }

    const std::vector<Card>& getCards() const { return cards; }

    // >>> ƒќЅј¬№ Ќ»∆≈ <<<

    // ќсобый вариант: пара тузов
    bool isPairOfAces() const {
        return cards.size() == 2 &&
            cards[0].getRank() == Rank::Ace &&
            cards[1].getRank() == Rank::Ace;
    }

    // ќбычный блэкджек (две карты на 21)
    bool isBlackjack() const {
        return cards.size() == 2 && total() == 21;
    }

    // ƒл€ сплита: две карты одного ранга
    bool canSplit() const {
        return cards.size() == 2 &&
            cards[0].getRank() == cards[1].getRank();
    }
};

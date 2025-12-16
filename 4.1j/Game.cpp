#include "Game.h"
#include <iostream>

static int g_balance = 10000;

Game::Game()
    : player("Игрок")
{
    for (int i = 0; i < 4; ++i)
        decks[i].shuffle();
}

Deck& Game::chooseDeck() {
    for (int i = 0; i < 4; ++i)
        if (!decks[i].empty())
            return decks[i];
    return decks[0];
}

void Game::printDeckSizes() {
    std::cout << "Колоды: ";
    for (int i = 0; i < 4; ++i)
        std::cout << "[" << decks[i].sizeLeft() << "] ";
    std::cout << "\n";
}

void Game::playRound() {
    int bet = 0;
    std::cout << "Ваша ставка? ";
    std::cin >> bet;
    if (bet <= 0 || bet > g_balance) {
        std::cout << "Неверная ставка.\n";
        return;
    }

    player.getHand().clear();
    dealer.getHand().clear();

    // ----- начальная раздача: игрок, дилер, игрок, дилер -----
    Deck& d0 = chooseDeck();
    player.takeCard(d0.deal());

    Deck& d1 = chooseDeck();
    dealer.takeCard(d1.deal());

    Deck& d2 = chooseDeck();
    player.takeCard(d2.deal());

    Deck& d3 = chooseDeck();
    dealer.takeCard(d3.deal());

    printDeckSizes();

    std::cout << "Дилер: "
        << dealer.getHand().getCards()[0]
        << " ??\n";

    std::cout << "Вы: ";
    for (auto const& c : player.getHand().getCards())
        std::cout << c << " ";
    std::cout << "\n";

    // ====== ОСОБЫЙ ВАРИАНТ: ПАРА ТУЗОВ + БЛЭКДЖЕК ======

    bool playerPairAces = false;
    bool dealerPairAces = false;
    bool playerBJ = false;
    bool dealerBJ = false;

    try {
        playerPairAces = player.getHand().isPairOfAces();
        dealerPairAces = dealer.getHand().isPairOfAces();
        playerBJ = player.getHand().isBlackjack();
        dealerBJ = dealer.getHand().isBlackjack();
    }
    catch (const BustException&) {
        // тут перебора быть не должно, всего две карты
    }

    // 1) особый случай: пара тузов
    if (playerPairAces && !dealerPairAces) {
        std::cout << "У вас пара тузов! Особый блэкджек.\n";
        g_balance += bet;
        std::cout << "Выигрыш: " << bet
            << ". Всего: " << g_balance << ".\n";
        return;
    }
    if (!playerPairAces && dealerPairAces) {
        std::cout << "У дилера пара тузов. Вы проиграли.\n";
        g_balance -= bet;
        std::cout << "Потеря: " << bet
            << ". Всего: " << g_balance << ".\n";
        return;
    }
    if (playerPairAces && dealerPairAces) {
        std::cout << "У обоих пара тузов. Ничья.\n";
        std::cout << "Баланс: " << g_balance << ".\n";
        return;
    }

    // 2) обычный блэкджек (21 из двух карт)
    if (playerBJ && !dealerBJ) {
        std::cout << "Блэкджек у игрока!\n";
        g_balance += bet;
        std::cout << "Выигрыш: " << bet
            << ". Всего: " << g_balance << ".\n";
        return;
    }
    if (!playerBJ && dealerBJ) {
        std::cout << "Блэкджек у дилера.\n";
        g_balance -= bet;
        std::cout << "Потеря: " << bet
            << ". Всего: " << g_balance << ".\n";
        return;
    }
    if (playerBJ && dealerBJ) {
        std::cout << "Блэкджек у обоих. Ничья.\n";
        std::cout << "Баланс: " << g_balance << ".\n";
        return;
    }

    // ====== СПЛИТ (одна рука -> две) ======

    bool hasSplit = false;
    Hand splitHand;   // вторая рука игрока

    if (player.getHand().canSplit()) {
        std::cout << "У вас пара одинаковых карт. Сделать сплит? (1 - да, 2 - нет): ";
        int ch;
        std::cin >> ch;
        if (ch == 1) {
            hasSplit = true;

            // переносим вторую карту во вторую руку
            auto& cards = const_cast<std::vector<Card>&>(player.getHand().getCards());
            splitHand.addCard(cards.back());
            cards.pop_back();

            // добираем по одной карте в каждую руку
            Deck& dA = chooseDeck();
            player.takeCard(dA.deal());
            Deck& dB = chooseDeck();
            splitHand.addCard(dB.deal());

            std::cout << "Первая рука: ";
            for (auto& c : player.getHand().getCards()) std::cout << c << " ";
            std::cout << "\nВторая рука: ";
            for (auto& c : splitHand.getCards()) std::cout << c << " ";
            std::cout << "\n";
        }
    }

    // ====== ХОД ИГРОКА (возможны 1 или 2 руки) ======

    auto playOneHand = [&](Hand& h, const std::string& title, bool& bustFlag) {
        while (true) {
            int total;
            try {
                total = h.total();
            }
            catch (const BustException&) {
                std::cout << title << ": перебор!\n";
                bustFlag = true;
                break;
            }

            std::cout << title << " (" << total << "). 1 - хватит, 2 - ещё: ";
            int choice;
            std::cin >> choice;
            if (choice == 1) break;
            if (choice == 2) {
                Deck& d = chooseDeck();
                Card c = d.deal();
                h.addCard(c);
                printDeckSizes();
                std::cout << title << " берёт: " << c << "\n";

                std::cout << title << ": ";
                for (auto const& k : h.getCards())
                    std::cout << k << " ";
                std::cout << "\n";
            }
        }
        };

    bool bustMain = false;
    bool bustSplit = false;

    if (!hasSplit) {
        playOneHand(player.getHand(), "Ваша рука", bustMain);
        if (bustMain) {
            g_balance -= bet;
            std::cout << "Вы проиграли.\n";
            std::cout << "Вы потеряли: " << bet
                << ". Всего: " << g_balance << ".\n";
            return;
        }
    }
    else {
        std::cout << "Играем первую руку.\n";
        playOneHand(player.getHand(), "Рука 1", bustMain);
        std::cout << "Играем вторую руку.\n";
        playOneHand(splitHand, "Рука 2", bustSplit);

        if (bustMain && bustSplit) {
            g_balance -= bet * 2; // считать, что при сплите ставка удваивается
            std::cout << "Обе руки с перебором. Вы проиграли две ставки.\n";
            std::cout << "Баланс: " << g_balance << ".\n";
            return;
        }
    }

    // ====== ХОД ДИЛЕРА ======

    std::cout << "Колоды: ";
    printDeckSizes();

    std::cout << "Дилер: ";
    for (auto const& c : dealer.getHand().getCards())
        std::cout << c << " ";
    std::cout << "\n";

    try {
        while (dealer.wantsCard(dealer.getHand().total())) {
            Deck& d = chooseDeck();
            Card c = d.deal();
            dealer.takeCard(c);
            std::cout << "Дилер берет: " << c << "\n";
        }
    }
    catch (const BustException&) {
        std::cout << "Перебор у дилера!\n";
        // если сплита нет — выигрывает одна ставка
        if (!hasSplit || (hasSplit && !bustMain && bustSplit) ||
            (hasSplit && bustMain && !bustSplit)) {
            std::cout << "Поздравляем! Вы выиграли!\n";
            g_balance += bet;
            std::cout << "Ваш выигрыш: " << bet
                << ". Всего: " << g_balance << ".\n";
        }
        else if (hasSplit && !bustMain && !bustSplit) {
            // обе руки живы – считаем, что выигрывают обе
            std::cout << "Поздравляем! Обе руки выиграли!\n";
            g_balance += bet * 2;
            std::cout << "Ваш выигрыш: " << bet * 2
                << ". Всего: " << g_balance << ".\n";
        }
        return;
    }

    int dt;
    try {
        dt = dealer.getHand().total();
    }
    catch (const BustException&) {
        std::cout << "Ошибка подсчёта у дилера.\n";
        return;
    }

    // ====== СРАВНЕНИЕ ОЧКОВ ======

    if (!hasSplit) {
        int pt;
        try {
            pt = player.getHand().total();
        }
        catch (const BustException&) {
            std::cout << "Ошибка подсчёта.\n";
            return;
        }

        if (pt > dt) {
            std::cout << "Поздравляем! Вы выиграли!\n";
            g_balance += bet;
            std::cout << "Ваш выигрыш: " << bet
                << ". Всего: " << g_balance << ".\n";
        }
        else if (pt < dt) {
            std::cout << "Вы проиграли.\n";
            g_balance -= bet;
            std::cout << "Вы потеряли: " << bet
                << ". Всего: " << g_balance << ".\n";
        }
        else {
            std::cout << "Ровно (ничья).\n";
            std::cout << "Всего: " << g_balance << ".\n";
        }
    }
    else {
        int p1 = bustMain ? -1 : player.getHand().total();
        int p2 = bustSplit ? -1 : splitHand.total();

        int winCount = 0;
        int loseCount = 0;

        auto cmpOne = [&](int pt) {
            if (pt < 0) return; // рука с перебором
            if (pt > dt) winCount++;
            else if (pt < dt) loseCount++;
            };

        cmpOne(p1);
        cmpOne(p2);

        int delta = (winCount - loseCount) * bet;
        if (delta > 0) {
            std::cout << "Итог по двум рукам: общий выигрыш " << delta << ".\n";
            g_balance += delta;
        }
        else if (delta < 0) {
            std::cout << "Итог по двум рукам: общий проигрыш " << -delta << ".\n";
            g_balance += delta; // delta отрицательное
        }
        else {
            std::cout << "Итог по двум рукам: в ноль.\n";
        }
        std::cout << "Текущий баланс: " << g_balance << ".\n";
    }
}

#include "order_book.hpp"
#include <cassert>
#include <iostream>
#include <stdexcept>

namespace {

// Helpers so each test reads clearly
AddResult buy(OrderBook& book, double price, int qty) {
    return book.addOrder({OrderType::BUY, price, qty, 0, 0});
}

AddResult sell(OrderBook& book, double price, int qty) {
    return book.addOrder({OrderType::SELL, price, qty, 0, 0});
}

void expectTrade(const Trade& t, double price, int qty) {
    assert(t.price == price);
    assert(t.quantity == qty);
}

template <typename F>
void expectInvalid(F f) {
    bool threw = false;
    try { f(); } catch (const std::invalid_argument&) { threw = true; }
    assert(threw);
}

void testIdsAreUnique() {
    OrderBook book;
    assert(buy(book, 100, 1).orderId != buy(book, 100, 1).orderId);
}

void testNoTradeWhenPricesDoNotCross() {
    OrderBook book;
    assert(buy(book, 99, 5).trades.empty());
    assert(sell(book, 101, 5).trades.empty());
}

void testExactFillEmptiesBothOrders() {
    OrderBook book;
    sell(book, 100, 5);
    auto r = buy(book, 100, 5);
    assert(r.trades.size() == 1);
    expectTrade(r.trades[0], 100, 5);
    assert(buy(book, 100, 1).trades.empty());
    assert(sell(book, 101, 1).trades.empty());
}

void testPartialFillLeavesRemainder() {
    OrderBook book;
    sell(book, 100, 10);
    expectTrade(buy(book, 100, 4).trades.at(0), 100, 4);
    auto r = buy(book, 100, 10);
    assert(r.trades.size() == 1);
    expectTrade(r.trades[0], 100, 6);
    // The unfilled 4 should now be resting as a buy
    expectTrade(sell(book, 100, 4).trades.at(0), 100, 4);
}

void testRestingPriceIsUsed() {
    OrderBook a;
    buy(a, 101, 5);
    expectTrade(sell(a, 99, 5).trades.at(0), 101, 5);

    OrderBook b;
    sell(b, 99, 5);
    expectTrade(buy(b, 101, 5).trades.at(0), 99, 5);
}

void testBuySweepsBestPricesFirst() {
    OrderBook book;
    sell(book, 102, 3);
    sell(book, 100, 3);
    sell(book, 101, 3);
    auto r = buy(book, 102, 8);
    assert(r.trades.size() == 3);
    expectTrade(r.trades[0], 100, 3);
    expectTrade(r.trades[1], 101, 3);
    expectTrade(r.trades[2], 102, 2);
}

void testSellSweepsBestPricesFirst() {
    OrderBook book;
    buy(book, 98, 3);
    buy(book, 100, 3);
    auto r = sell(book, 98, 6);
    assert(r.trades.size() == 2);
    expectTrade(r.trades[0], 100, 3);
    expectTrade(r.trades[1], 98, 3);
}

void testSamePriceFillsInArrivalOrder() {
    OrderBook book;
    auto first = sell(book, 100, 2);
    auto second = sell(book, 100, 3);
    auto r = buy(book, 100, 2);  // should consume only the first
    assert(r.trades.size() == 1);
    book.cancelOrder(first.orderId);   // already filled, so no effect
    book.cancelOrder(second.orderId);  // still resting, so removed
    assert(buy(book, 100, 1).trades.empty());
}

void testCancelRemovesOrder() {
    OrderBook book;
    auto b = buy(book, 100, 5);
    book.cancelOrder(b.orderId);
    assert(sell(book, 100, 5).trades.empty());
}

void testCancelUnknownIdDoesNothing() {
    OrderBook book;
    buy(book, 100, 5);
    book.cancelOrder(999);
    expectTrade(sell(book, 100, 5).trades.at(0), 100, 5);
}

// Amends the first of two same-price sells, then checks who fills first.
// A buy of 2 fills one order; cancelling the other tells us which is left.
void checkPriorityAfterAmend(int newQty, bool keepsPlace) {
    OrderBook book;
    auto a = sell(book, 100, 5);
    auto b = sell(book, 100, 2);
    book.amendOrder(a.orderId, 100, newQty);
    buy(book, 100, 2);
    // If A kept its place, B is untouched; otherwise B was filled
    book.cancelOrder(keepsPlace ? b.orderId : a.orderId);
    auto r = buy(book, 100, 100);
    if (keepsPlace) {
        assert(r.trades.size() == 1);
        expectTrade(r.trades[0], 100, newQty - 2);
    } else {
        assert(r.trades.empty());
    }
}

void testReducingQuantityKeepsPriority() {
    checkPriorityAfterAmend(4, true);
}

void testIncreasingQuantityLosesPriority() {
    OrderBook book;
    auto a = sell(book, 100, 5);
    auto b = sell(book, 100, 2);
    book.amendOrder(a.orderId, 100, 8);
    buy(book, 100, 2);                // should fill B, not A
    book.cancelOrder(b.orderId);      // no effect if B is gone
    expectTrade(buy(book, 100, 100).trades.at(0), 100, 8);
}

void testAmendBuyPriceCanTrade() {
    OrderBook book;
    sell(book, 105, 5);
    auto b = buy(book, 101, 5);
    auto trades = book.amendOrder(b.orderId, 106, 5);
    assert(trades.size() == 1);
    expectTrade(trades[0], 105, 5);   // the sell was resting
}

void testAmendSellPriceCanTrade() {
    OrderBook book;
    buy(book, 101, 5);
    auto s = sell(book, 105, 5);
    auto trades = book.amendOrder(s.orderId, 99, 5);
    assert(trades.size() == 1);
    expectTrade(trades[0], 101, 5);   // the buy was resting
}

void testInvalidInputThrows() {
    OrderBook book;
    expectInvalid([&] { buy(book, 100, 0); });
    expectInvalid([&] { buy(book, 100, -1); });
    expectInvalid([&] { sell(book, 0, 5); });
    auto b = buy(book, 100, 5);
    expectInvalid([&] { book.amendOrder(b.orderId, 100, 0); });
    expectInvalid([&] { book.amendOrder(b.orderId, -1, 5); });
    expectInvalid([&] { book.amendOrder(999, 100, 5); });
}

}  // namespace

int main() {
    testIdsAreUnique();
    testNoTradeWhenPricesDoNotCross();
    testExactFillEmptiesBothOrders();
    testPartialFillLeavesRemainder();
    testRestingPriceIsUsed();
    testBuySweepsBestPricesFirst();
    testSellSweepsBestPricesFirst();
    testSamePriceFillsInArrivalOrder();
    testCancelRemovesOrder();
    testCancelUnknownIdDoesNothing();
    testReducingQuantityKeepsPriority();
    testIncreasingQuantityLosesPriority();
    testAmendBuyPriceCanTrade();
    testAmendSellPriceCanTrade();
    testInvalidInputThrows();
    std::cout << "All tests passed\n";
}
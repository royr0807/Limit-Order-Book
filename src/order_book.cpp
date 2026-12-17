#include "order_book.hpp"
#include <stdexcept>
#include <algorithm>

std::vector<Trade> OrderBook::matchOrders() {
    std::vector<Trade> trades;

    while (!bids.empty() && !asks.empty()) {
        int bestBuyPrice = bids.begin()->first;
        int bestSellPrice = asks.begin()->first;
        if (bestBuyPrice < bestSellPrice) {
            return trades;
        }
        Order& buy = bids.begin()->second.front();
        Order& sell = asks.begin()->second.front();
        int fillQuantity = std::min(buy.quantity, sell.quantity);
        double tradePrice = buy.sequence < sell.sequence ? buy.price : sell.price;
        Trade trade{tradePrice, fillQuantity};
        trades.push_back(trade);
        buy.quantity -= fillQuantity;
        sell.quantity -= fillQuantity;
        if (buy.quantity == 0) removeOrder(buy.id);
        if (sell.quantity == 0) removeOrder(sell.id);
    }

    return trades;
}

AddResult OrderBook::addOrder(const Order& order) {
    if (order.quantity <= 0 || order.price <= 0) {
        throw std::invalid_argument("Order quantity and price must be greater than zero.");
    }
    Order newOrder = order;
    newOrder.id = nextOrderId++;
    newOrder.sequence = nextSequence++;
    insertOrder(newOrder);
    return {newOrder.id, matchOrders()};
}

void OrderBook::cancelOrder(int orderId) {
    removeOrder(orderId);
}

std::vector<Trade> OrderBook::amendOrder(int orderId, double newPrice, int newQuantity) {
    if (newQuantity <= 0 || newPrice <= 0) {
        throw std::invalid_argument("Order quantity and price must be greater than zero.");
    }
    auto it = index.find(orderId);
    if (it == index.end()) throw std::invalid_argument("Order not found");
    Order& current = *it->second.it;
    if (newPrice == current.price && newQuantity <= current.quantity) {
        current.quantity = newQuantity;
        return matchOrders();
    }
    Order order(current.type, newPrice, newQuantity, current.id, nextSequence++);
    removeOrder(current.id);
    insertOrder(order);
    return matchOrders();
}

void OrderBook::insertOrder(const Order& order) {
    bool buy = true;
    if (order.type == OrderType::SELL) buy = false;
    if (buy) {
        bids[order.price].push_back(order);
        Location loc{OrderType::BUY, order.price, std::prev(bids[order.price].end())};
        index[order.id] = loc;
    }
    else {
        asks[order.price].push_back(order);
        Location loc{OrderType::SELL, order.price, std::prev(asks[order.price].end())};
        index[order.id] = loc;
    }
}
void OrderBook::removeOrder(int orderId) {
    auto it = index.find(orderId);
    if (it == index.end()) return;
    Location loc = index[orderId];
    index.erase(orderId);
    if (loc.side == OrderType::BUY) {
        auto bid = bids.find(loc.price);
        bid->second.erase(loc.it);
        if (bid->second.empty()) bids.erase(bid);
    }
    else {
        auto ask = asks.find(loc.price);
        ask->second.erase(loc.it);
        if (ask->second.empty()) asks.erase(ask);
    }
}
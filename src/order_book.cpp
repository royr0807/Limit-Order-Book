#include "order_book.hpp"
#include <stdexcept>
#include <algorithm>

std::vector<Trade> OrderBook::matchOrders() {
    std::vector<Trade> trades;

    while (!buyOrders.empty() && !sellOrders.empty()) {
        int maxBuyIndex = 0;
        int minSellIndex = 0;
        for (int i = 0; i < buyOrders.size(); ++i) {
            if (buyOrders[i].price > buyOrders[maxBuyIndex].price) {
                maxBuyIndex = i;
            }
        }
        for (int i = 0; i < sellOrders.size(); ++i) {
            if (sellOrders[i].price < sellOrders[minSellIndex].price) {
                minSellIndex = i;
            }
        }
        if (buyOrders[maxBuyIndex].price < sellOrders[minSellIndex].price) {
            return trades;
        }
        int fillQuantity = std::min(buyOrders[maxBuyIndex].quantity, sellOrders[minSellIndex].quantity);
        Trade trade{sellOrders[minSellIndex].price, fillQuantity};
        trades.push_back(trade);
        buyOrders[maxBuyIndex].quantity -= fillQuantity;
        sellOrders[minSellIndex].quantity -= fillQuantity;
        if (buyOrders[maxBuyIndex].quantity == 0) buyOrders.erase(buyOrders.begin() + maxBuyIndex);
        if (sellOrders[minSellIndex].quantity == 0) sellOrders.erase(sellOrders.begin() + minSellIndex);
    }

    return trades;
}

void OrderBook::addOrder(const Order& order) {
    if (order.quantity <= 0) {
        throw std::invalid_argument("Order quantity must be greater than zero.");
    }
    Order newOrder = order;
    newOrder.id = nextOrderId++;
    if (order.type == OrderType::BUY) {
        buyOrders.push_back(newOrder);
    } else {
        sellOrders.push_back(newOrder);
    }
    matchOrders();
}

void OrderBook::cancelOrder(int orderId) {
    for (int i = 0; i < buyOrders.size(); ++i) {
        if (buyOrders[i].id == orderId) {
            buyOrders.erase(buyOrders.begin() + i);
            return;
        }
    }
    for (int i = 0; i < sellOrders.size(); ++i) {
        if (sellOrders[i].id == orderId) {
            sellOrders.erase(sellOrders.begin() + i);
            return;
        }
    }
}

void OrderBook::amendOrder(int orderId, double newPrice, int newQuantity) {
    if (newQuantity <= 0 || newPrice <= 0) {
        throw std::invalid_argument("Order quantity and price must be greater than zero.");
    }
    for (auto& order : buyOrders) {
        if (order.id == orderId) {
            order.price = newPrice;
            order.quantity = newQuantity;
            matchOrders();
            return;
        }
    }
    for (auto& order : sellOrders) {
        if (order.id == orderId) {
            order.price = newPrice;
            order.quantity = newQuantity;
            matchOrders();
            return;
        }
    }
    throw std::invalid_argument("Order not found.");
}